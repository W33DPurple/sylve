#include "SoundMap.hpp"
#include "../../src/machines/foret/Samples.hpp"
#include <dsp/fft.hpp>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <numeric>
#include <unordered_set>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <unistd.h>
#endif
#ifdef __APPLE__
#include <pthread.h>
#endif

namespace appeng {
namespace fs = std::filesystem;

namespace {

constexpr const char* kHead = "sylve sounds 1";  // another number: every file is heard again, the folders stay
constexpr size_t kFilesMost = 100000;
constexpr uintmax_t kReadMost = uintmax_t(6) << 20;  // of a file: its first seconds say what it is
constexpr float kHeard = 8.f;                        // seconds
constexpr int kFft = 1024;

/// What counts in a likeness, and on the map.
const float kWeight[kSoundTraits] = {
	1.3f, 1.0f, 1.2f, 2.0f, 1.5f, 0.7f, 0.7f, 1.2f, 1.2f, 0.8f, 0.5f, 1.0f,  // the traits, in their order
	0.8f, 0.8f, 0.8f, 0.8f, 0.7f, 0.7f, 0.7f, 0.7f, 0.7f, 0.7f, 0.7f, 0.7f,  // the bands
};

void behind() {  // this thread lets the sound pass first, its reads of the disk too
#ifdef _WIN32
	SetThreadPriority(GetCurrentThread(), THREAD_MODE_BACKGROUND_BEGIN);
#elif defined(__APPLE__)
	pthread_set_qos_class_self_np(QOS_CLASS_UTILITY, 0);
#else
	if (nice(10) == -1) {}  // of this thread alone, on Linux
#endif
}
double now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
bool isBar(char c) { return c == '/' || c == '\\'; }
uint8_t level(float v) { return uint8_t(std::lround(255.f * std::min(1.f, std::max(0.f, std::isfinite(v) ? v : 0.f)))); }

/// What a word of a file or of a folder says the sound is, -1 = nothing.
int kindOfWord(const std::string& text, bool loops) {
	const std::string l = foret::sampleLower(text);
	auto in = [&](std::initializer_list<const char*> ws) { return std::any_of(ws.begin(), ws.end(), [&](const char* w) { return foret::sampleHas(l, w); }); };
	auto word = [&](std::initializer_list<const char*> ws) { return std::any_of(ws.begin(), ws.end(), [&](const char* w) { return foret::sampleHasWord(l, w); }); };
	if (loops && (in({"loop", "breakbeat"}) || word({"break", "breaks", "groove", "beat", "beats", "bpm"}))) return SK_LOOP;
	if (in({"vox", "vocal", "voice", "voix", "speech", "spoken", "choir", "chant", "acapella", "whisper", "scream", "shout"}) || word({"say", "says", "talk", "words"})) return SK_VOICE;
	if (in({"riser", "sweep", "impact", "uplift", "downlift", "whoosh", "sfx", "transition"}) || word({"fx", "efx"})) return SK_FX;
	if (in({"drone", "ambien", "atmos", "texture", "soundscape", "nappe", "strings"}) || word({"pad", "pads"})) return SK_PAD;
	if (in({"bassline", "reese"})) return SK_BASS;
	switch (foret::sampleFamilyOfName(text)) {
		case foret::SF_KICK: return SK_KICK;
		case foret::SF_SNARE: case foret::SF_CLAP: return SK_SNARE;
		case foret::SF_CH: case foret::SF_OH: case foret::SF_CYMBAL: return SK_HAT;
		case foret::SF_BASS: return SK_BASS;
		case foret::SF_FX: return SK_FX;
		case foret::SF_TONAL: return SK_OTHER;
		case -1: return -1;
		default: return SK_PERC;
	}
}

/// How long the whole file is, when only its first seconds were read.
float lengthOf(const std::vector<uint8_t>& b, uint64_t size, const grain::Sample& s) {
	const float read = s.frames / s.rate;
	if (b.size() < 44) return read;
	if (!std::memcmp(b.data(), "FORM", 4)) {
		for (size_t at = 12; at + 16 <= b.size();) {
			const uint32_t n = uint32_t(b[at + 4]) << 24 | uint32_t(b[at + 5]) << 16 | uint32_t(b[at + 6]) << 8 | b[at + 7];
			if (!std::memcmp(&b[at], "COMM", 4)) return std::max(read, (uint32_t(b[at + 10]) << 24 | uint32_t(b[at + 11]) << 16 | uint32_t(b[at + 12]) << 8 | b[at + 13]) / s.rate);
			at += 8 + size_t(n) + (n & 1);
		}
		return read;
	}
	if (s.frames < int((kHeard - 0.1f) * s.rate) && size <= b.size()) return read;
	uint32_t each = 0;  // bytes a second
	for (size_t at = 12; at + 20 <= b.size();) {
		const uint32_t n = b[at + 4] | uint32_t(b[at + 5]) << 8 | uint32_t(b[at + 6]) << 16 | uint32_t(b[at + 7]) << 24;
		if (!std::memcmp(&b[at], "fmt ", 4)) each = b[at + 16] | uint32_t(b[at + 17]) << 8 | uint32_t(b[at + 18]) << 16 | uint32_t(b[at + 19]) << 24;
		if (!std::memcmp(&b[at], "data", 4)) return each > 1000 ? std::max(read, float(double(std::min<uint64_t>(n, size > at ? size - at : 0)) / each)) : read;
		at += 8 + size_t(n) + (n & 1);
	}
	return read;
}

/// The pitch of `x`, and how sure it is (0..1): where it looks most like itself, moved.
float pitchOf(const float* x, int n, float rate, float& sure) {
	sure = 0.f;
	const int win = std::min(int(rate * 0.046f), n / 2), most = std::min(int(rate / 35.f), n - win - 1), least = std::max(2, int(rate / 2000.f));
	if (win < 200 || most <= least + 2) return 0.f;
	std::vector<float> d(size_t(most) + 1, 0.f);
	double e0 = 0.0, e1 = 0.0;
	for (int i = 0; i < win; i++) e0 += double(x[i]) * x[i];
	e1 = e0;
	if (e0 < 1e-9) return 0.f;
	for (int t = 0; t <= most; t++) {
		float c = 0.f;
		for (int i = 0; i < win; i++) c += x[i] * x[i + t];
		d[t] = float(2.0 * c / std::max(1e-9, e0 + e1));
		e1 += double(x[win + t]) * x[win + t] - double(x[t]) * x[t];
	}
	int from = 1;
	while (from < most && d[from] > 0.f) from++;
	from = std::max(from, least);
	float top = 0.f;
	for (int t = from; t < most; t++) top = std::max(top, d[t]);
	if (top <= 0.f) return 0.f;
	for (int t = from; t < most; t++)
		if (d[t] >= 0.9f * top && d[t] >= d[t - 1] && d[t] >= d[t + 1]) {
			const float a = d[t - 1], b = d[t], c = d[t + 1], q = a - 2.f * b + c;
			sure = std::min(1.f, b);
			return rate / (t + (q < -1e-9f ? 0.5f * (a - c) / q : 0.f));
		}
	return 0.f;
}

}  // namespace

SoundMap& SoundMap::get() {
	static SoundMap m;
	return m;
}

void SoundMap::open(const std::string& file, const std::vector<Root>& roots) {
	std::lock_guard<std::mutex> l(m_);
	if (quit_) return;
	roots_ = roots;
	if (!thread_.joinable()) {
		file_ = file, loadFolders();
		listing = true;
		thread_ = std::thread([this] { run(); });
	}
	else listing = true, again_ = true, wake_.notify_one();
}
void SoundMap::close() {
	{
		std::lock_guard<std::mutex> l(m_);
		quit_ = true;
	}
	wake_.notify_one();
	if (thread_.joinable()) thread_.join();
}
std::shared_ptr<const SoundBook> SoundMap::book() {
	std::lock_guard<std::mutex> l(m_);
	return book_;
}
std::vector<std::string> SoundMap::folders() {
	std::lock_guard<std::mutex> l(m_);
	return own_;
}
void SoundMap::addFolder(const std::string& path) {
	std::lock_guard<std::mutex> l(m_);
	if (path.empty() || std::find(own_.begin(), own_.end(), path) != own_.end()) return;
	own_.push_back(path), dirty_ = true, listing = true, again_ = true;
	wake_.notify_one();
}
void SoundMap::dropFolder(const std::string& path) {
	std::lock_guard<std::mutex> l(m_);
	own_.erase(std::remove(own_.begin(), own_.end(), path), own_.end());
	dirty_ = true, listing = true, again_ = true;
	wake_.notify_one();
}

// ------------------------------------------------------------- what is kept on the disk

void SoundMap::loadFolders() {
	try {
		std::ifstream f(fs::u8path(file_), std::ios::binary);
		std::string s;
		if (!std::getline(f, s) || s.compare(0, 12, kHead, 12)) return;
		while (std::getline(f, s) && s.compare(0, 2, "+\t") == 0) own_.push_back(s.substr(2));
	}
	catch (...) {
	}
}
void SoundMap::load() {
	try {
		std::ifstream f(fs::u8path(file_), std::ios::binary);
		std::string s;
		if (!std::getline(f, s) || s != kHead) return;
		while (std::getline(f, s)) {
			if (s.compare(0, 2, "=\t")) continue;
			Known k;
			const char* p = s.c_str() + 2;
			char* q = nullptr;
			k.size = std::strtoull(p, &q, 10), p = q;
			k.date = std::strtoll(p, &q, 10), p = q;
			k.bad = std::strtol(p, &q, 10) != 0, p = q;
			k.byEar = int8_t(std::strtol(p, &q, 10)), p = q;
			k.note = int8_t(std::strtol(p, &q, 10)), p = q;
			k.hits = uint8_t(std::strtol(p, &q, 10)), p = q;
			k.seconds = std::strtol(p, &q, 10) * 0.001f, p = q;
			if (*p++ != '\t') continue;
			bool ok = true;
			for (uint8_t& t : k.trait) {
				auto digit = [&](char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : (ok = false, 0); };
				const int a = digit(*p), b = ok ? digit(p[1]) : 0;
				if (!ok) break;
				t = uint8_t(a << 4 | b), p += 2;
			}
			if (!ok || *p++ != '\t' || !*p) continue;
			known_[p] = k;
		}
	}
	catch (...) {
	}
}
void SoundMap::save() {
	dirty_ = false;  // before: a folder added meanwhile is for the next time
	const std::vector<std::string> own = folders();
	try {
		const fs::path last = fs::u8path(file_), fresh = fs::u8path(file_ + ".new");
		std::error_code e;
		bool ok;
		{
			std::ofstream f(fresh, std::ios::binary | std::ios::trunc);
			f << kHead << "\n";
			for (const std::string& o : own) f << "+\t" << o << "\n";
			for (const auto& x : known_) {
				const Known& k = x.second;
				if (x.first.find_first_of("\t\n\r") != std::string::npos) continue;
				char b[256];
				int n = std::snprintf(b, sizeof(b), "=\t%llu\t%lld\t%d\t%d\t%d\t%d\t%ld\t", (unsigned long long) k.size, (long long) k.date, int(k.bad), int(k.byEar), int(k.note), int(k.hits), std::lround(k.seconds * 1000.f));
				for (uint8_t t : k.trait) n += std::snprintf(b + n, sizeof(b) - n, "%02x", unsigned(t));
				f << b << "\t" << x.first << "\n";
			}
			f.flush();
			ok = bool(f);
		}
		if (ok) fs::rename(fresh, last, e);
		if (!ok || e) fs::remove(fresh, e);
	}
	catch (...) {
	}
}

// ------------------------------------------------------------- the thread

void SoundMap::run() {
	behind();
	load();
	while (!quit_) {
		again_ = false;
		listing = true;
		const std::vector<File> files = walk();
		if (stop()) continue;
		std::vector<const File*> todo;
		for (const File& f : files) {
			const auto k = known_.find(f.path);
			if (k == known_.end() || k->second.size != f.size || k->second.date != f.date) todo.push_back(&f);
		}
		listed = int(files.size()), done = int(files.size() - todo.size());
		publish(files, todo.empty());
		listing = false;
		double told = now(), kept = told, every = 1.0;
		for (const File* f : todo) {
			if (stop()) break;
			Known k;
			k.size = f->size, k.date = f->date;
			try {
				k.bad = !listen(*f, k);
			}
			catch (...) {
				k.bad = true;
			}
			known_[f->path] = k, dirty_ = true;
			done++;
			if (now() - told > every) {  // the map fills under the eyes; a big one less often
				const double t = now();
				publish(files, false);
				told = now(), every = std::max(1.5, 12.0 * (told - t));
			}
			if (now() - kept > 30.0) save(), kept = now();
		}
		if (stop()) continue;
		if (!todo.empty()) publish(files, true);
		if (dirty_) save();
		std::unique_lock<std::mutex> l(m_);
		wake_.wait(l, [this] { return stop(); });
	}
	if (dirty_) save();
}

std::vector<SoundMap::File> SoundMap::walk() {
	std::vector<Root> roots;
	{
		std::lock_guard<std::mutex> l(m_);
		roots = roots_;
		for (const std::string& o : own_) roots.push_back({o, false});
	}
	std::vector<File> out;
	std::unordered_set<std::string> seen;  // a folder in another one: once
	auto take = [&](const fs::directory_entry& d, size_t root) {
		std::error_code e;
		File f;
		f.path = d.path().u8string();
		if (d.path().filename().u8string().compare(0, 2, "._") == 0) return;  // what a Mac leaves on a stick
		f.size = d.file_size(e);
		if (e || f.size < 44) return;
		f.date = int64_t(d.last_write_time(e).time_since_epoch().count());
		f.root = root;
		if (!seen.insert(fs::path(d.path()).make_preferred().lexically_normal().u8string()).second) return;
		out.push_back(std::move(f));
	};
	for (const Root& r : roots) {
		if (r.path.empty()) continue;
		try {
			std::error_code e;
			const fs::path root = fs::u8path(r.path);
			if (!fs::is_directory(root, e)) continue;
			if (r.ableton) {
				foret::SampleLibrary lib;
				lib.scanAbleton(root);
				for (const auto* v : {&lib.files, &lib.breaks})
					for (const foret::SampleFile& f : *v) {
						const fs::directory_entry d(fs::u8path(f.path), e);
						if (!e) take(d, r.path.size());
						if (stop()) return out;
					}
				continue;
			}
			fs::recursive_directory_iterator it(root, fs::directory_options::skip_permission_denied, e), end;
			for (; !e && it != end; it.increment(e)) {
				if (stop() || out.size() >= kFilesMost) return out;
				std::error_code x;
				if (it.depth() > 8) it.disable_recursion_pending();
				try {  // a name the system cannot give in UTF-8: left out
					if (it->is_regular_file(x) && foret::sampleExtension(it->path())) take(*it, r.path.size());
				}
				catch (...) {
				}
			}
		}
		catch (...) {
		}
	}
	return out;
}

int SoundMap::kindOf(const File& f, const Known* k) {
	std::vector<std::string> word;  // the name, then its folders, the closest first
	size_t end = f.path.size();
	while (end > 0) {
		size_t at = end;
		while (at > 0 && !isBar(f.path[at - 1])) at--;
		word.push_back(f.path.substr(at, end - at));
		if (at == 0 || at <= f.root + 1 || word.size() > 4) break;
		end = at - 1;
	}
	const bool brief = k && !k->bad && k->seconds < 0.8f;
	int kind = -1;
	for (size_t i = 0; i < word.size() && kind < 0; i++) kind = kindOfWord(word[i], !brief);
	if (!k || k->bad) return kind < 0 ? int(SK_OTHER) : kind;
	if (kind >= 0 && kind <= SK_BASS && k->hits >= 6 && k->seconds > 1.5f) return SK_LOOP;
	return kind >= 0 ? kind : k->byEar >= 0 ? k->byEar : int(SK_OTHER);
}

bool SoundMap::listen(const File& f, Known& k) {
	std::vector<uint8_t> bytes;
	grain::Sample s;
	if (!foret::sampleReadBytes(fs::u8path(f.path), bytes, kReadMost)) return false;
	if (!grain::parseAudio(bytes, s, kHeard) || s.frames < 64 || !(s.rate > 1000.f)) return false;
	k.seconds = lengthOf(bytes, f.size, s);
	std::vector<float> m(size_t(s.frames));
	float peak = 0.f;
	for (size_t i = 0; i < m.size(); i++) {
		const float v = 0.5f * (s.data[2 * i] + s.data[2 * i + 1]);
		m[i] = std::isfinite(v) ? v : 0.f, peak = std::max(peak, std::fabs(m[i]));
	}
	if (peak < 1e-4f) return false;
	size_t a = 0, b = m.size();
	while (a < b && std::fabs(m[a]) < 0.004f * peak) a++;
	while (b > a + 64 && std::fabs(m[b - 1]) < 0.001f * peak) b--;
	const float* x = m.data() + a;
	const int n = int(b - a);
	const float rate = s.rate, sounds = m.size() < size_t((kHeard - 0.1f) * rate) ? n / rate : std::max(n / rate, k.seconds);

	// its shape, a millisecond at a time
	const int ms = std::max(1, int(rate / 1000.f));
	std::vector<float> e;
	for (int i = 0; i < n; i += ms) {
		float t = 0.f;
		for (int j = i; j < std::min(n, i + ms); j++) t = std::max(t, std::fabs(x[j]));
		e.push_back(t);
	}
	const float high = *std::max_element(e.begin(), e.end());
	size_t t10 = 0, t90 = 0, tail = e.size() - 1;
	while (t10 < e.size() && e[t10] < 0.1f * high) t10++;
	while (t90 < e.size() && e[t90] < 0.9f * high) t90++;
	while (tail > t90 && e[tail] < 0.1f * high) tail--;
	const float attack = float(t90 - std::min(t10, t90)), decay = float(tail - std::min(t90, tail));  // ms
	const float steady = std::accumulate(e.begin(), e.end(), 0.f) / (e.size() * high);
	double sum = 0.0;
	for (int i = 0; i < n; i++) sum += double(x[i]) * x[i];
	const float crest = 20.f * std::log10(peak / float(std::sqrt(std::max(1e-12, sum / n))));

	// its spectrum, and its hits
	rack::dsp::RealFFT fft(kFft);
	alignas(16) float in[kFft], out[2 * kFft];
	float hann[kFft];
	for (int i = 0; i < kFft; i++) hann[i] = 0.5f - 0.5f * std::cos(6.2831853f * i / kFft);
	int8_t band[kFft / 2];
	const float each = rate / kFft;
	for (int i = 0; i < kFft / 2; i++) band[i] = int8_t(std::min(kSoundBands - 1, std::max(0, int(kSoundBands * std::log(std::max(1, i) * each / 40.f) / std::log(400.f)))));
	const int hop = std::max(256, int(rate / 86.f));
	double all = 0.0, mean = 0.0, square = 0.0, flat = 0.0, low = 0.0, top = 0.0, bands[kSoundBands] = {}, head[2] = {}, rest[2] = {};
	std::vector<float> loud;
	for (int h = 0; h * hop < n; h++) {
		for (int i = 0; i < kFft; i++) {
			const int at = h * hop - kFft / 2 + i;
			in[i] = at >= 0 && at < n ? x[at] * hann[i] : 0.f;
		}
		fft.rfft(in, out);
		double sumP = 0.0, sumF = 0.0, sumL = 0.0, sumA = 0.0;
		int counted = 0;
		for (int i = 1; i < kFft / 2; i++) {
			const double p = double(out[2 * i]) * out[2 * i] + double(out[2 * i + 1]) * out[2 * i + 1], hz = i * each;
			sumP += p, sumF += p * hz, square += p * hz * hz, bands[band[i]] += p;
			if (hz < 150.0) low += p;
			if (hz > 5000.0) top += p;
			if (hz > 200.0 && hz < 12000.0) sumL += std::log(p + 1e-12), sumA += p, counted++;
		}
		all += sumP, mean += sumF;
		(h < 3 ? head : rest)[0] += sumP, (h < 3 ? head : rest)[1] += sumF;
		if (counted && sumA > 0.0) flat += sumP * std::exp(sumL / counted) / (sumA / counted + 1e-12);
		double r = 0.0;
		const int to = std::min(n, (h + 1) * hop);
		for (int i = h * hop; i < to; i++) r += double(x[i]) * x[i];
		loud.push_back(float(std::sqrt(r / std::max(1, to - h * hop))));
	}
	if (!(all > 0.0)) return false;
	const float bright = float(mean / all), width = float(std::sqrt(std::max(0.0, square / all - (mean / all) * (mean / all))));
	const float noise = float(flat / all), lows = float(low / all), highs = float(top / all);
	const float change = head[0] > 0.0 && rest[0] > 0.0 ? std::log2(std::max(20.f, float(head[1] / head[0])) / std::max(20.f, float(rest[1] / rest[0]))) : 0.f;
	const float most = *std::max_element(loud.begin(), loud.end());
	int hits = 1, last = 0;
	for (int h = 3; h < int(loud.size()); h++) {
		const float was = std::min({loud[h - 1], loud[h - 2], loud[h - 3]});
		if (h - last > 8 && loud[h] > 0.2f * most && loud[h] > 2.f * was + 0.02f * most) hits++, last = h;
	}

	// its pitch, once the hit has passed
	float sure = 0.f;
	const int from = std::min(n / 3, int((t90 + 20) * ms)), step = std::max(1, int(std::lround(rate / 44100.f)));
	std::vector<float> thin;
	for (int i = from; i + step <= n && thin.size() < 4000; i += step) {
		float v = 0.f;
		for (int j = 0; j < step; j++) v += x[i + j];
		thin.push_back(v / step);
	}
	const float hz = pitchOf(thin.data(), int(thin.size()), rate / step, sure);
	const float pitch = hz > 0.f ? std::log(hz / 35.f) / std::log(2000.f / 35.f) : 0.5f;
	k.note = hz > 0.f && sure > 0.85f ? int8_t(std::min(120.f, std::max(12.f, std::round(69.f + 12.f * std::log2(hz / 440.f))))) : int8_t(-1);
	k.hits = uint8_t(std::min(255, hits));

	auto& t = k.trait;
	t[ST_LENGTH] = level(std::log(std::max(0.03f, k.seconds) / 0.03f) / std::log(20.f / 0.03f));
	t[ST_ATTACK] = level(std::log(1.f + attack) / std::log(1001.f));
	t[ST_DECAY] = level(std::log(1.f + decay / 5.f) / std::log(801.f));
	t[ST_BRIGHT] = level(std::log(std::max(60.f, bright) / 60.f) / std::log(200.f));
	t[ST_NOISE] = level(std::sqrt(std::max(0.f, noise)));
	t[ST_WIDTH] = level(width / 6000.f);
	t[ST_CHANGE] = level(0.5f + change / 6.f);
	t[ST_HITS] = level(std::log(float(hits)) / std::log(32.f));
	t[ST_TONE] = level(sure);
	t[ST_PITCH] = level(0.5f + (pitch - 0.5f) * sure);
	t[ST_CREST] = level(crest / 30.f);
	t[ST_STEADY] = level(steady);
	const double strong = *std::max_element(bands, bands + kSoundBands);
	for (int i = 0; i < kSoundBands; i++) t[ST_BAND + i] = level(1.f + float(10.0 * std::log10(bands[i] / strong + 1e-9)) / 48.f);

	const bool brief = sounds < 1.2f, struck = attack < 40.f;
	k.byEar = int8_t(hits >= 5 && !brief ? SK_LOOP
	                 : lows > 0.5f && struck && brief && decay < 900.f ? SK_KICK
	                 : bright < 400.f && sure > 0.7f ? SK_BASS
	                 : brief && highs > 0.5f && noise > 0.1f ? SK_HAT
	                 : brief && struck && noise > 0.15f && bright > 700.f ? SK_SNARE
	                 : brief && struck ? SK_PERC
	                 : sounds > 2.f && noise < 0.2f && (attack > 120.f || steady > 0.3f) ? SK_PAD
	                 : !brief && noise > 0.2f ? SK_FX
	                 : SK_OTHER);
	return true;
}

// ------------------------------------------------------------- the list and the map

void SoundMap::publish(const std::vector<File>& files, bool whole) {
	auto b = std::make_shared<SoundBook>();
	b->whole = whole;
	b->s.reserve(files.size());
	for (const File& f : files) {
		const auto it = known_.find(f.path);
		const Known* k = it != known_.end() && it->second.size == f.size && it->second.date == f.date ? &it->second : nullptr;
		if (k && k->bad) continue;  // it cannot be read: not shown
		FoundSound s;
		s.path = f.path;
		size_t bar = f.path.size(), dot = std::string::npos;
		while (bar > 0 && !isBar(f.path[bar - 1])) bar--;
		dot = f.path.find_last_of('.');
		s.name = f.path.substr(bar, dot != std::string::npos && dot > bar ? dot - bar : std::string::npos);
		size_t from = std::min(f.root, bar);  // the folder: from the last name of its root
		while (from > 0 && isBar(f.path[from - 1])) from--;
		while (from > 0 && !isBar(f.path[from - 1])) from--;
		for (size_t i = from; i + 1 < bar; i++) isBar(f.path[i]) ? s.folder += " / " : s.folder += f.path[i];
		s.kind = uint8_t(kindOf(f, k));
		s.hay = foret::sampleLower(s.name + " " + s.folder + " " + soundKindName(s.kind));
		if (k) s.heard = true, s.trait = k->trait, s.seconds = k->seconds, s.note = k->note;
		b->s.push_back(std::move(s));
	}
	std::sort(b->s.begin(), b->s.end(), [](const FoundSound& x, const FoundSound& y) { return x.path < y.path; });
	place(*b);
	std::lock_guard<std::mutex> l(m_);
	book_ = std::move(b);
}

/// The two directions the sounds differ the most in (principal components), each evened out, then the points pushed
/// apart until none covers another. The same files give the same map.
void SoundMap::place(SoundBook& b) {
	constexpr int D = kSoundTraits;
	std::vector<int> id;
	for (int i = 0; i < int(b.s.size()); i++)
		if (b.s[i].heard) id.push_back(i);
	const int n = int(id.size());
	if (n < 3) {
		for (int i = 0; i < n; i++) b.s[id[i]].x = 0.35f + 0.3f * i, b.s[id[i]].y = 0.5f;
		return;
	}
	auto trait = [&](int i, int d) { return double(b.s[id[i]].trait[d]) / 255.0 * kWeight[d]; };
	double mean[D] = {};
	std::vector<std::array<double, D>> c(D);
	for (auto& r : c) r.fill(0.0);
	for (int i = 0; i < n; i++)
		for (int d = 0; d < D; d++) mean[d] += trait(i, d) / n;
	for (int i = 0; i < n; i++) {
		double v[D];
		for (int d = 0; d < D; d++) v[d] = trait(i, d) - mean[d];
		for (int p = 0; p < D; p++)
			for (int q = p; q < D; q++) c[p][q] += v[p] * v[q] / n;
	}
	for (int p = 0; p < D; p++)
		for (int q = 0; q < p; q++) c[p][q] = c[q][p];
	std::vector<float> at[2];
	for (int k = 0; k < 2; k++) {
		double v[D], w[D], size = 0.0;
		for (int d = 0; d < D; d++) v[d] = 1.0 + 0.1 * ((d * 7 + k * 3) % 5);
		for (int turn = 0; turn < 300; turn++) {
			size = 0.0;
			for (int p = 0; p < D; p++) {
				w[p] = 0.0;
				for (int q = 0; q < D; q++) w[p] += c[p][q] * v[q];
				size += w[p] * w[p];
			}
			size = std::sqrt(size);
			if (size < 1e-12) break;
			for (int d = 0; d < D; d++) v[d] = w[d] / size;
		}
		// Which way round: the bright ones at the right, the long ones up.
		if (v[k ? ST_LENGTH : ST_BRIGHT] * (k ? -1.0 : 1.0) < 0.0)
			for (double& d : v) d = -d;
		for (int p = 0; p < D; p++)
			for (int q = 0; q < D; q++) c[p][q] -= size * v[p] * v[q];
		std::vector<float> raw(n);
		for (int i = 0; i < n; i++) {
			double s = 0.0;
			for (int d = 0; d < D; d++) s += (trait(i, d) - mean[d]) * v[d];
			raw[i] = float(s);
		}
		std::vector<int> order(n);
		std::iota(order.begin(), order.end(), 0);
		std::stable_sort(order.begin(), order.end(), [&](int x, int y) { return raw[x] < raw[y]; });
		const float lo = raw[order[n / 50]], hi = raw[order[n - 1 - n / 50]];
		at[k].resize(n);
		for (int r = 0; r < n; r++) {
			const float even = float(r) / (n - 1), plain = hi > lo ? std::min(1.f, std::max(0.f, (raw[order[r]] - lo) / (hi - lo))) : even;
			at[k][order[r]] = 0.6f * even + 0.4f * plain;
		}
	}
	// The sounds of a kind a little closer together: the colours make places.
	float cx[kSoundKinds] = {}, cy[kSoundKinds] = {};
	int many[kSoundKinds] = {};
	for (int i = 0; i < n; i++) {
		const int k = b.s[id[i]].kind;
		cx[k] += at[0][i], cy[k] += at[1][i], many[k]++;
	}
	for (int i = 0; i < n; i++) {
		const int k = b.s[id[i]].kind;
		at[0][i] += 0.25f * (cx[k] / many[k] - at[0][i]), at[1][i] += 0.25f * (cy[k] / many[k] - at[1][i]);
	}
	const float d = 0.76f / std::sqrt(float(n));
	const int side = std::max(1, std::min(1024, int(1.f / d)));
	auto cell = [&](float v) { return std::min(side - 1, std::max(0, int(v * side))); };
	for (int turn = 0; turn < 60; turn++) {
		std::vector<int> head(size_t(side) * side, -1), next(n, -1);
		for (int i = n - 1; i >= 0; i--) {
			int& h = head[size_t(cell(at[1][i])) * side + cell(at[0][i])];
			next[i] = h, h = i;
		}
		bool moved = false;
		for (int i = 0; i < n; i++) {
			const int gx = cell(at[0][i]), gy = cell(at[1][i]);
			for (int yy = std::max(0, gy - 1); yy <= std::min(side - 1, gy + 1); yy++)
				for (int xx = std::max(0, gx - 1); xx <= std::min(side - 1, gx + 1); xx++)
					for (int j = head[size_t(yy) * side + xx]; j >= 0; j = next[j]) {
						if (j <= i) continue;
						float dx = at[0][j] - at[0][i], dy = at[1][j] - at[1][i], r = std::sqrt(dx * dx + dy * dy);
						if (r >= d) continue;
						if (r < 1e-6f) dx = std::cos(i * 2.4f), dy = std::sin(i * 2.4f), r = 1.f;
						const float push = 0.5f * (d - std::min(r, d) + (r == 1.f ? d : 0.f)) / r;
						for (int k = 0; k < 2; k++) {
							const float s = (k ? dy : dx) * push;
							at[k][i] = std::min(1.f, std::max(0.f, at[k][i] - s)), at[k][j] = std::min(1.f, std::max(0.f, at[k][j] + s));
						}
						moved = true;
					}
		}
		if (!moved) break;
	}
	for (int i = 0; i < n; i++) b.s[id[i]].x = at[0][i], b.s[id[i]].y = at[1][i];
}

std::vector<int> SoundMap::alike(const SoundBook& b, int of, int n) {
	std::vector<std::pair<float, int>> v;
	if (of < 0 || of >= int(b.s.size()) || !b.s[of].heard) return {};
	const FoundSound& o = b.s[of];
	for (int i = 0; i < int(b.s.size()); i++) {
		if (!b.s[i].heard) continue;
		float d = i == of ? -1.f : 0.f;
		for (int k = 0; k < kSoundTraits; k++) {
			const float x = (int(b.s[i].trait[k]) - int(o.trait[k])) * kWeight[k];
			d += x * x;
		}
		v.push_back({d, i});
	}
	n = std::min(n, int(v.size()));
	std::partial_sort(v.begin(), v.begin() + n, v.end());
	std::vector<int> out;
	for (int i = 0; i < n; i++) out.push_back(v[i].second);
	return out;
}

}  // namespace appeng
