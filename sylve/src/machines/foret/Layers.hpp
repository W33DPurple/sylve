#pragma once
// FORÊT — the LAYERS of a track (2026-11-23, lot v3 couches): the voice of a
// track is three layers summed before its chain of effects:
//   CIRCUIT  the track's voice as it always was (the library, the acoustic, a
//            sample, the Basimilus, the percussion block), at C.LEVEL
//   SAMPLE   a file struck with it (S.PICK: OWN = the track's own sample, then
//            the sounds of the bank shipped with the plugin, res/samples/Layer:
//            clicks, thumps, noises, metal, a voice...), S.TUNE (+-24
//            semitones), S.DECAY (the whole file at the top), at S.LEVEL
//   MODAL    a body that rings when the hit strikes it: eight modes in the
//            ratios of a SKIN, a TOM, a BAR, a MARIMBA bar, a BELL, a PLATE,
//            WOOD, METAL, GLASS, a TABLA (M.BODY), tuned (M.TUNE: 30 Hz to
//            5.4 kHz), M.DECAY (30 ms to 4 s, the high modes shorter), M.BRIGHT
//            (the hardness of the mallet: the high modes and a click), at M.LEVEL
// The values live in the track's insert state (core::InsertState::lay): they
// go wherever the track's insert goes (Undo, scenes, kits, the bank, a sound
// saved). At rest (C.LEVEL 1, S.LEVEL 0, M.LEVEL 0) the track is what it was,
// to the sample. Pure C++17, no Rack dependency, nothing allocated on the audio
// thread (tests/test_foret_layers.cpp).
#include "../../core/Insert.hpp"
#include "Samples.hpp"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

namespace foret {

enum LayerVal { LY_SLEVEL, LY_SPICK, LY_STUNE, LY_SDECAY, LY_MLEVEL, LY_MBODY, LY_MTUNE, LY_MDECAY, LY_MBRIGHT, LY_CLEVEL, LY_COUNT };
static_assert(LY_COUNT == core::InsertState::kLayerVals, "the layers of a track fill the insert state's room");
constexpr const char* kLayerNames[LY_COUNT] = {"S.Level", "S.Pick", "S.Tune", "S.Decay", "M.Level", "M.Body", "M.Tune", "M.Decay", "M.Bright", "C.Level"};
constexpr const char* kLayerKeys[LY_COUNT] = {"slevel", "spick", "stune", "sdecay", "mlevel", "mbody", "mtune", "mdecay", "mbright", "clevel"};

enum ModalBody { MB_SKIN, MB_TOM, MB_BAR, MB_MARIMBA, MB_BELL, MB_PLATE, MB_WOOD, MB_METAL, MB_GLASS, MB_TABLA, MB_COUNT };
constexpr const char* kBodyNames[MB_COUNT] = {"SKIN", "TOM", "BAR", "MARIMBA", "BELL", "PLATE", "WOOD", "METAL", "GLASS", "TABLA"};
constexpr const char* kBodySteps = "SKIN|TOM|BAR|MARIMBA|BELL|PLATE|WOOD|METAL|GLASS|TABLA";
constexpr int kModalModes = 8;
struct BodyDef {
	float ratio[kModalModes];
	float amp[kModalModes];
	float damp;  // the high modes decay faster by ratio^damp
};
/// The ratios of each body (the textbook solutions for the membrane, the free
/// bar, the plate; the marimba bar and the bell from measured partials; the
/// wood, the metal and the glass est.), normalised to the first mode.
inline const BodyDef& bodyDef(int b) {
	static const BodyDef k[MB_COUNT] = {
		{{1.f, 1.594f, 2.136f, 2.296f, 2.653f, 2.918f, 3.156f, 3.501f}, {1.f, 0.6f, 0.45f, 0.35f, 0.3f, 0.25f, 0.2f, 0.15f}, 1.2f},  // SKIN: the circular membrane
		{{1.f, 1.5f, 1.98f, 2.44f, 2.9f, 3.4f, 3.9f, 4.4f}, {1.f, 0.7f, 0.5f, 0.35f, 0.25f, 0.18f, 0.12f, 0.08f}, 1.1f},  // TOM: a membrane loaded by the shell (est.)
		{{1.f, 2.756f, 5.404f, 8.933f, 13.34f, 18.64f, 24.81f, 31.87f}, {1.f, 0.5f, 0.3f, 0.2f, 0.12f, 0.08f, 0.05f, 0.03f}, 1.5f},  // BAR: free-free beam
		{{1.f, 3.93f, 9.24f, 15.9f, 22.f, 29.f, 37.f, 46.f}, {1.f, 0.35f, 0.15f, 0.08f, 0.05f, 0.03f, 0.02f, 0.01f}, 2.f},  // MARIMBA: the undercut bar
		{{0.5f, 1.f, 1.183f, 1.506f, 2.f, 2.514f, 2.662f, 3.011f}, {0.6f, 1.f, 0.7f, 0.5f, 0.6f, 0.35f, 0.3f, 0.25f}, 0.6f},  // BELL: hum, prime, tierce, quint, nominal...
		{{1.f, 2.5f, 3.25f, 4.f, 5.f, 6.25f, 6.5f, 8.5f}, {0.8f, 0.7f, 0.6f, 0.55f, 0.45f, 0.4f, 0.35f, 0.3f}, 0.8f},  // PLATE: simply supported, sides 1 and 1.5
		{{1.f, 2.57f, 4.2f, 5.9f, 7.1f, 9.2f, 11.f, 13.6f}, {1.f, 0.6f, 0.4f, 0.3f, 0.2f, 0.15f, 0.1f, 0.08f}, 2.5f},  // WOOD: a block (est.)
		{{1.f, 1.47f, 2.09f, 2.56f, 3.39f, 4.07f, 4.71f, 5.4f}, {0.7f, 0.6f, 0.65f, 0.55f, 0.6f, 0.5f, 0.45f, 0.4f}, 0.5f},  // METAL: a pipe, an anvil (est.)
		{{1.f, 2.32f, 4.25f, 6.63f, 9.38f, 12.5f, 16.f, 19.9f}, {1.f, 0.4f, 0.3f, 0.2f, 0.15f, 0.1f, 0.08f, 0.05f}, 0.7f},  // GLASS (est.)
		{{1.f, 2.f, 3.f, 4.f, 5.f, 6.f, 7.f, 8.f}, {1.f, 0.8f, 0.6f, 0.45f, 0.3f, 0.2f, 0.12f, 0.08f}, 1.3f},  // TABLA: the loaded membrane, harmonic
	};
	return k[b < 0 ? 0 : (b >= MB_COUNT ? MB_COUNT - 1 : b)];
}
/// M.TUNE (0..1) in Hz: 30 Hz .. 5.4 kHz.
inline float modalHz(float tune) { return 30.f * std::exp2(7.5f * (tune < 0.f ? 0.f : (tune > 1.f ? 1.f : tune))); }
/// M.DECAY (0..1): the time the first mode takes to fall 60 dB, 30 ms .. 3.8 s.
inline float modalSeconds(float decay) { return 0.03f * std::exp2(7.f * (decay < 0.f ? 0.f : (decay > 1.f ? 1.f : decay))); }

/// The MODAL layer: eight resonators in complex form (z <- r e^{iw} z), struck
/// by setting their amplitudes (a phasor keeps its energy: no click), and a
/// short click whose level is BRIGHT. Asleep when silent.
struct ModalLayer {
	float zr[kModalModes] = {}, zi[kModalModes] = {};
	float cr[kModalModes] = {}, ci[kModalModes] = {};  // r cos w, r sin w
	float gain = 0.f;
	float click = 0.f, clickDecay = 0.f;
	uint32_t noise = 0x1234567u;
	bool active = false;
	int quiet = 0;

	/// A hit at `vel`, the layer's values `L` (InsertState::lay), `pitch` octaves
	/// added (the track's pitch envelope, LFO...).
	void strike(float vel, const float* L, float pitch, float sampleRate) {
		const BodyDef& b = bodyDef(static_cast<int>(std::lround(L[LY_MBODY])));
		float f0 = modalHz(L[LY_MTUNE]) * std::exp2(pitch);
		float t60 = modalSeconds(L[LY_MDECAY]);
		float bright = L[LY_MBRIGHT] < 0.f ? 0.f : (L[LY_MBRIGHT] > 1.f ? 1.f : L[LY_MBRIGHT]);
		float sum = 0.f;
		for (int k = 0; k < kModalModes; k++) {
			float f = f0 * b.ratio[k];
			float a = b.amp[k] * std::pow(0.35f + 1.3f * bright, std::log2(1.f + b.ratio[k]) - 1.f);
			if (f >= 0.45f * sampleRate) {
				cr[k] = ci[k] = 0.f;
				zr[k] = zi[k] = 0.f;
				continue;
			}
			float tau = t60 / std::pow(b.ratio[k] / b.ratio[0], b.damp);
			float r = std::exp(-6.9f / (std::max(0.002f, tau) * sampleRate));
			float w = 6.2831853f * f / sampleRate;
			cr[k] = r * std::cos(w);
			ci[k] = r * std::sin(w);
			// added: a hit on a ringing body rings on. (v6) But never louder
			// than the louder of what rings and this hit alone: fast hits
			// (hats, JEU, the psy rolls) on a long M.DECAY piled up to
			// +10..15 LU and a bus at its 10 V.
			float hit = a * vel;
			float old2 = zr[k] * zr[k] + zi[k] * zi[k];
			float nr = zr[k] + hit;
			float n2 = nr * nr + zi[k] * zi[k];
			float cap2 = std::max(old2, hit * hit);
			float scale = n2 > cap2 && n2 > 0.f ? std::sqrt(cap2 / n2) : 1.f;
			zr[k] = nr * scale;
			zi[k] *= scale;
			sum += a;
		}
		gain = sum > 0.f ? 1.4f / sum : 0.f;
		// (v6) A long ring holds its energy: the gain falls as the square root
		// of M.DECAY past a drum's 0.35 s (unchanged up to M.DECAY ~0.5), so
		// M.LEVEL 1 at a long decay sits near the circuit, not 10 LU over it.
		if (t60 > 0.35f)
			gain *= std::sqrt(0.35f / t60);
		// (v6) and as the square root of the pitch past 1.5 kHz (the ear's
		// weighting rises there: a 5 kHz bar at full gain pierced the mix)
		if (f0 > 1500.f)
			gain *= std::sqrt(1500.f / f0);
		click = 0.4f * bright * vel;
		clickDecay = std::exp(-1.f / (0.0015f * sampleRate));
		active = true;
		quiet = 0;
	}
	float step() {
		if (!active)
			return 0.f;
		float y = 0.f, e = 0.f;
		for (int k = 0; k < kModalModes; k++) {
			float r = zr[k] * cr[k] - zi[k] * ci[k];
			float i = zr[k] * ci[k] + zi[k] * cr[k];
			zr[k] = r;
			zi[k] = i;
			y += i;
			e += r * r + i * i;
		}
		y *= gain;
		if (click > 1e-5f) {
			noise = noise * 1664525u + 1013904223u;
			y += click * (static_cast<float>(noise >> 8) * (2.f / 16777216.f) - 1.f);
			click *= clickDecay;
		}
		if (e < 1e-10f && click <= 1e-5f) {
			if (++quiet > 64) {
				active = false;
				for (int k = 0; k < kModalModes; k++)
					zr[k] = zi[k] = 0.f;
			}
		}
		else
			quiet = 0;
		return std::isfinite(y) ? y : 0.f;
	}
};

/// The sounds of the bank the SAMPLE layer picks from (res/samples/Layer, the
/// files rendered by tools/render_bank.cpp): read once, on the UI thread (the
/// module's constructor, or a test), never freed; the audio thread reads them.
struct FactoryLayers {
	static constexpr int kMax = 32;
	SampleEntry* item[kMax] = {};
	char name[kMax][12] = {};
	char steps[kMax * 12 + 8] = "OWN";  // "OWN|CLICK1|..." for the page's switch
	std::atomic<int> count{0};
	std::atomic<bool> tried{false};

	/// Reads the .wav of `dir` (sorted by name), at most kMax. Once.
	void load(const std::string& dir) {
		bool expected = false;
		if (!tried.compare_exchange_strong(expected, true))
			return;
		namespace fs = std::filesystem;
		std::vector<std::string> files;
		std::error_code ec;
		for (fs::directory_iterator d(fs::u8path(dir), ec), end; !ec && d != end; d.increment(ec)) {
			const fs::path& p = d->path();
			std::string ext = sampleLower(p.extension().u8string());
			if (ext == ".wav")
				files.push_back(p.u8string());
		}
		std::sort(files.begin(), files.end());
		int n = 0;
		std::string st = "OWN";
		for (const std::string& f : files) {
			if (n >= kMax)
				break;
			std::unique_ptr<SampleEntry> e = sampleDecode(f, std::string());
			if (!e || !e->ok())
				continue;
			std::string stem = fs::u8path(f).stem().u8string();
			// "03_CLICK" -> "CLICK": the number orders the list, the word names it.
			size_t us = stem.find('_');
			if (us != std::string::npos && us < 3)
				stem = stem.substr(us + 1);
			char nm[12];
			std::snprintf(nm, sizeof(nm), "%.8s", stem.c_str());
			for (char& c : nm)
				c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
			std::snprintf(name[n], sizeof(name[n]), "%s", nm);
			st += "|";
			st += nm;
			item[n++] = e.release();
		}
		std::snprintf(steps, sizeof(steps), "%s", st.c_str());
		count.store(n, std::memory_order_release);
	}
	int size() const { return count.load(std::memory_order_acquire); }
	const SampleData* get(int i) const { return i >= 0 && i < size() ? item[i] : nullptr; }
	/// The name of S.PICK `pick` (0 = OWN).
	const char* pickName(int pick) const { return pick <= 0 ? "OWN" : pick - 1 < size() ? name[pick - 1] : "--"; }
};
inline FactoryLayers& factoryLayers() {
	static FactoryLayers f;
	return f;
}

/// The range of layer value `k`.
inline void layerRange(int k, float& lo, float& hi) {
	lo = 0.f;
	hi = 1.f;
	if (k == LY_SPICK)
		hi = static_cast<float>(factoryLayers().size());
	else if (k == LY_MBODY)
		hi = MB_COUNT - 1.f;
}
inline bool layerStepped(int k) { return k == LY_SPICK || k == LY_MBODY; }
inline float layerClamp(int k, float v) {
	float lo, hi;
	layerRange(k, lo, hi);
	if (!std::isfinite(v))
		v = core::InsertState::layerDefault(k);
	if (layerStepped(k))
		v = std::round(v);
	return v < lo ? lo : (v > hi ? hi : v);
}
/// A layer value as the display writes it.
inline void layerText(int k, float v, char* out, size_t size) {
	if (k == LY_SPICK)
		std::snprintf(out, size, "%s", factoryLayers().pickName(static_cast<int>(std::lround(v))));
	else if (k == LY_MBODY)
		std::snprintf(out, size, "%s", kBodyNames[std::max(0, std::min(MB_COUNT - 1, static_cast<int>(std::lround(v))))]);
	else if (k == LY_STUNE)
		std::snprintf(out, size, "%+dst", static_cast<int>(std::lround((v - 0.5f) * 48.f)));
	else if (k == LY_MTUNE)
		std::snprintf(out, size, "%dHz", static_cast<int>(std::lround(modalHz(v))));
	else if (k == LY_MDECAY)
		std::snprintf(out, size, "%.2fs", static_cast<double>(modalSeconds(v)));
	else
		std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(v * 100.f)));
}

}  // namespace foret
