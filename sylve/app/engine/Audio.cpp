#include "Audio.hpp"
#include "AppEngine.hpp"
#include "AudioTracks.hpp"
#include "Audition.hpp"
#include <rack.hpp>
#include <chrono>
#include <rtaudio/RtAudio.h>

using namespace rack;

namespace appeng {

static constexpr int kMaxBlock = 8192;
static constexpr int kCoreInL = 0, kCoreInR = 8;  // set by setCore() from the ports' names

AudioIo::AudioIo() {
	maxInputs = 64, maxOutputs = 64;
	for (auto* v : {&l_, &r_, &cl_, &cr_, &gain_}) v->assign(kMaxBlock, 0.f);
	for (auto& v : inBuf_) v.assign(kMaxBlock, 0.f);
	idle_ = std::thread([this] {
		contextSet(context);
		idle();
	});
}
AudioIo::~AudioIo() {
	hold(false);
	setDeviceId(-1);
	quit_ = true;
	idle_.join();
}

static int portNamed(engine::Module* m, bool input, const std::string& name) {
	auto& v = input ? m->inputInfos : m->outputInfos;
	for (size_t i = 0; i < v.size(); i++)
		if (v[i] && v[i]->name == name)
			return int(i);
	return -1;
}
static std::atomic<int> gInL{kCoreInL}, gInR{kCoreInR};

void AudioIo::setCore(engine::Module* core) {
	if (core) {
		if (Slot* s = slotOf(core)) {
			s->extra[0] = portNamed(core, false, "Cue left");
			s->extra[1] = portNamed(core, false, "Cue right");
		}
		gInL = portNamed(core, true, "Ch 1 left");
		gInR = portNamed(core, true, "Ch 1 right");
	}
	core_.store(core);
}

void AudioIo::onStartStream() {
	const float sr = getSampleRate();
	if (sr > 0.f)
		APP->engine->setSampleRate(sr);
	streaming_ = true;
	lastCall_ = int64_t(system::getTime() * 1000.0);
}
void AudioIo::onStopStream() { streaming_ = false; }
void AudioIo::quiet(bool on) {
	hush_ = on;
	if (on && streaming_) system::sleep(0.045 + getBlockSize() / std::max(8000.f, getSampleRate()));
}

void AudioIo::hold(bool on) {
	if (on == held_) return;
	held_ = on;
	if (on) quiet(true), own_.lock();
	else own_.unlock(), quiet(false);
}

void AudioIo::processBuffer(const float* input, int inStride, float* output, int outStride, int frames) {
	lastCall_.store(int64_t(system::getTime() * 1000.0), std::memory_order_relaxed);
	std::unique_lock<std::mutex> mine(own_, std::try_to_lock);
	if (!mine.owns_lock()) {
		if (output) std::fill(output, output + size_t(frames) * outStride, 0.f);
		now_ = fall_[0] = fall_[1] = 0.f;
		peakL.store(0.f, std::memory_order_relaxed), peakR.store(0.f, std::memory_order_relaxed);
		return;
	}
	engine::Module* core = core_.load(std::memory_order_acquire);
	const float vol = hush_.load(std::memory_order_relaxed) ? 0.f : volume.load(std::memory_order_relaxed) * 0.1f;  // 10 V = full scale, as Rack's Audio module
	const int main = outputOffset, cue = cueOut.load(std::memory_order_relaxed);
	for (int at = 0; at < frames;) {
		const int n = std::min(frames - at, kMaxBlock);
		Feed feeds[16];
		int nf = 0;
		if (core && input)
			for (int i = 0; i < std::min(inStride, 8); i++) {
				const int ch = in[i].channel.load(std::memory_order_relaxed), side = in[i].side.load(std::memory_order_relaxed);
				if (ch < 0 || ch > 7 || nf >= 15) continue;
				for (int k = 0; k < n; k++) inBuf_[i][k] = input[(at + k) * inStride + i] * 10.f;
				if (side != 1) feeds[nf++] = Feed{core, gInL + ch, inBuf_[i].data(), 1};
				if (side != 0) feeds[nf++] = Feed{core, gInR + ch, inBuf_[i].data(), 1};
			}
		setFeeds(feeds, nf);
		if (input) AudioTracks::get().input(input + size_t(at) * inStride, inStride, n);  // the audio tracks record it as it comes
		Out o;
		o.mainL = l_.data(), o.mainR = r_.data(), o.cueL = cl_.data(), o.cueR = cr_.data();
		render(APP->engine, n, core, o);
		const float sr = std::max(8000.f, APP->engine->getSampleRate()), c = std::min(1.f, 200.f / sr);
		sides.run(l_.data(), r_.data(), n, sr);
		if (mono.load(std::memory_order_relaxed))
			for (int k = 0; k < n; k++) l_[k] = r_[k] = 0.5f * (l_[k] + r_[k]), cl_[k] = cr_[k] = 0.5f * (cl_[k] + cr_[k]);
		phones.run(l_.data(), r_.data(), n, 0, sr), phones.run(cl_.data(), cr_.data(), n, 1, sr);
		for (int k = 0; k < n; k++) gain_[k] = now_ += (vol - now_) * c;
		const bool phones = cue >= 0 && cue != main && cue + 1 < outStride && Audition::get().cue.load(std::memory_order_relaxed);
		Audition::get().mix(phones ? cl_.data() : l_.data(), phones ? cr_.data() : r_.data(), n, APP->engine->getSampleRate());  // after every recording
		if (output) {
			std::fill(output + at * outStride, output + (at + n) * outStride, 0.f);
			uint32_t cut = 0;
			auto put = [&](const float* src, int ch, int meter) {
				if (ch < 0 || ch >= outStride) return;
				float top = 0.f;
				for (int k = 0; k < n; k++) {
					float v = src[k] * gain_[k];
					if (!std::isfinite(v)) v = 0.f;
					const float a = std::fabs(v);
					top = std::max(top, a);
					if (a > 1.f) cut++, v = v > 0.f ? 1.f : -1.f;
					output[(at + k) * outStride + ch] += v;
				}
				if (meter >= 0) fall_[meter] = std::max(top, fall_[meter] * std::exp(-float(n) / 9600.f));
			};
			put(l_.data(), main, 0), put(r_.data(), main + 1, 1);
			if (cue >= 0 && cue != main && cue + 1 < outStride) put(cl_.data(), cue, -1), put(cr_.data(), cue + 1, -1);
			if (cut) clips.fetch_add(cut, std::memory_order_relaxed);
			peakL.store(fall_[0], std::memory_order_relaxed), peakR.store(fall_[1], std::memory_order_relaxed);
		}
		at += n;
	}
}

void AudioIo::idle() {
	using clock = std::chrono::steady_clock;
	auto next = clock::now();
	while (!quit_) {
		if (streaming_) {
			std::this_thread::sleep_for(std::chrono::milliseconds(50));
			next = clock::now();
			continue;
		}
		std::unique_lock<std::mutex> mine(own_, std::try_to_lock);
		if (!mine.owns_lock()) {
			std::this_thread::sleep_for(std::chrono::milliseconds(10));
			next = clock::now();
			continue;
		}
		const int n = 512;
		if (APP && APP->engine && APP->engine->getSampleRate() > 0.f) {
			setFeeds(nullptr, 0);  // those of the card that was closed
			render(APP->engine, n, core_.load(), Out());
		}
		mine.unlock();
		next += std::chrono::microseconds(int64_t(n * 1e6 / std::max(APP->engine->getSampleRate(), 8000.f)));
		if (next < clock::now()) next = clock::now();
		std::this_thread::sleep_until(next);
	}
}

float AudioIo::latencyMs() {
	const float sr = std::max(getSampleRate(), 8000.f);
	return streaming_ ? 1000.f * (getBlockSize() + 2 * settings().quantum.load()) / sr : 0.f;
}

#ifdef _WIN32
/// The card Windows plays on, by its name ("" = not known): the first of WASAPI's list may be a screen with no speaker.
static std::string windowsCard() {
	RtAudio a(RtAudio::WINDOWS_WASAPI, [](RtAudioErrorType, const std::string&) {});
	a.showWarnings(false);
	const unsigned int id = a.getDefaultOutputDevice();
	return id ? a.getDeviceInfo(id).name : std::string();
}

void AudioIo::autoSelect(bool asio) {
	automatic = true;
	for (int d : {7, 6, 8}) {
		if (d == 7 && !asio) continue;
		setDriverId(d);
		if (!driver) continue;
		std::vector<int> ids = getDeviceIds();
		if (d == 7) {  // ASIO: only the owner's kind of card, never a generic wrapper
			for (int id : ids)
				if (getDeviceName(id).find("Focusrite") != std::string::npos) {
					setDeviceId(id);
					if (device) { setBlockSize(256); return; }
				}
			continue;
		}
		const std::string usual = d == 6 ? windowsCard() : std::string();
		for (int pass = 0; pass < 3; pass++)  // a Focusrite, else the one Windows plays on, else the first that has two outputs
			for (int id : ids)
				if (getDeviceNumOutputs(id) >= 2 && (pass == 2 || (pass ? !usual.empty() && getDeviceName(id) == usual : getDeviceName(id).find("Focusrite") != std::string::npos))) {
					setDeviceId(id);
					if (device) return;
				}
	}
}
#else
/// The card the system plays on, by its name ("" = not known).
static std::string usualCard(RtAudio::Api api) {
	RtAudio a(api, [](RtAudioErrorType, const std::string&) {});
	a.showWarnings(false);
	const unsigned int id = a.getDefaultOutputDevice();
	return id ? a.getDeviceInfo(id).name : std::string();
}

void AudioIo::autoSelect(bool) {
	automatic = true;
	// Rack's numbers (rtaudio.cpp). PulseAudio first: PipeWire answers to it too, and it shares the card.
	static const struct { int driver; RtAudio::Api api; } kOrder[] = {
#ifdef __APPLE__
		{5, RtAudio::MACOSX_CORE},
#else
		{2, RtAudio::LINUX_PULSE}, {4, RtAudio::UNIX_JACK}, {1, RtAudio::LINUX_ALSA},
#endif
	};
	for (const auto& o : kOrder) {
		setDriverId(o.driver);
		if (!driver || driverId != o.driver) continue;
		const std::vector<int> ids = getDeviceIds();
		if (ids.empty()) continue;
		const std::string usual = usualCard(o.api);
		for (int pass = 0; pass < 2; pass++)  // the one the system plays on, else the first that has two outputs
			for (int id : ids)
				if (getDeviceNumOutputs(id) >= 2 && (pass == 1 || (!usual.empty() && getDeviceName(id) == usual))) {
					setDeviceId(id);
					if (device) return;
				}
	}
}
#endif

void AudioIo::service(double now) {
	if (now < checkAt_) return;
	checkAt_ = now + 2.0;
	if (device) {
		wantDriver_ = driverId, wantName_ = getDeviceName(deviceId);
		// The card was taken away: its callback is silent.
		if (streaming_ && now * 1000.0 - double(lastCall_.load()) > 3000.0) {
			WARN("Audio: %s no longer answers, closed", wantName_.c_str());
			silentStops++;
			setDeviceId(-1);
		}
	}
	else if (wantDriver_ >= 0 && !wantName_.empty()) {
		if (driverId != wantDriver_) setDriverId(wantDriver_);
		for (int id : getDeviceIds())
			if (getDeviceName(id) == wantName_) { setDeviceId(id); break; }
	}
	// None: headphones pulled out, or no card yet at the first start. The one Windows plays on now, after six
	// seconds; an ASIO card that played is waited for: a set does not go on through the laptop's speakers.
	if (device) had_ = true;
	if (device || !automatic || (had_ && wantDriver_ == 7)) goneAt_ = now;
	else if (now - goneAt_ > 6.0) {
		goneAt_ = now;
		autoSelect(false);
		if (device) wantDriver_ = driverId, wantName_ = getDeviceName(deviceId), INFO("Audio: %s", wantName_.c_str());
	}
}

json_t* AudioIo::save() {
	json_t* j = toJson();
	json_object_set_new(j, "cueOut", json_integer(cueOut));
	json_object_set_new(j, "volume", json_real(volume));
	json_object_set_new(j, "automatic", json_boolean(automatic));
	if (const PhonesCurve* c = phones.curve())
		json_object_set_new(j, "phonesEq", json_pack("{s:s,s:s,s:i}", "name", c->name.c_str(), "text", c->text.c_str(), "where", phones.where.load()));
	json_t* a = json_array();
	for (In& i : in) json_array_append_new(a, json_pack("[i,i]", i.channel.load(), i.side.load()));
	json_object_set_new(j, "inputs", a);
	return j;
}
void AudioIo::load(json_t* j) {
	if (json_t* v = json_object_get(j, "cueOut")) cueOut = json_integer_value(v);
	if (json_t* v = json_object_get(j, "volume")) volume = json_number_value(v);
	if (json_t* v = json_object_get(j, "automatic")) automatic = json_is_true(v);
	if (json_t* p = json_object_get(j, "phonesEq"))
		if (const char* t = json_string_value(json_object_get(p, "text")))
			if (std::unique_ptr<PhonesCurve> c = PhonesCurve::read(t)) {
				if (const char* n = json_string_value(json_object_get(p, "name"))) c->name = n;
				phones.where = math::clamp(int(json_integer_value(json_object_get(p, "where"))), -1, 2);
				phones.set(std::move(c));
			}
	json_t* a = json_object_get(j, "inputs");
	for (int i = 0; i < 8; i++)
		if (json_t* p = json_array_get(a, i)) {
			in[i].channel = json_integer_value(json_array_get(p, 0));
			in[i].side = json_integer_value(json_array_get(p, 1));
		}
	if (json_t* v = json_object_get(j, "driver")) wantDriver_ = json_integer_value(v);
	if (json_t* v = json_object_get(j, "deviceName")) wantName_ = json_string_value(v);
	fromJson(j);
}

}  // namespace appeng
