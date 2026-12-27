// The audio tracks without the rack: every edit compared, tick by tick, with the same one
// done on a plain table. g++ -std=c++17 app/tests/audio_check.cpp
#include "../engine/AudioPlay.hpp"
#include "../engine/Timeline.hpp"
#include <cstdio>
#include <random>
using namespace arr;
using appeng::sound::kPi;

struct Heard { int file = -1; int32_t at = 0; bool operator==(const Heard& b) const { return file == b.file && at == b.at; } };
using Table = std::vector<Heard>;
static constexpr int kTracks = 3, kLen = 4000;

static Table tableOf(const AudioLanes& l, int track) {
	Table t(kLen);
	for (const AudioClip& c : l.clips)
		if (c.track == track)
			for (int32_t x = c.t; x < c.end() && x < kLen; x++) t[size_t(x)] = {std::atoi(c.file.c_str()), c.at(x)};
	return t;
}

// --- the sound itself: files written here, read by SoundFile.hpp, played by AudioPlay.hpp

static int gFalse = 0, gSaid = 0;
static void say(const char* what, bool ok, double v, const char* unit) { gSaid++, gFalse += !ok; std::printf("  %-58s %10.4f %s%s\n", what, v, unit, ok ? "" : "   FAUX"); }

static void wav(const char* path, const std::vector<float>& x, int rate, int bits) {
	FILE* f = std::fopen(path, "wb");
	const uint32_t step = uint32_t(bits / 8), data = uint32_t(x.size()) * step;
	auto u32 = [&](uint32_t v) { std::fwrite(&v, 4, 1, f); };
	auto u16 = [&](uint16_t v) { std::fwrite(&v, 2, 1, f); };
	std::fwrite("RIFF", 1, 4, f), u32(36 + data), std::fwrite("WAVEfmt ", 1, 8, f), u32(16), u16(1), u16(1), u32(uint32_t(rate)), u32(uint32_t(rate) * step), u16(uint16_t(step)), u16(uint16_t(bits)), std::fwrite("data", 1, 4, f), u32(data);
	for (float v : x) {
		const int32_t q = int32_t(std::lrint(v * (bits == 16 ? 32767.0 : 8388607.0)));
		std::fwrite(&q, 1, step, f);
	}
	std::fclose(f);
}
static std::vector<float> sine(double hz, int rate, double sec, float g = 0.5f) {
	std::vector<float> x(size_t(sec * rate));
	for (size_t k = 0; k < x.size(); k++) x[k] = g * float(std::sin(2.0 * kPi * hz * double(k) / rate));
	return x;
}
struct Player {
	appeng::Score s;
	appeng::Voices v;
	std::vector<float> out;
	/// The song from tick `from`, `bpm(tick)`; a loop [a, b) when b > 0.
	void run(double sec, const std::function<double(double)>& bpm, int32_t from = 0, int32_t a = 0, int32_t b = 0) {
		s.ready(), v.use(&s);
		double pos = from;
		int32_t last = -1;
		const int n = 32, q = int(sec * s.rate / n);
		for (int k = 0; k < q; k++) {
			float l[arr::kAudioTracks][32] = {}, r[arr::kAudioTracks][32] = {};
			float *pl[arr::kAudioTracks], *pr[arr::kAudioTracks];
			for (int t = 0; t < arr::kAudioTracks; t++) pl[t] = l[t], pr[t] = r[t];
			int at = -1;
			const double now = bpm(pos);
			for (int i = 0; i < n; i++) {
				if (b > 0 && pos >= b) pos -= b - a;
				if (int32_t(pos + 1e-9) != last) last = int32_t(pos + 1e-9), at = i;
				pos += now * arr::kBeat / 60.0 / s.rate;
			}
			v.run(n, true, at, last, false, float(now), 0, pl, pr);
			out.insert(out.end(), l[0], l[0] + n);
		}
	}
	double jump() const {  // the greatest step of the slope: a click
		double m = 0.0;
		for (size_t k = 2; k < out.size(); k++) m = std::max(m, std::fabs(double(out[k]) - 2.0 * out[k - 1] + out[k - 2]));
		return m;
	}
	double hz(size_t a, size_t b) const {
		double first = -1, end = -1;
		int n = 0;
		for (size_t k = a + 1; k < b; k++) if (out[k - 1] < 0.f && out[k] >= 0.f) { end = double(k) - out[k] / (out[k] - out[k - 1]); if (first < 0) first = end; else n++; }
		return n * s.rate / (end - first);
	}
};
static AudioClip clip(int32_t t, int32_t len, double bpm) { AudioClip c; c.t = t, c.len = len, c.bpm = bpm, c.file = "x"; return c; }

static void sounds() {
	using appeng::Sound;
	const char* path = "build/tmp/audc.wav";
	auto read = [&](const std::vector<float>& x, int rate, int bits, float to) { wav(path, x, rate, bits); auto s = std::make_unique<Sound>(); s->path = path, s->rate = to, appeng::loadSound(*s); return s; };
	auto at = [](double b) { return [b](double) { return b; }; };
	const std::vector<float> s440 = sine(440.0, 48000, 8.0);
	{
		std::mt19937 g(5);
		std::vector<float> noise(48000 * 4);
		for (float& v : noise) v = float(int(g() % 60001) - 30000) / 32767.f;
		auto s = read(noise, 48000, 16, 48000.f);
		say("a 16 bit file read: its own samples", s->ready() && s->frames == int64_t(noise.size()), double(s->frames), "frames");
		auto gap = [&](Player& p, size_t skip, size_t from, size_t to) { double m = 0.0; for (size_t k = from; k < to; k++) m = std::max(m, std::fabs(double(p.out[k]) - noise[k - skip])); return m; };
		Player p;
		p.s.at(48000.f), p.s.tracks = 1, p.s.add(clip(24, 192, 120.0), *s, 0.f, 1.f);
		p.run(4.4, at(120.0));
		double m = gap(p, 24000, 24000, p.out.size());
		say("at its tempo, one beat late: the same samples", m < 5e-5, m, "of 1");
		Player q;
		q.s.at(48000.f), q.s.tracks = 1;
		const AudioClip c = clip(24, 192, 120.0);
		q.s.add(c.part(24, 77), *s, 0.f, 1.f), q.s.add(c.part(77, 216), *s, 0.f, 1.f);
		q.run(4.4, at(120.0)), m = 0.0;
		for (size_t k = 0; k < p.out.size(); k++) m = std::max(m, std::fabs(double(p.out[k]) - q.out[k]));
		say("cut in two: the same sound", m < 1e-6, m, "of 1");
		Player u;
		u.s.at(48000.f), u.s.tracks = 1, u.s.add(clip(0, 192, 120.0), *s, 0.f, 1.f);
		u.run(1.0, at(120.0), 48);
		m = 0.0;
		for (size_t k = 100; k < 40000; k++) m = std::max(m, std::fabs(double(u.out[k]) - noise[k + 48000]));
		say("started in its middle: the same samples", m < 5e-5, m, "of 1");
	}
	{
		auto s = read(sine(440.0, 44100, 6.0), 44100, 24, 48000.f);
		double e = 0.0, w = 0.0;
		for (int64_t k = 2000; k < s->frames - 2000; k++) { const double x = 0.5 * std::sin(2.0 * kPi * 440.0 * double(k) / 48000.0), d = s->data[size_t(k)] * double(s->scale) - x; e += d * d, w += x * x; }
		say("44.1 to 48 kHz: noise under the sine", 10.0 * std::log10(e / w) < -85.0, 10.0 * std::log10(e / w), "dB");
	}
	for (const double b : {90.0, 113.0, 124.0, 180.0}) {
		auto s = read(s440, 48000, 16, 48000.f);
		Player p;
		p.s.at(48000.f), p.s.tracks = 1, p.s.add(clip(0, 10000, 120.0), *s, 0.f, 1.f);
		p.run(4.0, at(b));
		char what[96];
		std::snprintf(what, sizeof(what), "a file at 120 played at %.0f: its pitch, 440 Hz", b);
		const double hz = p.hz(4000, 180000);
		say(what, std::fabs(hz - 440.0) < 1.5, hz, "Hz");
		say("  no click: the curve of the sine at most", p.jump() < 0.5 * std::pow(2.0 * kPi * 440.0 / 48000.0, 2) * 2.5, p.jump() / (0.5 * std::pow(2.0 * kPi * 440.0 / 48000.0, 2)), "times its own");
	}
	{  // a click on each beat, decaying noise: where it is heard while the tempo goes from 100 to 160
		std::vector<float> x(48000 * 16, 0.f);
		std::mt19937 g(9);
		for (int b = 0; b < 32; b++) for (int k = 0; k < 3000; k++) x[size_t(b) * 24000 + size_t(k)] = 0.8f * std::exp(-k / 500.f) * float(int(g() % 2001) - 1000) / 1000.f;
		for (const bool ramp : {false, true}) {
			auto s = read(x, 48000, 16, 48000.f);
			Player p;
			p.s.at(48000.f), p.s.tracks = 1, p.s.add(clip(0, 700, 120.0), *s, 0.f, 1.f);
			std::function<double(double)> bpm = [&](double t) { return ramp ? 100.0 + 60.0 * std::min(1.0, t / 700.0) : 137.0; };
			p.run(10.0, bpm);
			std::vector<double> beats;  // samples of the beats of the song
			double pos = 0.0;
			int32_t last = -1;
			for (size_t k = 0; k < p.out.size(); k++) { if (int32_t(pos / 24 + 1e-9) != last) last = int32_t(pos / 24 + 1e-9), beats.push_back(double(k)); if (k % 32 == 0) {} pos += bpm(pos) * 24.0 / 60.0 / 48000.0; }
			double most = 0.0, sum = 0.0;
			int n = 0;
			for (size_t b = 1; b + 1 < beats.size() && b < 28; b++) {
				size_t from = size_t(std::max(0.0, beats[b] - 2400)), k = from;
				while (k < from + 4800 && std::fabs(p.out[k]) < 0.25f) k++;
				const double d = (double(k) - beats[b]) / 48.0;
				most = std::max(most, std::fabs(d)), sum += std::fabs(d), n++;
			}
			say(ramp ? "clicks on the beats, the tempo going from 100 to 160: worst" : "clicks on the beats, at 137: worst", most < 25.0, most, "ms");
			say("  and on the whole", sum / n < 12.0, sum / n, "ms");
		}
	}
	{  // a loop of a bar in the file, played for 8; the song's own loop
		auto s = read(sine(220.0, 48000, 2.0), 48000, 16, 48000.f);  // 440 whole turns a bar
		Player p;
		p.s.at(48000.f), p.s.tracks = 1;
		AudioClip c = clip(0, 96 * 8, 120.0);
		c.loop = 96;
		p.s.add(c, *s, 0.f, 1.f), p.run(12.0, at(120.0));
		double m = 0.0;
		for (size_t k = 0; k < 11 * 48000; k++) m = std::max(m, std::fabs(double(p.out[k]) - 0.5 * std::sin(2.0 * kPi * 220.0 * double(k) / 48000.0)));
		say("a file of a bar turning for 6 bars: the same sine", m < 1e-3, m, "of 1");
		Player q;
		q.s.at(48000.f), q.s.tracks = 1, q.s.add(c, *s, 0.f, 1.f), q.run(12.0, at(131.0), 0, 0, 192);
		say("  the song looping at another tempo: no click", q.jump() < 0.03, q.jump(), "of 1");
		AudioClip f = clip(0, 96, 120.0);
		f.fadeIn = 48, f.fadeOut = 24;
		Player r;
		r.s.at(48000.f), r.s.tracks = 1, r.s.add(f, *s, -6.f, 1.f), r.run(3.0, at(120.0));
		auto top = [&](size_t a, size_t b) { float t = 0.f; for (size_t k = a; k < b; k++) t = std::max(t, std::fabs(r.out[k])); return double(t); };
		say("fades: half way up", std::fabs(top(23800, 24200) - 0.25 * 1.0024 * std::sin(kPi / 4)) < 0.006, top(23800, 24200), "of 1");
		say("  nothing after its end", top(96200, 140000) == 0.0, top(96200, 140000), "of 1");
	}
	std::remove(path);
}

/// The song: what moves the lanes moves the sounds with them.
static void songs() {
	auto ok = [](const char* what, bool good, double v) { say(what, good, v, ""); };
	Song s;
	s.bar = 96, s.len = 8 * 96;
	const int k = s.audio.add("");
	AudioClip c = clip(96, 192, 120.0);
	c.track = k, c.in = 10;
	s.put(c), s.paint(PATTERN, 5, "m", 96, 288, 2.f);
	const auto all = [](const Lane&) { return true; };
	const auto machine = [](const Lane& l) { return l.kind == PATTERN && l.id == 5; };
	ok("one audio track, no lane of it", s.audio.tracks[0].on && s.lanes.size() == 1 && k == 0, double(s.lanes.size()));
	Song t = s;
	t.move(96, 288, 480, all, false);
	ok("a zone moved: the sound with it", t.audio.clips.size() == 1 && t.audio.clips[0].t == 480 && t.audio.clips[0].in == 10 && t.find(PATTERN, 5)->at(480) == 2.f, t.audio.clips[0].t);
	t = s, t.move(96, 288, 480, machine, false);
	ok("the machine alone moved: the sound stays", t.audio.clips.size() == 1 && t.audio.clips[0] == s.audio.clips[0], t.audio.clips[0].t);
	t = s, t.move(96, 192, 672, all, true);
	ok("a bar of it copied to the last bar", t.audio.clips.size() == 2 && t.audio.clips[1].t == 672 && t.audio.clips[1].len == 96 && t.len == 768, t.len);
	t = s, t.removeTime(144, 240);
	ok("time taken out inside it: two pieces, what follows earlier", t.audio.clips.size() == 2 && t.audio.clips[1].t == 144 && t.audio.clips[1].in == 154 && t.len == 672, t.audio.clips[1].in);
	t = s, t.insertTime(192, 96);
	ok("time put in: cut in two, silence between", t.audio.clips.size() == 2 && !t.audio.at(0, 200) && t.audio.at(0, 288) && t.audio.at(0, 288)->at(288) == 106, t.len);
	t = s, t.audio.split(0, 200), t.removeTime(480, 576);
	ok("cut by hand: still cut after another edit", t.audio.clips.size() == 2, double(t.audio.clips.size()));
	Song take;
	take.bar = 96, take.len = 192, take.paint(MUTE, 5, "m", 0, 96, 1.f);
	t = s, t.append(take.copy(0, 192, all));
	ok("what was played put after: the sounds stay", t.audio == s.audio && t.len == 960, t.len);
	c.t = 700, t = s, t.put(c);
	ok("a sound past the end: the song goes on to its bar", t.len == 960, t.len);
}

int main() {
	sounds(), songs();
	std::printf("pistes audio, le son et la chanson : %d mesures, %d fausses\n", gSaid, gFalse);
	std::mt19937 g(11);
	auto r = [&](int n) { return int32_t(g() % uint32_t(n)); };
	int bad = 0, done = 0;
	for (int run = 0; run < 60; run++) {
		AudioLanes l;
		Table t[kTracks];
		for (Table& x : t) x.assign(kLen, {});
		for (int k = 0; k < 120 && !bad; k++) {
			const int32_t a = r(1500), b = a + 1 + r(500), to = r(1500);
			const int tr = r(kTracks), op = r(7);
			auto sel = [&](int x) { return x != tr; };
			if (op <= 1) {
				AudioClip c;
				c.track = tr, c.t = a, c.len = b - a, c.file = std::to_string(r(4)), c.in = r(200), c.loop = r(2) ? 0 : 24 * (1 + r(8));
				if (c.loop) c.in %= c.loop;
				l.put(c);
				for (int32_t x = a; x < b; x++) t[tr][size_t(x)] = {std::atoi(c.file.c_str()), c.at(x)};
			}
			else if (op == 2) {
				l.erase(a, b, sel);
				for (int q = 0; q < kTracks; q++) if (sel(q)) std::fill(t[q].begin() + a, t[q].begin() + b, Heard{});
			}
			else if (op == 3) {
				const auto c = l.copy(a, b, sel);
				l.paste(to, b - a, c, sel);
				for (int q = 0; q < kTracks; q++) if (sel(q)) { const Table c2(t[q].begin() + a, t[q].begin() + b); std::copy(c2.begin(), c2.end(), t[q].begin() + to); }
			}
			else if (op == 4) {
				l.close(a, b);
				for (Table& x : t) x.erase(x.begin() + a, x.begin() + b), x.resize(kLen);
			}
			else if (op == 5) {
				l.open(a, b - a);
				for (Table& x : t) x.insert(x.begin() + a, size_t(b - a), Heard{}), x.resize(kLen);
			}
			else l.split(tr, a);
			// past the table: the same end for both
			l.erase(kLen, 1 << 29, [](int) { return true; });
			for (int q = 0; q < kTracks; q++) {
				done++;
				if (!(tableOf(l, q) == t[q])) bad++, std::printf("FAUX passe %d, geste %d (%d), piste %d\n", run, k, op, q);
			}
			for (size_t i = 1; i < l.clips.size(); i++)
				if (l.clips[i].track == l.clips[i - 1].track && l.clips[i].t < l.clips[i - 1].end()) bad++, std::printf("FAUX : deux morceaux se couvrent\n");
		}
	}
	std::printf("pistes audio : %d comparaisons, %d fausses\n", done, bad);
	return gFalse || bad != 0;
}
