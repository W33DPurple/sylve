#include "Export.hpp"
#include "AudioTracks.hpp"
#include "../../src/core/AppBridge.hpp"
#include "../../src/core/ExportRelease.hpp"
#include "../../src/core/Instrument.hpp"
#include "../../src/core/Shared.hpp"
#include "../../src/core/SongLink.hpp"
#include <rack.hpp>

using namespace rack;

namespace appeng {

static core::Transport& T() { return core::Registry::get().transport; }
static constexpr int kBlock = 256;
static constexpr float kSilent = 0.002f;  // volts: -74 dB under full scale

Export& Export::get() {
	static Export* e = new Export;  // never destroyed, as the arrangement
	return *e;
}

std::string Export::start(const Job& j, AudioIo* audio, Recorder* rec, Rewind* rewind) {
	if (on_) return "A file is already being written";
	if (!rec || rec->state() != Recorder::IDLE) return "REC is running: stop it first";
	if (AudioTracks::get().recording() != AudioTracks::NO) return "An audio track is recording: stop it first";
	if (!j.core || j.files.empty()) return "PUSH CORE is missing: add it to hear the machines";
	if (const int c = appcore::clockOf(j.core)) return c == 2 ? "PUSH CORE keeps time with Ableton Link: switch it off first, a file is written faster than Link runs" : "PUSH CORE follows a MIDI clock: switch it off first, a file is written faster than that clock runs";
	Arrangement& a = Arrangement::get();
	const arr::Song& s = j.source == Arrangement::TAKE ? a.take.s : a.song;
	if (s.empty()) return j.source == Arrangement::TAKE ? "Nothing kept yet: press play and perform" : "The song is empty";
	job_ = j, bar_ = std::max(1, s.bar);
	job_.from = s.floorBar(std::max(0, j.from)), job_.to = std::min(s.ceilBar(j.to), s.ceilBar(s.len));
	if (job_.to <= job_.from) return "Nothing to write there";
	audio_ = audio, rec_ = rec, rewind_ = rewind;
	kept_ = a.keeping(), a.keeping(false);  // it is no performance: the take stays as it is
	if (a.playing()) a.stop();
	T().askRun(false);
	if (rewind_) rewind_->away = true;
	if (audio_) audio_->hold(true);
	late_ = meter().late.load();
	reason_.clear(), said.clear(), files.clear(), film.clear(), filmSaid_.clear();
	due_ = drawn_ = 0;
	bad = open_ = false, cancel_ = false, quit_ = false;
	at_ = job_.from, began_ = took_ = wrote_ = 0.0;
	phase_ = HUSH, on_ = true;
	thread_ = std::thread([this, ctx = contextGet()] {
		contextSet(ctx);
		run();
	});
	return "";
}

void Export::cancel() {
	if (!on_ || cancel_) return;
	Arrangement::get().stop();
	cancel_ = true;
	turn_.notify_all();
}

float Export::progress() const {
	const int p = phase_.load();
	return p < PLAY ? 0.f : p > PLAY ? 1.f : math::clamp(float(at_.load() - job_.from) / float(std::max(1, job_.to - job_.from)), 0.f, 1.f);
}
double Export::seconds() const { return on_ && rec_ ? (phase_.load() < PLAY ? 0.0 : rec_->seconds()) : wrote_; }
double Export::speed() const {
	const double t = took_ > 0.0 ? took_ : began_ > 0.0 ? system::getTime() - began_ : 0.0;
	return t > 0.05 ? seconds() / t : 0.0;
}

bool Export::step() {
	frames_.fetch_add(1);
	if (!on_) return false;
	const int p = phase_.load(std::memory_order_acquire);
	if (p == READY && !cancel_ && AudioTracks::get().ready()) {  // the thread waits: nothing plays meanwhile, the files of the audio tracks are in memory
		// Check only audible clips in the requested interval, before creating files.
		if (job_.source == Arrangement::SONG) {
			const auto& audio = Arrangement::get().song.audio;
			for (const arr::AudioClip& c : audio.clips) {
				if (c.muted || c.track < 0 || c.track >= arr::kAudioTracks || c.len <= 0 ||
				    c.t >= job_.to || int64_t(c.t) + c.len <= job_.from) continue;
				const auto& track = audio.tracks[c.track];
				if (!track.on || track.muted) continue;
				const auto sound = AudioTracks::get().sound(c.file);
				const int state = sound->state.load(std::memory_order_acquire);
				if (state == Sound::LOADING) return false;
				if (state != Sound::READY) {
					reason_ = "Cannot export " + system::getFilename(c.file) + ": " + sound->why;
					phase_.store(CLOSE, std::memory_order_release);
					return false;
				}
			}
		}
		Recorder::Options o = job_.o;
		o.loopSeam = job_.loop;
		o.mixStems = job_.files.size() > 1;
		o.onBar = true, o.bars = job_.loop ? (job_.to - job_.from) / bar_ : 0;
		if (!rec_->start(job_.files, o)) reason_ = rec_->error().empty() ? "The files cannot be written" : rec_->error();
		else {
			open_ = true;
			if (job_.film) reason_ = job_.film->begin(rec_->files().front(), APP->engine->getSampleRate());
			if (reason_.empty()) reason_ = Arrangement::get().play(job_.source, job_.from, job_.to, !job_.loop);
			if (!reason_.empty()) rec_->stopNow();
		}
		began_ = system::getTime();
		phase_.store(reason_.empty() ? PLAY : CLOSE, std::memory_order_release);
	}
	if (job_.film && (p == PLAY || p == TAIL)) images();
	if (p >= CLOSE && began_ > 0.0 && took_ == 0.0) took_ = system::getTime() - began_;
	if (p != OVER || rec_->state() != Recorder::IDLE) return false;
	thread_.join();
	finish();
	return true;
}

/// The images the thread waits for, for a moment: the window lives on in between.
void Export::images() {
	const double until = system::getTime() + 0.04;
	while (!cancel_ && system::getTime() < until) {
		int64_t n;
		{
			std::unique_lock<std::mutex> l(gate_);
			if (!turn_.wait_for(l, std::chrono::milliseconds(12), [&] { return drawn_ < due_; })) return;  // it renders, or waits for the window
			n = drawn_;
		}
		filmSaid_ = job_.film->image(n);
		if (!filmSaid_.empty()) return cancel();
		{
			std::lock_guard<std::mutex> l(gate_);
			drawn_ = n + 1;
		}
		turn_.notify_all();
	}
}
/// What has sounded has its images before the sound goes on.
void Export::imagesUpTo(double seconds) {
	std::unique_lock<std::mutex> l(gate_);
	due_ = std::max(due_, int64_t(seconds * job_.film->fps + 1e-6) + 1);
	turn_.notify_all();
	while (drawn_ < due_ && !cancel_ && !quit_) turn_.wait_for(l, std::chrono::milliseconds(50));
}

/// The thread is over and the files are closed: everything as it was.
void Export::finish() {
	Arrangement& a = Arrangement::get();
	if (a.playing()) a.stop();
	wrote_ = open_ ? rec_->seconds() : 0.0;
	if (open_) files = rec_->files();
	bad = cancel_ || !reason_.empty() || files.empty();
	if (!bad) {
		const double want = wrote_ * APP->engine->getSampleRate() * (job_.o.float32 ? 8 : 6);
		for (const std::string& f : files) if (double(system::getFileSize(f)) < 0.99 * want) reason_ = "The disk is full: nothing is written", bad = true;
	}
	if (!bad && job_.film) filmSaid_ = job_.film->end(), bad = !filmSaid_.empty();
	if (bad) {
		if (job_.film) job_.film->drop();
		for (const std::string& f : files) system::remove(f);
		files.clear();
		const bool asked = cancel_ && filmSaid_.empty();
		said = asked ? "Cancelled: no file is left" : !filmSaid_.empty() ? filmSaid_ : reason_.empty() ? "Nothing was written" : reason_;
		bad = !asked;
	}
	else {
		const int s = int(wrote_ + 0.5);
		if (job_.film) film = job_.film->path;
		said = string::f("Written: %s, %d:%02d", system::getFilename(film.empty() ? files[0] : film).c_str(), s / 60, s % 60)
		       + (!film.empty() ? ", and its sound alone beside" : files.size() > 1 ? string::f(" and %d more", int(files.size()) - 1) : "")
		       + (speed() >= 1.5 ? string::f(", %.0f times faster than it plays", speed()) : std::string());
		if (const uint32_t n = rec_->lost()) said += string::f(". The disk lost %u samples", n), bad = true;
	}
	job_.film.reset();
	a.keeping(kept_);
	if (rewind_) rewind_->away = false;
	meter().late = late_;
	on_ = false;
	if (audio_) audio_->hold(false);
}
void Export::quit() {
	if (!on_) return;
	quit_ = cancel_ = true;
	turn_.notify_all();
	thread_.join();
	rec_->stopNow();
	for (int k = 0; k < 150 && rec_->state() != Recorder::IDLE; k++) system::sleep(0.02);
	finish();
}

// --------------------------------------------------------------- its thread

void Export::fail(const char* why) {
	reason_ = why;
	rec_->stopNow();
	T().askRun(false);
	phase_.store(CLOSE, std::memory_order_release);
}

void Export::run() {
	const double sr = std::max(8000.f, APP->engine->getSampleRate());
	const int64_t part = int64_t(0.25 * sr);
	std::vector<float> l(kBlock), r(kBlock);
	int64_t n = 0, still = 0;  // samples of this phase; the silent ones in a row
	Arrangement& a = Arrangement::get();
	setFeeds(nullptr, 0);  // the inputs of the card
	auto go = [&](Phase p) { n = still = 0, phase_.store(p, std::memory_order_release); };
	auto block = [&] {
		Out o;
		o.mainL = l.data(), o.mainR = r.data();
		render(APP->engine, kBlock, job_.core, o);
		float top = 0.f;
		for (int k = 0; k < kBlock; k++) top = std::max(top, std::max(std::fabs(l[k]), std::fabs(r[k])));
		still = top < kSilent ? still + kBlock : 0, n += kBlock;
		if (job_.film && rec_->state() != Recorder::WAIT_BAR && rec_->state() != Recorder::IDLE)
			if (const int p = phase_.load(); p == PLAY || p == TAIL) imagesUpTo(rec_->seconds());
	};
	auto room = [&] {  // the disk first
		while (rec_->room() < 8 * kBlock && !cancel_) system::sleep(0.002);
	};
	// Another pattern, another scene: a machine may read a sample beside, or ask its window for something. In real
	// time that takes a moment nobody hears; here a second of music would have gone by. Two images of the window.
	uint32_t was = 0;
	auto settle = [&] {
		uint32_t now = core::SongLink::get().landings.load();
		core::Registry::get().forEach([&](Instrument* i) { now = now * 31u + uint32_t(i->patterns.current.load() + 2); });
		if (now == was) return;
		was = now;
		const uint32_t f = frames_.load();
		for (int k = 0; k < 60 && frames_.load() - f < 2 && !cancel_; k++) system::sleep(0.002);
	};
	bool prepared = false, ran = false, fading = false;
	int32_t last = job_.from;
	std::vector<float> tops;  // of the tail, a quarter of a second each
	int64_t fadeFrom = 0;
	while (!quit_) {
		const int p = phase_.load(std::memory_order_acquire);
		if (cancel_ && p < CLOSE) {
			if (p != HUSH) rec_->stopNow();
			T().askRun(false), go(CLOSE);
			continue;
		}
		if (p == HUSH) {
			block();
			if (!prepared && !T().running.load()) {
				core::Registry::get().forEach([](Instrument* i) { i->prepareExport(); });
				prepared = true;
				n = still = 0;
			}
			if (n > 0.1 * sr && !T().running.load() && (still > 0.3 * sr || n > 6.0 * sr)) go(READY);
		}
		else if (p == READY) system::sleep(0.001);
		else if (p == PLAY) {
			room();
			core::exportRelease.store(!job_.loop && !cancel_, std::memory_order_relaxed);
			block();
			core::exportRelease.store(false, std::memory_order_relaxed);
			settle();
			const bool runs = T().running.load();
			ran = ran || runs;
			if (ran && a.playing()) last = std::max(last, std::min(a.pos(), job_.to)), at_ = last;
			if (!ran) {
				if (n > 12.0 * sr) n = still = 0, fail("The clock did not start: is PUSH CORE following another one?");
			}
			else if (job_.loop && rec_->state() != Recorder::RECORDING && rec_->state() != Recorder::WAIT_BAR) T().askRun(false), go(CLOSE);
			else if (!runs) {
				if (job_.loop || last < job_.to - 4) n = still = 0, fail("The clock was stopped before the end: nothing is written");
				else rec_->top(), go(TAIL);
			}
		}
		else if (p == TAIL) {
			room(), block();
			if (n / part == (n - kBlock) / part) continue;
			tops.push_back(rec_->top());
			const size_t k = tops.size();
			auto most = [&](size_t from) { return *std::max_element(tops.begin() + from, tops.begin() + from + 4); };
			if (fading ? n - fadeFrom > int64_t(4.0 * sr) : k >= 4 && most(k - 4) < kSilent) rec_->stopNow(), go(CLOSE);
			else if (!fading && k >= 16 && (most(k - 4) > 0.8f * most(k - 12) || k >= 120)) fading = true, fadeFrom = n, rec_->fade(4.0);
		}
		else if (p == CLOSE) {
			block();
			if (n > 0.05 * sr && !T().running.load() && (still > 0.2 * sr || n > 3.0 * sr)) go(OVER);
			else if (n > 12.0 * sr) go(OVER);
		}
		else return;
	}
}

}  // namespace appeng
