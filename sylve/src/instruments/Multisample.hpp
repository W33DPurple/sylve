#pragma once
// Multi-sampled instruments for Push Keybed and Push Drums: an SFZ file, a
// DecentSampler .dspreset, or a folder of WAV files named by note (C4,
// F#3, Db2, 060...). This is what Foundation-1 (RC Stable Audio Tools)
// exports for its generated keybeds, and what any sample library ships.
// Pure C++17, no Rack, covered by the host tests.
//
// Conventions: MIDI note 60 = C4 = 0 V. Zones keep the sample at its source
// rate as 16-bit stereo; the player resamples by the pitch ratio.
#include "SampleIO.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace ms {

namespace fs = std::filesystem;

constexpr int kMaxZoneSeconds = 12;  // longer samples are cut

/// One mapped sample.
struct Zone {
	std::string file;
	int lokey = 0, hikey = 127, root = 60;
	int lovel = 0, hivel = 127;
	float tuneCents = 0.f;
	float gainDb = 0.f;
	int loopStart = -1, loopEnd = -1;  // frames, -1 = one shot
	std::vector<int16_t> data;         // interleaved stereo
	int frames = 0;
	float rate = 44100.f;

	bool loaded() const { return frames > 0; }
	bool covers(int key, int vel) const { return key >= lokey && key <= hikey && vel >= lovel && vel <= hivel; }
	/// Linear-interpolated stereo read in -1..1.
	void read(double pos, float& l, float& r) const {
		if (pos < 0.0 || pos >= frames - 1) {
			l = r = 0.f;
			return;
		}
		int i = static_cast<int>(pos);
		float t = static_cast<float>(pos - i);
		const int16_t* p = &data[static_cast<size_t>(i) * 2];
		constexpr float k = 1.f / 32768.f;
		l = (p[0] + (p[2] - p[0]) * t) * k;
		r = (p[1] + (p[3] - p[1]) * t) * k;
	}
};

struct Instrument {
	std::string name;
	std::string source;  // the file or folder it came from
	std::vector<Zone> zones;
	float attack = -1.f, release = -1.f;  // seconds from the file, -1 = not given
	int lowest = 128, highest = -1;
	size_t bytes = 0;

	bool empty() const { return zones.empty(); }
	/// The zone for a key and velocity: exact range first, else the nearest root.
	const Zone* find(int key, int vel) const {
		const Zone* best = nullptr;
		int bestDist = 1 << 20;
		for (const Zone& z : zones) {
			if (!z.loaded())
				continue;
			if (z.covers(key, vel))
				return &z;
			int d = std::abs(z.root - key) + (vel >= z.lovel && vel <= z.hivel ? 0 : 64);
			if (d < bestDist) {
				bestDist = d;
				best = &z;
			}
		}
		return best;
	}
	void finish() {
		lowest = 128;
		highest = -1;
		bytes = 0;
		for (const Zone& z : zones) {
			lowest = std::min(lowest, z.lokey);
			highest = std::max(highest, z.hikey);
			bytes += z.data.size() * sizeof(int16_t);
		}
	}
};

// ---------------------------------------------------------------------------
// Note names
// ---------------------------------------------------------------------------
/// "C4" -> 60, "F#3" -> 54, "Db2" -> 37, "060" / "60" -> 60, else -1.
inline int noteFromName(const std::string& s) {
	std::string t;
	for (char c : s)
		if (!std::isspace(static_cast<unsigned char>(c)))
			t += c;
	if (t.empty())
		return -1;
	bool allDigits = std::all_of(t.begin(), t.end(), [](char c) { return std::isdigit(static_cast<unsigned char>(c)); });
	if (allDigits) {
		// Two or three digits read as a MIDI number ("60", "060") when they
		// are at least A0 (21): "01".."16" and "kick_1" are counters, not notes.
		if (t.size() < 2 || t.size() > 3)
			return -1;
		int n = std::atoi(t.c_str());
		return n >= 21 && n <= 127 ? n : -1;
	}
	static const int kBase[7] = {9, 11, 0, 2, 4, 5, 7};  // A B C D E F G
	char l = static_cast<char>(std::toupper(static_cast<unsigned char>(t[0])));
	if (l < 'A' || l > 'G')
		return -1;
	int semi = kBase[l - 'A'];
	size_t i = 1;
	while (i < t.size() && (t[i] == '#' || t[i] == 'b')) {  // C#4, Db4, Bb2
		semi += t[i] == '#' ? 1 : -1;
		i++;
	}
	if (i >= t.size())
		return -1;
	bool neg = t[i] == '-';
	if (neg)
		i++;
	if (i >= t.size() || !std::isdigit(static_cast<unsigned char>(t[i])))
		return -1;
	int octave = std::atoi(t.c_str() + i) * (neg ? -1 : 1);
	int n = (octave + 1) * 12 + semi;
	return n >= 0 && n <= 127 ? n : -1;
}

/// Finds a note in a file name such as "piano_C#4.wav", "note_060.wav",
/// "Grand Piano - F3 - main.wav". The last token that parses wins.
inline int noteFromFileName(const std::string& stem) {
	int found = -1;
	std::string tok;
	auto flush = [&]() {
		if (!tok.empty()) {
			int n = noteFromName(tok);
			if (n >= 0)
				found = n;
			tok.clear();
		}
	};
	for (char c : stem) {
		if (std::isalnum(static_cast<unsigned char>(c)) || c == '#' || c == '-')
			tok += c;
		else
			flush();
	}
	flush();
	return found;
}

// ---------------------------------------------------------------------------
// Loading
// ---------------------------------------------------------------------------
namespace detail {

inline std::string lower(std::string s) {
	for (char& c : s)
		c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
	return s;
}

inline bool loadZoneAudio(Zone& z, const fs::path& path, std::string& error) {
	grain::Sample s;
	if (!grain::WavIO::read(path.u8string(), s, kMaxZoneSeconds)) {
		error = "cannot read " + path.filename().string();
		return false;
	}
	int frames = std::min(s.frames, static_cast<int>(kMaxZoneSeconds * s.rate));
	z.data.resize(static_cast<size_t>(frames) * 2);
	for (int i = 0; i < frames * 2; i++)
		z.data[i] = static_cast<int16_t>(std::lround(std::clamp(s.data[i], -1.f, 1.f) * 32767.f));
	z.frames = frames;
	z.rate = s.rate;
	if (z.loopEnd > frames || (z.loopStart >= 0 && z.loopEnd < 0))
		z.loopEnd = frames;  // (corr 2212) no loop end said (or past the cut): the sample's
	return true;
}

/// SFZ key values: numbers or note names.
inline int sfzKey(const std::string& v) {
	int n = noteFromName(v);
	return n < 0 ? 60 : n;
}

}  // namespace detail

/// A folder of WAVs: the note comes from each file name; files without a
/// note are laid out chromatically from C2 (a one-shot kit).
inline bool loadFolder(const fs::path& dir, Instrument& out, std::string& error) {
	std::vector<fs::path> files;
	for (const auto& e : fs::directory_iterator(dir))
		if (e.is_regular_file() && detail::lower(e.path().extension().string()) == ".wav")
			files.push_back(e.path());
	if (files.empty()) {
		error = "no WAV files in the folder";
		return false;
	}
	std::sort(files.begin(), files.end());
	out = Instrument();
	out.name = dir.filename().string();
	out.source = dir.string();
	int nextKey = 36;  // C2 for unnamed one-shots
	for (const fs::path& f : files) {
		Zone z;
		z.file = f.string();
		int n = noteFromFileName(f.stem().string());
		if (n < 0)
			n = std::min(127, nextKey++);
		z.root = z.lokey = z.hikey = n;
		if (!detail::loadZoneAudio(z, f, error))
			continue;
		out.zones.push_back(std::move(z));
	}
	if (out.zones.empty())
		return false;
	// Stretch each zone to cover the keys up to its neighbours.
	std::sort(out.zones.begin(), out.zones.end(), [](const Zone& a, const Zone& b) { return a.root < b.root; });
	for (size_t i = 0; i < out.zones.size(); i++) {
		int lo = i == 0 ? 0 : (out.zones[i - 1].root + out.zones[i].root) / 2 + 1;
		int hi = i + 1 == out.zones.size() ? 127 : (out.zones[i].root + out.zones[i + 1].root) / 2;
		out.zones[i].lokey = lo;
		out.zones[i].hikey = std::max(hi, out.zones[i].root);
	}
	out.finish();
	return true;
}

/// SFZ: <control> default_path, <global>/<group>/<region> headers with
/// opcodes sample, key, lokey, hikey, pitch_keycenter, lovel, hivel, tune,
/// volume, loop_mode, loop_start, loop_end, ampeg_attack, ampeg_release.
inline bool loadSfz(const fs::path& path, Instrument& out, std::string& error) {
	std::ifstream f(path);
	if (!f) {
		error = "cannot open " + path.filename().string();
		return false;
	}
	std::stringstream ss;
	ss << f.rdbuf();
	std::string text = ss.str();
	// Strip comments.
	std::string clean;
	for (size_t i = 0; i < text.size(); i++) {
		if (text[i] == '/' && i + 1 < text.size() && text[i + 1] == '/') {
			while (i < text.size() && text[i] != '\n')
				i++;
			clean += '\n';
		}
		else
			clean += text[i];
	}
	out = Instrument();
	out.name = path.stem().string();
	out.source = path.string();
	fs::path base = path.parent_path();
	std::string defaultPath;
	std::map<std::string, std::string> global, group, region;
	std::string section;
	auto commit = [&]() {
		if (section != "region")
			return;
		std::map<std::string, std::string> m = global;
		for (auto& kv : group)
			m[kv.first] = kv.second;
		for (auto& kv : region)
			m[kv.first] = kv.second;
		auto get = [&](const char* k, const std::string& d = "") { auto it = m.find(k); return it == m.end() ? d : it->second; };
		if (get("sample").empty())
			return;
		Zone z;
		std::string sample = get("sample");
		for (char& c : sample)
			if (c == '\\')
				c = '/';
		fs::path sp = fs::path(defaultPath.empty() ? sample : defaultPath + sample);
		if (sp.is_relative())
			sp = base / sp;
		z.file = sp.string();
		if (!get("key").empty())
			z.lokey = z.hikey = z.root = detail::sfzKey(get("key"));
		if (!get("lokey").empty())
			z.lokey = detail::sfzKey(get("lokey"));
		if (!get("hikey").empty())
			z.hikey = detail::sfzKey(get("hikey"));
		if (!get("pitch_keycenter").empty())
			z.root = detail::sfzKey(get("pitch_keycenter"));
		else if (get("key").empty())
			z.root = std::clamp((z.lokey + z.hikey) / 2, 0, 127);
		if (!get("lovel").empty())
			z.lovel = std::atoi(get("lovel").c_str());
		if (!get("hivel").empty())
			z.hivel = std::atoi(get("hivel").c_str());
		z.tuneCents = static_cast<float>(std::atof(get("tune", "0").c_str()));
		z.gainDb = static_cast<float>(std::atof(get("volume", "0").c_str()));
		std::string loop = get("loop_mode");
		if (loop == "loop_continuous" || loop == "loop_sustain") {
			z.loopStart = std::atoi(get("loop_start", "0").c_str());
			z.loopEnd = std::atoi(get("loop_end", "-1").c_str());
		}
		if (!get("ampeg_attack").empty())
			out.attack = static_cast<float>(std::atof(get("ampeg_attack").c_str()));
		if (!get("ampeg_release").empty())
			out.release = static_cast<float>(std::atof(get("ampeg_release").c_str()));
		std::string err;
		if (detail::loadZoneAudio(z, sp, err))
			out.zones.push_back(std::move(z));
		else if (error.empty())
			error = err;
	};
	std::istringstream lines(clean);
	std::string line;
	while (std::getline(lines, line)) {
		size_t i = 0;
		while (i < line.size()) {
			while (i < line.size() && std::isspace(static_cast<unsigned char>(line[i])))
				i++;
			if (i >= line.size())
				break;
			if (line[i] == '<') {
				size_t e = line.find('>', i);
				if (e == std::string::npos)
					break;
				commit();
				section = detail::lower(line.substr(i + 1, e - i - 1));
				if (section == "region")
					region.clear();
				else if (section == "group") {
					group.clear();
					region.clear();
				}
				else if (section == "global") {
					global.clear();
					group.clear();
					region.clear();
				}
				i = e + 1;
				continue;
			}
			size_t eq = line.find('=', i);
			if (eq == std::string::npos)
				break;
			std::string key = detail::lower(line.substr(i, eq - i));
			// The value runs until the next " opcode=" (sample paths may contain spaces).
			size_t v0 = eq + 1, v1 = line.size();
			size_t scan = v0;
			while (true) {
				size_t nextEq = line.find('=', scan);
				if (nextEq == std::string::npos)
					break;
				size_t sp = line.rfind(' ', nextEq);
				if (sp != std::string::npos && sp >= v0) {
					v1 = sp;
					break;
				}
				scan = nextEq + 1;
			}
			std::string value = line.substr(v0, v1 - v0);
			while (!value.empty() && std::isspace(static_cast<unsigned char>(value.back())))
				value.pop_back();
			if (section == "control" && key == "default_path")
				defaultPath = value;
			else if (section == "global")
				global[key] = value;
			else if (section == "group")
				group[key] = value;
			else if (section == "region")
				region[key] = value;
			i = v1;
		}
	}
	commit();
	if (out.zones.empty()) {
		if (error.empty())
			error = "no region with a readable sample";
		return false;
	}
	error.clear();
	out.finish();
	return true;
}

/// DecentSampler .dspreset: <sample path="" rootNote="" loNote="" hiNote=""
/// loVel="" hiVel="" tuning="" volume="" loopStart="" loopEnd=""/> inside
/// <groups><group>, plus attack/release attributes on <groups> or <group>.
inline bool loadDspreset(const fs::path& path, Instrument& out, std::string& error) {
	std::ifstream f(path);
	if (!f) {
		error = "cannot open " + path.filename().string();
		return false;
	}
	std::stringstream ss;
	ss << f.rdbuf();
	std::string text = ss.str();
	out = Instrument();
	out.name = path.stem().string();
	out.source = path.string();
	fs::path base = path.parent_path();
	auto attr = [](const std::string& tag, const char* name) -> std::string {
		std::string key = std::string(name) + "=\"";
		size_t p = tag.find(key);
		if (p == std::string::npos) {
			key = std::string(name) + "='";
			p = tag.find(key);
			if (p == std::string::npos)
				return "";
		}
		size_t s = p + key.size();
		size_t e = tag.find(key.back(), s);
		return e == std::string::npos ? "" : tag.substr(s, e - s);
	};
	size_t pos = 0;
	float groupTune = 0.f;
	while ((pos = text.find('<', pos)) != std::string::npos) {
		size_t end = text.find('>', pos);
		if (end == std::string::npos)
			break;
		std::string tag = text.substr(pos + 1, end - pos - 1);
		pos = end + 1;
		std::string lname;
		for (char c : tag) {
			if (std::isspace(static_cast<unsigned char>(c)) || c == '/')
				break;
			lname += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
		}
		if (lname == "groups" || lname == "group") {
			if (!attr(tag, "attack").empty())
				out.attack = static_cast<float>(std::atof(attr(tag, "attack").c_str()));
			if (!attr(tag, "release").empty())
				out.release = static_cast<float>(std::atof(attr(tag, "release").c_str()));
			if (lname == "group")
				groupTune = static_cast<float>(std::atof(attr(tag, "tuning").c_str())) * 100.f;
		}
		else if (lname == "sample") {
			std::string sample = attr(tag, "path");
			if (sample.empty())
				continue;
			for (char& c : sample)
				if (c == '\\')
					c = '/';
			Zone z;
			fs::path sp = fs::path(sample);
			if (sp.is_relative())
				sp = base / sp;
			z.file = sp.string();
			z.root = attr(tag, "rootNote").empty() ? 60 : noteFromName(attr(tag, "rootNote"));
			z.lokey = attr(tag, "loNote").empty() ? z.root : noteFromName(attr(tag, "loNote"));
			z.hikey = attr(tag, "hiNote").empty() ? z.root : noteFromName(attr(tag, "hiNote"));
			if (z.root < 0)
				z.root = 60;
			if (z.lokey < 0)
				z.lokey = z.root;
			if (z.hikey < 0)
				z.hikey = z.root;
			if (!attr(tag, "loVel").empty())
				z.lovel = std::atoi(attr(tag, "loVel").c_str());
			if (!attr(tag, "hiVel").empty())
				z.hivel = std::atoi(attr(tag, "hiVel").c_str());
			z.tuneCents = groupTune + static_cast<float>(std::atof(attr(tag, "tuning").c_str())) * 100.f;
			if (!attr(tag, "volume").empty()) {
				std::string v = attr(tag, "volume");
				z.gainDb = static_cast<float>(std::atof(v.c_str()));  // "-6dB" or "-6"
			}
			if (!attr(tag, "loopEnabled").empty() && detail::lower(attr(tag, "loopEnabled")) == "true") {
				z.loopStart = std::atoi(attr(tag, "loopStart").c_str());
				z.loopEnd = attr(tag, "loopEnd").empty() ? -1 : std::atoi(attr(tag, "loopEnd").c_str());
			}
			std::string err;
			if (detail::loadZoneAudio(z, sp, err))
				out.zones.push_back(std::move(z));
			else if (error.empty())
				error = err;
		}
	}
	if (out.zones.empty()) {
		if (error.empty())
			error = "no <sample> with a readable path";
		return false;
	}
	error.clear();
	out.finish();
	return true;
}

/// Dispatch on what the path is.
inline bool load(const std::string& pathStr, Instrument& out, std::string& error) {
	fs::path path(pathStr);
	std::error_code ec;
	if (fs::is_directory(path, ec))
		return loadFolder(path, out, error);
	std::string ext = detail::lower(path.extension().string());
	if (ext == ".sfz")
		return loadSfz(path, out, error);
	if (ext == ".dspreset")
		return loadDspreset(path, out, error);
	if (ext == ".wav") {
		// A single WAV: one zone across the whole keyboard, root from its name.
		out = Instrument();
		out.name = path.stem().string();
		out.source = pathStr;
		Zone z;
		z.file = pathStr;
		int n = noteFromFileName(path.stem().string());
		z.root = n < 0 ? 60 : n;
		z.lokey = 0;
		z.hikey = 127;
		if (!detail::loadZoneAudio(z, path, error))
			return false;
		out.zones.push_back(std::move(z));
		out.finish();
		return true;
	}
	error = "not an SFZ, a .dspreset, a WAV or a folder";
	return false;
}

// ---------------------------------------------------------------------------
// Player
// ---------------------------------------------------------------------------
/// One playing sample: resampled to the target note, looped if the zone
/// loops, with a gate-driven release.
struct ZoneVoice {
	const Zone* zone = nullptr;
	double pos = 0.0;
	double step = 1.0;
	float gain = 1.f;
	bool active = false;

	void start(const Zone& z, int note, float sampleRate, float velocity) {
		zone = &z;
		double semis = note - z.root + z.tuneCents / 100.0;
		step = std::pow(2.0, semis / 12.0) * z.rate / sampleRate;
		pos = 0.0;
		gain = std::pow(10.f, z.gainDb / 20.f) * (0.2f + 0.8f * velocity);
		active = true;
	}
	/// Returns false when the sample is over (one shots).
	bool process(float& l, float& r) {
		if (!active || !zone) {
			l = r = 0.f;
			return false;
		}
		zone->read(pos, l, r);
		l *= gain;
		r *= gain;
		pos += step;
		if (zone->loopEnd > zone->loopStart && zone->loopStart >= 0 && pos >= zone->loopEnd)
			pos -= zone->loopEnd - zone->loopStart;
		if (pos >= zone->frames - 1) {
			active = false;
			return false;
		}
		return true;
	}
};

}  // namespace ms
