#pragma once
// CONFLUENCE, a deck: a piece of music played as a record and as a clock would like it.
// Audio thread, a sample at a time, nothing allocated. Pure C++ (tests/moteurs/confluence.cpp).
//
// TWO PLACES. `pos` is where the piece IS (frames of the file, a double): the tempo, the hand, the
// loops and the clock move it, and it is the truth of everything shown and kept. `x` is what is
// HEARD. Without KEY LOCK, and under the hand, x is pos: a record. With it, x goes at the file's
// own speed (or at the key asked for) and is brought back to pos by short crossfades:
//   - just before each attack (Prepared::onset), so that the attack itself is whole and on time;
//   - between two attacks only when it has drifted by kDrift, where the sound best goes on.
// At the file's own tempo nothing is cut: its samples as they are.
//
// JUMPS. A loop and a jump that waits for the beat are known in advance: the crossfade is over when
// the new place starts, its attack is whole. A jump under the finger starts at once.
//
// SLIP. `slip` goes on as if nothing had been touched; let go, the piece is back there.
//
// STEMS. A piece taken apart brings its voice, drums and bass beside it (Stems.hpp). The deck still
// reads the piece itself: it adds the difference each part asks for. All of them open, nothing is
// added and nothing is read but the piece, to the bit.
#include "Stems.hpp"
#include "Track.hpp"
#include <cstring>

namespace confluence {

/// A piece and what the deck needs of it, made on a loading thread.
struct Prepared {
	std::shared_ptr<const Track> track;
	std::shared_ptr<const std::vector<int64_t>> onset;  // frames where something is struck, growing (never null)
	std::shared_ptr<const Stems> stems;                 // null: not taken apart, or not read yet
	bool parts = false;        // brings its parts to the deck that holds this piece already; to no other
	Prepared* next = nullptr;  // of the list of those given back
};

/// Where something is struck: a rise of 5 dB at least in 3 ms steps, over the whole sound or under
/// 150 Hz, taken back to the sample where it begins.
inline void findOnsets(const Track& t, std::vector<int64_t>& out) {
	out.clear();
	const int hop = std::max(16, int(std::lround(t.rate * 0.003)));
	const int64_t n = t.frames / hop;
	if (n < 16) return;
	std::vector<float> all(static_cast<size_t>(n)), low(static_cast<size_t>(n));
	const float a = 1.f - std::exp(-2.f * 3.14159265f * 150.f / t.rate), g = t.scale;
	float z1 = 0.f, z2 = 0.f, was = 0.f;
	for (int64_t h = 0; h < n; h++) {
		double e = 0.0, b = 0.0;
		const int16_t* p = &t.pcm[static_cast<size_t>(h * hop * 2)];
		for (int i = 0; i < hop; i++) {
			const float m = (p[2 * i] + p[2 * i + 1]) * 0.5f * g;
			z1 += a * (m - z1), z2 += a * (z1 - z2);
			const float d = m - 0.9f * was;  // the highs count as much as the lows
			was = m;
			e += double(d) * d, b += double(z2) * z2;
		}
		all[static_cast<size_t>(h)] = 10.f * std::log10(float(e / hop) + 1e-7f);
		low[static_cast<size_t>(h)] = 10.f * std::log10(float(b / hop) + 1e-7f);
	}
	auto rise = [&](const std::vector<float>& v, int64_t h) {  // over what came before it, 6 to 24 ms ago
		float top = -100.f;
		for (int64_t k = h - 8; k <= h - 2; k++) top = std::max(top, v[static_cast<size_t>(k)]);
		return v[static_cast<size_t>(h)] - top;
	};
	int64_t last = -1000;
	for (int64_t h = 8; h + 4 < n; h++) {
		const float r = std::max(rise(all, h), rise(low, h));
		if (r < 5.f || h - last < 14) continue;  // 42 ms between two
		bool best = true;
		for (int64_t k = h + 1; k <= h + 3; k++) best = best && std::max(rise(all, k), rise(low, k)) <= r + 3.f;
		if (!best) continue;
		// the sample where it leaves the level of before
		const int64_t from = (h - 2) * hop, to = (h + 2) * hop;
		int top = 1, before = 0;
		auto level = [&](int64_t i) { return std::abs(int(t.pcm[static_cast<size_t>(2 * i)]) + t.pcm[static_cast<size_t>(2 * i + 1)]); };
		for (int64_t i = from - 2 * hop; i < from; i++) before = std::max(before, level(i));
		for (int64_t i = from; i < to; i++) top = std::max(top, level(i));
		int64_t at = h * hop - hop / 2;
		const int over = std::max(before + (top - before) / 8, top / 8);
		for (int64_t i = from; i < to; i++)
			if (level(i) > over) { at = i; break; }
		out.push_back(std::max<int64_t>(0, at - 8));
		last = h;
	}
}

/// A piece ready for a deck. Any thread but the audio's.
inline std::unique_ptr<Prepared> prepare(std::shared_ptr<const Track> t) {
	auto p = std::make_unique<Prepared>();
	auto on = std::make_shared<std::vector<int64_t>>();
	findOnsets(*t, *on);
	p->track = std::move(t), p->onset = std::move(on);
	return p;
}

/// Between two samples of a file: a windowed sinc, 32 samples wide at its own speed, wider when it
/// goes faster (what would fold back is taken out). On a sample: that sample.
struct Reader {
	static constexpr int kSide = 16, kPhases = 512;
	float row[kPhases + 1][2 * kSide];
	float proto[kSide * kPhases + 2];  // one half
	Reader() {
		const double pi = 3.14159265358979323846, beta = 8.0;
		auto bessel = [](double x) { double s = 1.0, k = 1.0; for (int i = 1; i < 32; i++) k *= x * x / (4.0 * i * i), s += k; return s; };
		auto h = [&](double u) {
			const double w = u / kSide;
			if (std::fabs(w) >= 1.0) return 0.0;
			const double s = std::fabs(u) < 1e-12 ? 1.0 : std::sin(pi * u) / (pi * u);
			return s * bessel(beta * std::sqrt(1.0 - w * w)) / bessel(beta);
		};
		for (int p = 0; p <= kPhases; p++) {
			double sum = 0.0;
			for (int k = 0; k < 2 * kSide; k++) sum += h(k - kSide + 1 - double(p) / kPhases);
			for (int k = 0; k < 2 * kSide; k++) row[p][k] = float(h(k - kSide + 1 - double(p) / kPhases) / sum);
		}
		for (int i = 0; i < kSide * kPhases + 2; i++) proto[i] = float(h(double(i) / kPhases));
	}
	static const Reader& get() { static const Reader r; return r; }

	/// `speed`: frames a sample, whatever its sign.
	void read(const Track& t, double x, double speed, float& l, float& r) const {
		l = r = 0.f;
		const double fl = std::floor(x);
		const int64_t c = int64_t(fl);
		const float f = float(x - fl);
		const int16_t* pcm = t.pcm.data();
		speed = std::min(8.0, std::fabs(speed));
		if (c < -200 || c > t.frames + 200) return;
		if (speed <= 1.03) {
			if (f == 0.f) {
				if (c >= 0 && c < t.frames) l = pcm[2 * c] * t.scale, r = pcm[2 * c + 1] * t.scale;
				return;
			}
			const float u = f * kPhases;
			const int p = std::min(kPhases - 1, int(u));
			const float k1 = u - p, k0 = 1.f - k1;
			const float *a = row[p], *b = row[p + 1];
			const int64_t from = c - kSide + 1;
			float sl = 0.f, sr = 0.f;
			if (from >= 0 && from + 2 * kSide <= t.frames) {
				const int16_t* s = pcm + 2 * from;
				for (int k = 0; k < 2 * kSide; k++) {
					const float w = a[k] * k0 + b[k] * k1;
					sl += w * s[2 * k], sr += w * s[2 * k + 1];
				}
			}
			else
				for (int k = 0; k < 2 * kSide; k++) {
					const int64_t i = from + k;
					if (i < 0 || i >= t.frames) continue;
					const float w = a[k] * k0 + b[k] * k1;
					sl += w * pcm[2 * i], sr += w * pcm[2 * i + 1];
				}
			l = sl * t.scale, r = sr * t.scale;
			return;
		}
		const float in = float(1.0 / speed);
		const int side = int(std::ceil(kSide * speed));
		float sl = 0.f, sr = 0.f, sum = 0.f;
		for (int64_t i = c - side + 1; i <= c + side; i++) {
			const float u = std::fabs(float(i - c) - f) * in * kPhases;
			const int q = int(u);
			if (q >= kSide * kPhases) continue;
			const float w = proto[q] + (proto[q + 1] - proto[q]) * (u - q);
			sum += w;
			if (i < 0 || i >= t.frames) continue;
			sl += w * pcm[2 * i], sr += w * pcm[2 * i + 1];
		}
		const float g = sum > 1e-6f ? t.scale / sum : 0.f;
		l = sl * g, r = sr * g;
	}

	/// The same with the parts at `g`: the piece at the level of the rest, and each part by what it has more or less.
	void read(const Track& t, const Stems& s, const float (&g)[4], double x, double speed, float& l, float& r) const {
		const int16_t* from[4] = {t.pcm.data()};
		float by[4] = {g[3] * t.scale};
		int n = by[0] != 0.f ? 1 : 0;
		for (int q = 0; q < 3; q++)
			if (const float d = (g[q] - g[3]) * Stems::kScale; d != 0.f) from[n] = s.part[q].data(), by[n++] = d;
		l = r = 0.f;
		const double fl = std::floor(x);
		const int64_t c = int64_t(fl);
		const float f = float(x - fl);
		speed = std::min(8.0, std::fabs(speed));
		if (!n || c < -200 || c > t.frames + 200) return;
		if (speed <= 1.03 && f == 0.f) {
			if (c >= 0 && c < t.frames)
				for (int q = 0; q < n; q++) l += from[q][2 * c] * by[q], r += from[q][2 * c + 1] * by[q];
			return;
		}
		float w[2 * kSide * 8 + 4];  // at eight times its speed
		int64_t at = c - kSide + 1;
		int taps = 2 * kSide;
		if (speed <= 1.03) {
			const float u = f * kPhases;
			const int p = std::min(kPhases - 1, int(u));
			const float k1 = u - p, k0 = 1.f - k1;
			for (int k = 0; k < taps; k++) w[k] = row[p][k] * k0 + row[p + 1][k] * k1;
		}
		else {
			const float in = float(1.0 / speed);
			const int side = int(std::ceil(kSide * speed));
			at = c - side + 1, taps = 2 * side;
			float sum = 0.f;
			for (int k = 0; k < taps; k++) {
				const float u = std::fabs(float(at + k - c) - f) * in * kPhases;
				const int q = int(u);
				w[k] = q >= kSide * kPhases ? 0.f : proto[q] + (proto[q + 1] - proto[q]) * (u - q);
				sum += w[k];
			}
			const float even = sum > 1e-6f ? 1.f / sum : 0.f;
			for (int k = 0; k < taps; k++) w[k] *= even;
		}
		const int a = int(std::max<int64_t>(0, -at)), z = int(std::min<int64_t>(taps, t.frames - at));
		for (int q = 0; q < n; q++) {
			const int16_t* p = from[q] + 2 * at;
			float sl = 0.f, sr = 0.f;
			for (int k = a; k < z; k++) sl += w[k] * p[2 * k], sr += w[k] * p[2 * k + 1];
			l += sl * by[q], r += sr * by[q];
		}
	}
};

/// The clock the decks are held to: Sylve's when it runs, else the deck that leads.
struct Beat {
	double at = 0.0;    // beats, growing
	double bpm = 120.0;
	bool alive = false;
};

struct Deck {
	// --- what the hand sets (audio thread; the surface writes them there)
	double tempo = 1.0;      // of the fader: 1 = the file's own
	bool keyLock = true;
	float keyShift = 0.f;    // semitones
	bool sync = false;
	bool quantize = true;    // cues, loops and jumps on the grid
	bool slipOn = false;
	float startTime = 0.f, brakeTime = 0.f;  // seconds of the motor
	double fold = 1.0;       // under SYNC: a beat of the piece = `fold` beats of the clock (174 over 87)
	double lead = 0.0;       // beats: held by the hand ahead of the clock (a nudge under SYNC)
	float part[4] = {1.f, 1.f, 1.f, 1.f};  // how much of the voice, the drums, the bass, the rest

	// --- what it is doing
	const Prepared* p = nullptr;
	double pos = 0.0, slip = 0.0;
	bool playing = false, reverse = false;
	bool loopOn = false;
	double loopIn = -1.0, loopOut = -1.0;  // frames; under 0: none
	double cueAt = 0.0;      // frames: CUE
	Cue hot[kCues];          // seconds, this deck's own copy
	Grid grid;               // too: moved by hand while it plays
	uint32_t edition = 0;    // a cue, the grid or a loop has been changed by the hand: to be kept
	uint32_t ended = 0;      // the piece has come to its end, so many times
	float motor = 0.f;       // 0 stopped, 1 at speed
	float peak = 0.f;

	static constexpr double kDrift = 0.010, kWindow = 0.012;  // seconds
	static constexpr float kFade = 0.006f;

	const Track* track() const { return p ? p->track.get() : nullptr; }
	bool loaded() const { return p != nullptr; }
	double rate() const { return p ? p->track->rate : 48000.0; }
	double seconds() const { return pos / rate(); }
	double beatNow() const { return grid.beatAt(seconds()); }
	double bpmNow() const { return grid.bpm * tempo; }
	/// Frames of the file a sample, asked by the fader or the clock, the hand apart.
	double asked(const Beat& b) const { return sync && b.alive && grid.ok() ? b.bpm * fold / grid.bpm : tempo; }

	// --- a piece --------------------------------------------------------------------------------
	/// Takes `n` in place of what it holds, given back (to be freed elsewhere).
	const Prepared* load(const Prepared* n) {
		const Prepared* was = p;
		drop();
		p = n;
		playing = reverse = loopOn = hand_ = held_ = false;
		motor = 0.f, loopIn = loopOut = -1.0, bend_ = 0.0, lead = 0.0, wait_ = Wait();
		rolling_ = 0, onsetAt_ = 0;
		grid = Grid();
		for (Cue& c : hot) c = Cue();
		pos = slip = cueAt = 0.0;
		if (p) {
			const Facts& f = p->track->facts;
			grid = f.grid;
			for (int i = 0; i < kCues; i++) hot[i] = f.cue[i];
			pos = slip = cueAt = std::max(0.0, f.mainCue) * rate();
		}
		x_ = std::round(pos), fresh_ = true;
		for (int q = 0; q < 4; q++) part_[q] = part[q];
		return was;
	}
	/// The same piece, its parts come: nothing is heard of it, but what is cut already leaves in 5 ms.
	const Prepared* renew(const Prepared* n) {
		const Prepared* was = p;
		if (n->stems && !was->stems) for (float& g : part_) g = 1.f;
		p = n;
		return was;
	}
	bool apart() const { return p && p->stems; }

	// --- the transport ----------------------------------------------------------------------------
	void play(bool on, const Beat& b) {
		if (!p) return;
		if (on && !playing) {
			if (pos >= double(p->track->frames)) place(cueAt, true);
			if (sync && b.alive && grid.ok() && !loopOn) {  // at once, in step with the clock
				const double off = phase(b);
				if (std::fabs(off) < 0.5) place(pos - off * grid.beat() * rate(), true);
			}
			if (startTime <= 0.001f) motor = 1.f;
		}
		playing = on, held_ = false;
		if (!on && brakeTime <= 0.001f) motor = 0.f, dying();
	}
	/// The CUE button of a CD deck. Stopped: the cue is put here, heard while it is held. Playing: back to it, stopped.
	void cue(bool down, const Beat& b) {
		(void) b;
		if (!p) return;
		if (down) {
			if (playing && !held_) {
				playing = false, motor = 0.f, loopOn = false;
				dying(), place(cueAt, true);
				return;
			}
			if (std::fabs(pos - cueAt) > 2.0) cueAt = snapped(pos), edition++;
			place(cueAt, true);
			playing = held_ = true, motor = 1.f;
		}
		else if (held_) {
			held_ = playing = false, motor = 0.f;
			dying(), place(cueAt, true);
		}
	}
	bool holding() const { return held_; }

	/// A hot cue: kept there the first time, then gone to (on the beat with QUANTIZE while it plays).
	void hotCue(int n, const Beat& b) {
		if (!p || n < 0 || n >= kCues) return;
		Cue& c = hot[n];
		if (!c.used) {
			c = Cue(), c.used = true, c.colour = uint8_t(n);
			c.at = snapped(pos) / rate();
			if (loopOn && loopOut > loopIn) c.at = loopIn / rate(), c.len = (loopOut - loopIn) / rate();
			edition++;
			return;
		}
		const double to = c.at * rate();
		if (c.len > 0.0) loopIn = to, loopOut = to + c.len * rate(), loopOn = true;
		else if (loopOn && (to < loopIn || to >= loopOut)) loopOn = false;
		go(to, b);
		if (!playing) play(true, b);
	}
	void clearCue(int n) {
		if (n >= 0 && n < kCues && hot[n].used) hot[n] = Cue(), edition++;
	}

	// --- loops ------------------------------------------------------------------------------------
	/// `beats` long from here (from the line before with QUANTIZE); on already: its length changes.
	void loop(double beats) {
		if (!p) return;
		const double len = beatFrames() * beats;
		if (loopOn && loopIn >= 0.0) {
			loopOut = loopIn + len;
			if (pos >= loopOut) place(loopIn + std::fmod(pos - loopIn, len), false);
			return;
		}
		loopIn = quantize && grid.ok() ? floorLine(pos, std::min(1.0, beats)) : pos;
		loopOut = loopIn + len, loopOn = true;
	}
	void loopEdge(bool out) {  // IN and OUT by hand
		if (!p) return;
		if (!out) loopIn = snapped(pos), loopOut = -1.0, loopOn = false;
		else if (loopIn >= 0.0 && snapped(pos) > loopIn + 0.01 * rate()) loopOut = snapped(pos), loopOn = true;
	}
	void loopToggle(const Beat& b) {  // out of it, or back in
		if (loopOn) { loopOn = false; if (slipOn) back(); return; }
		if (loopIn >= 0.0 && loopOut > loopIn) loopOn = true, (pos < loopIn || pos >= loopOut) ? go(loopIn, b) : void();
	}
	void loopScale(double by) {
		if (loopIn < 0.0 || loopOut <= loopIn) return;
		const double len = (loopOut - loopIn) * by;
		if (len < 0.004 * rate() || len > double(p->track->frames)) return;
		loopOut = loopIn + len;
		if (loopOn && pos >= loopOut) place(loopIn + std::fmod(pos - loopIn, len), false);
	}
	void loopMove(double beats) {
		if (loopIn < 0.0 || loopOut <= loopIn) return;
		const double by = beatFrames() * beats;
		if (loopIn + by < 0.0 || loopOut + by > double(p->track->frames)) return;
		loopIn += by, loopOut += by;
		if (loopOn) place(pos + by, false);
	}
	double loopBeats() const { return loopIn >= 0.0 && loopOut > loopIn && p ? (loopOut - loopIn) / beatFrames() : 0.0; }
	/// A roll while it is held: the loop comes round, the piece goes on under it.
	void roll(double beats, bool on) {
		if (!p) return;
		if (on) {
			if (!rolling_) rollIn_ = loopIn, rollOut_ = loopOut, rollWas_ = loopOn;
			rolling_++, loopOn = false;
			loop(beats);
		}
		else if (rolling_ > 0) {
			rolling_ = 0, loopIn = rollIn_, loopOut = rollOut_, loopOn = rollWas_;
			back();
		}
	}
	/// Backwards while it is held, the piece going on under it.
	void censor(bool on) {
		if (!p || on == reverse) return;
		reverse = on;
		if (!on) back();
	}
	void jump(double beats, const Beat& b) {
		if (!p) return;
		const double by = beatFrames() * beats;
		if (loopOn) return loopMove(beats);
		(void) b;
		place(std::max(0.0, std::min(double(p->track->frames), pos + by)), false);  // a whole number of beats: it stays in step
	}
	/// Anywhere, by the hand on the picture; `keep`: in step with the clock under SYNC.
	void seek(double frames, const Beat& b) {
		if (!p) return;
		loopOn = loopOn && frames >= loopIn && frames < loopOut;
		if (playing && sync && b.alive && grid.ok()) {
			place(frames, true);
			const double off = phase(b);
			place(pos - off * grid.beat() * rate(), true);
		}
		else place(frames, true);
	}

	// --- the hand on the record -------------------------------------------------------------------
	void touch(bool on) {
		if (!p || on == hand_) return;
		hand_ = on, handAt_ = pos, v_ = on ? v_ : v_;
		if (!on) { if (slipOn && playing) back(); vHand_ = 0.0; }
	}
	bool touched() const { return hand_; }
	void drag(double frames) { if (hand_) handAt_ += frames; }
	/// Pushed or held back, a share of its speed (0.02: 2 % faster), while it lasts.
	void nudge(double by) { bend_ = by; }

	// --- the grid ---------------------------------------------------------------------------------
	void downbeatHere() { if (p) grid.first = seconds(), grid.byHand = true, grid.confidence = 1.f, edition++; }
	void gridMove(double seconds) { grid.first += seconds, grid.byHand = true, edition++; }
	/// Its tempo changed around the place that plays.
	void gridTempo(double bpm) {
		if (!p || bpm < 20.0 || bpm > 400.0) return;
		const double line = grid.ok() ? grid.secondsAt(std::round(grid.beatAt(seconds()) / 4.0) * 4.0) : seconds();
		grid.bpm = bpm, grid.first = line, grid.byHand = true, grid.confidence = 1.f, edition++;
	}

	// --- a sample ---------------------------------------------------------------------------------
	void process(const Beat& b, float& l, float& r) {
		l = r = 0.f;
		if (!p) return;
		const Track& t = *p->track;
		const double dt = 1.0 / t.rate;
		// the motor
		const float to = playing ? 1.f : 0.f, time = playing ? startTime : brakeTime;
		if (motor != to) {
			const float step = time > 0.001f ? float(dt) / time : 1.f;
			motor = to > motor ? std::min(to, motor + step) : std::max(to, motor - step);
			if (motor == 0.f) dying();
		}
		// how fast
		double speed = asked(b);
		if (sync && b.alive && grid.ok() && playing && !hand_ && motor >= 1.f && !reverse && !waiting()) {
			lead += bend_ * speed * grid.bpm / 60.0 / fold * dt;  // a nudge moves it for good
			const double off = phase(b);
			speed *= 1.0 - std::max(-0.06, std::min(0.06, off * 1.5));
		}
		else speed *= 1.0 + bend_;
		speed *= motor;
		if (reverse) speed = -speed;
		const double free = speed;
		if (hand_) {
			const double k = 1.0 - std::exp(-dt / 0.004);
			vHand_ += k * ((handAt_ - pos) * (dt / 0.008) - vHand_);
			speed = std::max(-24.0, std::min(24.0, vHand_));
		}
		if (waiting()) step(b);
		// where it is
		const double before = pos;
		pos += speed;
		if (slipOn || rolling_ || reverse) slip += std::fabs(free);
		else slip = pos;
		bool moving = std::fabs(speed) > 1e-5;
		if (loopOn && loopOut > loopIn && !hand_ && speed > 0.0) {
			const double len = loopOut - loopIn, ahead = std::min(len * 0.25, kFade * t.rate * speed);
			if (before < loopOut && pos >= loopOut - ahead) place(pos - len, false, int(ahead / speed));
		}
		// (lot 30) its last 4 ms fade: a piece that ends on a full sample clicked, its last one played twice
		if (pos >= double(t.frames) - 0.004 * t.rate * speed && speed > 0.0 && playing && !loopOn) {
			playing = false, motor = 0.f, held_ = false, ended++;
			pos = double(t.frames);
			dying();
			moving = false;
		}
		if (pos < -2.0 * t.rate) pos = -2.0 * t.rate;
		if (hand_ && pos > double(t.frames)) pos = double(t.frames);
		// what is heard
		parted_ = p->stems != nullptr;
		if (parted_) {
			bool whole = true;
			const float step = float(dt) / 0.005f;
			for (int q = 0; q < 4; q++) {
				if (part_[q] != part[q]) part_[q] = part[q] > part_[q] ? std::min(part[q], part_[q] + step) : std::max(part[q], part_[q] - step);
				whole = whole && part_[q] == 1.f;
			}
			parted_ = !whole;
		}
		const bool record = !keyLock || hand_ || reverse || speed < 0.35 || speed > 2.5 || motor < 1.f;
		const double key = keyLock && keyShift != 0.f ? std::exp2(keyShift / 12.0) : 1.0;
		if (moving) {
			if (record) {
				if (!asRecord_ || fresh_) {
					if (!fresh_ && std::fabs(x_ - before) > 0.75) cut(before, int(0.003 * t.rate));
					x_ = before, asRecord_ = true;
				}
				inc_ = speed;
			}
			else {
				if (asRecord_ || fresh_) {
					const double at = key == 1.0 ? std::round(before) : before;
					if (!fresh_ && std::fabs(x_ - at) > 0.01) cut(at, int(0.002 * t.rate));
					x_ = at, asRecord_ = false, onsetAt_ = after(before);
				}
				inc_ = key;
				follow(before, speed, key);
			}
			fresh_ = false;
			float a, c;
			hear(t, x_, inc_, a, c);
			x_ += inc_;
			if (asRecord_) x_ = pos;
			float in = 1.f;
			if (up_ < upLen_) {
				const float u = float(++up_) / float(upLen_);
				in = shape(u);
			}
			l = a * in, r = c * in;
		}
		else {
			if (!asRecord_) x_ = pos, asRecord_ = true;
			inc_ = 0.0;
		}
		for (Old& o : old_) {
			if (o.left <= 0) continue;
			float a, c;
			hear(t, o.x, o.inc, a, c);
			o.x += o.inc;
			const float g = o.gain * shape(float(--o.left) / float(o.len));
			l += a * g, r += c * g;
		}
		const float m = std::max(std::fabs(l), std::fabs(r));
		peak = m > peak ? m : peak * 0.9998f;
		if (std::fabs(peak) < 1e-8f) peak = 0.f;
	}
	/// Beats ahead of the clock (under 0: late), of the nearest beat. SYNC brings it to 0.
	double phase(const Beat& b) const {
		if (!grid.ok()) return 0.0;
		const double d = beatNow() / 1.0 - (b.at + lead) * fold;
		return d - std::round(d);
	}
	bool waiting() const { return wait_.on; }
	double beatFrames() const { return (grid.ok() ? grid.beat() : 0.5) * rate(); }

private:
	struct Old { double x = 0.0, inc = 0.0; int left = 0, len = 1; float gain = 1.f; };
	struct Wait { bool on = false; double to = 0.0, beat = 0.0; };
	Old old_[4];
	Wait wait_;
	double x_ = 0.0, inc_ = 0.0;
	double handAt_ = 0.0, vHand_ = 0.0, v_ = 0.0, bend_ = 0.0;
	double rollIn_ = -1.0, rollOut_ = -1.0;
	bool rollWas_ = false, hand_ = false, held_ = false, asRecord_ = true, fresh_ = true;
	int rolling_ = 0, up_ = 1, upLen_ = 1;
	size_t onsetAt_ = 0;  // the first attack after pos
	float part_[4] = {1.f, 1.f, 1.f, 1.f};  // as heard now
	bool parted_ = false;                   // one of them is not whole

	void hear(const Track& t, double x, double inc, float& l, float& r) const {
		if (parted_) Reader::get().read(t, *p->stems, part_, x, inc, l, r);
		else Reader::get().read(t, x, inc, l, r);
	}
	static float shape(float u) { return u * u * (3.f - 2.f * u); }  // two of them, one coming and one leaving: always 1
	double snapped(double frames) const { return quantize && grid.ok() ? std::max(0.0, grid.snap(frames / rate()) * rate()) : frames; }
	double floorLine(double frames, double every) const { return grid.secondsAt(std::floor(grid.beatAt(frames / rate()) / every + 1e-4) * every) * rate(); }
	size_t after(double at) const {
		return size_t(std::upper_bound(p->onset->begin(), p->onset->end(), int64_t(at)) - p->onset->begin());
	}
	/// What is heard leaves in `n` samples, what comes starts at `at`.
	void cut(double at, int n, float gain = 1.f) {
		n = std::max(16, n);
		Old* o = &old_[0];
		for (Old& k : old_) if (k.left < o->left) o = &k;
		const float g = up_ < upLen_ ? shape(float(up_) / float(upLen_)) : 1.f;  // it was itself still coming
		*o = Old{x_, inc_, n, n, gain * g};
		x_ = at, up_ = 0, upLen_ = n;
	}
	void dying() {  // it stops: 4 ms
		if (std::fabs(inc_) > 1e-5) cut(x_, int(0.004 * rate()));
		inc_ = 0.0, asRecord_ = true, fresh_ = true, x_ = pos;
	}
	void drop() { for (Old& o : old_) o.left = 0; up_ = upLen_ = 1, inc_ = 0.0; }
	/// The piece is at `to` from now on. `hard`: under the finger, its first sample whole (the old one leaves behind it).
	void place(double to, bool hard, int n = 0) {
		if (std::fabs(inc_) > 1e-5 && !fresh_) {
			const double shift = asRecord_ ? 0.0 : std::max(-0.02 * rate(), std::min(0.02 * rate(), x_ - pos));
			double at = to + (hard ? 0.0 : shift);
			if (!asRecord_ && keyShift == 0.f) at = std::round(at);
			cut(at, n > 0 ? n : int((hard ? 0.002 : 0.005) * rate()));
		}
		else x_ = to;
		pos = to;
		if (!slipOn && !rolling_ && !reverse) slip = to;
		if (p) onsetAt_ = after(to);
	}
	void back() { place(slip, false); }  // out of a roll, a scratch, a loop under SLIP
	/// There now, or on the next beat of the clock.
	void go(double to, const Beat& b) {
		if (!playing || !quantize || !grid.ok()) return place(to, true);
		// the jump keeps the place in the beat: at once, and still in step
		if (!b.alive || !sync) {
			const double in = grid.beatAt(seconds()), part = in - std::floor(in + 0.02);
			return place(to + std::max(0.0, part) * beatFrames(), true);
		}
		const double part = (b.at + lead) * fold - std::floor((b.at + lead) * fold + 0.02);
		place(to + std::max(0.0, part) * beatFrames(), true);
	}
	void step(const Beat& b) { if (b.at >= wait_.beat) wait_.on = false, place(wait_.to, true); }

	/// KEY LOCK: what is heard is brought back to where the piece is.
	void follow(double at, double speed, double key) {
		const Track& t = *p->track;
		const double d = at - x_;  // over 0: what is heard is late
		const std::vector<int64_t>& on = *p->onset;
		while (onsetAt_ < on.size() && double(on[onsetAt_]) <= at) onsetAt_++;
		if (up_ < upLen_) return;
		const int n = int(kFade * t.rate);
		const double next = onsetAt_ < on.size() ? double(on[onsetAt_]) : 1e18;
		const double left = (next - at) / speed;  // samples before the attack
		if (left <= n && left >= 24.0) {
			double to = next - left * key;
			if (key == 1.0) to = std::round(to);
			if (std::fabs(to - x_) > 0.0002 * t.rate) cut(to, int(left) - 8);
			return;
		}
		// it must not play the attack before its time
		const bool early = d < 0.0 && next < 1e17 && (next - x_) / key < n + 32.0 && left > n + 32.0;
		if (std::fabs(d) < kDrift * t.rate && !early) return;
		if (left < 2.0 * n && !early) return;  // the attack will do it
		const double prev = onsetAt_ > 0 ? double(on[onsetAt_ - 1]) : -1e18;
		double lo = at - kWindow * t.rate, hi = at + kWindow * t.rate;
		if (at > prev + 0.012 * t.rate) lo = std::max(lo, prev + 0.008 * t.rate);  // nor twice
		if (next < 1e17) hi = std::min(hi, next - left * key + 0.001 * t.rate);
		if (early) hi = std::min(hi, at);
		if (hi <= lo + 8.0) hi = lo + 8.0;
		float like = 1.f;
		const double to = best(t, x_, lo, hi, d > 0.0, like);
		cut(key == 1.0 ? std::round(to) : to, early ? std::min(n, std::max(24, int((next - x_) / key) - 8)) : int(1.5 * n));
	}
	/// Where, from `lo` to `hi`, the sound looks most like what goes on from `from`.
	double best(const Track& t, double from, double lo, double hi, bool forward, float& like) {
		static constexpr int kThin = 4, kM = 220, kMost = 700;
		float ref[kM], c[kMost + kM];
		const int64_t f0 = int64_t(from), l0 = int64_t(lo);
		const int q = std::min(kMost - 1, std::max(1, int((hi - lo) / kThin)));
		auto mono = [&](int64_t i) { return i >= 0 && i < t.frames ? float(int(t.pcm[size_t(2 * i)]) + t.pcm[size_t(2 * i + 1)]) : 0.f; };
		auto thin = [&](int64_t i) { return mono(i) + mono(i + 1) + mono(i + 2) + mono(i + 3); };
		double own = 1.0, e = 1.0;
		for (int i = 0; i < kM; i++) ref[i] = thin(f0 + int64_t(i) * kThin), own += double(ref[i]) * ref[i];
		for (int i = 0; i < q + kM; i++) c[i] = thin(l0 + int64_t(i) * kThin);
		for (int i = 0; i < kM; i++) e += double(c[i]) * c[i];
		int at = 0;
		float top = -1e9f;
		for (int k = 0; k <= q - 1; k++) {
			float s = 0.f;
			for (int i = 0; i < kM; i++) s += ref[i] * c[k + i];
			const float fit = float(s / std::sqrt(own * std::max(1.0, e)));
			const float far = float(k) / float(q);  // a little rather on the side it drifts to: the next cut is further
			const float score = fit + 0.05f * (forward ? far : 1.f - far);
			if (score > top) top = score, at = k, like = fit;
			e += double(c[k + kM]) * c[k + kM] - double(c[k]) * c[k];
		}
		// to the sample
		const int64_t base = l0 + int64_t(at) * kThin;
		double fine = -1e30;
		int64_t got = base;
		for (int64_t k = base - kThin; k <= base + kThin; k++) {
			double s = 0.0, en = 1.0;
			for (int i = 0; i < 400; i++) {
				const double a = mono(f0 + 2 * i), v = mono(k + 2 * i);
				s += a * v, en += v * v;
			}
			s /= std::sqrt(en);
			if (s > fine) fine = s, got = k;
		}
		return double(got) + (from - double(f0));
	}
};

}  // namespace confluence
