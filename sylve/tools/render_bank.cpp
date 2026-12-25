// (2026-11-23, lot v3 couches) THE BANK SHIPPED WITH THE PLUGIN: one-shots,
// layers, voices, textures and loops rendered by the plugin's own engines (no
// file downloaded, nothing of anyone else's), into res/samples/<Family>/ so
// that FORET (SAMPLE, and S.PICK of its layers: res/samples/Layer), RECOLTE
// (FILES) and the machines to come (POLLEN) find them.
//
//   g++ -std=c++17 -O2 -Isrc -o build/tools/render_bank.exe tools/render_bank.cpp src/push/Push1.cpp src/core/Shared.cpp
//   build/tools/render_bank.exe [res/samples]
//
// The engines: FORET's library voices (the circuits of the 808, 909, CR-78,
// 606, the drum synth, the FM drum, the percussion block), FORET's MODAL layer
// (machines/foret/Layers.hpp), the drives of core/Drive.hpp, LIANE's voice (the
// Subharmonicon's oscillators and ladder), and a small formant voice written
// here for the vowels (SOURCE, the voice machine, is another lot). 48 kHz,
// 16 bits, mono, each one to -1 dBFS.
#include "machines/foret/Layers.hpp"
#include "machines/foret/Library.hpp"
#include "machines/liane/Engine.hpp"
#include "core/Drive.hpp"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <functional>
#include <string>
#include <vector>

namespace {

constexpr float kSr = 48000.f;
std::string gOut = "res/samples";
int gCount = 0;

void writeWav(const std::string& rel, std::vector<float> x) {
	// Trim the silent tail, a 3 ms fade at the end, peak to -1 dBFS.
	float peak = 0.f;
	for (float v : x)
		peak = std::max(peak, std::fabs(v));
	size_t n = x.size();
	while (n > 1 && std::fabs(x[n - 1]) < peak * 1e-3f)
		n--;
	n = std::min(x.size(), n + static_cast<size_t>(0.01f * kSr));
	x.resize(n);
	size_t fade = std::min(n, static_cast<size_t>(0.003f * kSr));
	for (size_t i = 0; i < fade; i++)
		x[n - 1 - i] *= static_cast<float>(i) / static_cast<float>(fade);
	float g = peak > 1e-6f ? 0.891f / peak : 1.f;
	std::filesystem::path p = std::filesystem::path(gOut) / rel;
	std::filesystem::create_directories(p.parent_path());
	FILE* f = std::fopen(p.string().c_str(), "wb");
	if (!f) {
		std::fprintf(stderr, "cannot write %s\n", p.string().c_str());
		return;
	}
	auto u32 = [&](uint32_t v) { std::fwrite(&v, 4, 1, f); };
	auto u16 = [&](uint16_t v) { std::fwrite(&v, 2, 1, f); };
	uint32_t bytes = static_cast<uint32_t>(n * 2);
	std::fwrite("RIFF", 1, 4, f);
	u32(36 + bytes);
	std::fwrite("WAVEfmt ", 1, 8, f);
	u32(16);
	u16(1);
	u16(1);
	u32(static_cast<uint32_t>(kSr));
	u32(static_cast<uint32_t>(kSr) * 2);
	u16(2);
	u16(16);
	std::fwrite("data", 1, 4, f);
	u32(bytes);
	for (size_t i = 0; i < n; i++) {
		float v = x[i] * g;
		v = v > 1.f ? 1.f : (v < -1.f ? -1.f : v);
		int16_t s = static_cast<int16_t>(std::lround(v * 32767.f));
		std::fwrite(&s, 2, 1, f);
	}
	std::fclose(f);
	gCount++;
	std::printf("  %-40s %.2f s\n", rel.c_str(), static_cast<double>(n) / kSr);
}

/// FORET's voice of that short name, -1 = none.
int voiceNamed(const char* name) {
	for (int v = 0; v < foret::kAllVoices; v++)
		if (!std::strcmp(foret::voiceShort(v), name))
			return v;
	std::fprintf(stderr, "no voice %s\n", name);
	return -1;
}

struct Hit {
	const char* voice;
	float tune = 0.5f, decay = 0.5f, c1 = 0.5f, c2 = 0.5f;
	float vel = 0.9f;
	int driveType = 0;
	float drive = 0.f;
	float seconds = 1.f;
};

/// One hit of a FORET voice (its circuit), through a drive if asked.
std::vector<float> render(const Hit& h) {
	std::vector<float> out(static_cast<size_t>(h.seconds * kSr), 0.f);
	int v = voiceNamed(h.voice);
	if (v < 0)
		return out;
	foret::CircuitLayer c;
	foret::lib::Controls k;
	k.tune = h.tune;
	k.decay = h.decay;
	k.c1 = h.c1;
	k.c2 = h.c2;
	c.strike(foret::voiceInstrument(v), h.vel);
	core::drive::Set ds;
	core::drive::Stage st;
	if (h.drive > 0.f)
		ds.set(h.driveType, h.drive, kSr);
	for (float& y : out) {
		float s = c.step(k, kSr);
		if (h.drive > 0.f)
			s = st.process(s, ds);
		y = s;
	}
	return out;
}

/// A pattern of hits at `bpm` (a 16-step grid per voice), `bars` long.
std::vector<float> loop(float bpm, int bars, const std::vector<std::pair<Hit, const char*>>& lanes, int driveType, float drive) {
	const int steps = 16 * bars;
	const float stepS = 60.f / bpm / 4.f;
	std::vector<float> out(static_cast<size_t>(steps * stepS * kSr), 0.f);
	for (const auto& lane : lanes) {
		const Hit& h = lane.first;
		const char* grid = lane.second;  // 'x' = full, 'o' = soft, '.' = rest, 16 characters a bar
		int len = static_cast<int>(std::strlen(grid));
		std::vector<float> one = render(h);
		for (int s = 0; s < steps; s++) {
			char g = grid[s % len];
			if (g == '.')
				continue;
			float a = g == 'x' ? 1.f : 0.45f;
			size_t at = static_cast<size_t>(s * stepS * kSr);
			for (size_t i = 0; i < one.size() && at + i < out.size(); i++)
				out[at + i] += a * one[i];
		}
	}
	if (drive > 0.f) {
		core::drive::Set ds;
		core::drive::Stage st;
		ds.set(driveType, drive, kSr);
		float peak = 0.f;
		for (float y : out)
			peak = std::max(peak, std::fabs(y));
		for (float& y : out)
			y = st.process(y / (peak > 0.f ? peak : 1.f), ds);
	}
	return out;
}

/// FORET's MODAL layer struck once (Layers.hpp).
std::vector<float> modal(int body, float tune, float decay, float bright, float seconds) {
	std::vector<float> out(static_cast<size_t>(seconds * kSr), 0.f);
	foret::ModalLayer m;
	float L[foret::LY_COUNT];
	for (int i = 0; i < foret::LY_COUNT; i++)
		L[i] = core::InsertState::layerDefault(i);
	L[foret::LY_MBODY] = static_cast<float>(body);
	L[foret::LY_MTUNE] = tune;
	L[foret::LY_MDECAY] = decay;
	L[foret::LY_MBRIGHT] = bright;
	m.strike(1.f, L, 0.f, kSr);
	for (float& y : out)
		y = m.step();
	return out;
}

/// A burst of noise (`ms` long), its colour a one-pole low-pass at `hz`.
std::vector<float> noiseBurst(float ms, float hz, uint32_t seed) {
	std::vector<float> out(static_cast<size_t>((ms * 0.001f + 0.05f) * kSr), 0.f);
	float a = 1.f - std::exp(-6.2831853f * hz / kSr), lp = 0.f, env = 1.f, fall = std::exp(-6.9f / (ms * 0.001f * kSr));
	for (float& y : out) {
		seed = seed * 1664525u + 1013904223u;
		float w = static_cast<float>(seed >> 8) * (2.f / 16777216.f) - 1.f;
		lp += a * (w - lp);
		y = lp * env;
		env *= fall;
	}
	return out;
}

/// A small formant voice: a glottal pulse at `hz` (vibrato), three band-passes
/// on the formants of the vowels it glides through, an envelope.
struct Formants {
	float f[3];
	float bw[3];
};
Formants vowel(char v) {
	switch (v) {  // F1 F2 F3 of a male voice (Peterson & Barney, rounded)
		case 'a': return {{730.f, 1090.f, 2440.f}, {90.f, 110.f, 170.f}};
		case 'e': return {{530.f, 1840.f, 2480.f}, {70.f, 100.f, 150.f}};
		case 'i': return {{270.f, 2290.f, 3010.f}, {60.f, 100.f, 170.f}};
		case 'o': return {{570.f, 840.f, 2410.f}, {80.f, 90.f, 160.f}};
		case 'u': return {{300.f, 870.f, 2240.f}, {60.f, 80.f, 150.f}};
		default: return {{500.f, 1500.f, 2500.f}, {100.f, 120.f, 180.f}};  // a neutral schwa
	}
}
struct Bp {
	float z1 = 0.f, z2 = 0.f;
	float run(float x, float f, float bw) {
		float r = std::exp(-3.14159265f * bw / kSr);
		float c = 2.f * r * std::cos(6.2831853f * f / kSr);
		float y = (1.f - r) * x + c * z1 - r * r * z2;
		z2 = z1;
		z1 = y;
		return y;
	}
};
std::vector<float> voiceRender(const char* vowels, float hz, float seconds, float breath, float shout, uint32_t seed = 7u) {
	std::vector<float> out(static_cast<size_t>(seconds * kSr), 0.f);
	Bp bp[3];
	double ph = 0.0;
	int nv = static_cast<int>(std::strlen(vowels));
	size_t n = out.size();
	for (size_t i = 0; i < n; i++) {
		float t = static_cast<float>(i) / static_cast<float>(n);
		float pos = t * static_cast<float>(nv - 1);
		int a = std::min(nv - 1, static_cast<int>(pos));
		int b = std::min(nv - 1, a + 1);
		float m = pos - static_cast<float>(a);
		Formants fa = vowel(vowels[a]), fb = vowel(vowels[b]);
		float pitch = hz * (1.f + 0.012f * std::sin(6.2831853f * 5.2f * static_cast<float>(i) / kSr)) * (1.f + shout * 0.25f * (1.f - t));
		ph += pitch / kSr;
		if (ph >= 1.0)
			ph -= 1.0;
		float glot = static_cast<float>(ph < 0.4 ? std::sin(3.14159265 * ph / 0.4) : 0.0);  // a pulse, then closed
		seed = seed * 1664525u + 1013904223u;
		float w = static_cast<float>(seed >> 8) * (2.f / 16777216.f) - 1.f;
		float x = glot + breath * w;
		float y = 0.f;
		for (int k = 0; k < 3; k++) {
			float f = fa.f[k] + m * (fb.f[k] - fa.f[k]);
			float bw = (fa.bw[k] + m * (fb.bw[k] - fa.bw[k])) * (1.f + shout);
			y += bp[k].run(x, f, bw) * (k == 0 ? 1.f : k == 1 ? 0.7f : 0.45f);
		}
		float env = std::min(1.f, t * 25.f) * std::min(1.f, (1.f - t) * 6.f);
		out[i] = std::tanh((1.f + 3.f * shout) * y * env);
	}
	return out;
}

/// LIANE's voice (the Subharmonicon's): a long note through the ladder.
std::vector<float> subDrone(float volts, int sub1, int sub2, float cutoff, float seconds) {
	liane::Settings s;
	s.v[liane::P_SUB1] = static_cast<float>(sub1);
	s.v[liane::P_SUB2] = static_cast<float>(sub2);
	s.v[liane::P_SUBMIX] = 0.7f;
	s.v[liane::P_CUTOFF] = cutoff;
	s.v[liane::P_RESO] = 0.45f;
	s.v[liane::P_FENV] = 0.2f;
	s.v[liane::P_ATK] = 0.6f;
	s.v[liane::P_DEC] = 0.9f;
	s.v[liane::P_LEVEL] = 0.8f;
	liane::Voice v;
	v.setSampleRate(kSr);
	v.note(0, volts, 1.f, static_cast<int>(seconds * 0.8f * kSr));
	std::vector<float> out(static_cast<size_t>(seconds * kSr), 0.f);
	for (float& y : out)
		y = v.process(s.v);
	return out;
}

void mix(std::vector<float>& a, const std::vector<float>& b, float g, size_t at = 0) {
	if (a.size() < at + b.size())
		a.resize(at + b.size(), 0.f);
	for (size_t i = 0; i < b.size(); i++)
		a[at + i] += g * b[i];
}

}  // namespace

int main(int argc, char** argv) {
	if (argc > 1)
		gOut = argv[1];
	using core::drive::DT_HARD;
	using core::drive::DT_STACK;
	using core::drive::DT_FUZZ;
	using core::drive::DT_DIGITAL;
	std::printf("THE BANK -> %s\n", gOut.c_str());
	// --- kicks: hard, tribe, psy, the machines ---------------------------------------------
	std::printf("Kick\n");
	writeWav("Kick/Kick_Psy.wav", render({"PSY KICK", 0.5f, 0.45f, 0.5f, 0.5f, 0.95f, 0, 0.f, 0.6f}));
	writeWav("Kick/Kick_Psy_Long.wav", render({"PSY LONG", 0.5f, 0.6f, 0.5f, 0.5f, 0.95f, 0, 0.f, 1.0f}));
	writeWav("Kick/Kick_Forest.wav", render({"FOREST K", 0.5f, 0.55f, 0.5f, 0.5f, 0.95f, 0, 0.f, 0.9f}));
	writeWav("Kick/Kick_Tribe_909.wav", render({"909 BD", 0.45f, 1.f, 0.6f, 0.5f, 1.f, DT_HARD, 0.55f, 1.0f}));
	writeWav("Kick/Kick_Tribe_Rumble.wav", render({"RUMBLE K", 0.5f, 1.f, 0.5f, 0.5f, 1.f, DT_STACK, 0.5f, 1.2f}));
	writeWav("Kick/Kick_Tekno_Punch.wav", render({"TEKPUNCH", 0.5f, 0.85f, 0.6f, 0.5f, 1.f, DT_HARD, 0.35f, 0.7f}));
	writeWav("Kick/Kick_Hard_Stack.wav", render({"HARDKICK", 0.5f, 0.6f, 0.6f, 0.5f, 1.f, DT_STACK, 0.75f, 0.9f}));
	writeWav("Kick/Kick_Hardcore_Fuzz.wav", render({"HARDKICK", 0.55f, 0.55f, 0.7f, 0.5f, 1.f, DT_FUZZ, 0.8f, 0.8f}));
	writeWav("Kick/Kick_808_Sub.wav", render({"SUB 808", 0.5f, 0.7f, 0.5f, 0.5f, 0.95f, 0, 0.f, 1.4f}));
	writeWav("Kick/Kick_Dub.wav", render({"DUB KICK", 0.5f, 0.6f, 0.5f, 0.5f, 0.95f, 0, 0.f, 1.0f}));
	// --- snares, claps, hats, toms, percussion ------------------------------------------
	std::printf("Snare, Clap, Hihat, Tom, Perc\n");
	writeWav("Snare/Snare_Psy.wav", render({"PSY SNR", 0.5f, 0.5f, 0.5f, 0.5f, 0.95f, 0, 0.f, 0.5f}));
	writeWav("Snare/Snare_909.wav", render({"909 SD", 0.5f, 0.5f, 0.6f, 0.6f, 0.95f, 0, 0.f, 0.5f}));
	writeWav("Snare/Snare_Synth.wav", render({"SYN SNR", 0.5f, 0.5f, 0.5f, 0.5f, 0.95f, 0, 0.f, 0.5f}));
	writeWav("Snare/Snare_Tekno_Dirt.wav", render({"909 SD", 0.45f, 0.6f, 0.7f, 0.7f, 1.f, DT_STACK, 0.6f, 0.5f}));
	writeWav("Clap/Clap_Big.wav", render({"BIG CLAP", 0.5f, 0.6f, 0.5f, 0.5f, 0.95f, 0, 0.f, 0.7f}));
	writeWav("Clap/Clap_Tight.wav", render({"TIGHT CP", 0.5f, 0.4f, 0.5f, 0.5f, 0.95f, 0, 0.f, 0.4f}));
	writeWav("Clap/Clap_Hard.wav", render({"909 CP", 0.5f, 0.5f, 0.5f, 0.5f, 1.f, DT_HARD, 0.5f, 0.5f}));
	writeWav("Hihat/Hihat_CH_Metal.wav", render({"METAL CH", 0.5f, 0.4f, 0.5f, 0.5f, 0.9f, 0, 0.f, 0.3f}));
	writeWav("Hihat/Hihat_CH_Tick.wav", render({"TICK CH", 0.5f, 0.3f, 0.5f, 0.5f, 0.9f, 0, 0.f, 0.2f}));
	writeWav("Hihat/Hihat_CH_707.wav", render({"707 CH", 0.5f, 0.4f, 0.5f, 0.5f, 0.9f, 0, 0.f, 0.3f}));
	writeWav("Hihat/Hihat_OH_Psy.wav", render({"PSY OH", 0.5f, 0.5f, 0.5f, 0.5f, 0.9f, 0, 0.f, 0.6f}));
	writeWav("Hihat/Hihat_OH_Sizzle.wav", render({"SIZZ OH", 0.5f, 0.6f, 0.5f, 0.5f, 0.9f, 0, 0.f, 1.0f}));
	writeWav("Tom/Tom_Psy.wav", render({"PSY TOM", 0.5f, 0.5f, 0.5f, 0.5f, 0.95f, 0, 0.f, 0.7f}));
	writeWav("Tom/Tom_Deep.wav", render({"DEEP TOM", 0.5f, 0.6f, 0.5f, 0.5f, 0.95f, 0, 0.f, 0.9f}));
	writeWav("Tom/Tom_FM.wav", render({"FM TOM", 0.5f, 0.5f, 0.5f, 0.5f, 0.95f, 0, 0.f, 0.7f}));
	writeWav("Perc/Perc_Rim_Psy.wav", render({"PSY RIM", 0.5f, 0.4f, 0.5f, 0.5f, 0.9f, 0, 0.f, 0.25f}));
	writeWav("Perc/Perc_Wood_FM.wav", render({"FM WOOD", 0.5f, 0.4f, 0.5f, 0.5f, 0.9f, 0, 0.f, 0.3f}));
	writeWav("Perc/Perc_Bell_Dub.wav", render({"DUB BELL", 0.5f, 0.95f, 0.5f, 0.5f, 0.9f, 0, 0.f, 1.5f}));
	writeWav("Perc/Perc_Zap_Psy.wav", render({"PSY ZAP", 0.5f, 0.5f, 0.5f, 0.5f, 0.9f, 0, 0.f, 0.6f}));
	writeWav("Perc/Perc_Clave_78.wav", render({"78 CLAV", 0.5f, 0.5f, 0.5f, 0.5f, 0.9f, 0, 0.f, 0.3f}));
	writeWav("Perc/Perc_Cowbell_808.wav", render({"808 CB", 0.5f, 0.5f, 0.5f, 0.5f, 0.9f, 0, 0.f, 0.5f}));
	writeWav("Perc/Perc_Djembe.wav", render({"DJEMBE", 0.5f, 0.5f, 0.5f, 0.5f, 0.9f, 0, 0.f, 0.6f}));
	writeWav("Perc/Perc_Tabla_Na.wav", render({"TABLA NA", 0.5f, 0.5f, 0.5f, 0.5f, 0.9f, 0, 0.f, 0.6f}));
	writeWav("Perc/Perc_Udu.wav", render({"UDU", 0.5f, 0.5f, 0.5f, 0.5f, 0.9f, 0, 0.f, 0.7f}));
	writeWav("Perc/Perc_Shaker.wav", render({"SHAKER", 0.5f, 0.4f, 0.5f, 0.5f, 0.9f, 0, 0.f, 0.3f}));
	// --- the layers of FORET (S.PICK): attacks and bodies to strike with a circuit ---------
	std::printf("Layer (FORET's S.PICK)\n");
	writeWav("Layer/01_CLICK.wav", render({"CLICK K", 0.6f, 0.15f, 0.7f, 0.5f, 1.f, 0, 0.f, 0.08f}));
	writeWav("Layer/02_TICK.wav", render({"TICK CH", 0.6f, 0.2f, 0.5f, 0.5f, 1.f, 0, 0.f, 0.08f}));
	writeWav("Layer/03_RIM.wav", render({"PSY RIM", 0.5f, 0.3f, 0.5f, 0.5f, 1.f, 0, 0.f, 0.15f}));
	writeWav("Layer/04_THUMP.wav", render({"SUB 808", 0.45f, 0.25f, 0.5f, 0.5f, 1.f, DT_HARD, 0.3f, 0.3f}));
	writeWav("Layer/05_NOISE.wav", noiseBurst(40.f, 6000.f, 11u));
	writeWav("Layer/06_SNAP.wav", render({"TIGHT CP", 0.6f, 0.2f, 0.5f, 0.5f, 1.f, 0, 0.f, 0.15f}));
	writeWav("Layer/07_ZAP.wav", render({"PSY ZAP", 0.6f, 0.3f, 0.5f, 0.5f, 1.f, 0, 0.f, 0.3f}));
	writeWav("Layer/08_METAL.wav", modal(foret::MB_METAL, 0.62f, 0.45f, 0.7f, 1.2f));
	writeWav("Layer/09_BELL.wav", modal(foret::MB_BELL, 0.55f, 0.75f, 0.5f, 2.0f));
	writeWav("Layer/10_GLASS.wav", modal(foret::MB_GLASS, 0.72f, 0.55f, 0.6f, 1.2f));
	writeWav("Layer/11_WOOD.wav", render({"FM WOOD", 0.55f, 0.3f, 0.5f, 0.5f, 1.f, 0, 0.f, 0.2f}));
	writeWav("Layer/12_TAIL.wav", render({"RUMBLE K", 0.5f, 0.85f, 0.5f, 0.5f, 1.f, DT_STACK, 0.45f, 1.3f}));
	writeWav("Layer/13_BOOM.wav", render({"PSY LONG", 0.45f, 0.7f, 0.5f, 0.5f, 1.f, 0, 0.f, 1.0f}));
	writeWav("Layer/14_HEY.wav", voiceRender("ea", 180.f, 0.35f, 0.25f, 0.8f, 3u));
	writeWav("Layer/15_CRUSH.wav", render({"909 BD", 0.5f, 0.4f, 0.6f, 0.5f, 1.f, DT_DIGITAL, 0.7f, 0.4f}));
	writeWav("Layer/16_SKIN.wav", modal(foret::MB_SKIN, 0.28f, 0.4f, 0.4f, 0.8f));
	// --- the voice: vowels, shouts, a choir (a formant voice, SOURCE to come) -----------------
	std::printf("Voice\n");
	writeWav("Voice/Vox_Aah.wav", voiceRender("aa", 130.f, 1.4f, 0.05f, 0.f, 5u));
	writeWav("Voice/Vox_Ooh.wav", voiceRender("ou", 130.f, 1.4f, 0.05f, 0.f, 6u));
	writeWav("Voice/Vox_Hey.wav", voiceRender("eai", 170.f, 0.45f, 0.3f, 1.f, 7u));
	writeWav("Voice/Vox_Ho.wav", voiceRender("oo", 150.f, 0.4f, 0.3f, 1.f, 8u));
	writeWav("Voice/Vox_Yeah.wav", voiceRender("iea", 160.f, 0.6f, 0.25f, 0.7f, 9u));
	{
		std::vector<float> ch = voiceRender("aao", 110.f, 2.5f, 0.06f, 0.f, 10u);
		mix(ch, voiceRender("aoo", 138.6f, 2.5f, 0.06f, 0.f, 11u), 0.8f);
		mix(ch, voiceRender("eao", 164.8f, 2.5f, 0.06f, 0.f, 12u), 0.7f);
		writeWav("Voice/Vox_Choir.wav", ch);
	}
	// --- textures (FRICHE's world): drones, metal, rumble, wind -------------------------------
	std::printf("Texture\n");
	writeWav("Texture/Tex_SubDrone.wav", subDrone(-2.f, 2, 3, 0.45f, 4.f));
	writeWav("Texture/Tex_SubDark.wav", subDrone(-2.5f, 3, 5, 0.3f, 4.f));
	{
		std::vector<float> m;
		uint32_t r = 5u;
		for (int i = 0; i < 9; i++) {
			r = r * 1664525u + 1013904223u;
			float tune = 0.5f + 0.2f * (static_cast<float>(r >> 8) / 16777216.f);
			mix(m, modal(foret::MB_METAL, tune, 0.6f, 0.5f, 1.5f), 0.6f, static_cast<size_t>(i * 0.37f * kSr));
		}
		writeWav("Texture/Tex_MetalYard.wav", m);
	}
	writeWav("Texture/Tex_Rumble.wav", loop(140.f, 2, {{{"RUMBLE K", 0.45f, 0.8f, 0.5f, 0.5f, 0.8f, DT_STACK, 0.4f, 1.f}, "xooxooxoxooxooxo"}}, DT_STACK, 0.5f));
	{
		std::vector<float> w(static_cast<size_t>(4.f * kSr), 0.f);
		uint32_t s = 21u;
		float lp = 0.f, lp2 = 0.f;
		for (size_t i = 0; i < w.size(); i++) {
			float t = static_cast<float>(i) / kSr;
			float hz = 300.f + 900.f * (0.5f + 0.5f * std::sin(6.2831853f * 0.21f * t));
			float a = 1.f - std::exp(-6.2831853f * hz / kSr);
			s = s * 1664525u + 1013904223u;
			float n = static_cast<float>(s >> 8) * (2.f / 16777216.f) - 1.f;
			lp += a * (n - lp);
			lp2 += a * (lp - lp2);
			w[i] = lp2 * std::min(1.f, t * 2.f) * std::min(1.f, (4.f - t) * 2.f);
		}
		writeWav("Texture/Tex_Wind.wav", w);
	}
	// --- loops (one bar, named for RECOLTE and FORET's breaks: BPM and BRK1) -------------------
	std::printf("Loop\n");
	writeWav("Loop/Loop_Indus_140bpm_BRK1.wav",
	         loop(140.f, 1,
	              {{{"HARDKICK", 0.5f, 0.55f, 0.6f, 0.5f, 1.f, 0, 0.f, 0.6f}, "x...x...x...x..."},
	               {{"METAL CH", 0.5f, 0.35f, 0.5f, 0.5f, 0.8f, 0, 0.f, 0.2f}, "..x...x...x...xo"},
	               {{"909 CP", 0.45f, 0.5f, 0.5f, 0.5f, 0.9f, 0, 0.f, 0.4f}, "....x.......x..."},
	               {{"FM WOOD", 0.4f, 0.4f, 0.5f, 0.5f, 0.7f, 0, 0.f, 0.2f}, ".o..o.o...o..o.o"}},
	              DT_STACK, 0.45f));
	writeWav("Loop/Loop_Tribe_175bpm_BRK1.wav",
	         loop(175.f, 1,
	              {{{"909 BD", 0.45f, 0.7f, 0.6f, 0.5f, 1.f, DT_HARD, 0.5f, 0.5f}, "x...x...x...x..."},
	               {{"PSY OH", 0.5f, 0.45f, 0.5f, 0.5f, 0.8f, 0, 0.f, 0.3f}, "..x...x...x...x."},
	               {{"909 SD", 0.5f, 0.45f, 0.6f, 0.6f, 0.7f, 0, 0.f, 0.3f}, "....x..o....x.oo"}},
	              DT_HARD, 0.35f));
	writeWav("Loop/Loop_Psy_145bpm_BRK1.wav",
	         loop(145.f, 1,
	              {{{"PSY KICK", 0.5f, 0.45f, 0.5f, 0.5f, 1.f, 0, 0.f, 0.4f}, "x...x...x...x..."},
	               {{"TICK CH", 0.5f, 0.3f, 0.5f, 0.5f, 0.7f, 0, 0.f, 0.15f}, "oxooxoxooxooxoxo"},
	               {{"PSY SNR", 0.5f, 0.45f, 0.5f, 0.5f, 0.8f, 0, 0.f, 0.3f}, "....x.......x..."}},
	              DT_HARD, 0.2f));
	writeWav("Loop/Loop_Tekno_165bpm_BRK1.wav",
	         loop(165.f, 1,
	              {{{"RUMBLE K", 0.5f, 0.6f, 0.5f, 0.5f, 1.f, DT_STACK, 0.5f, 0.5f}, "x...x...x...x..."},
	               {{"707 CH", 0.5f, 0.35f, 0.5f, 0.5f, 0.8f, 0, 0.f, 0.2f}, "xoxoxoxoxoxoxoxo"},
	               {{"TIGHT CP", 0.5f, 0.4f, 0.5f, 0.5f, 0.8f, 0, 0.f, 0.3f}, "....x.......x..."}},
	              DT_STACK, 0.55f));
	std::printf("%d files\n", gCount);
	return 0;
}
