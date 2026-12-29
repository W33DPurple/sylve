#pragma once
// RACINE: the factory patches, for the Browse button. Pure C++17, no Rack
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

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <utility>

namespace racine {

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
		// (v2 moteurs) VIRUS: the sawtooth, oscillator 2 a few cents up under it,
		// the SEM's state-variable filter (the nearest to the Virus's), a tight
		// contour: the full-on bass.
		case F_VIRUS:
			set({{S_CUTOFF, 0.4f}, {S_RESO, 0.3f}, {S_ENVAMT, 0.55f}, {S_DECAY, 0.25f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.1f},
			     {S_SUBLVL, 0.55f}, {S_TONE1, 0.5f}, {S_TONE2, 0.3f}, {S_FILTER, FT_SEM}, {S_KEYTRK, 0.4f}, {S_SNAP, 0.15f},
			     {S_ADECAY, 0.3f}, {S_SUSTAIN, 0.6f}, {S_RELEASE, 0.06f}, {S_XOVER, 0.45f}, {S_BODYLVL, 1.f}});
			break;
		// (v2 moteurs) WASP: oscillator 1's pulse, the square of oscillator 2 a
		// little flat under it (they beat), through the Wasp's own CMOS filter.
		case F_WASP:
			set({{S_CUTOFF, 0.5f}, {S_RESO, 0.35f}, {S_ENVAMT, 0.5f}, {S_DECAY, 0.3f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.15f},
			     {S_SUBLVL, 0.5f}, {S_TONE1, 0.88f}, {S_TONE2, 0.6f}, {S_FILTER, FT_CMOS}, {S_KEYTRK, 0.4f},
			     {S_SUSTAIN, 0.7f}, {S_RELEASE, 0.1f}, {S_XOVER, 0.4f}, {S_BODYLVL, 1.f}});
			break;
		// (v2 moteurs) KICKBASS: the kick is the sound; the ladder open, the SUB
		// low (the tail is a sine already), a short held note, the rumble half up.
		case F_KICKBASS:
			set({{S_CUTOFF, 0.75f}, {S_RESO, 0.1f}, {S_ENVAMT, 0.2f}, {S_DECAY, 0.35f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.f},
			     {S_SUBLVL, 0.2f}, {S_TONE1, 0.45f}, {S_TONE2, 0.35f}, {S_FILTER, FT_LADDER}, {S_KEYTRK, 0.5f},
			     {S_ATTACK, 0.f}, {S_ADECAY, 0.45f}, {S_SUSTAIN, 0.55f}, {S_RELEASE, 0.15f}, {S_XOVER, 0.25f}, {S_BODYLVL, 1.f}});
			break;
		// (lot 0312) PULSAR: a rolling bass that talks: the formant low and swept
		// by the contour, the ladder half open, the SUB under it.
		case F_PULSAR:
			set({{S_CUTOFF, 0.55f}, {S_RESO, 0.2f}, {S_ENVAMT, 0.5f}, {S_DECAY, 0.25f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.1f},
			     {S_SUBLVL, 0.45f}, {S_TONE1, 0.3f}, {S_TONE2, 0.55f}, {S_FILTER, FT_LADDER}, {S_KEYTRK, 0.4f},
			     {S_SUSTAIN, 0.6f}, {S_RELEASE, 0.08f}, {S_XOVER, 0.35f}, {S_BODYLVL, 1.f}});
			break;
		// (lot 0312 rares) POLIVOKS: generator 1's saw, generator 2 a few cents
		// up under it, through the Polivoks' own filter, a little driven.
		case F_POLIVOKS:
			set({{S_CUTOFF, 0.45f}, {S_RESO, 0.3f}, {S_ENVAMT, 0.55f}, {S_DECAY, 0.3f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.2f},
			     {S_SUBLVL, 0.5f}, {S_TONE1, 0.3f}, {S_TONE2, 0.6f}, {S_FILTER, FT_POLIVOKS}, {S_KEYTRK, 0.4f},
			     {S_SUSTAIN, 0.7f}, {S_RELEASE, 0.12f}, {S_XOVER, 0.4f}, {S_BODYLVL, 1.f}});
			break;
		// (lot 0312 rares) KOBOL: the knob between the triangle and the saw, the
		// contour sweeping it (Env>Wave), the four poles of the Prophet.
		case F_KOBOL:
			set({{S_CUTOFF, 0.45f}, {S_RESO, 0.3f}, {S_ENVAMT, 0.5f}, {S_DECAY, 0.4f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.1f},
			     {S_SUBLVL, 0.5f}, {S_TONE1, 0.25f}, {S_TONE2, 0.5f}, {S_FILTER, FT_PROPHET}, {S_KEYTRK, 0.4f},
			     {S_SUSTAIN, 0.75f}, {S_RELEASE, 0.15f}, {S_XOVER, 0.4f}, {S_BODYLVL, 1.f}});
			break;
		// (lot 0312 rares) XPANDER: two saws, VCO 2 a few cents up, its own
		// filter in LP 4 (Mode), a whole voice: the FILTER control does not apply.
		case F_XPANDER:
			set({{S_CUTOFF, 0.45f}, {S_RESO, 0.3f}, {S_ENVAMT, 0.5f}, {S_DECAY, 0.35f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.1f},
			     {S_SUBLVL, 0.5f}, {S_TONE1, 0.f}, {S_TONE2, 0.6f}, {S_KEYTRK, 0.4f},
			     {S_SUSTAIN, 0.75f}, {S_RELEASE, 0.15f}, {S_XOVER, 0.4f}, {S_BODYLVL, 1.f}});
			break;
		// (lot 0312) MORSING: the lamella and the mouth are the sound; the SEM's
		// filter open over them, the SUB low under the boing, the note held while
		// the lamella rings (its own decay, NATIVE Decay).
		case F_MORSING:
			set({{S_CUTOFF, 0.8f}, {S_RESO, 0.1f}, {S_ENVAMT, 0.15f}, {S_DECAY, 0.4f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.f},
			     {S_SUBLVL, 0.3f}, {S_TONE1, 0.35f}, {S_TONE2, 0.5f}, {S_FILTER, FT_SEM}, {S_KEYTRK, 0.5f},
			     {S_ATTACK, 0.f}, {S_ADECAY, 0.6f}, {S_SUSTAIN, 1.f}, {S_RELEASE, 0.15f}, {S_XOVER, 0.3f}, {S_BODYLVL, 1.f}});
			break;
		// (lot1512 ondebasse) ONDE: its saw (onde::bass::bodyDefaults), the ladder
		// half open over it, the SUB under it; TONE 1 / TONE 2 at their middle (no
		// offset of the positions and warps: the sound of ONDE as it is).
		case F_ONDE:
			set({{S_CUTOFF, 0.5f}, {S_RESO, 0.2f}, {S_ENVAMT, 0.4f}, {S_DECAY, 0.35f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.1f},
			     {S_SUBLVL, 0.55f}, {S_TONE1, 0.5f}, {S_TONE2, 0.5f}, {S_FILTER, FT_LADDER}, {S_KEYTRK, 0.4f}, {S_PHASE, 0.f},
			     {S_SUSTAIN, 0.75f}, {S_RELEASE, 0.12f}, {S_XOVER, 0.45f}, {S_BODYLVL, 1.f}});
			break;
		case F_SYRINX:  // (lot 2412 moteurs)
			set({{S_CUTOFF, 0.5f}, {S_RESO, 0.35f}, {S_ENVAMT, 0.5f}, {S_DECAY, 0.35f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.1f},
			     {S_TONE1, 0.45f}, {S_TONE2, 0.6f}, {S_KEYTRK, 0.4f}, {S_SUSTAIN, 0.75f}, {S_RELEASE, 0.15f}, {S_SUBLVL, 0.45f}, {S_XOVER, 0.35f}, {S_BODYLVL, 1.f}});
			break;
		case F_TX81Z:  // (lot 2412 moteurs)
			set({{S_CUTOFF, 0.8f}, {S_RESO, 0.1f}, {S_ENVAMT, 0.15f}, {S_DECAY, 0.35f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.05f},
			     {S_TONE1, 0.1f}, {S_TONE2, 0.6f}, {S_FILTER, FT_SEM}, {S_FSUSTAIN, 0.25f}, {S_KEYTRK, 0.4f}, {S_SUSTAIN, 0.75f}, {S_RELEASE, 0.12f}, {S_SUBLVL, 0.45f}, {S_XOVER, 0.35f}, {S_BODYLVL, 1.f}});
			break;
		case F_SID:  // (lot 2412 moteurs)
			set({{S_CUTOFF, 0.5f}, {S_RESO, 0.45f}, {S_ENVAMT, 0.5f}, {S_DECAY, 0.35f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.1f},
			     {S_TONE1, 0.4f}, {S_TONE2, 0.4f}, {S_KEYTRK, 0.4f}, {S_SUSTAIN, 0.75f}, {S_RELEASE, 0.12f}, {S_SUBLVL, 0.45f}, {S_XOVER, 0.35f}, {S_BODYLVL, 1.f}});
			break;
		case F_OSCAR:  // (lot 2412 moteurs)
			set({{S_CUTOFF, 0.45f}, {S_RESO, 0.35f}, {S_ENVAMT, 0.5f}, {S_DECAY, 0.4f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.05f},
			     {S_TONE1, 0.18f}, {S_TONE2, 0.7f}, {S_KEYTRK, 0.4f}, {S_SUSTAIN, 0.75f}, {S_RELEASE, 0.15f}, {S_SUBLVL, 0.45f}, {S_XOVER, 0.35f}, {S_BODYLVL, 1.f}});
			break;
		// (lot 2412 basses) DEVIL: the 303 pushed a little, its accent quick. MONOMACH: the SuperWave saw. MOTHER32: the
		// saw and a little pulse. SUB 37: saw and VCO 2 a few cents up, the sub under it. MBRUTE: the saw's two shadows.
		case F_BOARD:  // (1.3) the knobs where a 303 line usually sits
			set({{S_CUTOFF, 0.35f}, {S_RESO, 0.75f}, {S_ENVAMT, 0.5f}, {S_DECAY, 0.45f}, {S_ACCENT, 0.7f}, {S_DRIVE, 0.12f},
			     {S_DRVPOS, 1.f}, {S_TONE1, 0.f}, {S_TONE2, 0.5f}, {S_KEYTRK, 0.f}, {S_ATTACK, 0.f}, {S_ADECAY, 0.4f}, {S_SUSTAIN, 0.6f},
			     {S_RELEASE, 0.08f}, {S_SUBLVL, 0.4f}, {S_XOVER, 0.3f}});
			break;
		case F_DEVIL:
			set({{S_CUTOFF, 0.35f}, {S_RESO, 0.75f}, {S_ENVAMT, 0.45f}, {S_DECAY, 0.55f}, {S_ACCENT, 0.7f}, {S_DRIVE, 0.2f},
			     {S_DRVPOS, 1.f}, {S_TONE1, 0.f}, {S_TONE2, 0.5f}, {S_KEYTRK, 0.f}, {S_ATTACK, 0.f}, {S_ADECAY, 0.41f}, {S_SUSTAIN, 0.6f},
			     {S_RELEASE, 0.08f}, {S_SUBLVL, 0.4f}, {S_XOVER, 0.3f}, {S_BODYLVL, 1.f}});
			break;
		case F_MONOMACH:
			set({{S_CUTOFF, 0.5f}, {S_RESO, 0.2f}, {S_ENVAMT, 0.45f}, {S_DECAY, 0.35f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.1f},
			     {S_TONE1, 0.4f}, {S_TONE2, 0.3f}, {S_FILTER, FT_LADDER}, {S_KEYTRK, 0.4f},
			     {S_SUSTAIN, 0.75f}, {S_RELEASE, 0.12f}, {S_SUBLVL, 0.45f}, {S_XOVER, 0.4f}, {S_BODYLVL, 1.f}});
			break;
		case F_MOTHER32:
			set({{S_CUTOFF, 0.42f}, {S_RESO, 0.3f}, {S_ENVAMT, 0.5f}, {S_DECAY, 0.35f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.1f},
			     {S_TONE1, 0.25f}, {S_TONE2, 0.f}, {S_KEYTRK, 0.4f},
			     {S_SUSTAIN, 0.75f}, {S_RELEASE, 0.12f}, {S_SUBLVL, 0.5f}, {S_XOVER, 0.35f}, {S_BODYLVL, 1.f}});
			break;
		case F_SUB37:
			set({{S_CUTOFF, 0.42f}, {S_RESO, 0.3f}, {S_ENVAMT, 0.5f}, {S_DECAY, 0.38f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.1f},
			     {S_TONE1, 0.33f}, {S_TONE2, 0.7f}, {S_KEYTRK, 0.4f},
			     {S_SUSTAIN, 0.75f}, {S_RELEASE, 0.15f}, {S_SUBLVL, 0.45f}, {S_XOVER, 0.35f}, {S_BODYLVL, 1.f}});
			break;
		case F_MICROBRUTE:
			set({{S_CUTOFF, 0.48f}, {S_RESO, 0.35f}, {S_ENVAMT, 0.5f}, {S_DECAY, 0.35f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.1f},
			     {S_TONE1, 0.25f}, {S_TONE2, 0.4f}, {S_KEYTRK, 0.4f},
			     {S_SUSTAIN, 0.75f}, {S_RELEASE, 0.12f}, {S_SUBLVL, 0.45f}, {S_XOVER, 0.4f}, {S_BODYLVL, 1.f}});
			break;
		case F_MACRO:  // (lot 2412 moteurs 2)
			set({{S_CUTOFF, 0.65f}, {S_RESO, 0.15f}, {S_ENVAMT, 0.35f}, {S_DECAY, 0.4f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.05f},
			     {S_TONE1, 0.35f}, {S_TONE2, 0.4f}, {S_FILTER, FT_LADDER}, {S_KEYTRK, 0.4f}, {S_SUSTAIN, 0.75f}, {S_RELEASE, 0.12f}, {S_SUBLVL, 0.45f}, {S_XOVER, 0.35f}, {S_BODYLVL, 1.f}});
			break;
		case F_LOQUEL:  // (lot 2412 moteurs 2)
			set({{S_CUTOFF, 0.65f}, {S_RESO, 0.15f}, {S_ENVAMT, 0.35f}, {S_DECAY, 0.4f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.05f},
			     {S_TONE1, 0.4f}, {S_TONE2, 0.2f}, {S_FILTER, FT_LADDER}, {S_KEYTRK, 0.4f}, {S_SUSTAIN, 0.75f}, {S_RELEASE, 0.12f}, {S_SUBLVL, 0.45f}, {S_XOVER, 0.35f}, {S_BODYLVL, 1.f}});
			break;
		case F_MANIS:  // (lot 2412 moteurs 2)
			set({{S_CUTOFF, 0.65f}, {S_RESO, 0.15f}, {S_ENVAMT, 0.35f}, {S_DECAY, 0.4f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.05f},
			     {S_TONE1, 0.2f}, {S_TONE2, 0.2f}, {S_FILTER, FT_LADDER}, {S_KEYTRK, 0.4f}, {S_SUSTAIN, 0.75f}, {S_RELEASE, 0.12f}, {S_SUBLVL, 0.45f}, {S_XOVER, 0.35f}, {S_BODYLVL, 1.f}});
			break;
		case F_CURSUS:  // (lot 2412 moteurs 2)
			set({{S_CUTOFF, 0.65f}, {S_RESO, 0.15f}, {S_ENVAMT, 0.35f}, {S_DECAY, 0.4f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.05f},
			     {S_TONE1, 0.15f}, {S_TONE2, 0.4f}, {S_FILTER, FT_LADDER}, {S_KEYTRK, 0.4f}, {S_SUSTAIN, 0.75f}, {S_RELEASE, 0.12f}, {S_SUBLVL, 0.45f}, {S_XOVER, 0.35f}, {S_BODYLVL, 1.f}});
			break;
		case F_TRAVELER:  // (2026-12-25, moteurs 4) CHORUS I between the two filters
			set({{S_CUTOFF, 0.5f}, {S_RESO, 0.6f}, {S_ENVAMT, 0.4f}, {S_DECAY, 0.4f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.05f},
			     {S_TONE1, 0.75f}, {S_TONE2, 0.3f}, {S_KEYTRK, 0.4f}, {S_SUSTAIN, 0.75f}, {S_RELEASE, 0.12f}, {S_SUBLVL, 0.45f}, {S_XOVER, 0.35f}, {S_BODYLVL, 1.f}});
			break;
		case F_CS30:  // (2026-12-25, moteurs 4) one filter opens on the first oscillator while the other closes on the second
			set({{S_CUTOFF, 0.42f}, {S_RESO, 0.7f}, {S_ENVAMT, 0.45f}, {S_DECAY, 0.45f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.05f},
			     {S_TONE1, 0.2f}, {S_TONE2, 0.8f}, {S_KEYTRK, 0.4f}, {S_SUSTAIN, 0.75f}, {S_RELEASE, 0.15f}, {S_SUBLVL, 0.45f}, {S_XOVER, 0.35f}, {S_BODYLVL, 1.f}});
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
		default:  // ROLLING
			set({{S_CUTOFF, 0.3f}, {S_RESO, 0.45f}, {S_ENVAMT, 0.55f}, {S_DECAY, 0.22f}, {S_ACCENT, 0.5f}, {S_DRIVE, 0.2f},
			     {S_SUBLVL, 0.65f}, {S_TONE1, 0.45f}, {S_TONE2, 0.65f}, {S_FILTER, FT_MS20}, {S_SNAP, 0.25f},
			     {S_ADECAY, 0.3f}, {S_SUSTAIN, 0.5f}, {S_RELEASE, 0.05f}, {S_XOVER, 0.45f}, {S_KEYTRK, 0.4f}});
			break;
	}
}
/// (lot 24) What the opening sound of a family needs to come within 6 dB of the others (measured on one
/// note, K-weighted, LOT2012 analyse_2812/rapports/niveaux_racine.txt), dB: its Level, then its Body Lvl
/// for what the Level cannot give. The hand's alone (openSound): GEN and the factory sounds have their own.
inline float openDb(int family) {
	switch (family) {
		case F_REESE: case F_WEST: case F_DUB: return -2.f;
		case F_WAVETABLE: case F_SUB808: return -1.f;
		case F_NEURO: case F_SUPERSAW: case F_TRI: return -1.f;
		case F_KICKBASS: return 5.f;
		case F_BASSGTR: return 4.f;
		case F_ACID: case F_DEVIL: case F_BOARD: return 2.f;
		case F_BASIMILUS: return 1.f;
		default: return 0.f;
	}
}
/// The same for a family turned by the hand on a new sound, before anything is heard (its other controls are
/// those of the sound there, not the family's own): measured there, one note.
inline float handDb(int family) {
	switch (family) {
		case F_PROONE: case F_KOBOL: return -3.3f;
		case F_ODYSSEY: return -2.3f;
		case F_BASSGTR: return 2.f;
		case F_KICKBASS: return 3.5f;
		case F_ACID: case F_DEVIL: case F_BOARD: return 0.5f;
		case F_REESE: case F_TRI: case F_SUPERSAW: return 0.f;
		case F_DUB: return -0.8f;
		default: return openDb(family);
	}
}
/// (29/12) The Level a sound opens at in the hand, and a machine new in the rack: at the 0.8 of the table a new RACINE
/// played 8 dB over a new SPORE, on its guard. A session of before keeps the Level it has.
constexpr float kOpenLevel = 0.35f;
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
	s[S_LEVEL] *= kOpenLevel / spec(S_LEVEL).def;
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
};

struct Factory {
	static constexpr int kMax = 96;  // (v9 gen browse) 87: + the ten styles of GEN that had no sound;  // (2026-11-13, ultime v2_a) 64 -> 72: page 9 DRUM BASS; (SONS4) 80: BASS GTR, NEURO (SONS3) at the merge; (v2 moteurs) 77 of them
	FactoryPatch p[kMax];
	int count = 0;
};

/// The pages of Browse, eight patches each, in the order of the table below.
/// (2026-11-13, ultime v2_a) page 9 DRUM BASS (the Basimilus), after the
/// others: the index of every patch of before stays.
/// (v9 gen browse) Pages 10 and 11: the end of DRUM BASS's (the patches
/// added after it) and the sounds of GEN's styles that had none.
constexpr int kFactoryPages = 11;
constexpr const char* kFactoryPageNames[kFactoryPages] = {"SUB", "ANALOG", "ACID / PSY", "DIGITAL", "HEAVY", "PLUCK / POP",
	"WAVES / FILTERS", "MONOSYNTHS", "DRUM BASS", "MORE / PSY", "HARD / CLUB"};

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

		// --- page 1: SUB ---------------------------------------------------------------------
		add("Pure Sub", "a sine and nothing else", 124.f, "Octaves",
		    F_SINE, {{S_LEVEL, 0.8f}},
		    F_SINE, {{S_TONE1, 0.6f}, {S_TONE2, 0.25f}, {S_DRIVE, 0.2f}, {S_LEVEL, 0.8f}},
		    {{M_GLUE, 0.2f}});
		add("Trap 808", "trap 808, long and gliding", 140.f, "Trap808",
		    F_SUB808, {{S_DECAY, 0.75f}, {S_TONE2, 0.75f}, {S_DRIVE, 0.45f}, {S_DRVPOS, 1.f}, {S_SUBLVL, 0.45f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.85f}},
		    F_SUB808, {{S_TONE1, 0.6f}, {S_TONE2, 0.9f}, {S_DRIVE, 0.6f}, {S_DRVPOS, 1.f}, {S_DECAY, 0.85f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.8f}},
		    {{M_GLUE, 0.3f}});
		add("808 Dist", "distorted drill 808", 142.f, "Trap808",
		    F_SUB808, {{S_DECAY, 0.7f}, {S_TONE1, 0.55f}, {S_TONE2, 1.f}, {S_DRIVE, 0.7f}, {S_DRVPOS, 1.f}, {S_CUTOFF, 0.75f},
		               {S_SUBLVL, 0.55f}, {S_BODYLVL, 1.f}, {S_XOVER, 0.35f}, {S_LEVEL, 0.8f}},
		    F_SUB808, {{S_DECAY, 0.8f}, {S_TONE1, 0.7f}, {S_TONE2, 1.f}, {S_DRIVE, 0.95f}, {S_DRVPOS, 1.f}, {S_CUTOFF, 0.85f},
		               {S_FILTER, FT_POLIVOKS}, {S_SUBLVL, 0.5f}, {S_BODYLVL, 1.f}, {S_XOVER, 0.4f}, {S_LEVEL, 0.78f}},
		    {{M_GLUE, 0.45f}});
		add("HeldSub", "held sub under a pad", 80.f, "HeldSub",
		    F_SUB808, {{S_DECAY, 1.f}, {S_SUSTAIN, 0.9f}, {S_TONE2, 0.3f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.85f}},
		    F_DUB, {{S_CUTOFF, 0.55f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.82f}}, {});
		add("Dembow", "reggaeton", 96.f, "Dembow",
		    F_SUB808, {{S_DECAY, 0.5f}, {S_TONE1, 0.45f}, {S_TONE2, 0.8f}, {S_DRIVE, 0.4f}, {S_DRVPOS, 1.f}, {S_SUBLVL, 0.45f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.85f}},
		    F_MOOG, {{S_CUTOFF, 0.5f}, {S_SUBLVL, 0.45f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.8f}}, {{M_GLUE, 0.3f}});
		add("Dub Sub", "dub with its echo", 72.f, "Dub",
		    F_DUB, {{S_CUTOFF, 0.5f}, {S_ENVAMT, 0.3f}, {S_SUBLVL, 0.55f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.85f}},
		    F_DUB, {{S_CUTOFF, 0.65f}, {S_ENVAMT, 0.5f}, {S_RESO, 0.3f}, {S_DRIVE, 0.3f}, {S_SUBLVL, 0.5f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.82f}},
		    {{M_ECHOSEND, 0.45f}, {M_ECHOTIME, 0.4f}, {M_ECHOFB, 0.55f}});
		add("OneDrop", "reggae one drop", 75.f, "OneDrop",
		    F_DUB, {{S_CUTOFF, 0.5f}, {S_SUBLVL, 0.55f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.85f}},
		    F_PLUCKED, {{S_CUTOFF, 0.7f}, {S_SUBLVL, 0.5f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.82f}}, {{M_ECHOSEND, 0.3f}});
		add("Deep Sin", "deep house sine pluck", 122.f, "OffBeat",
		    F_SINE, {{S_TONE1, 0.5f}, {S_TONE2, 0.3f}, {S_CUTOFF, 0.45f}, {S_ENVAMT, 0.45f}, {S_DECAY, 0.3f}, {S_SUBLVL, 0.55f},
		            {S_SUBOCT, 1.f}, {S_BODYLVL, 1.f}, {S_ADECAY, 0.35f}, {S_SUSTAIN, 0.f}, {S_RELEASE, 0.1f}, {S_LEVEL, 0.82f}},
		    F_FM, {{S_TONE1, 0.19f}, {S_TONE2, 0.45f}, {S_DECAY, 0.25f}, {S_SUBLVL, 0.5f}, {S_BODYLVL, 1.f},
		           {S_ADECAY, 0.35f}, {S_SUSTAIN, 0.f}, {S_LEVEL, 0.8f}},
		    {{M_ECHOSEND, 0.15f}});

		// --- page 2: ANALOG --------------------------------------------------------------------
		add("MoogFunk", "funk", 108.f, "Funk",
		    F_MOOG, {{S_CUTOFF, 0.5f}, {S_RESO, 0.3f}, {S_ENVAMT, 0.65f}, {S_SUBLVL, 0.4f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.8f}},
		    F_MOOG, {{S_CUTOFF, 0.62f}, {S_RESO, 0.5f}, {S_ENVAMT, 0.8f}, {S_DRIVE, 0.25f}, {S_SUBLVL, 0.4f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.78f}},
		    {});
		add("Fat Moog", "the Model D wide open, three oscillators", 110.f, "Octaves",
		    F_MOOG, {{S_CUTOFF, 0.62f}, {S_RESO, 0.15f}, {S_ENVAMT, 0.45f}, {S_TONE1, 0.56f}, {S_TONE2, 0.8f}, {S_DRIVE, 0.3f},
		             {S_SUBLVL, 0.35f}, {S_BODYLVL, 1.f}, {S_SUSTAIN, 0.85f}, {S_LEVEL, 0.8f}},
		    F_MOOG, {{S_CUTOFF, 0.78f}, {S_RESO, 0.25f}, {S_ENVAMT, 0.5f}, {S_TONE1, 0.6f}, {S_TONE2, 0.9f}, {S_DRIVE, 0.55f},
		             {S_SUBLVL, 0.35f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.78f}},
		    {{M_GLUE, 0.4f}});
		add("Disco", "disco octaves", 118.f, "Disco8va",
		    F_MOOG, {{S_CUTOFF, 0.55f}, {S_DECAY, 0.3f}, {S_ENVAMT, 0.6f}, {S_SUBLVL, 0.4f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.8f}},
		    F_ACID, {{S_CUTOFF, 0.45f}, {S_RESO, 0.5f}, {S_SUBLVL, 0.4f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.78f}}, {});
		add("Motown", "motown, round and short", 100.f, "Motown",
		    F_PLUCKED, {{S_CUTOFF, 0.7f}, {S_SUBLVL, 0.45f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.85f}},
		    F_MOOG, {{S_CUTOFF, 0.45f}, {S_SUBLVL, 0.45f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.8f}}, {});
		add("Saw Bass", "one saw then two, the filter open", 126.f, "Octaves",
		    F_SAW, {{S_TONE1, 0.f}, {S_TONE2, 0.f}, {S_CUTOFF, 0.55f}, {S_ENVAMT, 0.55f}, {S_RESO, 0.3f}, {S_SUBLVL, 0.45f},
		            {S_BODYLVL, 1.f}, {S_XOVER, 0.35f}, {S_LEVEL, 0.8f}},
		    F_SAW, {{S_TONE1, 0.45f}, {S_TONE2, 1.f}, {S_CUTOFF, 0.65f}, {S_ENVAMT, 0.55f}, {S_RESO, 0.35f}, {S_DRIVE, 0.3f},
		            {S_SUBLVL, 0.45f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.8f}},
		    {{M_GLUE, 0.35f}});
		add("PWM 101", "SH-101 bass, its width swept", 110.f, "Funk",
		    F_SQUARE, {{S_TONE1, 0.4f}, {S_TONE2, 0.4f}, {S_CUTOFF, 0.6f}, {S_ENVAMT, 0.6f}, {S_SUBLVL, 0.35f}, {S_BODYLVL, 1.f},
		               {S_LFORATE, 0.4f}, {S_LFOWAVE, LW_TRI}, {S_LFODEST, LD_TONE}, {S_LFODEPTH, 0.7f}, {S_LEVEL, 0.8f}},
		    F_SQUARE, {{S_TONE1, 0.1f}, {S_TONE2, 0.9f}, {S_CUTOFF, 0.62f}, {S_RESO, 0.5f}, {S_SUBLVL, 0.4f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.8f}},
		    {});
		add("Square", "a plain square and its sub square", 120.f, "SynthPop",
		    F_SQUARE, {{S_TONE1, 0.f}, {S_TONE2, 0.7f}, {S_CUTOFF, 0.52f}, {S_RESO, 0.2f}, {S_ENVAMT, 0.45f}, {S_FILTER, FT_LADDER},
		               {S_SUBLVL, 0.4f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.8f}},
		    F_SQUARE, {{S_TONE1, 0.25f}, {S_TONE2, 0.7f}, {S_CUTOFF, 0.7f}, {S_RESO, 0.3f}, {S_ENVAMT, 0.5f}, {S_DRIVE, 0.3f},
		               {S_SUBLVL, 0.4f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.8f}},
		    {});
		add("Hollow", "a narrow pulse, nasal, Juno-like", 118.f, "OffBeat",
		    F_SQUARE, {{S_TONE1, 0.7f}, {S_TONE2, 0.5f}, {S_CUTOFF, 0.55f}, {S_RESO, 0.25f}, {S_ENVAMT, 0.4f}, {S_FILTER, FT_SEM},
		               {S_SUBLVL, 0.45f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.8f}},
		    F_WAVETABLE, {{S_TONE1, 0.4f}, {S_TONE2, 9.5f / 16.f}, {S_CUTOFF, 0.7f}, {S_SUBLVL, 0.45f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.8f}},
		    {{M_ECHOSEND, 0.12f}});

		// --- page 3: ACID / PSY ----------------------------------------------------------------
		add("Acid 303", "acid house", 132.f, "Acid 1",
		    F_ACID, {{S_CUTOFF, 0.35f}, {S_RESO, 0.75f}, {S_ENVAMT, 0.65f}, {S_SUBLVL, 0.3f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.8f}},
		    F_ACID, {{S_CUTOFF, 0.55f}, {S_RESO, 0.88f}, {S_ENVAMT, 0.85f}, {S_TONE1, 1.f}, {S_DRIVE, 0.55f}, {S_SUBLVL, 0.3f},
		             {S_BODYLVL, 1.f}, {S_LEVEL, 0.75f}},
		    {});
		add("Acid Sqk", "acid squelch, driven", 136.f, "Acid 2",
		    F_ACID, {{S_CUTOFF, 0.4f}, {S_RESO, 0.88f}, {S_ENVAMT, 0.75f}, {S_DRIVE, 0.5f}, {S_SUBLVL, 0.3f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.78f}},
		    F_ROLLING, {{S_CUTOFF, 0.45f}, {S_RESO, 0.6f}, {S_SUBLVL, 0.4f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.8f}}, {});
		add("AcidSlow", "slow acid", 110.f, "Acid 3",
		    F_ACID, {{S_GLIDE, 0.3f}, {S_CUTOFF, 0.35f}, {S_RESO, 0.7f}, {S_SUBLVL, 0.35f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.8f}},
		    F_MOOG, {{S_CUTOFF, 0.55f}, {S_RESO, 0.45f}, {S_SUBLVL, 0.4f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.8f}}, {});
		add("Acid Sq", "the 303 on its square", 128.f, "Acid 2",
		    F_ACID, {{S_TONE1, 1.f}, {S_CUTOFF, 0.38f}, {S_RESO, 0.7f}, {S_ENVAMT, 0.6f}, {S_SUBLVL, 0.3f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.8f}},
		    F_ACID, {{S_TONE1, 1.f}, {S_CUTOFF, 0.5f}, {S_RESO, 0.85f}, {S_ENVAMT, 0.8f}, {S_DRIVE, 0.6f}, {S_SUBLVL, 0.3f},
		             {S_BODYLVL, 1.f}, {S_LEVEL, 0.76f}},
		    {{M_ECHOSEND, 0.15f}, {M_ECHOTIME, 0.35f}});
		add("PsyRoll", "psytrance rolling bass", 145.f, "OffKick",
		    F_ROLLING, {{S_CUTOFF, 0.55f}, {S_ENVAMT, 0.7f}, {S_TONE1, 0.55f}, {S_DRIVE, 0.6f}, {S_DRVPOS, 1.f}, {S_SUBLVL, 0.42f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.8f}},
		    F_ROLLING, {{S_CUTOFF, 0.58f}, {S_RESO, 0.6f}, {S_TONE1, 0.65f}, {S_DECAY, 0.3f}, {S_DRIVE, 0.7f}, {S_DRVPOS, 1.f}, {S_SUBLVL, 0.42f},
		                {S_BODYLVL, 1.f}, {S_LEVEL, 0.78f}},
		    {{M_GLUE, 0.4f}});
		add("PsyTight", "psy, short and clicking", 146.f, "Roll16",
		    F_ROLLING, {{S_CUTOFF, 0.52f}, {S_ENVAMT, 0.75f}, {S_DECAY, 0.2f}, {S_SNAP, 0.45f}, {S_DRIVE, 0.65f}, {S_DRVPOS, 1.f}, {S_TONE1, 0.55f}, {S_ADECAY, 0.2f},
		                {S_SUSTAIN, 0.2f}, {S_SUBLVL, 0.28f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.8f}},
		    F_SAW, {{S_CUTOFF, 0.48f}, {S_ENVAMT, 0.75f}, {S_DECAY, 0.2f}, {S_RESO, 0.4f}, {S_SNAP, 0.4f}, {S_FILTER, FT_MS20},
		            {S_ADECAY, 0.2f}, {S_SUSTAIN, 0.2f}, {S_SUBLVL, 0.3f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.8f}},
		    {{M_GLUE, 0.45f}});
		add("Goa", "goa gallop", 148.f, "Gallop",
		    F_ROLLING, {{S_TONE1, 0.65f}, {S_CUTOFF, 0.58f}, {S_DRIVE, 0.6f}, {S_DRVPOS, 1.f}, {S_SUBLVL, 0.28f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.8f}},
		    F_ACID, {{S_CUTOFF, 0.45f}, {S_SUBLVL, 0.4f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.78f}}, {{M_GLUE, 0.35f}});
		add("TechRmbl", "techno rumble", 130.f, "Rumble",
		    F_ROLLING, {{S_CUTOFF, 0.48f}, {S_DRIVE, 0.6f}, {S_DRVPOS, 1.f}, {S_SUBLVL, 0.35f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.8f}},
		    F_DUB, {{S_CUTOFF, 0.5f}, {S_DRIVE, 0.4f}, {S_SUBLVL, 0.55f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.8f}},
		    // (lot 0812B basse) SC Depth 0.8 / SC Rel 0.6 (were the defaults 0.6 / 0.35): its
		    // off-beat sixteenths sat on the techno kick's tail (69 % of its sub while the kick
		    // is within 12 dB of its peak, 0.3 dB under it); the DUCK deeper and long enough
		    // to reach the first sixteenth after the kick.
		    {{M_ECHOSEND, 0.25f}, {M_ECHOTIME, 0.3f}, {M_GLUE, 0.4f}, {M_SCDEPTH, 0.8f}, {M_SCREL, 0.6f}});

		// --- page 4: DIGITAL -------------------------------------------------------------------
		add("FM Bass", "techno FM", 128.f, "Octaves",
		    F_FM, {{S_TONE1, 0.19f}, {S_TONE2, 0.8f}, {S_SUBLVL, 0.4f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.8f}},
		    F_FM, {{S_TONE1, 0.31f}, {S_TONE2, 0.85f}, {S_DECAY, 0.2f}, {S_SUBLVL, 0.45f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.78f}}, {});
		add("Rubber", "FM rubber, a soft knock", 120.f, "Funk",
		    F_FM, {{S_TONE1, 0.19f}, {S_TONE2, 0.65f}, {S_DECAY, 0.2f}, {S_FSUSTAIN, 0.f}, {S_SNAP, 0.2f}, {S_ADECAY, 0.35f},
		           {S_SUSTAIN, 0.4f}, {S_SUBLVL, 0.45f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.8f}},
		    F_FM, {{S_TONE1, 0.19f}, {S_TONE2, 0.8f}, {S_DECAY, 0.3f}, {S_FSUSTAIN, 0.2f}, {S_DRIVE, 0.3f}, {S_SUBLVL, 0.45f},
		           {S_BODYLVL, 1.f}, {S_LEVEL, 0.78f}},
		    {});
		add("DX Slap", "DX7 slap, a bright strike", 112.f, "Funk",
		    F_FM, {{S_TONE1, 0.31f}, {S_TONE2, 0.9f}, {S_DECAY, 0.1f}, {S_FSUSTAIN, 0.15f}, {S_ACCENT, 0.8f}, {S_SUBLVL, 0.4f},
		           {S_BODYLVL, 1.f}, {S_LEVEL, 0.78f}},
		    F_FM, {{S_TONE1, 0.44f}, {S_TONE2, 0.85f}, {S_DECAY, 0.15f}, {S_FSUSTAIN, 0.25f}, {S_SUBLVL, 0.4f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.76f}},
		    {});
		add("Electro", "electro", 125.f, "Electro",
		    F_FM, {{S_TONE1, 0.31f}, {S_TONE2, 0.75f}, {S_SUBLVL, 0.45f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.8f}},
		    F_ACID, {{S_TONE1, 1.f}, {S_CUTOFF, 0.45f}, {S_SUBLVL, 0.4f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.78f}}, {});
		add("DeepHous", "deep house off-beat", 122.f, "OffBeat",
		    F_MOOG, {{S_CUTOFF, 0.55f}, {S_ENVAMT, 0.55f}, {S_TONE2, 0.4f}, {S_SUBLVL, 0.35f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.82f}},
		    F_FM, {{S_TONE2, 0.55f}, {S_SUBLVL, 0.45f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.8f}}, {});
		add("Minimal", "minimal techno", 124.f, "Minimal",
		    F_PLUCKED, {{S_DECAY, 0.4f}, {S_TONE2, 0.55f}, {S_CUTOFF, 0.8f}, {S_SUBLVL, 0.15f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.82f}},
		    F_FM, {{S_TONE2, 0.65f}, {S_SUBLVL, 0.45f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.8f}}, {{M_ECHOSEND, 0.2f}});
		add("PPG Bass", "wavetable bass, the wave swept", 124.f, "Minimal",
		    F_WAVETABLE, {{S_TONE2, 13.5f / 16.f}, {S_TONE1, 0.25f}, {S_CUTOFF, 0.65f}, {S_SUBLVL, 0.45f}, {S_BODYLVL, 1.f},
		                  {S_LFOSYNC, 1.f}, {S_LFORATE, 0.2f}, {S_LFOWAVE, LW_TRI}, {S_LFODEST, LD_TONE}, {S_LFODEPTH, 0.6f}, {S_LEVEL, 0.8f}},
		    F_WAVETABLE, {{S_TONE2, 0.5f / 16.f}, {S_TONE1, 0.5f}, {S_CUTOFF, 0.65f}, {S_SUBLVL, 0.45f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.8f}},
		    {{M_ECHOSEND, 0.2f}});
		add("SyncBass", "electro sync sweep", 125.f, "Electro",
		    F_SYNC, {{S_TONE1, 0.3f}, {S_CUTOFF, 0.65f}, {S_SUBLVL, 0.45f}, {S_BODYLVL, 1.f},
		             {S_LFOSYNC, 1.f}, {S_LFORATE, 0.3f}, {S_LFOWAVE, LW_TRI}, {S_LFODEST, LD_TONE}, {S_LFODEPTH, 0.5f}, {S_LEVEL, 0.8f}},
		    F_SYNC, {{S_TONE1, 0.75f}, {S_TONE2, 0.5f}, {S_CUTOFF, 0.75f}, {S_SUBLVL, 0.45f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.78f}}, {});

		// --- page 5: HEAVY ---------------------------------------------------------------------
		add("Reese", "drum and bass Reese", 174.f, "DnB",
		    F_REESE, {{S_CUTOFF, 0.65f}, {S_TONE1, 0.3f}, {S_DRIVE, 0.4f}, {S_SUBLVL, 0.5f}, {S_BODYLVL, 1.f}, {S_XOVER, 0.55f}, {S_LEVEL, 0.85f}},
		    F_REESE, {{S_TONE1, 0.5f}, {S_CUTOFF, 0.75f}, {S_DRIVE, 0.65f}, {S_FILTER, FT_POLIVOKS}, {S_SUBLVL, 0.5f}, {S_BODYLVL, 1.f},
		              {S_XOVER, 0.55f}, {S_LEVEL, 0.82f}},
		    {{M_GLUE, 0.4f}});
		add("Neuro", "rolling neurofunk", 172.f, "Roll16",
		    F_REESE, {{S_TONE1, 0.5f}, {S_CUTOFF, 0.78f}, {S_RESO, 0.35f}, {S_DRIVE, 0.85f}, {S_DRVPOS, 1.f}, {S_FILTER, FT_MS20},
		              {S_SUBLVL, 0.5f}, {S_BODYLVL, 1.f}, {S_XOVER, 0.6f},
		              {S_LFOSYNC, 1.f}, {S_LFORATE, 0.75f}, {S_LFOWAVE, LW_SH}, {S_LFODEST, LD_CUTOFF}, {S_LFODEPTH, 0.35f}, {S_LEVEL, 0.82f}},
		    F_FM, {{S_TONE1, 0.44f}, {S_TONE2, 0.95f}, {S_DRIVE, 0.6f}, {S_SUBLVL, 0.5f}, {S_BODYLVL, 1.f}, {S_XOVER, 0.6f}, {S_LEVEL, 0.78f}},
		    {{M_GLUE, 0.5f}});
		add("Dubstep", "dubstep growl", 140.f, "Dubstep",
		    F_REESE, {{S_DRIVE, 0.8f}, {S_DRVPOS, 1.f}, {S_FILTER, FT_MS20}, {S_CUTOFF, 0.68f}, {S_RESO, 0.4f}, {S_SUBLVL, 0.5f}, {S_BODYLVL, 1.f},
		              {S_XOVER, 0.55f}, {S_LEVEL, 0.82f}},
		    F_ROLLING, {{S_DRIVE, 0.6f}, {S_CUTOFF, 0.55f}, {S_SUBLVL, 0.5f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.8f}}, {{M_GLUE, 0.45f}});
		add("Wobble", "dubstep wobble on the tempo", 140.f, "Dubstep",
		    F_SAW, {{S_TONE1, 0.4f}, {S_TONE2, 1.f}, {S_CUTOFF, 0.52f}, {S_RESO, 0.55f}, {S_ENVAMT, 0.1f}, {S_DRIVE, 0.65f}, {S_SUSTAIN, 1.f},
		            {S_SUBLVL, 0.4f}, {S_BODYLVL, 1.f}, {S_XOVER, 0.5f},
		            {S_LFOSYNC, 1.f}, {S_LFORATE, 0.7f}, {S_LFOWAVE, LW_SINE}, {S_LFODEST, LD_CUTOFF}, {S_LFODEPTH, 0.85f}, {S_LFORETRIG, 1.f},
		            {S_LEVEL, 0.8f}},
		    F_SUPERSAW, {{S_CUTOFF, 0.55f}, {S_RESO, 0.5f}, {S_DRIVE, 0.6f}, {S_SUSTAIN, 1.f}, {S_SUBLVL, 0.4f}, {S_BODYLVL, 1.f},
		                 {S_LFOSYNC, 1.f}, {S_LFORATE, 0.85f}, {S_LFOWAVE, LW_SAW}, {S_LFODEST, LD_CUTOFF}, {S_LFODEPTH, 0.8f},
		                 {S_LFORETRIG, 1.f}, {S_LEVEL, 0.8f}},
		    {{M_GLUE, 0.45f}});
		add("Garage", "UK garage, a detuned organ-ish body", 132.f, "Garage",
		    F_REESE, {{S_TONE1, 0.15f}, {S_CUTOFF, 0.62f}, {S_DRIVE, 0.3f}, {S_SUBLVL, 0.5f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.82f}},
		    F_SUB808, {{S_TONE2, 0.5f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.82f}}, {{M_GLUE, 0.35f}});
		add("Growl", "a sync growl, the ratio moved", 140.f, "DnB",
		    F_SYNC, {{S_TONE1, 0.35f}, {S_TONE2, 0.4f}, {S_CUTOFF, 0.6f}, {S_RESO, 0.35f}, {S_DRIVE, 0.6f}, {S_FILTER, FT_POLIVOKS},
		             {S_SUBLVL, 0.5f}, {S_BODYLVL, 1.f}, {S_XOVER, 0.55f},
		             {S_LFOSYNC, 1.f}, {S_LFORATE, 0.55f}, {S_LFOWAVE, LW_TRI}, {S_LFODEST, LD_TONE}, {S_LFODEPTH, 0.45f}, {S_LEVEL, 0.8f}},
		    F_SYNC, {{S_TONE1, 0.6f}, {S_TONE2, 0.4f}, {S_CUTOFF, 0.7f}, {S_RESO, 0.4f}, {S_DRIVE, 0.8f}, {S_FILTER, FT_POLIVOKS},
		             {S_SUBLVL, 0.5f}, {S_BODYLVL, 1.f}, {S_XOVER, 0.55f}, {S_LEVEL, 0.78f}},
		    {{M_GLUE, 0.5f}});
		add("Dist Saw", "a saw through the Polivoks, overdriven", 130.f, "Rumble",
		    F_SAW, {{S_TONE1, 0.3f}, {S_TONE2, 0.8f}, {S_CUTOFF, 0.55f}, {S_RESO, 0.45f}, {S_ENVAMT, 0.45f}, {S_DRIVE, 0.75f},
		            {S_DRVPOS, 1.f}, {S_FILTER, FT_POLIVOKS}, {S_SUBLVL, 0.5f}, {S_BODYLVL, 1.f}, {S_XOVER, 0.5f}, {S_LEVEL, 0.8f}},
		    F_SAW, {{S_TONE1, 0.5f}, {S_TONE2, 1.f}, {S_CUTOFF, 0.7f}, {S_RESO, 0.55f}, {S_ENVAMT, 0.5f}, {S_DRIVE, 0.95f},
		            {S_DRVPOS, 1.f}, {S_FILTER, FT_POLIVOKS}, {S_SUBLVL, 0.5f}, {S_BODYLVL, 1.f}, {S_XOVER, 0.5f}, {S_LEVEL, 0.78f}},
		    {{M_GLUE, 0.5f}});
		add("Fuzz Sq", "a fuzzed square, the CMOS filter", 126.f, "Garage",
		    F_SQUARE, {{S_TONE1, 0.2f}, {S_TONE2, 0.3f}, {S_CUTOFF, 0.7f}, {S_RESO, 0.3f}, {S_DRIVE, 0.85f}, {S_DRVPOS, 1.f}, {S_FILTER, FT_CMOS},
		               {S_SUBLVL, 0.4f}, {S_BODYLVL, 1.f}, {S_XOVER, 0.5f}, {S_LEVEL, 0.8f}},
		    F_SQUARE, {{S_TONE1, 0.55f}, {S_TONE2, 0.5f}, {S_CUTOFF, 0.75f}, {S_RESO, 0.4f}, {S_DRIVE, 1.f}, {S_DRVPOS, 1.f},
		               {S_FILTER, FT_CMOS}, {S_SUBLVL, 0.5f}, {S_BODYLVL, 1.f}, {S_XOVER, 0.5f}, {S_LEVEL, 0.78f}},
		    {{M_GLUE, 0.45f}});

		// --- page 6: PLUCK / POP ---------------------------------------------------------------
		add("Upright", "jazz walking upright", 120.f, "Walking",
		    F_PLUCKED, {{S_CUTOFF, 0.65f}, {S_SUBLVL, 0.4f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.85f}},
		    F_PLUCKED, {{S_TONE1, 0.4f}, {S_DECAY, 0.6f}, {S_CUTOFF, 0.75f}, {S_SUBLVL, 0.4f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.82f}},
		    {{M_GATE, 0.8f}});
		add("Fingered", "electric bass, fingers", 104.f, "Motown",
		    F_PLUCKED, {{S_TONE1, 0.2f}, {S_TONE2, 0.35f}, {S_DECAY, 0.55f}, {S_CUTOFF, 0.62f}, {S_FILTER, FT_LADDER}, {S_SUBLVL, 0.4f},
		                {S_BODYLVL, 1.f}, {S_LEVEL, 0.85f}},
		    F_MOOG, {{S_CUTOFF, 0.5f}, {S_ENVAMT, 0.4f}, {S_SUBLVL, 0.4f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.8f}}, {});
		add("Picked", "electric bass, a pick near the bridge", 128.f, "Disco8va",
		    F_PLUCKED, {{S_TONE1, 0.1f}, {S_TONE2, 0.6f}, {S_DECAY, 0.45f}, {S_CUTOFF, 0.75f}, {S_DRIVE, 0.25f}, {S_SUBLVL, 0.4f},
		                {S_BODYLVL, 1.f}, {S_LEVEL, 0.83f}},
		    F_PLUCKED, {{S_TONE1, 0.05f}, {S_TONE2, 0.75f}, {S_DECAY, 0.4f}, {S_CUTOFF, 0.85f}, {S_DRIVE, 0.5f}, {S_SUBLVL, 0.4f},
		                {S_BODYLVL, 1.f}, {S_LEVEL, 0.8f}},
		    {});
		add("Wood", "a short wooden knock", 122.f, "Minimal",
		    F_PLUCKED, {{S_TONE1, 0.3f}, {S_TONE2, 0.4f}, {S_DECAY, 0.25f}, {S_CUTOFF, 0.75f}, {S_ADECAY, 0.25f}, {S_SUSTAIN, 0.f},
		                {S_SUBLVL, 0.12f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.85f}},
		    F_FM, {{S_TONE1, 0.55f}, {S_TONE2, 0.6f}, {S_DECAY, 0.1f}, {S_ADECAY, 0.25f}, {S_SUSTAIN, 0.f}, {S_SUBLVL, 0.45f},
		           {S_BODYLVL, 1.f}, {S_LEVEL, 0.8f}},
		    {{M_ECHOSEND, 0.2f}});
		add("SynthPop", "synth-pop", 115.f, "SynthPop",
		    F_MOOG, {{S_CUTOFF, 0.62f}, {S_ENVAMT, 0.6f}, {S_SUBLVL, 0.3f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.8f}},
		    F_BASIC, {{S_CUTOFF, 0.65f}, {S_TONE1, 2.4f / 7.f}, {S_TONE2, 0.7f}, {S_SUBLVL, 0.35f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.8f}}, {});
		add("Trance", "trance super saw off the kick", 138.f, "OffKick",
		    F_SUPERSAW, {{S_TONE1, 0.35f}, {S_TONE2, 0.3f}, {S_CUTOFF, 0.65f}, {S_ENVAMT, 0.55f}, {S_SUBLVL, 0.4f}, {S_BODYLVL, 1.f},
		                 {S_XOVER, 0.5f}, {S_LEVEL, 0.8f}},
		    F_SAW, {{S_CUTOFF, 0.65f}, {S_ENVAMT, 0.6f}, {S_TONE2, 1.f}, {S_TONE1, 0.4f}, {S_SUBLVL, 0.5f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.8f}},
		    {{M_ECHOSEND, 0.15f}, {M_ECHOTIME, 0.4f}, {M_GLUE, 0.35f}});
		add("Organ", "an organ bass, its drawbars", 118.f, "Walking",
		    F_WAVETABLE, {{S_TONE2, 2.5f / 16.f}, {S_TONE1, 0.3f}, {S_CUTOFF, 0.75f}, {S_ENVAMT, 0.1f}, {S_SUSTAIN, 1.f}, {S_RELEASE, 0.1f},
		                  {S_SUBLVL, 0.4f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.8f}},
		    F_WAVETABLE, {{S_TONE2, 2.5f / 16.f}, {S_TONE1, 0.7f}, {S_CUTOFF, 0.8f}, {S_DRIVE, 0.3f}, {S_SUSTAIN, 1.f}, {S_SUBLVL, 0.4f},
		                  {S_BODYLVL, 1.f}, {S_LEVEL, 0.8f}},
		    {});
		add("Donk", "a hollow donk, hard dance", 150.f, "Gallop",
		    F_TRI, {{S_TONE1, 0.85f}, {S_TONE2, 0.f}, {S_CUTOFF, 0.62f}, {S_RESO, 0.6f}, {S_ENVAMT, 0.6f}, {S_DECAY, 0.2f}, {S_DRIVE, 0.4f}, {S_SNAP, 0.5f},
		            {S_FILTER, FT_SEM}, {S_ADECAY, 0.25f}, {S_SUSTAIN, 0.f}, {S_SUBLVL, 0.3f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.82f}},
		    F_FM, {{S_TONE1, 0.31f}, {S_TONE2, 0.8f}, {S_DECAY, 0.12f}, {S_SNAP, 0.5f}, {S_ADECAY, 0.25f}, {S_SUSTAIN, 0.f},
		           {S_SUBLVL, 0.4f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.8f}},
		    {{M_GLUE, 0.4f}});

		// --- page 7: WAVES / FILTERS (2026-11-02) -------------------------------------------
		// The families of the second page (CZ PD, WEST, X-MOD), the waves of
		// BASIC, and the eight filters under Shift, each in a patch.
		add("CZ Bass", "CZ-101 saw, its DCW swept by the contour", 125.f, "Electro",
		    F_CZ, {{S_TONE1, 0.05f}, {S_ENVAMT, 0.6f}, {S_DECAY, 0.3f}, {S_SUBLVL, 0.45f}, {S_LEVEL, 0.8f}},
		    F_CZ, {{S_TONE2, 5.f / 7.f}, {S_TONE1, 0.15f}, {S_ENVAMT, 0.7f}, {S_DECAY, 0.25f}, {S_SUBLVL, 0.45f}, {S_LEVEL, 0.8f}},
		    {{M_GLUE, 0.35f}});
		add("CZ Reso", "the CZ's resonance waves, the DCW on the LFO", 128.f, "Acid 2",
		    F_CZ, {{S_TONE2, 6.f / 7.f}, {S_TONE1, 0.25f}, {S_ENVAMT, 0.45f}, {S_DECAY, 0.25f}, {S_SUBLVL, 0.45f},
		           {S_LFOSYNC, 1.f}, {S_LFORATE, 0.45f}, {S_LFOWAVE, LW_TRI}, {S_LFODEST, LD_TONE}, {S_LFODEPTH, 0.35f}, {S_LEVEL, 0.8f}},
		    F_CZ, {{S_TONE2, 4.f / 7.f}, {S_TONE1, 0.3f}, {S_ENVAMT, 0.5f}, {S_DRIVE, 0.3f}, {S_SUBLVL, 0.45f}, {S_LEVEL, 0.8f}},
		    {{M_ECHOSEND, 0.15f}});
		add("West", "west coast: a folded sine into the low pass gate", 118.f, "Minimal",
		    F_WEST, {{S_TONE1, 0.3f}, {S_TONE2, 0.15f}, {S_ADECAY, 0.4f}, {S_SUSTAIN, 0.3f}, {S_LEVEL, 0.8f}},
		    F_WEST, {{S_TONE1, 0.7f}, {S_TONE2, 0.45f}, {S_CUTOFF, 0.55f}, {S_ADECAY, 0.4f}, {S_SUSTAIN, 0.3f}, {S_LEVEL, 0.8f}},
		    {{M_ECHOSEND, 0.2f}});
		add("Bongo", "a struck low pass gate, it rings out", 110.f, "Funk",
		    F_BASIC, {{S_TONE1, 6.f / 7.f}, {S_FILTER, FT_LPG}, {S_RESO, 1.f}, {S_CUTOFF, 0.35f}, {S_ENVAMT, 0.7f}, {S_DECAY, 0.2f},
		              {S_FSUSTAIN, 0.f}, {S_ADECAY, 0.5f}, {S_SUSTAIN, 0.6f}, {S_SUBLVL, 0.4f}, {S_LEVEL, 0.8f}},
		    F_WEST, {{S_TONE1, 0.5f}, {S_TONE2, 0.3f}, {S_RESO, 1.f}, {S_CUTOFF, 0.35f}, {S_ENVAMT, 0.75f}, {S_DECAY, 0.2f},
		             {S_FSUSTAIN, 0.f}, {S_SUBLVL, 0.4f}, {S_LEVEL, 0.8f}},
		    {});
		add("X-Growl", "an ARP 2600 cross-modulated on itself", 172.f, "DnB",
		    F_XMOD, {{S_TONE1, 0.55f}, {S_DRIVE, 0.5f}, {S_DRVPOS, 1.f}, {S_CUTOFF, 0.62f}, {S_RESO, 0.4f}, {S_SUBLVL, 0.5f},
		             {S_XOVER, 0.55f}, {S_LFOSYNC, 1.f}, {S_LFORATE, 0.55f}, {S_LFOWAVE, LW_TRI}, {S_LFODEST, LD_TONE},
		             {S_LFODEPTH, 0.4f}, {S_LEVEL, 0.8f}},
		    F_XMOD, {{S_TONE1, 0.6f}, {S_TONE2, 0.f}, {S_FILTER, FT_JUPITER}, {S_DRIVE, 0.6f}, {S_DRVPOS, 1.f}, {S_CUTOFF, 0.7f},
		             {S_RESO, 0.45f}, {S_SUBLVL, 0.5f}, {S_XOVER, 0.55f}, {S_LEVEL, 0.78f}},
		    {{M_GLUE, 0.5f}});
		add("JP Pro", "a square on the Jupiter's filter, a saw on the Prophet's", 122.f, "OffBeat",
		    F_BASIC, {{S_TONE1, 3.f / 7.f}, {S_FILTER, FT_JUPITER}, {S_CUTOFF, 0.45f}, {S_RESO, 0.55f}, {S_ENVAMT, 0.55f},
		              {S_DECAY, 0.3f}, {S_SUBLVL, 0.45f}, {S_LEVEL, 0.8f}},
		    F_SAW, {{S_TONE1, 0.3f}, {S_TONE2, 0.8f}, {S_FILTER, FT_PROPHET}, {S_CUTOFF, 0.5f}, {S_RESO, 0.6f}, {S_ENVAMT, 0.6f},
		            {S_DECAY, 0.3f}, {S_SUBLVL, 0.45f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.8f}},
		    {});
		add("Talker", "a saw that speaks: the PS-3100's three peaks", 130.f, "Rumble",
		    F_SAW, {{S_TONE1, 0.35f}, {S_TONE2, 0.8f}, {S_FILTER, FT_FORMANT}, {S_CUTOFF, 0.42f}, {S_RESO, 0.4f}, {S_ENVAMT, 0.2f},
		            {S_DRIVE, 0.3f}, {S_SUBLVL, 0.3f}, {S_BODYLVL, 1.f}, {S_XOVER, 0.5f},
		            {S_LFOSYNC, 1.f}, {S_LFORATE, 0.4f}, {S_LFOWAVE, LW_SINE}, {S_LFODEST, LD_CUTOFF}, {S_LFODEPTH, 0.3f}, {S_LEVEL, 0.8f}},
		    F_BASIC, {{S_TONE1, 1.f}, {S_FILTER, FT_BANDPASS}, {S_CUTOFF, 0.5f}, {S_RESO, 0.5f}, {S_ENVAMT, 0.5f}, {S_DRIVE, 0.4f},
		              {S_SUBLVL, 0.35f}, {S_XOVER, 0.5f}, {S_LEVEL, 0.8f}},
		    {{M_GLUE, 0.4f}});
		add("Hi Pass", "a thin pulse on the Polysix, then a high-passed super saw on the sub", 126.f, "Garage",
		    F_BASIC, {{S_TONE1, 4.f / 7.f}, {S_FILTER, FT_POLYSIX}, {S_CUTOFF, 0.5f}, {S_RESO, 0.5f}, {S_ENVAMT, 0.5f},
		              {S_DECAY, 0.35f}, {S_SUBLVL, 0.3f}, {S_LEVEL, 0.8f}},
		    F_SUPERSAW, {{S_FILTER, FT_HP24}, {S_CUTOFF, 0.42f}, {S_RESO, 0.35f}, {S_ENVAMT, 0.f}, {S_SUBLVL, 0.75f},
		                 {S_XOVER, 0.5f}, {S_BODYLVL, 1.f}, {S_LEVEL, 0.8f}},
		    {{M_GLUE, 0.35f}});

		// --- page 8: MONOSYNTHS (2026-11-13, ultime): the seven new families ---------------
		add("MS-20 Sq", "MS-20 squelch, the Korg35 peaking", 128.f, "Acid 2",
		    F_MS20, {{S_RESO, 0.65f}, {S_ENVAMT, 0.7f}, {S_LEVEL, 0.8f}},
		    F_MS20, {{S_TONE1, 0.75f}, {S_RESO, 0.75f}, {S_DRIVE, 0.35f}, {S_LEVEL, 0.78f}}, {{M_GLUE, 0.3f}});
		add("SEM Bass", "the SEM's round sawtooth", 118.f, "Funk",
		    F_SEM, {{S_LEVEL, 0.8f}},
		    F_SEM, {{S_TONE1, 0.5f}, {S_TONE2, 0.9f}, {S_CUTOFF, 0.6f}, {S_LEVEL, 0.78f}}, {});
		add("OdySync", "Odyssey sync sweep", 126.f, "Octaves",
		    F_ODYSSEY, {{S_TONE1, 0.25f}, {S_TONE2, 0.8f}, {S_LEVEL, 0.8f}},
		    F_ODYSSEY, {{S_TONE1, 0.8f}, {S_TONE2, 1.f}, {S_RESO, 0.45f}, {S_LEVEL, 0.78f}}, {});
		add("ProOne", "Pro-One, A synced to B", 124.f, "Rumble",
		    F_PROONE, {{S_LEVEL, 0.8f}},
		    F_PROONE, {{S_TONE1, 0.6f}, {S_CUTOFF, 0.6f}, {S_DRIVE, 0.3f}, {S_LEVEL, 0.78f}}, {{M_GLUE, 0.3f}});
		add("101 Sub", "the SH-101 with its sub", 122.f, "Minimal",
		    F_SH101, {{S_LEVEL, 0.8f}},
		    F_SH101, {{S_TONE1, 0.7f}, {S_TONE2, 0.9f}, {S_RESO, 0.55f}, {S_LEVEL, 0.78f}}, {});
		add("MonoPoly", "four VCOs in unison", 120.f, "OffBeat",
		    F_MONOPOLY, {{S_LEVEL, 0.8f}},
		    F_MONOPOLY, {{S_TONE1, 0.9f}, {S_TONE2, 0.5f}, {S_CUTOFF, 0.6f}, {S_LEVEL, 0.78f}}, {});
		add("2600 Fat", "three ARP 2600 VCOs", 110.f, "Dub",
		    F_ARP2600, {{S_LEVEL, 0.8f}},
		    F_ARP2600, {{S_TONE1, 0.7f}, {S_TONE2, 1.f}, {S_RESO, 0.4f}, {S_LEVEL, 0.78f}}, {{M_ECHOSEND, 0.2f}});
		add("MonoStck", "Pro-One under an SH-101 (STACK them)", 128.f, "Roll16",
		    F_PROONE, {{S_LEVEL, 0.8f}},
		    F_SH101, {{S_OCTAVE, 3.f}, {S_LEVEL, 0.7f}}, {});

		// --- page 9: DRUM BASS (2026-11-13, ultime v2_a): the Basimilus, struck at each note ---
		add("BIA Kick", "a kick that is the bass: the Basimilus tuned, psy", 145.f, "Roll16",
		    F_BASIMILUS, {{S_TONE1, 0.1f}, {S_DECAY, 0.3f}, {S_SUBLVL, 0.3f}, {S_LEVEL, 0.8f}},
		    F_BASIMILUS, {{S_TONE1, 0.3f}, {S_TONE2, 0.2f}, {S_DECAY, 0.25f}, {S_LEVEL, 0.78f}}, {{M_GLUE, 0.3f}});
		add("BIA Boom", "a long boom of six modes, an 808 of its own", 140.f, "Trap808",
		    F_BASIMILUS, {{S_TONE1, 0.05f}, {S_DECAY, 0.62f}, {S_SUBLVL, 0.5f}, {S_LEVEL, 0.8f}},
		    F_BASIMILUS, {{S_TONE1, 0.2f}, {S_DECAY, 0.55f}, {S_DRIVE, 0.35f}, {S_LEVEL, 0.78f}}, {});
		add("BIA Tom", "tuned drums walking, the modes opened", 112.f, "Funk",
		    F_BASIMILUS, {{S_TONE1, 0.5f}, {S_TONE2, 0.3f}, {S_DECAY, 0.35f}, {S_LEVEL, 0.8f}},
		    F_BASIMILUS, {{S_TONE1, 0.65f}, {S_TONE2, 0.45f}, {S_DECAY, 0.3f}, {S_LEVEL, 0.78f}}, {{M_ECHOSEND, 0.15f}});
		add("BIA Ring", "a hollow ringing bass, square modes", 124.f, "Minimal",
		    F_BASIMILUS, {{S_TONE1, 0.8f}, {S_TONE2, 0.7f}, {S_DECAY, 0.45f}, {S_CUTOFF, 0.6f}, {S_LEVEL, 0.8f}},
		    F_SAW, {{S_CUTOFF, 0.5f}, {S_LEVEL, 0.75f}}, {{M_ECHOSEND, 0.2f}});
		// (r1) after them, on the same page (indices of before kept): the two families of r1.
		add("SubHarm", "the Subharmonicon: a VCO and its subs a fifth and an octave down", 124.f, "Rumble",
		    F_SUBHARM, {{S_TONE1, 0.15f}, {S_TONE2, 0.f}, {S_LEVEL, 0.8f}},
		    F_SUBHARM, {{S_TONE1, 0.45f}, {S_TONE2, 0.5f}, {S_CUTOFF, 0.55f}, {S_LEVEL, 0.78f}}, {{M_GLUE, 0.3f}});
		add("DPO Fold", "the DPO struck at each note, folded, B into A", 132.f, "Acid 2",
		    F_DPO, {{S_TONE1, 0.3f}, {S_TONE2, 0.25f}, {S_LEVEL, 0.8f}},
		    F_DPO, {{S_TONE1, 0.65f}, {S_TONE2, 0.5f}, {S_LEVEL, 0.78f}}, {{M_ECHOSEND, 0.15f}});
		// (SONS3) after them, on the same page: NEURO, the table on the tempo.
		add("NeuroTbl", "neurofunk: the GROWL table swept by the LFO on the tempo", 172.f, "Roll16",
		    F_NEURO, {{S_TONE1, 0.3f}, {S_LFOSYNC, 1.f}, {S_LFORATE, 0.75f}, {S_LFOWAVE, LW_TRI}, {S_LFODEST, LD_TONE}, {S_LFODEPTH, 0.55f},
		              {S_LFORETRIG, 1.f}, {S_LEVEL, 0.8f}},
		    F_NEURO, {{S_TONE1, 0.6f}, {S_TONE2, 4.5f / 8.f}, {S_CUTOFF, 0.7f}, {S_DRIVE, 0.25f}, {S_LEVEL, 0.78f}}, {{M_GLUE, 0.45f}});
		add("Yoy Wob", "dubstep: the TALK table and the filter wobbling together", 140.f, "Dubstep",
		    F_NEURO, {{S_TONE1, 0.2f}, {S_TONE2, 3.5f / 8.f}, {S_CUTOFF, 0.5f}, {S_RESO, 0.35f},
		              {S_LFOSYNC, 1.f}, {S_LFORATE, 0.7f}, {S_LFOWAVE, LW_SINE}, {S_LFODEST, LD_CUTOFF}, {S_LFODEPTH, 0.7f},
		              {S_LFORETRIG, 1.f}, {S_LEVEL, 0.8f}},
		    F_NEURO, {{S_TONE1, 0.7f}, {S_TONE2, 6.5f / 8.f}, {S_CUTOFF, 0.65f}, {S_LEVEL, 0.78f}}, {{M_GLUE, 0.45f}});
		// (SONS4) after them, on the same page: BASS GTR (its PLAY, BODY, FRET are
		// NATIVE settings: SOURCE 2/2; the factory gives the finger on an electric).
		add("FingrBas", "the electric bass played with the fingers, the neck pickup", 104.f, "Motown",
		    F_BASSGTR, {{S_TONE1, 0.4f}, {S_TONE2, 0.85f}, {S_DECAY, 0.45f}, {S_LEVEL, 0.8f}},
		    F_BASSGTR, {{S_TONE1, 0.15f}, {S_TONE2, 0.1f}, {S_DECAY, 0.4f}, {S_OCTAVE, 3.f}, {S_LEVEL, 0.7f}}, {});
		add("BridgBas", "the electric bass near the bridge, the bridge pickup: funk", 108.f, "Funk",
		    F_BASSGTR, {{S_TONE1, 0.08f}, {S_TONE2, 0.05f}, {S_DECAY, 0.35f}, {S_ACCENT, 0.5f}, {S_LEVEL, 0.8f}},  // (reana3) ACCENT 0.7 -> 0.5: its accented pops went over the 10 V guard (-1.5, -3 dB alone, Position 0.14: no better)
		    F_MOOG, {{S_CUTOFF, 0.4f}, {S_LEVEL, 0.7f}}, {});
		// (v2 moteurs) after them, on the same page: VIRUS, WASP, KICKBASS (their
		// NATIVE settings on SOURCE 2/2; GEN draws them in their styles too).
		add("VirusPsy", "the Virus's full-on bass: a sawtooth, the punch, the filter snapping", 145.f, "Roll16",
		    F_VIRUS, {{S_LEVEL, 0.8f}},
		    F_VIRUS, {{S_TONE1, 0.75f}, {S_TONE2, 0.6f}, {S_CUTOFF, 0.5f}, {S_RESO, 0.45f}, {S_LEVEL, 0.78f}}, {{M_GLUE, 0.3f}});
		add("WaspDirt", "the Wasp's two CMOS oscillators beating, through its own filter", 132.f, "Acid 2",
		    F_WASP, {{S_LEVEL, 0.8f}},
		    F_WASP, {{S_TONE1, 0.5f}, {S_TONE2, 0.9f}, {S_RESO, 0.65f}, {S_DRIVE, 0.35f}, {S_LEVEL, 0.78f}}, {{M_ECHOSEND, 0.15f}});
		add("KickRmbl", "hard techno: a kick tuned to the note, its tail rumbling between the notes", 145.f, "Rumble",
		    F_KICKBASS, {{S_TONE2, 0.5f}, {S_LEVEL, 0.8f}},
		    F_KICKBASS, {{S_TONE1, 0.8f}, {S_TONE2, 0.8f}, {S_DRIVE, 0.3f}, {S_LEVEL, 0.78f}}, {{M_GLUE, 0.4f}});
		// (v9 gen browse, 2026-11-23) The styles of GEN that had no sound in
		// Browse, one each, made by GEN + a hand: the two sounds GEN SOUND draws
		// in the style (drawSounds + genLevelSet, seed 0x5EED<style>), frozen
		// here, the machine's glue / echo set by hand, the nearest line of
		// Lines.hpp. Named as GEN names the style. After the 77 of before (their
		// indices stay): pages 10 and 11 of Browse.
		add("DARKPSY", "dark psy: rolling, low steps, bursts", 150.f, "Roll16",
		    F_ROLLING, {{S_CUTOFF, 0.30f}, {S_RESO, 0.53f}, {S_ENVAMT, 0.59f}, {S_DECAY, 0.30f}, {S_ACCENT, 0.57f}, {S_DRIVE, 0.27f}, {S_TONE1, 0.75f}, {S_TONE2, 0.41f}, {S_LEVEL, 0.72f}},
		    F_ROLLING, {{S_CUTOFF, 0.29f}, {S_RESO, 0.39f}, {S_ENVAMT, 0.53f}, {S_DECAY, 0.18f}, {S_ACCENT, 0.44f}, {S_GLIDE, 0.03f}, {S_TONE1, 0.20f}, {S_TONE2, 0.61f}, {S_LEVEL, 0.73f}},
		    {{M_GLUE, 0.35f}, {M_ECHOSEND, 0.15f}});
		add("FOREST", "forest psy: rolling sixteenths with gaps, short, low", 155.f, "Roll16",
		    F_VIRUS, {{S_CUTOFF, 0.32f}, {S_RESO, 0.34f}, {S_ENVAMT, 0.67f}, {S_DECAY, 0.21f}, {S_ACCENT, 0.52f}, {S_DRIVE, 0.16f}, {S_TONE1, 0.70f}, {S_TONE2, 0.64f}, {S_LEVEL, 0.71f}},
		    F_ACID, {{S_CUTOFF, 0.27f}, {S_RESO, 0.48f}, {S_ENVAMT, 0.49f}, {S_DECAY, 0.24f}, {S_ACCENT, 0.61f}, {S_DRIVE, 0.24f}, {S_SUBLVL, 0.48f}, {S_TONE1, 0.24f}, {S_TONE2, 0.76f}, {S_BODYLVL, 0.95f}, {S_LEVEL, 1.00f}},
		    {{M_GLUE, 0.3f}});
		add("HI-TECH", "hi-tech psy: rolling sixteenths at 180 and more", 185.f, "Roll16",
		    F_SAW, {{S_CUTOFF, 0.52f}, {S_RESO, 0.27f}, {S_ENVAMT, 0.60f}, {S_DECAY, 0.21f}, {S_ACCENT, 0.60f}, {S_DRIVE, 0.13f}, {S_TONE1, 0.42f}, {S_TONE2, 0.57f}, {S_LEVEL, 0.71f}},
		    F_SAW, {{S_CUTOFF, 0.46f}, {S_RESO, 0.20f}, {S_ENVAMT, 0.45f}, {S_DECAY, 0.30f}, {S_ACCENT, 0.49f}, {S_DRIVE, 0.23f}, {S_GLIDE, 0.04f}, {S_TONE1, 0.42f}, {S_TONE2, 0.51f}, {S_LEVEL, 0.71f}},
		    {{M_GLUE, 0.3f}});
		add("AMBIENT", "ambient: long notes held into the next, glides, air", 80.f, "HeldSub",
		    F_SUBHARM, {{S_CUTOFF, 0.30f}, {S_RESO, 0.15f}, {S_ENVAMT, 0.35f}, {S_DECAY, 0.72f}, {S_ACCENT, 0.44f}, {S_DRIVE, 0.10f}, {S_GLIDE, 0.31f}, {S_TONE1, 0.41f}, {S_TONE2, 0.03f}, {S_LEVEL, 0.90f}},
		    F_SUBHARM, {{S_CUTOFF, 0.43f}, {S_RESO, 0.21f}, {S_ENVAMT, 0.22f}, {S_DECAY, 0.63f}, {S_ACCENT, 0.38f}, {S_DRIVE, 0.14f}, {S_GLIDE, 0.37f}, {S_TONE1, 0.34f}, {S_LEVEL, 0.86f}},
		    {{M_ECHOSEND, 0.3f}});
		add("TEKNO", "tribe / tekno: rolling sixteenths round one note", 175.f, "OffKick",
		    F_WASP, {{S_CUTOFF, 0.38f}, {S_RESO, 0.50f}, {S_ENVAMT, 0.48f}, {S_DECAY, 0.22f}, {S_ACCENT, 0.63f}, {S_DRIVE, 0.29f}, {S_GLIDE, 0.04f}, {S_TONE1, 1.00f}, {S_TONE2, 0.83f}, {S_LEVEL, 0.86f}},
		    F_WASP, {{S_CUTOFF, 0.56f}, {S_RESO, 0.50f}, {S_ENVAMT, 0.49f}, {S_DECAY, 0.24f}, {S_ACCENT, 0.57f}, {S_DRIVE, 0.26f}, {S_GLIDE, 0.01f}, {S_TONE1, 1.00f}, {S_TONE2, 0.44f}, {S_LEVEL, 0.90f}},
		    {{M_GLUE, 0.4f}});
		add("HARDTEK", "hardtek: the off-beat and its sixteenths, octave jumps", 180.f, "Rumble",
		    F_ACID, {{S_CUTOFF, 0.31f}, {S_RESO, 0.52f}, {S_ENVAMT, 0.54f}, {S_DECAY, 0.30f}, {S_ACCENT, 0.73f}, {S_DRIVE, 0.35f}, {S_SUBLVL, 0.48f}, {S_TONE1, 0.29f}, {S_TONE2, 0.60f}, {S_BODYLVL, 0.96f}, {S_LEVEL, 1.00f}},
		    F_ACID, {{S_CUTOFF, 0.44f}, {S_RESO, 0.52f}, {S_ENVAMT, 0.72f}, {S_DECAY, 0.22f}, {S_ACCENT, 0.61f}, {S_DRIVE, 0.54f}, {S_SUBLVL, 0.47f}, {S_GLIDE, 0.01f}, {S_TONE2, 0.60f}, {S_BODYLVL, 0.95f}, {S_LEVEL, 1.00f}},
		    {{M_GLUE, 0.4f}});
		add("HARDCORE", "hardcore / gabber: a note with each kick, a stab off the beat", 190.f, "OffBeat",
		    F_SUB808, {{S_CUTOFF, 0.51f}, {S_RESO, 0.32f}, {S_ENVAMT, 0.20f}, {S_DECAY, 0.54f}, {S_ACCENT, 0.55f}, {S_DRIVE, 0.44f}, {S_GLIDE, 0.01f}, {S_TONE1, 0.44f}, {S_TONE2, 0.43f}, {S_LEVEL, 0.35f}},
		    F_SUPERSAW, {{S_CUTOFF, 0.45f}, {S_RESO, 0.22f}, {S_ENVAMT, 0.51f}, {S_DECAY, 0.55f}, {S_ACCENT, 0.64f}, {S_DRIVE, 0.58f}, {S_GLIDE, 0.01f}, {S_TONE1, 0.27f}, {S_TONE2, 0.40f}, {S_LEVEL, 0.50f}},
		    {{M_GLUE, 0.45f}});
		add("HARDSTYL", "hardstyle: the hard bass off the kick (GEN swells it)", 150.f, "OffKick",
		    F_SAW, {{S_CUTOFF, 0.59f}, {S_RESO, 0.29f}, {S_ENVAMT, 0.35f}, {S_DECAY, 0.47f}, {S_ACCENT, 0.68f}, {S_DRIVE, 0.34f}, {S_TONE1, 0.31f}, {S_TONE2, 0.39f}, {S_LEVEL, 0.75f}},
		    F_MS20, {{S_CUTOFF, 0.49f}, {S_RESO, 0.32f}, {S_ENVAMT, 0.55f}, {S_DECAY, 0.32f}, {S_ACCENT, 0.51f}, {S_DRIVE, 0.52f}, {S_GLIDE, 0.02f}, {S_TONE2, 0.84f}, {S_LEVEL, 0.73f}},
		    {{M_GLUE, 0.4f}});
		add("GQOM", "gqom: dark and broken, 3-3-2, a few held notes", 122.f, "Dembow",
		    F_FM, {{S_CUTOFF, 0.55f}, {S_RESO, 0.14f}, {S_ENVAMT, 0.36f}, {S_DECAY, 0.54f}, {S_ACCENT, 0.68f}, {S_DRIVE, 0.24f}, {S_TONE1, 0.00f}, {S_TONE2, 0.38f}, {S_LEVEL, 0.49f}},
		    F_FM, {{S_CUTOFF, 0.49f}, {S_RESO, 0.26f}, {S_ENVAMT, 0.30f}, {S_DECAY, 0.46f}, {S_ACCENT, 0.50f}, {S_DRIVE, 0.41f}, {S_GLIDE, 0.05f}, {S_TONE1, 0.05f}, {S_TONE2, 0.28f}, {S_LEVEL, 0.51f}},
		    {{M_GLUE, 0.3f}});
		add("JERSEY", "Jersey club: the bounce of its kicks, the bass in the gaps", 140.f, "Garage",
		    F_SQUARE, {{S_CUTOFF, 0.58f}, {S_RESO, 0.33f}, {S_ENVAMT, 0.40f}, {S_DECAY, 0.31f}, {S_ACCENT, 0.44f}, {S_DRIVE, 0.10f}, {S_SUBLVL, 0.57f}, {S_TONE1, 0.47f}, {S_TONE2, 0.35f}, {S_BODYLVL, 0.82f}, {S_LEVEL, 1.00f}},
		    F_SQUARE, {{S_CUTOFF, 0.46f}, {S_RESO, 0.30f}, {S_ENVAMT, 0.38f}, {S_DECAY, 0.39f}, {S_ACCENT, 0.47f}, {S_DRIVE, 0.23f}, {S_SUBLVL, 0.57f}, {S_GLIDE, 0.06f}, {S_TONE1, 0.00f}, {S_TONE2, 0.37f}, {S_BODYLVL, 0.83f}, {S_LEVEL, 1.00f}},
		    {{M_GLUE, 0.3f}});
		// (lot 0312) after them (the indices of before stay): PULSAR, a train of
		// windowed pulses, its formant swept by the contour (NATIVE on SOURCE 2/2).
		add("PulsarBs", "pulsar synthesis: a train of grains on the note, the formant opening with each note", 112.f, "Dub",
		    F_PULSAR, {{S_TONE1, 0.3f}, {S_TONE2, 0.6f}, {S_LEVEL, 0.6f}},  // (measured: -11.9 LUFS and the 10 V guard at 0.8 / 0.78)
		    F_PULSAR, {{S_TONE1, 0.6f}, {S_TONE2, 0.35f}, {S_CUTOFF, 0.6f}, {S_LEVEL, 0.58f}}, {{M_ECHOSEND, 0.15f}});
		// (lot 0312) MORSING after them all (the indices of before stay): the jaw
		// harp's boing on the rolling line, the second sound the mouth open.
		add("Morsing", "the jaw harp: a plucked lamella, the mouth moving its formants, the twang", 140.f, "Roll16",
		    F_MORSING, {{S_TONE1, 0.35f}, {S_TONE2, 0.6f}, {S_LEVEL, 0.8f}},
		    F_MORSING, {{S_TONE1, 0.7f}, {S_TONE2, 0.3f}, {S_LEVEL, 0.78f}}, {{M_ECHOSEND, 0.2f}});

		// The levels, from the renders (tools/render_racine.cpp): every patch
		// peaks between 4.5 and 6 V on its pattern, where the TB-303 (3.9 V) and
		// the Minimoog (4.35 V) sit, by the Level of its two sounds only.
		struct Trim {
			const char* name;
			float gain;
		};
		static const Trim kTrims[] = {
			{"Pure Sub", 1.27f},
			{"Trap 808", 0.89f},
			{"HeldSub", 0.80f},
			{"Dembow", 0.88f},
			{"Dub Sub", 0.45f},
			{"OneDrop", 0.65f},
			{"Deep Sin", 1.20f},
			{"Fat Moog", 0.85f},
			{"Motown", 0.81f},
			{"Saw Bass", 0.78f},
			{"PWM 101", 1.92f},
			{"Square", 0.80f},
			{"Hollow", 0.52f},
			{"Acid 303", 0.93f},
			{"Acid Sqk", 1.08f},
			{"AcidSlow", 0.93f},
			{"Acid Sq", 0.86f},
			{"PsyRoll", 3.08f},
			{"PsyTight", 1.25f},
			{"Goa", 1.08f},
			{"TechRmbl", 0.85f},
			{"FM Bass", 0.84f},
			{"Rubber", 0.81f},
			{"DX Slap", 0.40f},
			{"Electro", 0.71f},
			{"DeepHous", 1.05f},
			{"PPG Bass", 0.48f},
			{"SyncBass", 0.74f},
			{"Reese", 0.53f},
			{"Neuro", 0.50f},
			{"Wobble", 1.40f},
			{"Garage", 0.89f},
			{"Growl", 0.38f},
			{"Dist Saw", 0.57f},
			{"Upright", 0.83f},
			{"Fingered", 0.92f},
			{"Picked", 0.78f},
			{"Wood", 1.38f},
			{"SynthPop", 0.87f},
			{"Trance", 0.87f},
			{"Organ", 0.73f},
			{"Donk", 0.76f},
			{"CZ Reso", 0.83f},
			{"West", 0.81f},
			{"Bongo", 0.85f},
			{"X-Growl", 0.68f},
			{"Talker", 1.35f},
			{"Hi Pass", 0.94f},
			// (r1, S3) the twelve of 13/11 (ultime, v2_a), measured as the
			// others (son.md: 4.5 to 12 V before): no patch holds them yet.
			{"MS-20 Sq", 0.62f},
			{"SEM Bass", 0.81f},
			{"OdySync", 0.67f},
			{"ProOne", 0.63f},
			{"101 Sub", 1.63f},
			{"MonoStck", 0.85f},
			{"BIA Kick", 0.63f},
			{"BIA Boom", 0.67f},
			{"BIA Tom", 0.91f},
			{"BIA Ring", 1.15f},
			{"SubHarm", 1.03f},
			{"DPO Fold", 0.59f},
			// (v2 moteurs) from tools/render_racine.cpp (peaks 4.5 .. 6 V)
			{"VirusPsy", 0.35f},
			{"WaspDirt", 0.45f},
		};
		// (r1, S2) "MonoStck" is what its comment says: the two sounds STACKed.
		for (int i = 0; i < f.count; i++)
			if (!std::strcmp(f.p[i].name, "MonoStck"))
				f.p[i].layer = 1;  // LY_STACK
		for (int i = 0; i < f.count; i++)
			for (const Trim& t : kTrims)
				if (!std::strcmp(t.name, f.p[i].name)) {
					// What the Level of the two sounds cannot give (they stop at
					// 1) goes to the machine's Volume.
					float* v = f.p[i].v;
					float top = std::max(v[S_LEVEL], v[kSoundParams + S_LEVEL]) * t.gain;
					float over = std::max(top, 1.f);
					for (int snd = 0; snd < 2; snd++) {
						float& l = v[snd * kSoundParams + S_LEVEL];
						l = clampf(l * t.gain / over, 0.f, 1.f);
					}
					v[M_VOLUME] = clampf(v[M_VOLUME] * over, 0.f, 0.9f);  // the hand keeps room to turn it up
				}
		// (2026-11-17, crash test) Then by loudness, each sound on its own (A
		// and B): the patches were 11.5 LU apart (peaks matched, not loudness)
		// and some sounds A sat 8 dB under their B (TechRmbl, Hi Pass...).
		// dB measured with tools/crash_rythme_racine.cpp ab (each sound alone,
		// its line, 4 bars), towards -23 .. -18 LUFS before the +6 dB of the
		// output (a second pass after it); a quiet sound with sharp crests rises only as far as the
		// guard leaves it room (Wood, Minimal stay a little under).
		struct LoudTrim {
			const char* name;
			float dbA, dbB;
		};
		static const LoudTrim kLoud[] = {
			{"Pure Sub", -4.7f, -3.5f},
			{"Trap 808", -2.9f, -4.7f},
			{"808 Dist", -3.4f, -3.0f},
			{"HeldSub", -3.8f, -4.0f},
			{"Dembow", -2.5f, 0.0f},
			{"OneDrop", -1.7f, 0.0f},
			{"Disco", -2.0f, 3.5f},
			{"Square", 0.0f, 2.3f},
			{"Hollow", 1.1f, 2.5f},
			{"Acid Sqk", 0.0f, -0.9f},
			{"PsyTight", 0.0f, -2.0f},
			{"TechRmbl", 4.0f, -4.6f},
			{"FM Bass", -2.1f, -2.2f},
			{"Rubber", -0.5f, -0.9f},
			{"Electro", 0.0f, 2.7f},
			{"DeepHous", 0.0f, 0.2f},
			{"Minimal", 3.0f, 0.7f},
			{"PPG Bass", 5.4f, 0.8f},
			{"Neuro", 0.0f, -1.0f},
			{"Dubstep", -3.0f, -0.4f},
			{"Wobble", -3.4f, -4.2f},
			{"Garage", 0.0f, -2.3f},
			{"Fuzz Sq", 0.4f, 0.0f},
			{"Wood", 3.5f, 0.0f},
			{"SynthPop", 0.0f, 1.2f},
			{"Organ", -4.7f, -5.5f},
			{"Donk", -2.7f, 0.0f},
			{"CZ Reso", -1.7f, 0.0f},
			{"Bongo", 0.0f, -4.3f},
			{"JP Pro", 0.0f, 0.8f},
			{"Hi Pass", 2.3f, -2.8f},
			{"SEM Bass", -0.3f, -1.6f},
			{"ProOne", 0.3f, 0.0f},
			{"2600 Fat", -1.1f, -1.0f},
			{"Dub Sub", -0.1f, 0.0f},
			{"PsyRoll", -0.5f, -0.5f},
			{"Upright", 0.0f, -0.1f},
			{"Trance", -0.4f, -0.4f},
			{"MonoStck", -0.1f, 0.0f},
			// (2026-11-18, fix2) the sounds of SONS3 / SONS4, measured the same way
			// (NeuroTbl, Yoy Wob 4-5 dB over the median, FingrBas 5 dB under)
			{"NeuroTbl", -7.9f, -8.4f},  // (the guard eats half: measured twice)
			{"Yoy Wob", -8.1f, -9.6f},
			// (reana3) 1.5 dB less (BridgBas 3 dB and ACCENT 0.5): the pluck's attack touched the 10 V guard
			// (BridgBas 2 samples over it, both at 10.00 V with the strip to B)
			{"FingrBas", 3.2f, 4.0f},
			{"BridgBas", -2.7f, -4.2f},  // (reana3) with ACCENT 0.5: 0 samples over the guard (-16.9 LUFS)
		};
		for (int i = 0; i < f.count; i++)
			for (const LoudTrim& t : kLoud)
				if (!std::strcmp(t.name, f.p[i].name)) {
					float* v = f.p[i].v;
					float la = v[S_LEVEL] * std::pow(10.f, t.dbA / 20.f);
					float lb = v[kSoundParams + S_LEVEL] * std::pow(10.f, t.dbB / 20.f);
					float over = std::max(1.f, std::max(la, lb));
					v[S_LEVEL] = clampf(la / over, 0.f, 1.f);
					v[kSoundParams + S_LEVEL] = clampf(lb / over, 0.f, 1.f);
					v[M_VOLUME] = clampf(v[M_VOLUME] * over, 0.f, 1.f);
				}
		// (v10) The v8 battery (tools/v8_rythme_sweep.cpp rpatches, each patch
		// with its line at its tempo, the kick on the side chain): 11.7 LU from
		// Wood to Rubber, 13 sounds at the 10 V guard. The quiet ones up (as far
		// as their crests leave room), the loud ones and those at the guard down
		// (A and B alike); the ten style sounds of v9 into the range of the others.
		// Wood and Minimal stay under: made of crests, the guard leaves them no room.
		static const LoudTrim kV10[] = {
			{"VirusPsy", 3.5f, 3.5f}, {"WaspDirt", 2.5f, 2.5f}, {"KickRmbl", 3.f, 3.f},
			{"Rubber", -1.5f, -1.5f}, {"808 Dist", -1.f, -1.f}, {"HI-TECH", -0.6f, -0.6f}, {"AMBIENT", -0.6f, -0.6f},
			{"HARDSTYL", -0.6f, -0.6f},
			// at the guard
			{"MoogFunk", -1.f, -1.f}, {"Fat Moog", -1.5f, -1.5f}, {"Saw Bass", -1.5f, -1.5f}, {"Hollow", -0.7f, -0.7f},
			{"DX Slap", -1.2f, -1.2f}, {"Dist Saw", -1.5f, -1.5f}, {"Fuzz Sq", -0.7f, -0.7f}, {"Fingered", -1.5f, -1.5f},
			{"Talker", -1.5f, -1.5f}, {"101 Sub", -1.5f, -1.5f}, {"BIA Tom", -3.5f, -3.5f}, {"SubHarm", -2.5f, -2.5f},
			{"FOREST", -2.f, -2.f}, {"Minimal", -1.5f, -1.5f},
			// (lot 0812B, niveaux) The psy basses of the factory, measured again
			// (tools/lot0812b_niveaux.cpp PART_RACINE, c_bass's way): VirusPsy
			// -15.5 / -15.1 and Goa -15.1 / -14.3 LUFS (A / B) against DARKPSY and
			// HI-TECH at -10.9, the median -14.2: VirusPsy +4 dB more (on the 3.5
			// above: both apply), Goa +3 dB. After: VirusPsy -12.9 / -13.4 (its
			// crests at the 10 V guard: +2 dB gave -13.8), Goa -12.3 / -11.9.
			{"VirusPsy", 4.f, 4.f}, {"Goa", 3.f, 3.f},
		};
		for (int i = 0; i < f.count; i++)
			for (const LoudTrim& t : kV10)
				if (!std::strcmp(t.name, f.p[i].name)) {
					float* v = f.p[i].v;
					float la = v[S_LEVEL] * std::pow(10.f, t.dbA / 20.f);
					float lb = v[kSoundParams + S_LEVEL] * std::pow(10.f, t.dbB / 20.f);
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

/// The patch a new RACINE starts on (and Initialize goes back to): PsyRoll,
/// wherever Browse shows it.
inline int defaultPatch() {
	const Factory& f = factory();
	for (int i = 0; i < f.count; i++)
		if (!std::strcmp(f.p[i].name, "PsyRoll"))
			return i;
	return 0;
}

}  // namespace racine
