#include "AudioTracks.hpp"
#include "AppEngine.hpp"
#include "../../src/core/AppBridge.hpp"
#include "../../src/core/Quantum.hpp"
#include "../../src/core/Shared.hpp"
#include <ctime>

using namespace rack;

namespace appeng {

static core::Transport& T() { return core::Registry::get().transport; }

AudioTracks& AudioTracks::get() {
	static AudioTracks* a = new AudioTracks;  // never destroyed, as the arrangement
	return *a;
}

// ------------------------------------------------------------------ the files

static bool whole(const std::string& f) { return (f.size() > 1 && f[1] == ':') || (!f.empty() && (f[0] == '/' || f[0] == '\\')); }
static std::string folderOf(const std::string& session, const std::string& free) {
	return session.empty() ? system::join(free, "Audio tracks") : system::join(system::getDirectory(session), system::getStem(session) + " sounds");
}

void AudioTracks::place(const std::string& session, const std::string& free) {
	free_ = free;
	if (session == session_) return;
	session_ = session;
	sounds_.clear();  // another session: what it plays is read again, what plays now is held by its plan
}
std::string AudioTracks::resolve(const std::string& file) const {
	if (whole(file)) return file;
	const std::string here = system::join(session_.empty() ? free_ : system::getDirectory(session_), file);
	if (system::exists(here)) return here;
	auto it = was_.find(file);
	return it == was_.end() ? here : it->second;
}
std::string AudioTracks::shortened(const std::string& file) const {
	if (session_.empty() || !whole(file)) return file;
	const std::string dir = system::getDirectory(session_) + "/";
	std::string a = file, b = dir;
	for (std::string* s : {&a, &b}) std::replace(s->begin(), s->end(), '\\', '/');
	return a.size() > b.size() && a.compare(0, b.size(), b) == 0 ? a.substr(b.size()) : file;
}
bool AudioTracks::moveTo(const std::string& to, arr::Song& song) {
	if (to == session_) return true;
	const std::string from = system::getAbsolute(folderOf(session_, free_)), dir = folderOf(to, free_);
	bool ok = true;
	std::map<std::string, std::string> gone;
	for (arr::AudioClip& c : song.audio.clips) {
		const std::string is = resolve(c.file);
		auto it = gone.find(is);
		if (it == gone.end()) {
			std::string now = is;
			if (system::getAbsolute(system::getDirectory(is)) == from && system::exists(is)) {  // recorded for this session: it goes with it
				system::createDirectories(dir);
				const std::string there = system::join(dir, system::getFilename(is));
				if (system::exists(there) || system::copy(is, there)) now = there;
				else ok = false;
			}
			it = gone.emplace(is, now).first;
		}
		if (it->second == c.file) continue;
		if (auto s = sounds_.find(c.file); s != sounds_.end()) {
			const std::shared_ptr<Sound> same = s->second;
			sounds_[it->second] = same;
		}
		c.file = it->second;
	}
	session_ = to;
	return ok;
}

std::shared_ptr<Sound> AudioTracks::sound(const std::string& file) {
	const float rate = std::max(8000.f, APP->engine->getSampleRate());
	auto it = sounds_.find(file);
	if (it != sounds_.end() && it->second->rate == rate) return it->second;
	auto s = std::make_shared<Sound>();
	s->path = resolve(file), s->rate = rate;
	sounds_[file] = s, waiting_++;
	std::lock_guard<std::mutex> lock(mutex_);
	if (!loader_.joinable()) loader_ = std::thread([this] { loader(); });
	queue_.push_back(s);
	wake_.notify_one();
	return s;
}

bool AudioTracks::step(engine::Module* core) {
	core_.store(core);
	const double now = system::getTime();
	const uint64_t gone = gone_.load();
	for (Plan* p; dead_.pop(p);) {
		for (auto& s : p->held) grave_.push_back({gone + uint64_t(p->score.rate), std::move(s)});
		delete p;
	}
	grave_.erase(std::remove_if(grave_.begin(), grave_.end(), [&](const auto& g) { return g.first < gone; }), grave_.end());
	if (armed && !ring_.load()) ringHeld_.reset(new float[size_t(kRing) * kIns]()), ring_.store(ringHeld_.get(), std::memory_order_release);
	hearMask_.store(armed & hear);
	const int was = waiting_;
	waiting_ = 0;
	static double looked = 0.0;
	const bool look = now - looked > 3.0;
	if (look) looked = now;
	bool back = false;
	for (auto it = sounds_.begin(); it != sounds_.end();) {
		const int st = it->second->state.load(std::memory_order_acquire);
		waiting_ += st == Sound::LOADING;
		if (look && st == Sound::MISSING && it->second->why == "not found" && system::exists(resolve(it->first))) it = sounds_.erase(it), back = true;  // it is there again
		else ++it;
	}
	return back || waiting_ < was;
}

void AudioTracks::publish(const arr::Song& s, float bpm, bool heard) {
	auto* p = new Plan;
	Score& q = p->score;
	q.at(APP->engine->getSampleRate());
	for (int k = 0; k < arr::kAudioTracks; k++) {
		const arr::AudioTrack& t = s.audio.tracks[k];
		if (t.on) q.tracks |= 1u << k;
		p->channel[k] = math::clamp(t.channel, 0, 15);
		hearIn_[k].store(uint32_t(math::clamp(t.input, 0, kIns - 1)) | (t.stereo ? 16u : 0u));
	}
	if (!s.audio.clips.empty()) {
		// the seconds of the song, for the pieces that keep their own speed
		const arr::Lane* tempo = s.find(arr::TEMPO, -1);
		const int beats = std::max(s.len, s.audio.last()) / arr::kBeat + 2;
		q.clock.reserve(size_t(beats) + 1);
		for (int b = 0; b < beats; b++) {
			double sec = 0.0;
			for (int part = 0; part < 4; part++) {
				float v = tempo ? tempo->at(b * arr::kBeat + 3 + part * 6) : 0.f;
				if (!(v > 1.f)) v = std::max(1.f, bpm);
				sec += 15.0 / v;
			}
			q.clock.push_back(q.clock.back() + sec);
		}
		for (const arr::AudioClip& c : s.audio.clips) {
			if (c.track < 0 || c.track >= arr::kAudioTracks || c.len <= 0) continue;
			const arr::AudioTrack& t = s.audio.tracks[c.track];
			const std::shared_ptr<Sound> so = sound(c.file);  // asked for even when it is not heard now
			if (heard && t.on && !t.muted && !c.muted && so->ready()) q.add(c, *so, c.gain + t.gain, 10.f), p->held.push_back(so);
		}
	}
	q.ready();
	delete next_.exchange(p, std::memory_order_acq_rel);  // one that was never taken
}
int AudioTracks::freeChannel(const arr::Song& s, engine::Module* core) const {
	uint32_t taken = 0;
	for (const arr::AudioTrack& t : s.audio.tracks) if (t.on && t.channel >= 0) taken |= 1u << t.channel;
	for (int k = 0; k < 16; k++) if (!((taken >> k) & 1u) && appcore::channelFree(core, k)) return k;
	for (int k = 0; k < 16; k++) if ((taken >> k) & 1u) return k;
	return 0;
}

void AudioTracks::loader() {
	system::setThreadName("Audio tracks");
	while (true) {
		std::shared_ptr<Sound> s;
		{
			std::unique_lock<std::mutex> lock(mutex_);
			wake_.wait(lock, [this] { return !queue_.empty(); });
			s = queue_.front(), queue_.erase(queue_.begin());
		}
		if (s.use_count() < 2) continue;  // nobody waits for it any more
		try { loadSound(*s); }
		catch (std::exception& e) {
			WARN("Audio tracks: %s: %s", s->path.c_str(), e.what());
			s->why = "cannot be read", s->state.store(Sound::MISSING, std::memory_order_release);
		}
	}
}

// ------------------------------------------------------------------ recording

static void wavHeader(FILE* f, uint64_t frames, int channels, float rate);

std::string AudioTracks::record(const arr::Song& s, int cardInputs, int roundTrip) {
	if (rec_ != NO) return "The last recording is being written: a moment";
	if (cardInputs <= 0) return "This sound card has no input: choose another one in SETTINGS (a guitar or a microphone: the card in ASIO)";
	files_.clear();
	uint32_t mask = 0;
	const std::string dir = folderOf(session_, free_);
	system::createDirectories(dir);
	char when[32];
	const std::time_t t = std::time(nullptr);
	std::strftime(when, sizeof(when), "%Y-%m-%d_%H-%M-%S", std::localtime(&t));
	std::string no;
	for (int k = 0; k < arr::kAudioTracks && no.empty(); k++) {
		const arr::AudioTrack& q = s.audio.tracks[k];
		if (!q.on || !((armed >> k) & 1u)) continue;
		File f;
		f.track = k, f.in = q.input, f.stereo = q.stereo && q.input + 1 < kIns;
		if (f.in >= std::min(cardInputs, kIns)) { no = string::f("%s records input %d: this card has %d", q.name.c_str(), f.in + 1, cardInputs); break; }
		std::string name = q.name;
		for (char& c : name) if (std::strchr("\\/:*?\"<>|", c) || uint8_t(c) < 32) c = '-';
		f.path = system::join(dir, name + "_" + when + ".wav");
		for (int n = 2; system::exists(f.path); n++) f.path = system::join(dir, name + "_" + when + string::f("_%d.wav", n));
		f.f = std::fopen(f.path.c_str(), "wb");
		if (!f.f) no = "Cannot write " + f.path;
		else {
			wavHeader(f.f, 0, f.stereo ? 2 : 1, std::max(8000.f, APP->engine->getSampleRate()));
			mask |= 1u << k, files_.push_back(f);
		}
	}
	if (no.empty() && !mask) no = "First press the red dot of an audio track: it is the one that records";
	if (!no.empty()) {
		for (File& f : files_) std::fclose(f.f), system::remove(f.path);
		files_.clear();
		return no;
	}
	if (!ring_.load()) ringHeld_.reset(new float[size_t(kRing) * kIns]()), ring_.store(ringHeld_.get(), std::memory_order_release);
	recRate_ = std::max(8000.f, APP->engine->getSampleRate());
	recMask_ = mask, punch_ = cancel_ = false, round_ = roundTrip + trim.load();
	if (!writer_.joinable()) writer_ = std::thread([this] { writer(); });
	rec_.store(WAITING, std::memory_order_release);
	return "";
}
void AudioTracks::cancel() { cancel_ = true; }
void AudioTracks::quit() {
	int st = rec_.load();
	if (st == NO) return;
	if (st == WAITING) cancel_ = true;
	else if (st == ROLLING) {  // the engine no longer calls: what came is kept
		recTo_ = w_.load(), recT1_ = recT0_ + int32_t(double(w_.load() - std::min(w_.load(), recFrom_.load())) / recRate_ * recBpm_ / 60.0 * arr::kBeat);
		rec_.compare_exchange_strong(st, CLOSING);
	}
	for (int k = 0; k < 100 && rec_ != NO; k++) system::sleep(0.02);
}
bool AudioTracks::done(Take& t) {
	std::lock_guard<std::mutex> lock(mutex_);
	if (done_.empty()) return false;
	t = done_.front(), done_.erase(done_.begin());
	return true;
}

static void wavHeader(FILE* f, uint64_t frames, int channels, float rate) {
	const uint32_t block = 3 * uint32_t(channels), data = uint32_t(std::min<uint64_t>(frames * block, 0xFFFFFF00u - 36u));
	uint8_t h[44];
	auto u32 = [&](int at, uint32_t v) { std::memcpy(h + at, &v, 4); };
	auto u16 = [&](int at, uint16_t v) { std::memcpy(h + at, &v, 2); };
	std::memcpy(h, "RIFF", 4), u32(4, 36 + data), std::memcpy(h + 8, "WAVEfmt ", 8), u32(16, 16);
	u16(20, 1), u16(22, uint16_t(channels)), u32(24, uint32_t(rate)), u32(28, uint32_t(rate) * block), u16(32, uint16_t(block)), u16(34, 24);
	std::memcpy(h + 36, "data", 4), u32(40, data);
	std::fseek(f, 0, SEEK_SET), std::fwrite(h, 1, 44, f), std::fseek(f, 0, SEEK_END);
}
void AudioTracks::writer() {
	system::setThreadName("Audio tracks: disk");
	std::vector<uint8_t> b;
	uint64_t last = 0;
	double moved = 0.0;
	bool begun = false;
	while (true) {
		system::sleep(0.03);
		const int st = rec_.load(std::memory_order_acquire);
		if (st == NO) { begun = false; continue; }
		if (st == WAITING) {
			begun = false;
			int was = WAITING;
			if (cancel_ && rec_.compare_exchange_strong(was, CLOSING)) {
				for (File& f : files_) std::fclose(f.f), system::remove(f.path);
				files_.clear();
				rec_.store(NO, std::memory_order_release);
			}
			continue;
		}
		const uint64_t w = w_.load(std::memory_order_acquire), end = st == CLOSING ? recTo_.load() : UINT64_MAX;
		const double now = system::getTime();
		if (!begun) {
			begun = true, last = w, moved = now;
			for (File& f : files_) f.at = recFrom_.load();
		}
		if (w != last) last = w, moved = now;
		const float* ring = ring_.load(std::memory_order_acquire);
		bool all = true;
		for (File& f : files_) {
			const uint64_t to = std::min(w, end);
			if (w > f.at && w - f.at > kRing - 16384) {  // the disk slept too long: silence in its place, what follows stays on time
				const uint64_t gone = std::min(to, w - kRing / 2) - f.at;
				f.lost += uint32_t(gone), f.at += gone;
				b.assign(size_t(gone) * (f.stereo ? 6 : 3), 0);
				std::fwrite(b.data(), 1, b.size(), f.f), f.written += gone;
			}
			b.clear();
			for (; f.at < to; f.at++, f.written++)
				for (int c = 0; c < (f.stereo ? 2 : 1); c++) {
					const float v = ring[size_t(f.at & (kRing - 1)) * kIns + f.in + c];
					const int32_t x = f.dither.to(v);
					b.push_back(x & 255), b.push_back((x >> 8) & 255), b.push_back((x >> 16) & 255);
				}
			if (!b.empty()) std::fwrite(b.data(), 1, b.size(), f.f);
			all &= f.at >= end;
		}
		if (st != CLOSING || (!all && now - moved < 1.5)) continue;  // no card any more: what came is kept
		std::vector<Take> takes;
		for (File& f : files_) {
			wavHeader(f.f, f.written, f.stereo ? 2 : 1, recRate_);
			std::fclose(f.f);
			if (!f.written) { system::remove(f.path); continue; }
			Take t;
			t.track = f.track, t.file = f.path, t.from = recT0_, t.to = std::max(recT0_ + 1, recT1_.load()), t.bpm = recBpm_, t.steady = recSteady_, t.lost = f.lost;
			takes.push_back(t);
		}
		files_.clear();
		{
			std::lock_guard<std::mutex> lock(mutex_);
			done_.insert(done_.end(), takes.begin(), takes.end());
		}
		recMask_ = 0;
		rec_.store(NO, std::memory_order_release);
	}
}

// ---------------------------------------------------------------- audio thread

void AudioTracks::input(const float* in, int stride, int n) {
	const uint64_t w = w_.load(std::memory_order_relaxed);
	shift_ = int64_t(w) - APP->engine->getFrame();
	const int ins = std::min(stride, kIns);
	for (int i = 0; i < ins; i++) {
		float top = inPeak_[i].load(std::memory_order_relaxed) * std::exp(-float(n) / 9600.f);
		for (int k = 0; k < n; k++) top = std::max(top, std::fabs(in[size_t(k) * stride + i]));
		inPeak_[i].store(top, std::memory_order_relaxed);
	}
	if (float* ring = ring_.load(std::memory_order_acquire))
		for (int k = 0; k < n; k++) {
			float* p = ring + size_t((w + uint64_t(k)) & (kRing - 1)) * kIns;
			for (int i = 0; i < kIns; i++) p[i] = i < ins ? in[size_t(k) * stride + i] : 0.f;
		}
	w_.store(w + uint64_t(n), std::memory_order_release);
}

void AudioTracks::quantum(int64_t frame, int n, const Clock& c) {
	if (stuck_ && dead_.push(stuck_)) stuck_ = nullptr;
	if (!stuck_ && next_.load(std::memory_order_relaxed))
		if (Plan* p = next_.exchange(nullptr, std::memory_order_acq_rel)) {
			Plan* old = plan_;
			plan_ = p;
			play_.use(&p->score);
			if (old && !dead_.push(old)) stuck_ = old;
		}
	const core::Transport& t = T();
	qt::Now* now = qt::now();
	auto put = [&](int k) { if (now) now->offset = k; };
	// The straight ticks (the off-beats of the swing reach the machines late): where one comes in this quantum.
	auto straight = [&] { return int64_t(std::floor(t.beatTicks.load())); };
	const int64_t raw = t.tick.load(), st = straight();
	int at = -1;
	if (c.on && (!wasOn_ || st != straight_)) {
		at = 0;
		for (int k = 0; k < n; k++)
			if (put(k), t.running.load() && (wasOn_ ? straight() == st : t.tick.load() == raw)) { at = k; break; }
		put(n - 1);
	}
	straight_ = st;
	const int32_t song = c.on ? int32_t(c.tick + (st - raw)) : play_.song;

	// --- the recording: from the bar line the song starts at, to where it stops
	const int64_t ahead = 2 * n + round_.load(std::memory_order_relaxed) + shift_;  // what is heard of a tick, played along, comes in there
	const int rec = rec_.load(std::memory_order_acquire);
	if (rec == WAITING && c.on && at >= 0 && !cancel_.load(std::memory_order_relaxed)) {
		recFrom_ = uint64_t(std::max<int64_t>(0, frame + at + ahead)), recT0_ = song, recBpm_ = c.bpm, recSteady_ = true;
		int was = WAITING;
		rec_.compare_exchange_strong(was, ROLLING);
	}
	else if (rec == ROLLING) {
		if (std::fabs(c.bpm - recBpm_.load(std::memory_order_relaxed)) > 0.0005f * c.bpm) recSteady_ = false;
		const bool line = c.on && at >= 0 && punch_.load(std::memory_order_relaxed) && song > recT0_ && (song - recT0_) % std::max(1, c.bar) == 0;
		if (!c.on || line) {
			recTo_ = uint64_t(std::max<int64_t>(int64_t(recFrom_.load()) + 1, frame + std::max(0, at) + ahead)), recT1_ = c.on ? song : play_.song + 1;
			int was = ROLLING;
			rec_.compare_exchange_strong(was, CLOSING);
		}
	}

	// --- the sound of this quantum, heard two quanta later as the machines' is
	float mix[16][2][64];
	uint32_t on = 0;
	if (plan_) {
		for (int k = 0; k < arr::kAudioTracks; k++)
			if (const int ch = plan_->channel[k]; ((plan_->score.tracks >> k) & 1u) && !((on >> ch) & 1u)) on |= 1u << ch, std::memset(mix[ch], 0, sizeof(mix[ch]));
		float *l[arr::kAudioTracks], *r[arr::kAudioTracks];
		for (int k = 0; k < arr::kAudioTracks; k++) l[k] = mix[plan_->channel[k]][0], r[k] = mix[plan_->channel[k]][1];
		play_.run(n, c.on, at, song, c.last, c.bpm, rec_.load(std::memory_order_acquire) == NO ? 0u : recMask_.load(std::memory_order_relaxed), l, r);
	}
	else play_.song = song;
	wasOn_ = c.on;

	appcore::AudioIn& to = appcore::audioIn;
	to.core.store(core_.load(std::memory_order_relaxed), std::memory_order_relaxed), to.on.store(on, std::memory_order_relaxed);
	to.frame = frame + n, to.n = n;
	for (int ch = 0; on >> ch; ch++) {
		if (!((on >> ch) & 1u)) continue;
		const bool held = lateN_ == n && ((lateOn_ >> ch) & 1u);
		for (int s = 0; s < 2; s++) {
			float* q = s ? to.r[ch] : to.l[ch];
			if (held) std::copy(late_[ch][s], late_[ch][s] + n, q);
			else std::fill(q, q + n, 0.f);
			std::copy(mix[ch][s], mix[ch][s] + n, late_[ch][s]);
		}
	}
	lateOn_ = on, lateN_ = n;
	gone_.fetch_add(uint64_t(n), std::memory_order_relaxed);
	listen(frame, n);
}
/// The inputs of the armed tracks that are heard, into their channels: two quanta after they came.
void AudioTracks::listen(int64_t frame, int n) {
	const uint32_t m = hearMask_.load(std::memory_order_relaxed);
	const float* ring = ring_.load(std::memory_order_acquire);
	if (!m || !ring || !plan_) return;
	const uint64_t w = w_.load(std::memory_order_relaxed), exact = uint64_t(std::max<int64_t>(0, frame - n + shift_));
	mon_ += uint64_t(n);
	if (mon_ + uint64_t(n) > w || mon_ > exact + 4 * uint64_t(n) || mon_ + 4 * uint64_t(n) < exact) mon_ = exact;
	if (mon_ + uint64_t(n) > w || w - mon_ > kRing / 2) return;  // no card, or it has stopped
	appcore::AudioIn& to = appcore::audioIn;
	for (int k = 0; k < arr::kAudioTracks; k++) {
		if (!((m >> k) & (plan_->score.tracks >> k) & 1u)) continue;
		const uint32_t in = hearIn_[k].load(std::memory_order_relaxed);
		const int a = int(in & 7u), b = (in & 16u) && a + 1 < kIns ? a + 1 : a, ch = plan_->channel[k];
		for (int i = 0; i < n; i++) {
			const float* p = ring + size_t((mon_ + uint64_t(i)) & (kRing - 1)) * kIns;
			to.l[ch][i] += 10.f * p[a], to.r[ch][i] += 10.f * p[b];
		}
	}
}

}  // namespace appeng
