#pragma once
// SPORE: the factory patches, for the Browse button. Pure C++17, no Rack
// header.
//
// A patch is the whole machine: sound A, sound B, the controls of the machine
// (morph back on A), and a pattern: one of the lines of Lines.hpp, which a
// load puts in the pattern slot being played. Every family is the A or the B
// of at least two patches, and every style of the lines is in one.
//
// A sound starts from the starting point of its family (familySound(), which
// the SOUND view's FAM INIT also uses) and changes what the patch says. A
// patch can set the LFO of a sound too: its local controls (S_LFORATE...) go
// to their ids through soundId().
#include "Lines.hpp"
#include "Generator.hpp"  // (v2-spore) the GEN style of a lead patch

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <utility>

namespace spore {

/// A family as a starting point: the 32 controls of a sound (its LFO is left
/// as it is).
inline void familySound(int family, float* s) {
	for (int i = 0; i < kSoundParams; i++)
		s[i] = spec(i).def;
	s[S_FAMILY] = static_cast<float>(family);
	auto set = [s](std::initializer_list<std::pair<int, float>> v) {
		for (const auto& p : v)
			s[p.first] = p.second;
	};
	switch (family) {
		case F_SUB808:
			set({{S_CUTOFF, 0.9f}, {S_RESO, 0.1f}, {S_ENVAMT, 0.05f}, {S_DECAY, 0.6f}, {S_ACCENT, 0.4f}, {S_DRIVE, 0.25f},
			     {S_SUBLVL, 0.75f}, {S_GLIDE, 0.25f}, {S_TONE1, 0.35f}, {S_TONE2, 0.35f}, {S_FILTER, FT_SEM}, {S_KEYTRK, 0.f},
			     {S_ADECAY, 0.7f}, {S_SUSTAIN, 0.55f}, {S_RELEASE, 0.35f}, {S_XOVER, 0.15f}, {S_SUBGLIDE, 0.35f}});
			break;
		case F_ACID:
			set({{S_CUTOFF, 0.3f}, {S_RESO, 0.72f}, {S_ENVAMT, 0.6f}, {S_DECAY, 0.35f}, {S_ACCENT, 0.7f}, {S_DRIVE, 0.25f},
			     {S_DRVPOS, 1.f}, {S_SUBLVL, 0.4f}, {S_TONE1, 0.f}, {S_TONE2, 0.5f}, {S_XOVER, 0.3f}, {S_SUSTAIN, 0.6f},
			     {S_ADECAY, 0.4f}, {S_RELEASE, 0.08f}});
			break;
		case F_MOOG:
			set({{S_CUTOFF, 0.42f}, {S_RESO, 0.25f}, {S_ENVAMT, 0.55f}, {S_DECAY, 0.45f}, {S_ACCENT, 0.4f}, {S_DRIVE, 0.1f},
			     {S_SUBLVL, 0.5f}, {S_TONE1, 0.55f}, {S_TONE2, 0.45f}, {S_KEYTRK, 0.5f}, {S_ADECAY, 0.5f}, {S_SUSTAIN, 0.7f},
			     {S_RELEASE, 0.2f}, {S_FSUSTAIN, 0.3f}, {S_XOVER, 0.35f}});
			break;
		case F_REESE:
			set({{S_CUTOFF, 0.55f}, {S_RESO, 0.2f}, {S_ENVAMT, 0.25f}, {S_DECAY, 0.5f}, {S_DRIVE, 0.3f}, {S_SUBLVL, 0.8f},
			     {S_TONE1, 0.22f}, {S_TONE2, 0.6f}, {S_FILTER, FT_LADDER}, {S_PHASE, 0.f}, {S_SUSTAIN, 0.9f},
			     {S_RELEASE, 0.25f}, {S_FSUSTAIN, 0.4f}, {S_KEYTRK, 0.3f}, {S_XOVER, 0.45f}});
			break;
		case F_FM:
			set({{S_CUTOFF, 0.88f}, {S_RESO, 0.1f}, {S_ENVAMT, 0.1f}, {S_DECAY, 0.35f}, {S_ACCENT, 0.6f}, {S_SUBLVL, 0.6f},
			     {S_TONE1, 0.19f}, {S_TONE2, 0.55f}, {S_FILTER, FT_SEM}, {S_FSUSTAIN, 0.25f}, {S_SUSTAIN, 0.75f},
			     {S_RELEASE, 0.15f}, {S_XOVER, 0.4f}});
			break;
		case F_DUB:
			set({{S_CUTOFF, 0.45f}, {S_RESO, 0.1f}, {S_ENVAMT, 0.2f}, {S_DECAY, 0.6f}, {S_ACCENT, 0.3f}, {S_SUBLVL, 0.7f},
			     {S_TONE1, 0.5f}, {S_TONE2, 0.5f}, {S_ATTACK, 0.05f}, {S_SUSTAIN, 0.85f}, {S_RELEASE, 0.4f},
			     {S_XOVER, 0.3f}, {S_GLIDE, 0.2f}});
			break;
		case F_PLUCKED:
			set({{S_CUTOFF, 0.75f}, {S_RESO, 0.15f}, {S_ENVAMT, 0.15f}, {S_DECAY, 0.45f}, {S_ACCENT, 0.5f}, {S_SUBLVL, 0.45f},
			     {S_TONE1, 0.25f}, {S_TONE2, 0.55f}, {S_FILTER, FT_SEM}, {S_SUSTAIN, 1.f}, {S_RELEASE, 0.3f},
			     {S_XOVER, 0.35f}, {S_KEYTRK, 0.6f}});
			break;
		case F_SAW:
			set({{S_CUTOFF, 0.45f}, {S_RESO, 0.25f}, {S_ENVAMT, 0.5f}, {S_DECAY, 0.4f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.1f},
			     {S_SUBLVL, 0.6f}, {S_TONE1, 0.3f}, {S_TONE2, 0.7f}, {S_FILTER, FT_LADDER}, {S_KEYTRK, 0.4f},
			     {S_SUSTAIN, 0.8f}, {S_RELEASE, 0.15f}, {S_FSUSTAIN, 0.2f}, {S_XOVER, 0.4f}});
			break;
		case F_SQUARE:
			set({{S_CUTOFF, 0.4f}, {S_RESO, 0.35f}, {S_ENVAMT, 0.55f}, {S_DECAY, 0.35f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.1f},
			     {S_SUBLVL, 0.55f}, {S_TONE1, 0.25f}, {S_TONE2, 0.5f}, {S_FILTER, FT_DIODE}, {S_KEYTRK, 0.4f},
			     {S_SUSTAIN, 0.7f}, {S_RELEASE, 0.12f}, {S_XOVER, 0.35f}});
			break;
		case F_TRI:
			set({{S_CUTOFF, 0.8f}, {S_RESO, 0.1f}, {S_ENVAMT, 0.15f}, {S_DECAY, 0.5f}, {S_ACCENT, 0.4f}, {S_SUBLVL, 0.7f},
			     {S_TONE1, 0.2f}, {S_TONE2, 0.3f}, {S_FILTER, FT_SEM}, {S_SUSTAIN, 0.9f}, {S_RELEASE, 0.25f},
			     {S_XOVER, 0.3f}});
			break;
		case F_SYNC:
			set({{S_CUTOFF, 0.6f}, {S_RESO, 0.2f}, {S_ENVAMT, 0.35f}, {S_DECAY, 0.4f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.2f},
			     {S_SUBLVL, 0.6f}, {S_TONE1, 0.35f}, {S_TONE2, 0.3f}, {S_FILTER, FT_MS20}, {S_KEYTRK, 0.5f},
			     {S_SUSTAIN, 0.75f}, {S_RELEASE, 0.15f}, {S_XOVER, 0.45f}});
			break;
		case F_SUPERSAW:
			set({{S_CUTOFF, 0.5f}, {S_RESO, 0.2f}, {S_ENVAMT, 0.35f}, {S_DECAY, 0.45f}, {S_ACCENT, 0.4f}, {S_DRIVE, 0.1f},
			     {S_SUBLVL, 0.7f}, {S_TONE1, 0.3f}, {S_TONE2, 0.5f}, {S_FILTER, FT_LADDER}, {S_PHASE, 0.f},
			     {S_SUSTAIN, 0.85f}, {S_RELEASE, 0.2f}, {S_FSUSTAIN, 0.3f}, {S_KEYTRK, 0.3f}, {S_XOVER, 0.45f}});
			break;
		case F_WAVETABLE:
			set({{S_CUTOFF, 0.6f}, {S_RESO, 0.15f}, {S_ENVAMT, 0.3f}, {S_DECAY, 0.45f}, {S_ACCENT, 0.5f}, {S_SUBLVL, 0.6f},
			     {S_TONE1, 0.2f}, {S_TONE2, 1.5f / 16.f}, {S_FILTER, FT_SEM}, {S_KEYTRK, 0.4f}, {S_SUSTAIN, 0.8f},
			     {S_RELEASE, 0.2f}, {S_XOVER, 0.4f}});
			break;
		case F_SINE:
			set({{S_CUTOFF, 0.75f}, {S_RESO, 0.f}, {S_ENVAMT, 0.f}, {S_DECAY, 0.5f}, {S_ACCENT, 0.3f}, {S_SUBLVL, 0.65f},
			     {S_SUBWAVE, 0.f}, {S_SUBOCT, 1.f}, {S_TONE1, 0.f}, {S_TONE2, 0.f}, {S_FILTER, FT_SEM}, {S_KEYTRK, 0.f},
			     {S_SUSTAIN, 0.9f}, {S_RELEASE, 0.15f}, {S_XOVER, 0.25f}, {S_BODYLVL, 1.f}});
			break;
		case F_BASIC:
			set({{S_CUTOFF, 0.55f}, {S_RESO, 0.2f}, {S_ENVAMT, 0.45f}, {S_DECAY, 0.4f}, {S_ACCENT, 0.5f}, {S_SUBLVL, 0.4f},
			     {S_TONE1, 2.f / 7.f}, {S_TONE2, 0.f}, {S_FILTER, FT_LADDER}, {S_KEYTRK, 0.4f}, {S_SUSTAIN, 0.8f},
			     {S_RELEASE, 0.15f}, {S_XOVER, 0.35f}, {S_BODYLVL, 1.f}});  // Tone 1 on SAW
			break;
		case F_CZ:  // the filter open: the DCW, opened by the contour, is the sweep
			set({{S_CUTOFF, 0.9f}, {S_RESO, 0.f}, {S_ENVAMT, 0.5f}, {S_DECAY, 0.35f}, {S_ACCENT, 0.5f}, {S_SUBLVL, 0.5f},
			     {S_TONE1, 0.1f}, {S_TONE2, 0.f}, {S_FILTER, FT_SEM}, {S_KEYTRK, 0.f}, {S_FSUSTAIN, 0.2f}, {S_SUSTAIN, 0.8f},
			     {S_RELEASE, 0.15f}, {S_XOVER, 0.4f}, {S_BODYLVL, 1.f}});
			break;
		case F_WEST:  // the complex oscillator into the low pass gate, as on the Easel
			set({{S_CUTOFF, 0.45f}, {S_RESO, 0.6f}, {S_ENVAMT, 0.6f}, {S_DECAY, 0.35f}, {S_ACCENT, 0.5f}, {S_SUBLVL, 0.5f},
			     {S_TONE1, 0.35f}, {S_TONE2, 0.2f}, {S_FILTER, FT_LPG}, {S_KEYTRK, 0.3f}, {S_SUSTAIN, 0.7f},
			     {S_RELEASE, 0.2f}, {S_XOVER, 0.4f}, {S_BODYLVL, 1.f}});
			break;
		case F_XMOD:  // through ARP's own filter
			set({{S_CUTOFF, 0.55f}, {S_RESO, 0.3f}, {S_ENVAMT, 0.45f}, {S_DECAY, 0.4f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.2f},
			     {S_SUBLVL, 0.55f}, {S_TONE1, 0.5f}, {S_TONE2, 1.f / 3.f}, {S_FILTER, FT_ODYSSEY}, {S_KEYTRK, 0.4f},
			     {S_SUSTAIN, 0.8f}, {S_RELEASE, 0.15f}, {S_XOVER, 0.45f}, {S_BODYLVL, 1.f}});
			break;
		// (2026-11-13, ultime) the monosynths of the house, each through its own filter.
		case F_MS20:
			set({{S_CUTOFF, 0.42f}, {S_RESO, 0.45f}, {S_ENVAMT, 0.55f}, {S_DECAY, 0.35f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.15f},
			     {S_SUBLVL, 0.55f}, {S_TONE1, 0.f}, {S_TONE2, 0.6f}, {S_FILTER, FT_MS20}, {S_KEYTRK, 0.4f},
			     {S_SUSTAIN, 0.7f}, {S_RELEASE, 0.15f}, {S_XOVER, 0.4f}, {S_BODYLVL, 1.f}});
			break;
		case F_SEM:
			set({{S_CUTOFF, 0.5f}, {S_RESO, 0.3f}, {S_ENVAMT, 0.45f}, {S_DECAY, 0.4f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.1f},
			     {S_SUBLVL, 0.55f}, {S_TONE1, 0.f}, {S_TONE2, 0.5f}, {S_FILTER, FT_SEM}, {S_KEYTRK, 0.4f},
			     {S_SUSTAIN, 0.8f}, {S_RELEASE, 0.2f}, {S_XOVER, 0.4f}, {S_BODYLVL, 1.f}});
			break;
		case F_ODYSSEY:
			set({{S_CUTOFF, 0.5f}, {S_RESO, 0.35f}, {S_ENVAMT, 0.5f}, {S_DECAY, 0.35f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.15f},
			     {S_SUBLVL, 0.55f}, {S_TONE1, 0.3f}, {S_TONE2, 0.5f}, {S_FILTER, FT_ODYSSEY}, {S_KEYTRK, 0.4f},
			     {S_SUSTAIN, 0.75f}, {S_RELEASE, 0.15f}, {S_XOVER, 0.45f}, {S_BODYLVL, 1.f}});
			break;
		case F_PROONE:
			set({{S_CUTOFF, 0.45f}, {S_RESO, 0.3f}, {S_ENVAMT, 0.6f}, {S_DECAY, 0.3f}, {S_ACCENT, 0.6f}, {S_DRIVE, 0.15f},
			     {S_SUBLVL, 0.5f}, {S_TONE1, 0.2f}, {S_TONE2, 0.6f}, {S_FILTER, FT_PROPHET}, {S_KEYTRK, 0.4f},
			     {S_SUSTAIN, 0.6f}, {S_RELEASE, 0.12f}, {S_XOVER, 0.4f}, {S_BODYLVL, 1.f}});
			break;
		case F_SH101:  // a whole voice: its own IR3109, its ADSR from AMPLI
			set({{S_CUTOFF, 0.4f}, {S_RESO, 0.35f}, {S_ENVAMT, 0.55f}, {S_DECAY, 0.35f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.1f},
			     {S_SUBLVL, 0.45f}, {S_TONE1, 0.f}, {S_TONE2, 0.6f}, {S_KEYTRK, 0.4f}, {S_ADECAY, 0.35f},
			     {S_SUSTAIN, 0.45f}, {S_RELEASE, 0.12f}, {S_XOVER, 0.4f}, {S_BODYLVL, 1.f}});
			break;
		case F_MONOPOLY:
			set({{S_CUTOFF, 0.45f}, {S_RESO, 0.25f}, {S_ENVAMT, 0.5f}, {S_DECAY, 0.4f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.15f},
			     {S_SUBLVL, 0.5f}, {S_TONE1, 0.4f}, {S_TONE2, 0.f}, {S_FILTER, FT_POLYSIX}, {S_KEYTRK, 0.4f},
			     {S_SUSTAIN, 0.8f}, {S_RELEASE, 0.2f}, {S_XOVER, 0.45f}, {S_BODYLVL, 1.f}});
			break;
		case F_ARP2600:
			set({{S_CUTOFF, 0.5f}, {S_RESO, 0.3f}, {S_ENVAMT, 0.5f}, {S_DECAY, 0.4f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.2f},
			     {S_SUBLVL, 0.55f}, {S_TONE1, 0.3f}, {S_TONE2, 0.5f}, {S_FILTER, FT_LADDER}, {S_KEYTRK, 0.4f},
			     {S_SUSTAIN, 0.8f}, {S_RELEASE, 0.15f}, {S_XOVER, 0.4f}, {S_BODYLVL, 1.f}});
			break;
		// (2026-11-13, ultime v2_a) the Basimilus: the filter open (its modes are
		// the sound), DECAY its ring, the amp contour held so that the drum rings out.
		case F_BASIMILUS:
			set({{S_CUTOFF, 0.8f}, {S_RESO, 0.1f}, {S_ENVAMT, 0.2f}, {S_DECAY, 0.45f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.1f},
			     {S_SUBLVL, 0.4f}, {S_TONE1, 0.2f}, {S_TONE2, 0.f}, {S_FILTER, FT_LADDER}, {S_KEYTRK, 0.5f},
			     {S_SUSTAIN, 1.f}, {S_RELEASE, 0.3f}, {S_XOVER, 0.35f}, {S_BODYLVL, 1.f}});
			break;
		// (r1) SUBHARM: the subs a fifth and an octave down, the ladder as its own.
		case F_SUBHARM:
			set({{S_CUTOFF, 0.45f}, {S_RESO, 0.3f}, {S_ENVAMT, 0.5f}, {S_DECAY, 0.4f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.15f},
			     {S_SUBLVL, 0.4f}, {S_TONE1, 0.15f}, {S_TONE2, 0.0f}, {S_FILTER, FT_LADDER}, {S_KEYTRK, 0.4f},
			     {S_SUSTAIN, 0.8f}, {S_RELEASE, 0.15f}, {S_XOVER, 0.4f}, {S_BODYLVL, 1.f}});
			break;
		// (r1) DPO: a little fold and FM, the filter open (the folder is the colour).
		case F_DPO:
			set({{S_CUTOFF, 0.7f}, {S_RESO, 0.15f}, {S_ENVAMT, 0.35f}, {S_DECAY, 0.4f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.1f},
			     {S_SUBLVL, 0.5f}, {S_TONE1, 0.3f}, {S_TONE2, 0.25f}, {S_FILTER, FT_SEM}, {S_KEYTRK, 0.4f},
			     {S_SUSTAIN, 0.8f}, {S_RELEASE, 0.15f}, {S_XOVER, 0.4f}, {S_BODYLVL, 1.f}});
			break;
		// (SONS3) NEURO: the GROWL table half way, the ladder open (the table
		// and the distortion are the colour), the cutoff moving the table too.
		case F_NEURO:
			set({{S_CUTOFF, 0.6f}, {S_RESO, 0.2f}, {S_ENVAMT, 0.3f}, {S_DECAY, 0.4f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.f},
			     {S_SUBLVL, 0.55f}, {S_TONE1, 0.35f}, {S_TONE2, 2.5f / 8.f}, {S_FILTER, FT_LADDER}, {S_KEYTRK, 0.3f},
			     {S_SUSTAIN, 0.85f}, {S_RELEASE, 0.15f}, {S_XOVER, 0.45f}, {S_BODYLVL, 1.f}});
			break;  // (fusion)
		// (SONS4) BASS GTR: the string is the sound; the ladder wide open, the
		// amplitude contour held (the string decays by itself, DECAY its time).
		case F_BASSGTR:
			set({{S_CUTOFF, 0.85f}, {S_RESO, 0.05f}, {S_ENVAMT, 0.1f}, {S_DECAY, 0.5f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.f},
			     {S_SUBLVL, 0.15f}, {S_TONE1, 0.35f}, {S_TONE2, 0.6f}, {S_FILTER, FT_LADDER}, {S_KEYTRK, 0.5f},
			     {S_ATTACK, 0.f}, {S_ADECAY, 0.6f}, {S_SUSTAIN, 1.f}, {S_RELEASE, 0.12f}, {S_XOVER, 0.3f}, {S_BODYLVL, 1.f}});
			break;
		// (v2-spore) SPORE's sources: a lead's starting points (no SUB, the body whole).
		case F_CMOS:
			set({{S_CUTOFF, 0.6f}, {S_RESO, 0.35f}, {S_ENVAMT, 0.45f}, {S_DECAY, 0.4f}, {S_FILTER, FT_MS20}, {S_TONE1, 0.2f}, {S_TONE2, 0.5f},
			     {S_SUSTAIN, 0.8f}, {S_RELEASE, 0.2f}, {S_KEYTRK, 0.5f}, {S_SUBLVL, 0.f}, {S_XOVER, 0.f}});
			break;
		case F_HYPER:
			set({{S_CUTOFF, 0.7f}, {S_RESO, 0.15f}, {S_ENVAMT, 0.3f}, {S_DECAY, 0.5f}, {S_FILTER, FT_LADDER}, {S_TONE1, 0.5f}, {S_TONE2, 0.5f},
			     {S_ATTACK, 0.02f}, {S_SUSTAIN, 0.9f}, {S_RELEASE, 0.3f}, {S_KEYTRK, 0.5f}, {S_SUBLVL, 0.f}, {S_XOVER, 0.f}});
			break;
		case F_FMHOT:
			set({{S_CUTOFF, 0.8f}, {S_RESO, 0.1f}, {S_ENVAMT, 0.2f}, {S_DECAY, 0.4f}, {S_FILTER, FT_SEM}, {S_TONE1, 0.35f}, {S_TONE2, 0.45f},
			     {S_SUSTAIN, 0.8f}, {S_RELEASE, 0.2f}, {S_KEYTRK, 0.5f}, {S_SUBLVL, 0.f}, {S_XOVER, 0.f}});
			break;
		case F_RING:
			set({{S_CUTOFF, 0.65f}, {S_RESO, 0.3f}, {S_ENVAMT, 0.4f}, {S_DECAY, 0.35f}, {S_FILTER, FT_POLIVOKS}, {S_TONE1, 0.37f}, {S_TONE2, 0.2f},
			     {S_SUSTAIN, 0.7f}, {S_RELEASE, 0.2f}, {S_KEYTRK, 0.5f}, {S_SUBLVL, 0.f}, {S_XOVER, 0.f}});
			break;
		case F_TRAUTO:
			set({{S_CUTOFF, 0.7f}, {S_RESO, 0.2f}, {S_ENVAMT, 0.3f}, {S_DECAY, 0.45f}, {S_FILTER, FT_MS20}, {S_TONE1, 0.17f}, {S_TONE2, 0.4f},
			     {S_SUSTAIN, 0.85f}, {S_RELEASE, 0.25f}, {S_KEYTRK, 0.5f}, {S_SUBLVL, 0.f}, {S_XOVER, 0.f}});
			break;
		case F_ONDES:
			set({{S_CUTOFF, 0.85f}, {S_RESO, 0.05f}, {S_ENVAMT, 0.1f}, {S_DECAY, 0.5f}, {S_FILTER, FT_SEM}, {S_TONE1, 0.1f}, {S_TONE2, 0.5f},
			     {S_ATTACK, 0.1f}, {S_SUSTAIN, 0.9f}, {S_RELEASE, 0.35f}, {S_GLIDE, 0.2f}, {S_KEYTRK, 0.5f}, {S_SUBLVL, 0.f}, {S_XOVER, 0.f}});
			break;
		case F_SYNTHI:
			// (LOT0312) through the Synthi's own diode ladder (MS-20 before).
			set({{S_CUTOFF, 0.7f}, {S_RESO, 0.25f}, {S_ENVAMT, 0.35f}, {S_DECAY, 0.4f}, {S_FILTER, FT_SYNTHI}, {S_TONE1, 0.3f}, {S_TONE2, 0.4f},
			     {S_SUSTAIN, 0.8f}, {S_RELEASE, 0.25f}, {S_KEYTRK, 0.5f}, {S_SUBLVL, 0.f}, {S_XOVER, 0.f}});
			break;
		case F_PULSAR:  // (lot 0312) a voice: the formant fixed (a vowel), the SEM open, a little glide
			set({{S_CUTOFF, 0.75f}, {S_RESO, 0.15f}, {S_ENVAMT, 0.3f}, {S_DECAY, 0.45f}, {S_FILTER, FT_SEM}, {S_TONE1, 0.45f}, {S_TONE2, 0.5f},
			     {S_ATTACK, 0.08f}, {S_SUSTAIN, 0.85f}, {S_RELEASE, 0.3f}, {S_GLIDE, 0.15f}, {S_KEYTRK, 0.5f}, {S_SUBLVL, 0.f}, {S_XOVER, 0.f}});
			break;
		case F_CHAOS:  // (lot 0312) the attractor half wild, locked on the note, through the Polivoks
			set({{S_CUTOFF, 0.65f}, {S_RESO, 0.3f}, {S_ENVAMT, 0.4f}, {S_DECAY, 0.35f}, {S_FILTER, FT_POLIVOKS}, {S_TONE1, 0.5f}, {S_TONE2, 0.8f},
			     {S_SUSTAIN, 0.8f}, {S_RELEASE, 0.25f}, {S_KEYTRK, 0.5f}, {S_SUBLVL, 0.f}, {S_XOVER, 0.f}});
			break;
		// (lot 0312) RACINE's VIRUS and WASP, as RACINE starts them (racine/Patches.hpp
		// familySound: the SEM's filter for the Virus, the Wasp's own CMOS filter),
		// as a lead of SPORE's: no SUB, the body whole.
		case F_VIRUS:
			set({{S_CUTOFF, 0.5f}, {S_RESO, 0.3f}, {S_ENVAMT, 0.5f}, {S_DECAY, 0.3f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.1f},
			     {S_TONE1, 0.5f}, {S_TONE2, 0.3f}, {S_FILTER, FT_SEM}, {S_KEYTRK, 0.5f}, {S_SNAP, 0.15f},
			     {S_ADECAY, 0.3f}, {S_SUSTAIN, 0.75f}, {S_RELEASE, 0.15f}, {S_SUBLVL, 0.f}, {S_XOVER, 0.f}});
			break;
		case F_WASP:
			set({{S_CUTOFF, 0.55f}, {S_RESO, 0.4f}, {S_ENVAMT, 0.5f}, {S_DECAY, 0.3f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.15f},
			     {S_TONE1, 0.88f}, {S_TONE2, 0.6f}, {S_FILTER, FT_CMOS}, {S_KEYTRK, 0.5f},
			     {S_SUSTAIN, 0.75f}, {S_RELEASE, 0.15f}, {S_SUBLVL, 0.f}, {S_XOVER, 0.f}});
			break;
		// (lot 0312) BYTEBEAT: the first formula, the ladder half open over its steps.
		case F_BYTEBEAT:
			set({{S_CUTOFF, 0.65f}, {S_RESO, 0.2f}, {S_ENVAMT, 0.35f}, {S_DECAY, 0.35f}, {S_FILTER, FT_LADDER}, {S_TONE1, 0.f}, {S_TONE2, 0.f},
			     {S_SUSTAIN, 0.85f}, {S_RELEASE, 0.2f}, {S_KEYTRK, 0.5f}, {S_SUBLVL, 0.f}, {S_XOVER, 0.f}});
			break;
		// (lot0312) THEREMIN: the filter open (the tone filter is its own), the
		// sound coming and going with the hands: a soft attack, a long release,
		// the glide of the pitch hand.
		case F_THEREMIN:
			set({{S_CUTOFF, 0.92f}, {S_RESO, 0.05f}, {S_ENVAMT, 0.05f}, {S_DECAY, 0.5f}, {S_FILTER, FT_SEM}, {S_TONE1, 0.3f}, {S_TONE2, 0.45f},
			     {S_ATTACK, 0.12f}, {S_SUSTAIN, 1.f}, {S_RELEASE, 0.4f}, {S_GLIDE, 0.25f}, {S_KEYTRK, 0.5f}, {S_SUBLVL, 0.f}, {S_XOVER, 0.f}});
			break;
		// (lot 0412 rares2) RACINE's POLIVOKS, KOBOL, XPANDER, as RACINE starts them
		// (racine/Patches.hpp familySound), as a lead of SPORE's: no SUB, the body whole.
		case F_POLIVOKS:
			set({{S_CUTOFF, 0.45f}, {S_RESO, 0.3f}, {S_ENVAMT, 0.55f}, {S_DECAY, 0.3f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.2f},
			     {S_TONE1, 0.3f}, {S_TONE2, 0.6f}, {S_FILTER, FT_POLIVOKS}, {S_KEYTRK, 0.4f},
			     {S_SUSTAIN, 0.7f}, {S_RELEASE, 0.12f}, {S_SUBLVL, 0.f}, {S_XOVER, 0.f}});
			break;
		case F_KOBOL:
			set({{S_CUTOFF, 0.45f}, {S_RESO, 0.3f}, {S_ENVAMT, 0.5f}, {S_DECAY, 0.4f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.1f},
			     {S_TONE1, 0.25f}, {S_TONE2, 0.5f}, {S_FILTER, FT_PROPHET}, {S_KEYTRK, 0.4f},
			     {S_SUSTAIN, 0.75f}, {S_RELEASE, 0.15f}, {S_SUBLVL, 0.f}, {S_XOVER, 0.f}});
			break;
		case F_XPANDER:
			set({{S_CUTOFF, 0.45f}, {S_RESO, 0.3f}, {S_ENVAMT, 0.5f}, {S_DECAY, 0.35f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.1f},
			     {S_TONE1, 0.f}, {S_TONE2, 0.6f}, {S_KEYTRK, 0.4f},
			     {S_SUSTAIN, 0.75f}, {S_RELEASE, 0.15f}, {S_SUBLVL, 0.f}, {S_XOVER, 0.f}});
			break;
		// (lot1512 ondebasse) ONDE, as RACINE starts it (its saw, the ladder half open).
		case F_ONDE:
			set({{S_CUTOFF, 0.5f}, {S_RESO, 0.2f}, {S_ENVAMT, 0.4f}, {S_DECAY, 0.35f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.1f},
			     {S_TONE1, 0.5f}, {S_TONE2, 0.5f}, {S_FILTER, FT_LADDER}, {S_KEYTRK, 0.4f}, {S_PHASE, 0.f},
			     {S_SUSTAIN, 0.75f}, {S_RELEASE, 0.12f}, {S_SUBLVL, 0.f}, {S_XOVER, 0.f}});
			break;
		case F_BENJOLIN:  // (lot 2412 moteurs)
			set({{S_CUTOFF, 0.55f}, {S_RESO, 0.45f}, {S_ENVAMT, 0.3f}, {S_DECAY, 0.35f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.1f},
			     {S_TONE1, 0.33f}, {S_TONE2, 0.35f}, {S_KEYTRK, 0.4f}, {S_SUSTAIN, 0.85f}, {S_RELEASE, 0.15f}, {S_SUBLVL, 0.f}, {S_XOVER, 0.f}});
			break;
		case F_SYRINX:  // (lot 2412 moteurs)
			set({{S_CUTOFF, 0.5f}, {S_RESO, 0.35f}, {S_ENVAMT, 0.5f}, {S_DECAY, 0.35f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.1f},
			     {S_TONE1, 0.45f}, {S_TONE2, 0.6f}, {S_KEYTRK, 0.4f}, {S_SUSTAIN, 0.75f}, {S_RELEASE, 0.15f}, {S_SUBLVL, 0.f}, {S_XOVER, 0.f}});
			break;
		case F_SID:  // (lot 2412 moteurs)
			set({{S_CUTOFF, 0.5f}, {S_RESO, 0.45f}, {S_ENVAMT, 0.5f}, {S_DECAY, 0.35f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.1f},
			     {S_TONE1, 0.4f}, {S_TONE2, 0.4f}, {S_KEYTRK, 0.4f}, {S_SUSTAIN, 0.75f}, {S_RELEASE, 0.12f}, {S_SUBLVL, 0.f}, {S_XOVER, 0.f}});
			break;
		case F_OSCAR:  // (lot 2412 moteurs)
			set({{S_CUTOFF, 0.45f}, {S_RESO, 0.35f}, {S_ENVAMT, 0.5f}, {S_DECAY, 0.4f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.05f},
			     {S_TONE1, 0.18f}, {S_TONE2, 0.7f}, {S_KEYTRK, 0.4f}, {S_SUSTAIN, 0.75f}, {S_RELEASE, 0.15f}, {S_SUBLVL, 0.f}, {S_XOVER, 0.f}});
			break;
		// (lot 2412 basses) DEVIL: the 303 pushed a little, its accent quick. MONOMACH: the SuperWave saw. MOTHER32: the
		// saw and a little pulse. SUB 37: saw and VCO 2 a few cents up, the sub under it. MBRUTE: the saw's two shadows.
		case F_BOARD:  // (1.3) the knobs where a 303 line usually sits
			set({{S_CUTOFF, 0.35f}, {S_RESO, 0.75f}, {S_ENVAMT, 0.5f}, {S_DECAY, 0.45f}, {S_ACCENT, 0.7f}, {S_DRIVE, 0.12f},
			     {S_DRVPOS, 1.f}, {S_TONE1, 0.f}, {S_TONE2, 0.5f}, {S_KEYTRK, 0.f}, {S_ATTACK, 0.f}, {S_ADECAY, 0.4f}, {S_SUSTAIN, 0.6f},
			     {S_RELEASE, 0.08f}, {S_SUBLVL, 0.f}, {S_XOVER, 0.f}});
			break;
		case F_DEVIL:
			set({{S_CUTOFF, 0.35f}, {S_RESO, 0.75f}, {S_ENVAMT, 0.45f}, {S_DECAY, 0.55f}, {S_ACCENT, 0.7f}, {S_DRIVE, 0.2f},
			     {S_DRVPOS, 1.f}, {S_TONE1, 0.f}, {S_TONE2, 0.5f}, {S_KEYTRK, 0.f}, {S_ATTACK, 0.f}, {S_ADECAY, 0.41f}, {S_SUSTAIN, 0.6f},
			     {S_RELEASE, 0.08f}, {S_SUBLVL, 0.f}, {S_XOVER, 0.f}});
			break;
		case F_MONOMACH:
			set({{S_CUTOFF, 0.5f}, {S_RESO, 0.2f}, {S_ENVAMT, 0.45f}, {S_DECAY, 0.35f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.1f},
			     {S_TONE1, 0.4f}, {S_TONE2, 0.3f}, {S_FILTER, FT_LADDER}, {S_KEYTRK, 0.4f},
			     {S_SUSTAIN, 0.75f}, {S_RELEASE, 0.12f}, {S_SUBLVL, 0.f}, {S_XOVER, 0.f}});
			break;
		case F_MOTHER32:
			set({{S_CUTOFF, 0.42f}, {S_RESO, 0.3f}, {S_ENVAMT, 0.5f}, {S_DECAY, 0.35f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.1f},
			     {S_TONE1, 0.25f}, {S_TONE2, 0.f}, {S_KEYTRK, 0.4f},
			     {S_SUSTAIN, 0.75f}, {S_RELEASE, 0.12f}, {S_SUBLVL, 0.f}, {S_XOVER, 0.f}});
			break;
		case F_SUB37:
			set({{S_CUTOFF, 0.42f}, {S_RESO, 0.3f}, {S_ENVAMT, 0.5f}, {S_DECAY, 0.38f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.1f},
			     {S_TONE1, 0.33f}, {S_TONE2, 0.7f}, {S_KEYTRK, 0.4f},
			     {S_SUSTAIN, 0.75f}, {S_RELEASE, 0.15f}, {S_SUBLVL, 0.f}, {S_XOVER, 0.f}});
			break;
		case F_MICROBRUTE:
			set({{S_CUTOFF, 0.48f}, {S_RESO, 0.35f}, {S_ENVAMT, 0.5f}, {S_DECAY, 0.35f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.1f},
			     {S_TONE1, 0.25f}, {S_TONE2, 0.4f}, {S_KEYTRK, 0.4f},
			     {S_SUSTAIN, 0.75f}, {S_RELEASE, 0.12f}, {S_SUBLVL, 0.f}, {S_XOVER, 0.f}});
			break;
		case F_MACRO:  // (lot 2412 moteurs 2)
			set({{S_CUTOFF, 0.65f}, {S_RESO, 0.15f}, {S_ENVAMT, 0.35f}, {S_DECAY, 0.4f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.05f},
			     {S_TONE1, 0.35f}, {S_TONE2, 0.4f}, {S_FILTER, FT_LADDER}, {S_KEYTRK, 0.4f}, {S_SUSTAIN, 0.75f}, {S_RELEASE, 0.12f}, {S_SUBLVL, 0.f}, {S_XOVER, 0.f}});
			break;
		case F_MACROB:  // (lot 2412 moteurs 2)
			set({{S_CUTOFF, 0.65f}, {S_RESO, 0.15f}, {S_ENVAMT, 0.35f}, {S_DECAY, 0.4f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.05f},
			     {S_TONE1, 0.35f}, {S_TONE2, 0.5f}, {S_FILTER, FT_LADDER}, {S_KEYTRK, 0.4f}, {S_SUSTAIN, 0.75f}, {S_RELEASE, 0.12f}, {S_SUBLVL, 0.f}, {S_XOVER, 0.f}});
			break;
		case F_LOQUEL:  // (lot 2412 moteurs 2)
			set({{S_CUTOFF, 0.65f}, {S_RESO, 0.15f}, {S_ENVAMT, 0.35f}, {S_DECAY, 0.4f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.05f},
			     {S_TONE1, 0.4f}, {S_TONE2, 0.2f}, {S_FILTER, FT_LADDER}, {S_KEYTRK, 0.4f}, {S_SUSTAIN, 0.75f}, {S_RELEASE, 0.12f}, {S_SUBLVL, 0.f}, {S_XOVER, 0.f}});
			break;
		case F_MANIS:  // (lot 2412 moteurs 2)
			set({{S_CUTOFF, 0.65f}, {S_RESO, 0.15f}, {S_ENVAMT, 0.35f}, {S_DECAY, 0.4f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.05f},
			     {S_TONE1, 0.2f}, {S_TONE2, 0.2f}, {S_FILTER, FT_LADDER}, {S_KEYTRK, 0.4f}, {S_SUSTAIN, 0.75f}, {S_RELEASE, 0.12f}, {S_SUBLVL, 0.f}, {S_XOVER, 0.f}});
			break;
		case F_CURSUS:  // (lot 2412 moteurs 2)
			set({{S_CUTOFF, 0.65f}, {S_RESO, 0.15f}, {S_ENVAMT, 0.35f}, {S_DECAY, 0.4f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.05f},
			     {S_TONE1, 0.15f}, {S_TONE2, 0.4f}, {S_FILTER, FT_LADDER}, {S_KEYTRK, 0.4f}, {S_SUSTAIN, 0.75f}, {S_RELEASE, 0.12f}, {S_SUBLVL, 0.f}, {S_XOVER, 0.f}});
			break;
		case F_HERTZ:  // (lot 2412 moteurs 2)
			set({{S_CUTOFF, 0.65f}, {S_RESO, 0.15f}, {S_ENVAMT, 0.35f}, {S_DECAY, 0.4f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.05f},
			     {S_TONE1, 0.3f}, {S_TONE2, 0.3f}, {S_FILTER, FT_LADDER}, {S_KEYTRK, 0.4f}, {S_SUSTAIN, 0.75f}, {S_RELEASE, 0.12f}, {S_SUBLVL, 0.f}, {S_XOVER, 0.f}});
			break;
		case F_PISTON:  // (lot 2412 moteurs 2)
			set({{S_CUTOFF, 0.65f}, {S_RESO, 0.15f}, {S_ENVAMT, 0.35f}, {S_DECAY, 0.4f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.05f},
			     {S_TONE1, 0.4f}, {S_TONE2, 0.2f}, {S_FILTER, FT_LADDER}, {S_KEYTRK, 0.4f}, {S_SUSTAIN, 0.75f}, {S_RELEASE, 0.12f}, {S_SUBLVL, 0.f}, {S_XOVER, 0.f}});
			break;
		case F_SHIFTER:  // (lot 2412 moteurs 2)
			set({{S_CUTOFF, 0.65f}, {S_RESO, 0.15f}, {S_ENVAMT, 0.35f}, {S_DECAY, 0.4f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.05f},
			     {S_TONE1, 0.3f}, {S_TONE2, 0.3f}, {S_FILTER, FT_LADDER}, {S_KEYTRK, 0.4f}, {S_SUSTAIN, 0.75f}, {S_RELEASE, 0.12f}, {S_SUBLVL, 0.f}, {S_XOVER, 0.f}});
			break;
		case F_CLUSTER:  // (lot 2412 moteurs 3)
			set({{S_CUTOFF, 0.75f}, {S_RESO, 0.1f}, {S_ENVAMT, 0.3f}, {S_DECAY, 0.4f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.05f},
			     {S_TONE1, 0.4f}, {S_TONE2, 0.25f}, {S_FILTER, FT_LADDER}, {S_KEYTRK, 0.4f}, {S_SUSTAIN, 0.75f}, {S_RELEASE, 0.12f}, {S_SUBLVL, 0.f}, {S_XOVER, 0.f}});
			break;
		case F_BLIPPOO:  // (lot 2512, circuits)
			set({{S_CUTOFF, 0.8f}, {S_RESO, 0.05f}, {S_ENVAMT, 0.15f}, {S_DECAY, 0.4f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.05f},
			     {S_TONE1, 0.45f}, {S_TONE2, 0.4f}, {S_FILTER, FT_LADDER}, {S_KEYTRK, 0.4f}, {S_SUSTAIN, 0.75f}, {S_RELEASE, 0.12f}, {S_SUBLVL, 0.f}, {S_XOVER, 0.f}});
			break;
		case F_PUNK:  // (lot 2512, circuits)
			set({{S_CUTOFF, 0.65f}, {S_RESO, 0.15f}, {S_ENVAMT, 0.35f}, {S_DECAY, 0.4f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.05f},
			     {S_TONE1, 0.65f}, {S_TONE2, 0.f}, {S_FILTER, FT_LADDER}, {S_KEYTRK, 0.4f}, {S_SUSTAIN, 0.75f}, {S_RELEASE, 0.12f}, {S_SUBLVL, 0.f}, {S_XOVER, 0.f}});
			break;
		case F_SPELL:  // (lot 2512, circuits)
			set({{S_CUTOFF, 0.95f}, {S_RESO, 0.05f}, {S_ENVAMT, 0.15f}, {S_DECAY, 0.4f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.05f},
			     {S_TONE1, 0.5f}, {S_TONE2, 0.f}, {S_FILTER, FT_LADDER}, {S_KEYTRK, 0.4f}, {S_SUSTAIN, 1.f}, {S_RELEASE, 0.12f}, {S_SUBLVL, 0.f}, {S_XOVER, 0.f}});
			break;
		case F_MOUTH:  // (lot 2512, circuits)
			set({{S_CUTOFF, 0.95f}, {S_RESO, 0.05f}, {S_ENVAMT, 0.15f}, {S_DECAY, 0.4f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.05f},
			     {S_TONE1, 0.5f}, {S_TONE2, 0.5f}, {S_FILTER, FT_LADDER}, {S_KEYTRK, 0.4f}, {S_SUSTAIN, 1.f}, {S_RELEASE, 0.12f}, {S_SUBLVL, 0.f}, {S_XOVER, 0.f}});
			break;
		case F_TRAVELER:  // (2026-12-25, moteurs 4) CHORUS I between the two filters
			set({{S_CUTOFF, 0.5f}, {S_RESO, 0.6f}, {S_ENVAMT, 0.4f}, {S_DECAY, 0.4f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.05f},
			     {S_TONE1, 0.75f}, {S_TONE2, 0.3f}, {S_KEYTRK, 0.4f}, {S_SUSTAIN, 0.75f}, {S_RELEASE, 0.12f}, {S_SUBLVL, 0.f}, {S_XOVER, 0.f}});
			break;
		case F_CS30:  // (2026-12-25, moteurs 4) one filter opens on the first oscillator while the other closes on the second
			set({{S_CUTOFF, 0.42f}, {S_RESO, 0.7f}, {S_ENVAMT, 0.45f}, {S_DECAY, 0.45f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.05f},
			     {S_TONE1, 0.2f}, {S_TONE2, 0.8f}, {S_KEYTRK, 0.4f}, {S_SUSTAIN, 0.75f}, {S_RELEASE, 0.15f}, {S_SUBLVL, 0.f}, {S_XOVER, 0.f}});
			break;
		case F_BUZZER:  // (2026-12-25, moteurs 5)
			set({{S_CUTOFF, 0.7f}, {S_RESO, 0.1f}, {S_ENVAMT, 0.25f}, {S_DECAY, 0.4f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.05f},
			     {S_TONE1, 0.9f}, {S_TONE2, 0.f}, {S_KEYTRK, 0.4f}, {S_SUSTAIN, 0.75f}, {S_RELEASE, 0.12f}, {S_SUBLVL, 0.4f}, {S_XOVER, 0.35f}, {S_BODYLVL, 1.f}});
			break;
		case F_FMDAC:  // (2026-12-25, moteurs 5)
			set({{S_CUTOFF, 0.75f}, {S_RESO, 0.05f}, {S_ENVAMT, 0.2f}, {S_DECAY, 0.4f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.05f},
			     {S_TONE1, 0.55f}, {S_TONE2, 0.65f}, {S_KEYTRK, 0.4f}, {S_SUSTAIN, 0.75f}, {S_RELEASE, 0.12f}, {S_SUBLVL, 0.4f}, {S_XOVER, 0.35f}, {S_BODYLVL, 1.f}});
			break;
		case F_RASP:  // (2026-12-25, moteurs 5)
			set({{S_CUTOFF, 0.65f}, {S_RESO, 0.15f}, {S_ENVAMT, 0.3f}, {S_DECAY, 0.4f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.05f},
			     {S_TONE1, 0.25f}, {S_TONE2, 0.35f}, {S_KEYTRK, 0.4f}, {S_SUSTAIN, 0.75f}, {S_RELEASE, 0.12f}, {S_SUBLVL, 0.4f}, {S_XOVER, 0.35f}, {S_BODYLVL, 1.f}});
			break;
		case F_CHAIN:  // (2026-12-25, moteurs 5)
			set({{S_CUTOFF, 0.65f}, {S_RESO, 0.1f}, {S_ENVAMT, 0.3f}, {S_DECAY, 0.4f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.05f},
			     {S_TONE1, 0.35f}, {S_TONE2, 0.6f}, {S_KEYTRK, 0.4f}, {S_SUSTAIN, 0.75f}, {S_RELEASE, 0.12f}, {S_SUBLVL, 0.4f}, {S_XOVER, 0.35f}, {S_BODYLVL, 1.f}});
			break;
		case F_ONEBIT:  // (2026-12-25, moteurs 5)
			set({{S_CUTOFF, 0.75f}, {S_RESO, 0.05f}, {S_ENVAMT, 0.2f}, {S_DECAY, 0.4f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.05f},
			     {S_TONE1, 0.5f}, {S_TONE2, 0.2f}, {S_KEYTRK, 0.4f}, {S_SUSTAIN, 0.75f}, {S_RELEASE, 0.12f}, {S_SUBLVL, 0.4f}, {S_XOVER, 0.35f}, {S_BODYLVL, 1.f}});
			break;
		case F_GENDY:  // (2026-12-25, moteurs 5)
			set({{S_CUTOFF, 0.65f}, {S_RESO, 0.15f}, {S_ENVAMT, 0.3f}, {S_DECAY, 0.45f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.05f},
			     {S_TONE1, 0.55f}, {S_TONE2, 0.3f}, {S_KEYTRK, 0.4f}, {S_SUSTAIN, 0.75f}, {S_RELEASE, 0.12f}, {S_SUBLVL, 0.4f}, {S_XOVER, 0.35f}, {S_BODYLVL, 1.f}});
			break;
		default:  // ROLLING
			set({{S_CUTOFF, 0.3f}, {S_RESO, 0.45f}, {S_ENVAMT, 0.55f}, {S_DECAY, 0.22f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.2f},
			     {S_SUBLVL, 0.65f}, {S_TONE1, 0.45f}, {S_TONE2, 0.65f}, {S_FILTER, FT_MS20}, {S_SNAP, 0.25f},
			     {S_ADECAY, 0.3f}, {S_SUSTAIN, 0.5f}, {S_RELEASE, 0.05f}, {S_XOVER, 0.45f}, {S_KEYTRK, 0.4f}});
			break;
	}
}
/// (lot 24) What the opening sound of a family needs to come within 6 dB of the others (measured on one
/// note, K-weighted, LOT2012 analyse_2812/rapports/niveaux_spore.txt), dB: its Level, then its Body Lvl
/// for what the Level cannot give. The hand's alone (openSound): GEN and the factory sounds have their own.
inline float openDb(int family) {
	switch (family) {
		case F_FM: return -9.f;
		case F_WAVETABLE: return -6.f;
		case F_SINE: return -5.5f;
		case F_SUB808: case F_WEST: return -4.f;
		case F_BASIC: return -3.f;
		case F_DUB: case F_HERTZ: return -2.f;
		case F_CZ: case F_POLIVOKS: case F_TRAVELER: return -1.f;
		case F_PLUCKED: return 6.f;
		case F_BASSGTR: return 4.f;
		case F_DEVIL: return 3.f;
		case F_TRAUTO: return 1.5f;
		default: return 0.f;
	}
}
/// The same for a family turned by the hand on a new sound, before anything is heard (its other controls are
/// those of the sound there, not the family's own): measured there, one note.
inline float handDb(int family) {
	switch (family) {
		case F_SQUARE: return -12.f;
		case F_PROONE: case F_KOBOL: return -10.7f;
		case F_FM: return -9.f;
		case F_WAVETABLE: return -6.5f;
		case F_ODYSSEY: return -5.6f;
		case F_BOARD: return -4.9f;
		case F_XMOD: case F_WASP: case F_HERTZ: case F_ROLLING: case F_SUB808: return -4.2f;
		case F_BASIC: return -3.8f;
		case F_SHIFTER: case F_MACRO: case F_MS20: case F_ARP2600: return -3.f;
		case F_SAW: case F_DUB: case F_CS30: case F_MACROB: case F_ACID: return -2.3f;
		case F_SINE: case F_WEST: return -2.f;
		case F_DEVIL: return 0.8f;
		case F_SEM: case F_MOTHER32: case F_CHAOS: return 2.4f;
		case F_FMHOT: case F_BUZZER: return 3.f;
		case F_PLUCKED: case F_BASSGTR: case F_RING: case F_GENDY: case F_BASIMILUS: case F_SYNTHI: case F_ONDES: return 3.9f;
		case F_TRAUTO: return 3.6f;
		default: return 0.f;
	}
}
inline void openLevel(int family, float* s, bool hand = false) {
	const float db = hand ? handDb(family) : openDb(family);
	if (db == 0.f)
		return;
	const float g = std::pow(10.f, db / 20.f), was = s[S_LEVEL];
	s[S_LEVEL] = std::min(1.f, was * g);
	s[S_BODYLVL] = std::min(1.f, s[S_BODYLVL] * g * was / std::max(s[S_LEVEL], 1e-3f));
}
/// (mot5 son) A family as the hand opens it: familySound(), which GEN draws round (its seeds keep
/// their sound), but for three that opened on the sound of another (tests/son, dB between the
/// spectra, their time and their level): MOTH32 0.8 from ONDE, now on its pulse 1.8 from the nearest;
/// SUB 37 1.0 from SUBHRM, now on its square 2.4; CS-30 1.4 from BASIC, now on its squares 3.0.
inline void openSound(int family, float* s) {
	familySound(family, s);
	switch (family) {
		case F_MOTHER32: s[S_TONE1] = 1.f; s[S_CUTOFF] = 0.55f; s[S_RESO] = 0.5f; s[S_DECAY] = 0.5f; break;
		case F_SUB37: s[S_TONE1] = 0.66f; s[S_CUTOFF] = 0.55f; break;
		case F_CS30: s[S_TONE1] = 0.5f; s[S_CUTOFF] = 0.55f; break;
		case F_FM: s[S_TONE2] = 0.75f; s[S_FSUSTAIN] = 0.7f; break;  // (lot 24) its Index died in 50 ms: a SINE
		case F_DUB: s[S_RELEASE] = 0.08f; break;  // (lot 24) TAURUS still rang at -18 dB 2.7 s after the note
		default: break;
	}
	openLevel(family, s);  // (lot 24)
}

struct FactoryPatch {
	char name[9];
	const char* style;
	float bpm;   // what it is meant for (the renders play it at this tempo)
	int line;    // its pattern
	float v[kParamCount];
	// (r1, S2) Its LAYER (Son::layer, LayerMode): a sound loaded takes it, its
	// SUB+ at the defaults (they no longer stay from the sound of before).
	uint8_t layer = 0;
	int genStyle = -1;  // (v2-spore) the GEN style it belongs to (-1: by its line)
};

struct Factory {
	static constexpr int kMax = 80;  // (2026-11-13, ultime v2_a) 64 -> 72: page 9 DRUM BASS; (SONS4) 80: BASS GTR, NEURO (SONS3) at the merge
	FactoryPatch p[kMax];
	int count = 0;
};

/// The pages of Browse, eight patches each, in the order of the table below.
/// (2026-11-13, ultime v2_a) page 9 DRUM BASS (the Basimilus), after the
/// others: the index of every patch of before stays.
// (v2-spore) SPORE's three pages of leads.
constexpr int kFactoryPages = 3;
constexpr const char* kFactoryPageNames[kFactoryPages] = {"PSY", "TEKNO / HARD", "CHILL"};

inline int lineIndex(const char* name) {
	for (int i = 0; i < kLineCount; i++)
		if (!std::strcmp(kLines[i].name, name))
			return i;
	return 0;
}

/// The factory, seven pages of eight (2026-11-02: re-voiced from the renders;
/// the patches of before were nearly all sub: their body under 2 % of the
/// energy above 300 Hz, dull on anything but a sub-woofer). A sound of
/// character now keeps a sub under it (Sub Lvl about 0.5) and a body that
/// speaks in the mids (Body Lvl up, the filter opened, drive where the style
/// has it); a SUB patch stays round, with just enough harmonics (drive, click)
/// to be heard on small speakers. B is A's variation along the strip.
inline const Factory& factory() {
	static const Factory table = [] {
		Factory f;
		using V = std::initializer_list<std::pair<int, float>>;
		auto add = [&f](const char* name, const char* style, float bpm, const char* line, int famA, V a, int famB, V b, V machine) {
			FactoryPatch& p = f.p[f.count++];
			std::snprintf(p.name, sizeof(p.name), "%s", name);
			p.style = style;
			p.bpm = bpm;
			p.line = lineIndex(line);
			defaults(p.v);
			familySound(famA, p.v);
			familySound(famB, p.v + kSoundParams);
			for (const auto& x : a)
				p.v[soundId(0, x.first)] = x.second;
			for (const auto& x : b)
				p.v[soundId(1, x.first)] = x.second;
			for (const auto& x : machine)
				p.v[x.first] = x.second;
			p.v[M_MORPH] = 0.f;
		};

		// (v2-spore) SPORE's factory: three pages of leads, each sound a source,
		// its cry and its dirt (the bass patches are RACINE's). Levels: by the
		// renders (tools/render_spore.cpp), the trims below.
		using C = std::initializer_list<std::pair<int, float>>;
		auto lead = [&](const char* name, const char* style, float bpm, const char* line, int gs, int famA, C a, int famB, C b, C machine) {
			add(name, style, bpm, line, famA, a, famB, b, machine);
			FactoryPatch& p = f.p[f.count - 1];
			p.genStyle = gs;
			for (int snd = 0; snd < 2; snd++) {  // a lead: no SUB unless the patch asks for it
				bool sub = false;
				for (const auto& x : (snd ? b : a))
					sub = sub || x.first == S_SUBLVL;
				if (!sub) {
					p.v[soundId(snd, S_SUBLVL)] = 0.f;
					p.v[soundId(snd, S_XOVER)] = 0.f;
				}
			}
		};
		constexpr float kFuzz = core::drive::DT_FUZZ, kStack = core::drive::DT_STACK, kHard = core::drive::DT_HARD,
		                kDigi = core::drive::DT_DIGITAL, kTube = core::drive::DT_TUBE, kRect = core::drive::DT_RECT, kFold = core::drive::DT_FOLD;
		// --- page 1: PSY -----------------------------------------------------------------------
		lead("DarkCry", "dark psy: FM pushed into noise, the vowels screaming", 148.f, "Roll16", GS_L_DARKPSY,
		     F_FMHOT, {{S_TONE1, 0.55f}, {S_TONE2, 0.5f}, {S_CUTOFF, 0.62f}, {S_RESO, 0.4f}, {S_DECAY, 0.3f}, {S_CRY, CRY_FORMANT}, {S_SCREAM, 0.55f},
		               {S_DIRT, 0.35f}, {S_DIRTTYPE, kFuzz}, {S_LEVEL, 0.7f}},
		     F_FMHOT, {{S_TONE1, 0.85f}, {S_TONE2, 0.7f}, {S_CUTOFF, 0.7f}, {S_CRY, CRY_FORMANT}, {S_SCREAM, 0.8f}, {S_FEEDBACK, 0.3f},
		               {S_DIRT, 0.55f}, {S_DIRTTYPE, kStack}, {S_LEVEL, 0.65f}},
		     {{M_SPACE, 0.25f}, {M_CRYRATE, 6.f}, {M_ECHOSEND, 0.2f}});
		// (lot 0812B couleur, B5) HiTekZap, Forest, Tribe, Hardtek and Hoover brighter on
		// their A (the ENERGY 0 side): Reso, Key Trk, Tone 2, Dirt, Scream, Env Amt up
		// (the B as before). Centroid 373/477/320/425/519 Hz -> 441/748/415/554/583,
		// over 4 kHz x 1.3 to x 11; the level within 0.1 LU (Tribe retrimmed -1.6 dB).
		lead("HiTekZap", "hi-tech: the Wasp's CMOS, a larsen on the harmonic", 185.f, "Gallop", GS_L_HITECH,
		     F_CMOS, {{S_TONE1, 0.3f}, {S_TONE2, 0.7f}, {S_CUTOFF, 0.55f}, {S_RESO, 0.7f}, {S_ENVAMT, 0.6f}, {S_DECAY, 0.18f}, {S_SUSTAIN, 0.3f}, {S_KEYTRK, 0.9f},
		              {S_CRY, CRY_LARSEN}, {S_SCREAM, 0.3f}, {S_DIRT, 0.5f}, {S_DIRTTYPE, kHard}, {S_LEVEL, 0.7f}},
		     F_CMOS, {{S_TONE1, 0.6f}, {S_TONE2, 1.f}, {S_CUTOFF, 0.75f}, {S_RESO, 0.6f}, {S_DECAY, 0.15f}, {S_SUSTAIN, 0.2f}, {S_CRY, CRY_LARSEN},
		              {S_SCREAM, 0.6f}, {S_DIRT, 0.5f}, {S_DIRTTYPE, kDigi}, {S_LEVEL, 0.65f}},
		     {{M_SPACE, 0.15f}, {M_CRYRATE, 5.f}, {M_ECHOSEND, 0.25f}, {M_ECHOTIME, 0.3f}});
		lead("GoaRise", "goa: the Virus stack, the siren on the eighths", 142.f, "Acid 2", GS_L_GOA,
		     F_HYPER, {{S_TONE1, 0.45f}, {S_TONE2, 0.45f}, {S_CUTOFF, 0.6f}, {S_RESO, 0.3f}, {S_CRY, CRY_SIREN}, {S_SCREAM, 0.15f},
		               {S_DIRT, 0.15f}, {S_DIRTTYPE, kTube}, {S_LEVEL, 0.7f}},
		     F_HYPER, {{S_TONE1, 0.8f}, {S_TONE2, 0.7f}, {S_CUTOFF, 0.8f}, {S_RESO, 0.35f}, {S_OCTAVE, 3.f}, {S_CRY, CRY_SIREN}, {S_SCREAM, 0.5f},
		               {S_DIRT, 0.3f}, {S_DIRTTYPE, kHard}, {S_LEVEL, 0.6f}},
		     {{M_SPACE, 0.3f}, {M_CRYRATE, 3.f}, {M_ECHOSEND, 0.3f}});
		lead("FullOn", "full-on: the Super Saw, bright, the vowel on the strip", 145.f, "Roll16", GS_L_FULLON,
		     F_SUPERSAW, {{S_TONE1, 0.55f}, {S_TONE2, 0.2f}, {S_CUTOFF, 0.65f}, {S_RESO, 0.25f}, {S_ENVAMT, 0.4f}, {S_DECAY, 0.25f},
		                  {S_CRY, CRY_FORMANT}, {S_SCREAM, 0.2f}, {S_DIRT, 0.2f}, {S_DIRTTYPE, kHard}, {S_LEVEL, 0.7f}},
		     F_SUPERSAW, {{S_TONE1, 0.8f}, {S_TONE2, 0.5f}, {S_CUTOFF, 0.85f}, {S_RESO, 0.3f}, {S_CRY, CRY_FORMANT}, {S_SCREAM, 0.6f},
		                  {S_DIRT, 0.35f}, {S_DIRTTYPE, kStack}, {S_LEVEL, 0.65f}},
		     {{M_SPACE, 0.2f}, {M_CRYRATE, 5.f}, {M_ECHOSEND, 0.25f}});
		lead("Forest", "forest: the Synthi's cross-modulation, metal ringing", 150.f, "Acid 3", GS_L_FOREST,
		     F_SYNTHI, {{S_TONE1, 0.45f}, {S_TONE2, 0.65f}, {S_CUTOFF, 0.55f}, {S_RESO, 0.45f}, {S_ENVAMT, 0.5f}, {S_DECAY, 0.25f},
		                {S_CRY, CRY_METAL}, {S_SCREAM, 0.3f}, {S_DIRT, 0.45f}, {S_DIRTTYPE, kFold}, {S_LEVEL, 0.7f}},
		     F_SYNTHI, {{S_TONE1, 0.8f}, {S_TONE2, 0.6f}, {S_CUTOFF, 0.7f}, {S_RESO, 0.5f}, {S_CRY, CRY_FORMANT}, {S_SCREAM, 0.6f},
		                {S_METAL, 0.3f}, {S_DIRT, 0.45f}, {S_DIRTTYPE, kFuzz}, {S_LEVEL, 0.65f}},
		     {{M_SPACE, 0.3f}, {M_CRYRATE, 6.f}, {M_ECHOSEND, 0.3f}, {M_ECHOTIME, 0.35f}});
		lead("PsyScrch", "psy acid: the 303 voice up there, the larsen on top", 145.f, "Acid 1", GS_L_ACIDSCREAM,
		     F_ACID, {{S_CUTOFF, 0.35f}, {S_RESO, 0.8f}, {S_ENVAMT, 0.7f}, {S_DECAY, 0.3f}, {S_CRY, CRY_LARSEN}, {S_SCREAM, 0.35f},
		              {S_DIRT, 0.35f}, {S_DIRTTYPE, kRect}, {S_LEVEL, 0.75f}},
		     F_ACID, {{S_CUTOFF, 0.5f}, {S_RESO, 0.9f}, {S_ENVAMT, 0.85f}, {S_DECAY, 0.4f}, {S_TONE1, 1.f}, {S_CRY, CRY_LARSEN},
		              {S_SCREAM, 0.7f}, {S_FEEDBACK, 0.2f}, {S_DIRT, 0.6f}, {S_DIRTTYPE, kFuzz}, {S_LEVEL, 0.7f}},
		     {{M_SPACE, 0.15f}, {M_CRYRATE, 5.f}, {M_ECHOSEND, 0.25f}});
		lead("Squelch", "psy: the 2600's ring and sample & hold, burbling", 146.f, "Electro", GS_L_FOREST,
		     F_RING, {{S_TONE1, 0.4f}, {S_TONE2, 0.35f}, {S_CUTOFF, 0.5f}, {S_RESO, 0.55f}, {S_ENVAMT, 0.6f}, {S_DECAY, 0.22f},
		              {S_CRY, CRY_FORMANT}, {S_SCREAM, 0.3f}, {S_DIRT, 0.25f}, {S_DIRTTYPE, kHard}, {S_LEVEL, 0.7f}},
		     F_RING, {{S_TONE1, 0.7f}, {S_TONE2, 0.7f}, {S_CUTOFF, 0.65f}, {S_RESO, 0.6f}, {S_CRY, CRY_METAL}, {S_SCREAM, 0.5f},
		              {S_DIRT, 0.4f}, {S_DIRTTYPE, kFold}, {S_LEVEL, 0.65f}},
		     {{M_SPACE, 0.2f}, {M_CRYRATE, 4.f}, {M_ECHOSEND, 0.2f}});
		lead("Trauto", "the Trautonium: subharmonics, sour and nasal", 138.f, "Walking", GS_L_DARKPSY,
		     F_TRAUTO, {{S_TONE1, 0.17f}, {S_TONE2, 0.45f}, {S_CUTOFF, 0.7f}, {S_RESO, 0.2f}, {S_GLIDE, 0.15f}, {S_CRY, CRY_FORMANT},
		                {S_SCREAM, 0.25f}, {S_DIRT, 0.2f}, {S_DIRTTYPE, kTube}, {S_LEVEL, 0.7f}},
		     F_TRAUTO, {{S_TONE1, 0.5f}, {S_TONE2, 0.8f}, {S_CUTOFF, 0.85f}, {S_RESO, 0.3f}, {S_CRY, CRY_DIVE}, {S_SCREAM, 0.3f},
		                {S_DIRT, 0.4f}, {S_DIRTTYPE, kFuzz}, {S_LEVEL, 0.65f}},
		     {{M_SPACE, 0.3f}, {M_CRYRATE, 3.f}, {M_ECHOSEND, 0.2f}});
		// --- page 2: TEKNO / HARD -----------------------------------------------------------------
		lead("TeknoAcd", "tekno: the acid riff, the larsen and the stack", 170.f, "Acid 1", GS_L_TEKNO,
		     F_ACID, {{S_CUTOFF, 0.3f}, {S_RESO, 0.85f}, {S_ENVAMT, 0.75f}, {S_DECAY, 0.35f}, {S_CRY, CRY_LARSEN}, {S_SCREAM, 0.45f},
		              {S_FEEDBACK, 0.15f}, {S_DIRT, 0.5f}, {S_DIRTTYPE, kStack}, {S_LEVEL, 0.75f}},
		     F_CMOS, {{S_CUTOFF, 0.45f}, {S_RESO, 0.7f}, {S_ENVAMT, 0.7f}, {S_DECAY, 0.25f}, {S_CRY, CRY_LARSEN}, {S_SCREAM, 0.7f},
		              {S_DIRT, 0.65f}, {S_DIRTTYPE, kRect}, {S_LEVEL, 0.65f}},
		     {{M_SPACE, 0.12f}, {M_CRYRATE, 3.f}, {M_ECHOSEND, 0.15f}});
		lead("Tribe", "tribe: the Wasp struck on its metal, the 3-3-2", 165.f, "Electro", GS_L_TRIBE,
		     F_CMOS, {{S_TONE1, 0.15f}, {S_TONE2, 0.6f}, {S_CUTOFF, 0.5f}, {S_RESO, 0.6f}, {S_ENVAMT, 0.6f}, {S_DECAY, 0.2f}, {S_SUSTAIN, 0.4f}, {S_KEYTRK, 0.9f},
		              {S_CRY, CRY_METAL}, {S_SCREAM, 0.35f}, {S_DIRT, 0.65f}, {S_DIRTTYPE, kStack}, {S_LEVEL, 0.7f}},
		     F_CMOS, {{S_TONE1, 0.4f}, {S_TONE2, 0.8f}, {S_CUTOFF, 0.65f}, {S_RESO, 0.55f}, {S_CRY, CRY_LARSEN}, {S_SCREAM, 0.5f},
		              {S_METAL, 0.3f}, {S_DIRT, 0.6f}, {S_DIRTTYPE, kHard}, {S_LEVEL, 0.65f}},
		     {{M_SPACE, 0.15f}, {M_CRYRATE, 3.f}, {M_ECHOSEND, 0.2f}});
		lead("Hardtek", "hardtek: the CMOS pushed through the stack", 175.f, "Roll16", GS_L_HARDTEK,
		     F_CMOS, {{S_TONE1, 0.25f}, {S_TONE2, 0.6f}, {S_CUTOFF, 0.5f}, {S_RESO, 0.6f}, {S_ENVAMT, 0.55f}, {S_DECAY, 0.2f}, {S_CRY, CRY_LARSEN},
		              {S_SCREAM, 0.7f}, {S_FEEDBACK, 0.2f}, {S_DIRT, 0.75f}, {S_DIRTTYPE, kStack}, {S_LEVEL, 0.7f}},
		     F_FMHOT, {{S_TONE1, 0.7f}, {S_TONE2, 0.6f}, {S_CUTOFF, 0.65f}, {S_CRY, CRY_SIREN}, {S_SCREAM, 0.5f}, {S_DIRT, 0.7f},
		               {S_DIRTTYPE, kRect}, {S_LEVEL, 0.65f}},
		     {{M_SPACE, 0.1f}, {M_CRYRATE, 5.f}, {M_ECHOSEND, 0.15f}});
		lead("Hoover", "hardcore: the stack of saws, the dive, hard", 180.f, "OffBeat", GS_L_HARDCORE,
		     F_HYPER, {{S_TONE1, 0.75f}, {S_TONE2, 0.55f}, {S_CUTOFF, 0.75f}, {S_RESO, 0.2f}, {S_ATTACK, 0.05f}, {S_ENVAMT, 0.8f}, {S_KEYTRK, 0.9f}, {S_CRY, CRY_DIVE},
		               {S_SCREAM, 0.25f}, {S_DIRT, 0.7f}, {S_DIRTTYPE, kHard}, {S_LEVEL, 0.7f}, {S_GLIDE, 0.25f}},
		     F_HYPER, {{S_TONE1, 1.f}, {S_TONE2, 0.75f}, {S_CUTOFF, 0.8f}, {S_RESO, 0.3f}, {S_CRY, CRY_SIREN}, {S_SCREAM, 0.6f},
		               {S_DIVE, 0.2f}, {S_DIRT, 0.7f}, {S_DIRTTYPE, kStack}, {S_LEVEL, 0.65f}},
		     {{M_SPACE, 0.2f}, {M_CRYRATE, 2.f}, {M_ECHOSEND, 0.15f}});
		lead("Siren", "the siren on the beat: a square that climbs", 150.f, "HeldSub", GS_L_HARDCORE,
		     F_SQUARE, {{S_TONE1, 0.3f}, {S_TONE2, 0.f}, {S_CUTOFF, 0.7f}, {S_RESO, 0.3f}, {S_SUSTAIN, 1.f}, {S_CRY, CRY_SIREN},
		                {S_SCREAM, 0.7f}, {S_DIRT, 0.4f}, {S_DIRTTYPE, kHard}, {S_LEVEL, 0.65f}},
		     F_SAW, {{S_CUTOFF, 0.8f}, {S_RESO, 0.4f}, {S_SUSTAIN, 1.f}, {S_CRY, CRY_SIREN}, {S_SCREAM, 1.f}, {S_FEEDBACK, 0.25f},
		             {S_DIRT, 0.55f}, {S_DIRTTYPE, kStack}, {S_LEVEL, 0.6f}},
		     {{M_SPACE, 0.25f}, {M_CRYRATE, 2.f}, {M_ECHOSEND, 0.2f}});
		lead("HardTech", "hard techno: the FM hot, short, through the digital clip", 150.f, "Rumble", GS_L_HARDTECHNO,
		     F_FMHOT, {{S_TONE1, 0.6f}, {S_TONE2, 0.55f}, {S_CUTOFF, 0.55f}, {S_RESO, 0.35f}, {S_DECAY, 0.15f}, {S_SUSTAIN, 0.2f},
		               {S_CRY, CRY_LARSEN}, {S_SCREAM, 0.35f}, {S_DIRT, 0.55f}, {S_DIRTTYPE, kDigi}, {S_LEVEL, 0.7f}},
		     F_FMHOT, {{S_TONE1, 0.9f}, {S_TONE2, 0.8f}, {S_CUTOFF, 0.7f}, {S_DECAY, 0.2f}, {S_SUSTAIN, 0.3f}, {S_CRY, CRY_DIVE},
		               {S_SCREAM, 0.3f}, {S_METAL, 0.2f}, {S_DIRT, 0.7f}, {S_DIRTTYPE, kHard}, {S_LEVEL, 0.65f}},
		     {{M_SPACE, 0.15f}, {M_CRYRATE, 3.f}, {M_ECHOSEND, 0.1f}, {M_CRUSH, 0.1f}});
		lead("Indus", "industrial: the ring modulator on metal, crushed", 128.f, "Minimal", GS_L_INDUS,
		     F_RING, {{S_TONE1, 0.65f}, {S_TONE2, 0.15f}, {S_CUTOFF, 0.55f}, {S_RESO, 0.4f}, {S_DECAY, 0.3f}, {S_SUSTAIN, 0.3f},
		              {S_CRY, CRY_METAL}, {S_SCREAM, 0.5f}, {S_DIRT, 0.5f}, {S_DIRTTYPE, kDigi}, {S_LEVEL, 0.7f}},
		     F_SYNTHI, {{S_TONE1, 0.7f}, {S_TONE2, 0.7f}, {S_CUTOFF, 0.6f}, {S_RESO, 0.4f}, {S_CRY, CRY_METAL}, {S_SCREAM, 0.8f},
		                {S_DIRT, 0.7f}, {S_DIRTTYPE, kFold}, {S_LEVEL, 0.65f}},
		     {{M_SPACE, 0.35f}, {M_CRYRATE, 4.f}, {M_ECHOSEND, 0.2f}, {M_CRUSH, 0.25f}});
		lead("Larsen", "the larsen held: a saw in front of its speaker", 140.f, "HeldSub", GS_L_HARDTECHNO,
		     F_SAW, {{S_TONE1, 0.2f}, {S_TONE2, 0.3f}, {S_CUTOFF, 0.6f}, {S_RESO, 0.3f}, {S_SUSTAIN, 0.9f}, {S_CRY, CRY_LARSEN},
		             {S_SCREAM, 0.6f}, {S_FEEDBACK, 0.3f}, {S_DIRT, 0.4f}, {S_DIRTTYPE, kFuzz}, {S_LEVEL, 0.6f}},
		     F_SAW, {{S_TONE1, 0.5f}, {S_TONE2, 0.6f}, {S_CUTOFF, 0.75f}, {S_RESO, 0.35f}, {S_SUSTAIN, 0.9f}, {S_CRY, CRY_LARSEN},
		             {S_SCREAM, 0.9f}, {S_FEEDBACK, 0.5f}, {S_DIRT, 0.6f}, {S_DIRTTYPE, kStack}, {S_LEVEL, 0.55f}},
		     {{M_SPACE, 0.3f}, {M_CRYRATE, 3.f}, {M_ECHOSEND, 0.25f}});
		// --- page 3: CHILL ---------------------------------------------------------------------
		lead("AmbCry", "ambient: the Ondes Martenot, the vowel and the space", 90.f, "HeldSub", GS_L_AMBCRY,
		     F_ONDES, {{S_TONE1, 0.25f}, {S_TONE2, 0.6f}, {S_CUTOFF, 0.8f}, {S_ATTACK, 0.25f}, {S_RELEASE, 0.5f}, {S_GLIDE, 0.35f},
		               {S_CRY, CRY_FORMANT}, {S_SCREAM, 0.3f}, {S_DIRT, 0.05f}, {S_DIRTTYPE, kTube}, {S_LEVEL, 0.75f}},
		     F_ONDES, {{S_TONE1, 0.85f}, {S_TONE2, 0.7f}, {S_CUTOFF, 0.85f}, {S_ATTACK, 0.2f}, {S_RELEASE, 0.5f}, {S_CRY, CRY_METAL},
		               {S_SCREAM, 0.3f}, {S_DIRT, 0.1f}, {S_DIRTTYPE, kTube}, {S_LEVEL, 0.7f}},
		     {{M_SPACE, 0.7f}, {M_CRYRATE, 0.f}, {M_ECHOSEND, 0.35f}, {M_ECHOTIME, 0.7f}});
		lead("Ondes", "the Ondes: the ribbon's vibrato, the palme ringing", 100.f, "Walking", GS_L_PSYCHILL,
		     F_ONDES, {{S_TONE1, 0.05f}, {S_TONE2, 0.7f}, {S_CUTOFF, 0.9f}, {S_ATTACK, 0.08f}, {S_GLIDE, 0.3f}, {S_CRY, CRY_NONE},
		               {S_LEVEL, 0.75f}},
		     F_ONDES, {{S_TONE1, 0.55f}, {S_TONE2, 0.8f}, {S_CUTOFF, 0.9f}, {S_ATTACK, 0.08f}, {S_CRY, CRY_FORMANT}, {S_SCREAM, 0.25f},
		               {S_LEVEL, 0.7f}},
		     {{M_SPACE, 0.45f}, {M_CRYRATE, 1.f}, {M_ECHOSEND, 0.25f}});
		lead("PsyChill", "psychill: the Virus stack, soft, long", 105.f, "Dub", GS_L_PSYCHILL,
		     F_HYPER, {{S_TONE1, 0.35f}, {S_TONE2, 0.3f}, {S_CUTOFF, 0.5f}, {S_RESO, 0.2f}, {S_ATTACK, 0.1f}, {S_RELEASE, 0.45f},
		               {S_CRY, CRY_FORMANT}, {S_SCREAM, 0.2f}, {S_DIRT, 0.1f}, {S_DIRTTYPE, kTube}, {S_LEVEL, 0.75f}},
		     F_HYPER, {{S_TONE1, 0.6f}, {S_TONE2, 0.55f}, {S_CUTOFF, 0.7f}, {S_RESO, 0.25f}, {S_ATTACK, 0.1f}, {S_RELEASE, 0.45f},
		               {S_CRY, CRY_FORMANT}, {S_SCREAM, 0.45f}, {S_LEVEL, 0.7f}},
		     {{M_SPACE, 0.5f}, {M_CRYRATE, 1.f}, {M_ECHOSEND, 0.3f}, {M_ECHOTIME, 0.6f}});
		lead("Downtmpo", "downtempo: the Trautonium warm, through the tube", 92.f, "OneDrop", GS_L_DOWNTEMPO,
		     F_TRAUTO, {{S_TONE1, 0.33f}, {S_TONE2, 0.25f}, {S_CUTOFF, 0.55f}, {S_RESO, 0.15f}, {S_RELEASE, 0.4f}, {S_GLIDE, 0.2f},
		                {S_CRY, CRY_FORMANT}, {S_SCREAM, 0.15f}, {S_DIRT, 0.2f}, {S_DIRTTYPE, kTube}, {S_LEVEL, 0.75f}},
		     F_TRAUTO, {{S_TONE1, 0.5f}, {S_TONE2, 0.5f}, {S_CUTOFF, 0.65f}, {S_RELEASE, 0.4f}, {S_CRY, CRY_METAL}, {S_SCREAM, 0.2f},
		                {S_DIRT, 0.25f}, {S_DIRTTYPE, kTube}, {S_LEVEL, 0.7f}},
		     {{M_SPACE, 0.4f}, {M_CRYRATE, 2.f}, {M_ECHOSEND, 0.3f}});
		lead("Glass", "the FM cold, the metal ringing on it", 110.f, "Minimal", GS_L_AMBCRY,
		     F_FMHOT, {{S_TONE1, 0.1f}, {S_TONE2, 0.3f}, {S_CUTOFF, 0.85f}, {S_DECAY, 0.5f}, {S_SUSTAIN, 0.4f}, {S_RELEASE, 0.4f},
		               {S_CRY, CRY_METAL}, {S_SCREAM, 0.35f}, {S_LEVEL, 0.75f}},
		     F_FMHOT, {{S_TONE1, 0.3f}, {S_TONE2, 0.55f}, {S_CUTOFF, 0.85f}, {S_SUSTAIN, 0.4f}, {S_RELEASE, 0.4f}, {S_CRY, CRY_METAL},
		               {S_SCREAM, 0.6f}, {S_LEVEL, 0.7f}},
		     {{M_SPACE, 0.5f}, {M_CRYRATE, 2.f}, {M_ECHOSEND, 0.3f}});
		// (lot0312) the THEREMIN family now (it was the Ondes' sine): the strip the pitch, the pressure the volume.
		lead("Theremin", "the theremin: the strip, the hand, the glide", 96.f, "HeldSub", GS_L_AMBCRY,
		     F_THEREMIN, {{S_TONE1, 0.15f}, {S_TONE2, 0.6f}, {S_CUTOFF, 1.f}, {S_ATTACK, 0.15f}, {S_RELEASE, 0.45f}, {S_GLIDE, 0.5f},
		                  {S_CRY, CRY_NONE}, {S_LEVEL, 0.75f}},
		     F_THEREMIN, {{S_TONE1, 0.5f}, {S_TONE2, 0.7f}, {S_CUTOFF, 1.f}, {S_ATTACK, 0.15f}, {S_RELEASE, 0.45f}, {S_GLIDE, 0.5f},
		                  {S_CRY, CRY_SIREN}, {S_SCREAM, 0.15f}, {S_LEVEL, 0.7f}},
		     {{M_SPACE, 0.55f}, {M_CRYRATE, 0.f}, {M_ECHOSEND, 0.3f}});
		lead("Whale", "the Synthi slow, the dive into the deep", 85.f, "Dub", GS_L_DOWNTEMPO,
		     F_SYNTHI, {{S_TONE1, 0.2f}, {S_TONE2, 0.2f}, {S_CUTOFF, 0.5f}, {S_RESO, 0.3f}, {S_ATTACK, 0.2f}, {S_RELEASE, 0.5f},
		                {S_CRY, CRY_DIVE}, {S_SCREAM, 0.25f}, {S_DIRT, 0.1f}, {S_DIRTTYPE, kTube}, {S_LEVEL, 0.75f}},
		     F_SYNTHI, {{S_TONE1, 0.5f}, {S_TONE2, 0.4f}, {S_CUTOFF, 0.6f}, {S_RESO, 0.35f}, {S_ATTACK, 0.2f}, {S_RELEASE, 0.5f},
		                {S_CRY, CRY_FORMANT}, {S_SCREAM, 0.35f}, {S_LEVEL, 0.7f}},
		     {{M_SPACE, 0.6f}, {M_CRYRATE, 0.f}, {M_ECHOSEND, 0.3f}});
		lead("DiveBomb", "the dive bomb: the CMOS falls after each note", 140.f, "OffKick", GS_L_RIFF,
		     F_CMOS, {{S_TONE1, 0.25f}, {S_TONE2, 0.5f}, {S_CUTOFF, 0.6f}, {S_RESO, 0.4f}, {S_SUSTAIN, 0.8f}, {S_CRY, CRY_DIVE},
		              {S_SCREAM, 0.45f}, {S_DIRT, 0.4f}, {S_DIRTTYPE, kHard}, {S_LEVEL, 0.7f}},
		     F_CMOS, {{S_TONE1, 0.5f}, {S_TONE2, 0.8f}, {S_CUTOFF, 0.7f}, {S_RESO, 0.5f}, {S_CRY, CRY_DIVE}, {S_SCREAM, 0.8f},
		              {S_FEEDBACK, 0.2f}, {S_DIRT, 0.55f}, {S_DIRTTYPE, kFuzz}, {S_LEVEL, 0.65f}},
		     {{M_SPACE, 0.25f}, {M_CRYRATE, 3.f}, {M_ECHOSEND, 0.2f}});
		// (v2-spore) The levels: each patch's trim in dB from the renders (tools/render_spore.cpp).
		struct LeadTrim {
			const char* name;
			float db;
		};
		// Towards -15.5 LUFS on its line (RACINE's factory: median -14.7 on the same
		// harness; a lead a little under the bass), measured before the trim.
		static const LeadTrim kLeadTrims[] = {
			{"DarkCry", 0.3f},  // -15.8 LUFS
			{"HiTekZap", -0.7f},  // -14.8 LUFS
			{"GoaRise", 2.9f},  // -18.4 LUFS
			{"FullOn", 0.7f},  // -16.2 LUFS
			{"Forest", 0.7f},  // -16.2 LUFS
			{"PsyScrch", -1.7f},  // -13.8 LUFS
			{"Squelch", 6.4f},  // -21.9 LUFS
			{"Trauto", 2.3f},  // -17.8 LUFS
			{"TeknoAcd", -2.5f},  // -13.0 LUFS
			{"Tribe", 1.5f},  // (lot 0812B couleur) was 3.1: Tone 2, Dirt and Reso up, +1.6 LU brighter A
			{"Hardtek", -0.3f},  // -15.2 LUFS
			{"Hoover", 3.9f},  // -19.4 LUFS
			{"Siren", 0.4f},  // -15.9 LUFS
			{"HardTech", 3.1f},  // -18.6 LUFS
			{"Indus", 6.0f},  // -21.5 LUFS
			{"Larsen", 1.2f},  // -16.7 LUFS
			{"AmbCry", 1.4f},  // -16.9 LUFS
			{"Ondes", 2.7f},  // -18.2 LUFS
			{"PsyChill", 4.9f},  // -20.4 LUFS
			{"Downtmpo", 4.1f},  // -19.6 LUFS
			{"Glass", 3.9f},  // -19.4 LUFS
			{"Theremin", -1.4f},  // (lot0312) -14.1 LUFS, the THEREMIN family now (tools/lot0312_theremin.cpp); was 1.6, the Ondes
			{"Whale", 1.6f},  // -17.1 LUFS
			{"DiveBomb", 0.7f},  // -16.2 LUFS
		};
		for (int i = 0; i < f.count; i++)
			for (const LeadTrim& tr : kLeadTrims)
				if (tr.name[0] && !std::strcmp(tr.name, f.p[i].name)) {
					float* v = f.p[i].v;
					float g = std::pow(10.f, tr.db / 20.f);
					float la = v[S_LEVEL] * g, lb = v[kSoundParams + S_LEVEL] * g;
					float over = std::max(1.f, std::max(la, lb));
					v[S_LEVEL] = clampf(la / over, 0.f, 1.f);
					v[kSoundParams + S_LEVEL] = clampf(lb / over, 0.f, 1.f);
					v[M_VOLUME] = clampf(v[M_VOLUME] * over, 0.f, 1.f);
				}
		return f;
	}();
	return table;
}

/// (2026-11-13, ultime) The GEN style a patch belongs to (GEN's target SOUND
/// draws a patch of its style): by its line's family of styles.
inline int patchGenStyle(const FactoryPatch& p) {
	if (p.genStyle >= 0)
		return p.genStyle;  // (v2-spore)
	const Line& l = kLines[p.line >= 0 && p.line < kLineCount ? p.line : 0];
	const char* n = l.name;
	if (!std::strcmp(n, "Octaves") || !std::strcmp(n, "Minimal") || !std::strcmp(n, "Rumble"))
		return 5;  // GS_TECHNO
	if (!std::strcmp(n, "OffBeat") || !std::strcmp(n, "Garage"))
		return 2;  // GS_OFFBEAT
	if (!std::strcmp(n, "Trap808") || !std::strcmp(n, "Dembow"))
		return 7;  // GS_TRAP
	if (!std::strcmp(n, "DnB") || !std::strcmp(n, "Dubstep"))
		return 6;  // GS_REESE
	switch (l.hue) {
		case kHueRoll: return 0;   // GS_ROLLING
		case kHueAcid: return 1;   // GS_ACID
		case kHueDeep: return 3;   // GS_DUB
		case kHueBreak: return 6;  // GS_REESE
		default: return 4;         // GS_FUNK
	}
}

/// The patch a new SPORE starts on (and Initialize goes back to): PsyRoll,
/// wherever Browse shows it.
inline int defaultPatch() {
	const Factory& f = factory();
	for (int i = 0; i < f.count; i++)
		if (!std::strcmp(f.p[i].name, "DarkCry"))  // (v2-spore)
			return i;
	return 0;
}

}  // namespace spore
