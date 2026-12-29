#pragma once
// CANOPÉE — (lot 7) every envelope of an engine behind AMPLI.
//
// AMPLI opens on its main page (Attack, Decay, Sustain, Release, Level...); the
// pages after it are the envelopes of the engine edited, always in this order:
// AMP ENV, FILTER ENV, PITCH ENV, MOD ENV. Before, they were where the
// instrument draws them: the Virus's in FILTRE, the pitch EG of the DX7 in MOD,
// the PPG's third one with its LFO...
//
// The pages of an instrument (Host::pages) are not touched: its own module, the
// names of the lanes and the draws of GEN read them. What CANOPÉE shows is an
// arrangement of them (Host::shownPages), made once with the host by the table
// below: a page of the instrument kept, renamed, or replaced by one or several.
// Its controls ARE those of the instrument (the same params, the same names):
// there is no copy of a value. A page with other things on it (FILTER with its
// cutoff, EG+FX) stays where one looks for it, its envelope is on AMPLI too.
// Nothing gets lost: arrangeMissing() counts what the arrangement forgot
// (tests/moteurs/enveloppes.cpp wants 0 for every engine).
//
// Pure C++17, no Rack header; everything here runs with the building of a host.
#include "Hosts.hpp"

namespace canopee {

/// `p` of a row: the page of the instrument itself, whatever is on it.
constexpr int16_t kOwnPage = -2;

/// One page CANOPÉE shows. `in` = the page of the instrument it stands for, or
/// the first of several standing there; `name` nullptr = that page goes away
/// (all its controls are on others). `p`: ids as the instrument's own pages
/// have them, -1 = nothing on this encoder.
struct ShownRow {
	int8_t e;
	const char* in;
	const char* name;
	int16_t p[push::kEncoders];
};

constexpr int16_t kNo = -1;
/// (lot 19) The stages CANOPÉE adds to an engine that lacks them (Host::addEnv).
constexpr int16_t kEnvA = kEnvId + ENV_ATTACK, kEnvD = kEnvId + ENV_DECAY, kEnvS = kEnvId + ENV_SUSTAIN, kEnvR = kEnvId + ENV_RELEASE;
#define OWN_PAGE {kOwnPage, kNo, kNo, kNo, kNo, kNo, kNo, kNo}
#define NO_PAGE {kNo, kNo, kNo, kNo, kNo, kNo, kNo, kNo}
inline const ShownRow* shownRows(int& count) {
	namespace jp = jupiter8;
	namespace p5 = prophet5;
	namespace w = wave22;
	namespace v = virusb;
	namespace j8 = jp8000;
	namespace mp = monopoly;
	namespace ps = ps3100;
	namespace nl = lead2;
	namespace dx = pushdx7::device;
	namespace cz = pushcz101::device;
	constexpr int k6 = pushp6::P_KNOB;
	// clang-format off
	static const ShownRow kRows[] = {
		// One envelope for the filter and the amplifier.
		{E_JUNO, "VCA+ENV", "AMP ENV", OWN_PAGE},
		{E_PROPHET5, "AMPLIFIER", "AMP ENV", OWN_PAGE},
		{E_PROPHET5, "AMPLIFIER", "FILTER ENV", {p5::FILTER_A_PARAM, p5::FILTER_D_PARAM, p5::FILTER_S_PARAM, p5::FILTER_R_PARAM, p5::ENV_AMOUNT_PARAM, p5::PMOD_ENV_PARAM, kNo, kNo}},
		{E_JUPITER8, "ENVELOPES", "AMP ENV", {jp::P_A2, jp::P_D2, jp::P_S2, jp::P_R2, jp::P_ENV2_KEY, jp::P_VCA_LEVEL, jp::P_VCA_LFO, kNo}},
		{E_JUPITER8, "ENVELOPES", "FILTER ENV", {jp::P_A1, jp::P_D1, jp::P_S1, jp::P_R1, jp::P_ENV1_KEY, jp::P_ENV1_POLARITY, jp::P_VCF_ENV, jp::P_VCF_ENV_SEL}},
		{E_PPG, "ENVELOPES", "AMP ENV", {w::P_A2, w::P_D2, w::P_S2, w::P_R2, w::P_ENV2_LOUD, w::P_VL, w::P_KL, kNo}},
		{E_PPG, "ENVELOPES", "FILTER ENV", {w::P_A1, w::P_D1, w::P_S1, w::P_R1, w::P_ENV1_VCF, w::P_ENV1_WAVES, w::P_VF, kNo}},
		{E_PPG, "ENVELOPES", "PITCH ENV", {w::P_ATTACK3, w::P_DECAY3, w::P_ENV3_ATT, w::P_EO, w::P_ES, kNo, kNo, kNo}},
		// The operator is chosen on every page of an operator (DX7Host::kView).
		{E_DX7, "OPERATOR", "OPERATOR", {DX7Host::kView, dx::xop(fm7::OP_OUTPUT_LEVEL), dx::xop(fm7::OP_COARSE), dx::xop(fm7::OP_FINE), dx::xop(fm7::OP_DETUNE), dx::xop(fm7::OP_MODE), dx::xop(fm7::OP_ON), dx::xop(fm7::OP_VELOCITY_SENS)}},
		{E_DX7, "OP EG+SENS", "OP RATES", {DX7Host::kView, dx::xop(fm7::OP_RATE + 0), dx::xop(fm7::OP_RATE + 1), dx::xop(fm7::OP_RATE + 2), dx::xop(fm7::OP_RATE + 3), dx::xop(fm7::OP_RATE_SCALING), dx::xop(fm7::OP_VELOCITY_SENS), dx::xop(fm7::OP_AMP_MOD_SENS)}},
		{E_DX7, "OP EG+SENS", "OP LEVELS", {DX7Host::kView, dx::xop(fm7::OP_LEVEL + 0), dx::xop(fm7::OP_LEVEL + 1), dx::xop(fm7::OP_LEVEL + 2), dx::xop(fm7::OP_LEVEL + 3), dx::xop(fm7::OP_OUTPUT_LEVEL), dx::xop(fm7::OP_ON), kNo}},
		{E_DX7, "OP EG+SENS", "PITCH ENV", {fm7::PARAM_PITCH_RATE + 0, fm7::PARAM_PITCH_RATE + 1, fm7::PARAM_PITCH_RATE + 2, fm7::PARAM_PITCH_RATE + 3, fm7::PARAM_PITCH_LEVEL + 0, fm7::PARAM_PITCH_LEVEL + 1, fm7::PARAM_PITCH_LEVEL + 2, fm7::PARAM_PITCH_LEVEL + 3}},
		{E_DX7, "OP SCALING", "OP SCALING", {DX7Host::kView, dx::xop(fm7::OP_BREAK_POINT), dx::xop(fm7::OP_LEFT_DEPTH), dx::xop(fm7::OP_LEFT_CURVE), dx::xop(fm7::OP_RIGHT_DEPTH), dx::xop(fm7::OP_RIGHT_CURVE), dx::xop(fm7::OP_RATE_SCALING), kNo}},
		{E_DX7, "PITCH EG", nullptr, NO_PAGE},
		{E_POLYSIX, "EG+FX", "AMP ENV", {k6 + p6::K_ATTACK, k6 + p6::K_DECAY, k6 + p6::K_SUSTAIN, k6 + p6::K_RELEASE, k6 + p6::K_EG_INT, pushp6::P_VCAMODE, pushp6::P_ATTENUATOR, kNo}},
		{E_POLYSIX, "EG+FX", "EG+FX", OWN_PAGE},
		{E_VIRUS, "FLT ENV", "FILT MODE", {v::P_FILT1_MODE, v::P_FILT2_MODE, v::P_ROUTING, kNo, kNo, kNo, kNo, kNo}},
		{E_VIRUS, "AMP", "AMP ENV", OWN_PAGE},
		{E_VIRUS, "AMP", "FILTER ENV", {v::P_FLT_ATTACK, v::P_FLT_DECAY, v::P_FLT_SUSTAIN, v::P_FLT_TIME, v::P_FLT_RELEASE, v::P_ENV_AMOUNT, v::P_ENV_AMOUNT2, v::P_VEL_FILT}},
		{E_JP8000, "ENVELOPES", "AMP ENV", {j8::P_AMP_A, j8::P_AMP_D, j8::P_AMP_S, j8::P_AMP_R, j8::P_AMP_LEVEL, j8::P_VEL_LEVEL, kNo, kNo}},
		{E_JP8000, "ENVELOPES", "FILTER ENV", {j8::P_FLT_A, j8::P_FLT_D, j8::P_FLT_S, j8::P_FLT_R, j8::P_FLT_ENV, j8::P_VEL_ENV, j8::P_VEL_CUTOFF, kNo}},
		{E_JP8000, "ENVELOPES", "PITCH ENV", {j8::P_OSC_ENV_A, j8::P_OSC_ENV_D, j8::P_OSC_ENV, j8::P_MOD_DEST, kNo, kNo, kNo, kNo}},
		// The envelope is chosen on every page of an envelope (CZ101Host::kView): the DCA of line 1 first.
		{E_CZ101, "ENV RATES", "ENV ST1-3", {CZ101Host::kView, cz::xrate(0), cz::xlevel(0), cz::xrate(1), cz::xlevel(1), cz::xrate(2), cz::xlevel(2), CZ101Host::kViewSus}},
		{E_CZ101, "ENV RATES", "ENV ST4-6", {CZ101Host::kView, cz::xrate(3), cz::xlevel(3), cz::xrate(4), cz::xlevel(4), cz::xrate(5), cz::xlevel(5), CZ101Host::kViewEnd}},
		{E_CZ101, "ENV RATES", "ENV ST7-8", {CZ101Host::kView, cz::xrate(6), cz::xlevel(6), cz::xrate(7), cz::xlevel(7), CZ101Host::kViewSus, CZ101Host::kViewEnd, kNo}},
		{E_CZ101, "ENV LEVELS", nullptr, NO_PAGE},
		{E_CZ101, "LINE", "LINE", {CZ101Host::kView, cz::xline(0), cz::xline(1), cz101::PARAM_LINE_SELECT, kNo, kNo, kNo, kNo}},
		// GEG: the General Envelope Generator, on the pitch and the cutoff.
		{E_PS3100, "GEG+VCA+VP", "AMP ENV", {ps::ATTACK_PARAM, ps::DECAY_PARAM, ps::SUSTAIN_PARAM, ps::RELEASE_PARAM, ps::EXPAND_PARAM, kNo, kNo, kNo}},
		{E_PS3100, "GEG+VCA+VP", "MOD ENV", {ps::GEG_DELAY_PARAM, ps::GEG_ATTACK_PARAM, ps::GEG_RELEASE_PARAM, ps::GEG_AUTO_PARAM, ps::GEG_POLARITY_PARAM, ps::FM_EXT_PARAM, ps::FCM_EXT_PARAM, ps::KBD_TRIG_PARAM}},
		{E_PS3100, "GEG+VCA+VP", "GEG+VCA+VP", OWN_PAGE},
		{E_MONOPOLY, "VCA+LEVELS", "AMP ENV", {mp::AMP_A_PARAM, mp::AMP_D_PARAM, mp::AMP_S_PARAM, mp::AMP_R_PARAM, mp::TRIGGER_PARAM, mp::AUTO_DAMP_PARAM, kNo, kNo}},
		{E_MONOPOLY, "VCA+LEVELS", "FILTER ENV", {mp::FILTER_A_PARAM, mp::FILTER_D_PARAM, mp::FILTER_S_PARAM, mp::FILTER_R_PARAM, mp::EG_INT_PARAM, kNo, kNo, kNo}},
		{E_MONOPOLY, "VCA+LEVELS", "VCA+LEVELS", OWN_PAGE},
		{E_NORDLEAD, "ENVELOPES", "AMP ENV", {nl::P_A_ATTACK, nl::P_A_DECAY, nl::P_A_SUSTAIN, nl::P_A_RELEASE, nl::P_GAIN, kNo, kNo, kNo}},
		{E_NORDLEAD, "ENVELOPES", "FILTER ENV", {nl::P_F_ATTACK, nl::P_F_DECAY, nl::P_F_SUSTAIN, nl::P_F_RELEASE, nl::P_ENV_AMOUNT, nl::P_VELOCITY, kNo, kNo}},
		{E_NORDLEAD, "ENVELOPES", "MOD ENV", {nl::P_M_ATTACK, nl::P_M_DECAY, nl::P_M_AMOUNT, nl::P_M_DEST, kNo, kNo, kNo, kNo}},
		// The engines of the house.
		{E_CHOIR, "ENVELOPE", "AMP ENV", OWN_PAGE},
		{E_CHIP, "VOLUME", "AMP ENV", OWN_PAGE},
		{E_CHIP, "VOLUME", "PITCH ENV", {synths::chip::CP_SWEEP, synths::chip::CP_SWEEPTIME, kNo, kNo, kNo, kNo, kNo, kNo}},
		{E_HOOVER, "ENVELOPE", "AMP ENV", OWN_PAGE},
		{E_HOOVER, "ENVELOPE", "PITCH ENV", {synths::hoover::HP_DIVE, synths::hoover::HP_DIVETIME, kNo, kNo, kNo, kNo, kNo, kNo}},
		{E_VECTOR, "AMP", "AMP ENV", OWN_PAGE},
		{E_VECTOR, "AMP", "FILTER ENV", {vecsyn::P_FATTACK, vecsyn::P_FDECAY, vecsyn::P_FSUSTAIN, vecsyn::P_FRELEASE, vecsyn::P_ENVAMT, kNo, kNo, kNo}},
		{E_ADDITIVE, "AMP", "AMP ENV", OWN_PAGE},
		{E_ADDITIVE, "AMP", "SPECT ENV", {addpoly::P_SPECATT, addpoly::P_SPECDEC, addpoly::P_SPECENV, kNo, kNo, kNo, kNo, kNo}},
		{E_POLYSEM, "ENVELOPES", "AMP ENV", {polysem::P_ATTACK, polysem::P_DECAY, polysem::P_SUSTAIN, polysem::P_RELEASE, kNo, kNo, kNo, kNo}},
		{E_POLYSEM, "ENVELOPES", "FILTER ENV", {polysem::P_FATTACK, polysem::P_FDECAY, polysem::P_FSUSTAIN, polysem::P_FRELEASE, polysem::P_ENVAMT, kNo, kNo, kNo}},
		{E_CS80, "AMP EG", "AMP ENV", OWN_PAGE},
		{E_CS80, "AMP EG", "LAYER2 ENV", {cs80::P_IIATK, cs80::P_IIDEC, cs80::P_IIREL, cs80::P_IIAL, cs80::P_PORTA, cs80::P_GLISS, kNo, kNo}},
		{E_CS80, "AMP EG", "FILTER ENV", {cs80::P_IL, cs80::P_AL, cs80::P_FATTACK, cs80::P_FDECAY, cs80::P_FRELEASE, kNo, kNo, kNo}},
		{E_CS80, "AMP EG", "MOD ENV", {cs80::P_RINGATK, cs80::P_RINGDEC, cs80::P_RINGDEP, cs80::P_RINGSPD, cs80::P_RING, kNo, kNo, kNo}},
		{E_CS80, "II ENV", nullptr, NO_PAGE},
		{E_GRAINS, "AMP", "AMP ENV", OWN_PAGE},
		{E_VOCODER, "AMP", "AMP ENV", OWN_PAGE},
		{E_HARMO, "AMP", "AMP ENV", OWN_PAGE},
		{E_TERRAIN, "AMP", "AMP ENV", OWN_PAGE},
		{E_TERRAIN, "AMP", "MOD ENV", {terrain::P_SIZEDEC, terrain::P_ENVSIZE, terrain::P_SIZE, kNo, kNo, kNo, kNo, kNo}},
		// ONDE: ENV 1 the loudness, ENV 2 the filters, ENV 3 and ENV 4 by the MATRIX.
		{E_ONDE, "ENV 1 2", "AMP ENV", {onde::envP(0, 0), onde::envP(0, 1), onde::envP(0, 2), onde::envP(0, 3), onde::P_CRV1, onde::P_VELAMP, kNo, kNo}},
		{E_ONDE, "ENV 1 2", "FILTER ENV", {onde::envP(1, 0), onde::envP(1, 1), onde::envP(1, 2), onde::envP(1, 3), onde::P_CRV2, onde::filtP(0, onde::FP_ENVAMT), onde::filtP(1, onde::FP_ENVAMT), kNo}},
		{E_ONDE, "ENV 1 2", "MOD ENV 3", {onde::envP(2, 0), onde::envP(2, 1), onde::envP(2, 2), onde::envP(2, 3), onde::P_CRV3, onde::P_ENVMODE, kNo, kNo}},
		{E_ONDE, "ENV 1 2", "MOD ENV 4", {onde::envP(3, 0), onde::envP(3, 1), onde::envP(3, 2), onde::envP(3, 3), onde::P_CRV4, onde::P_E4VEL, onde::P_ENVMODE + 1, kNo}},
		{E_ONDE, "ENV 3", nullptr, NO_PAGE},
		{E_ONDE, "ENV 4", nullptr, NO_PAGE},
		{E_TX81Z, "AMP", "AMP ENV", OWN_PAGE},
		{E_TX81Z, "AMP", "MOD ENV", {tx81z::P_MATTACK, tx81z::P_MDECAY, tx81z::P_MSUSTAIN, tx81z::P_ENVIDX, tx81z::P_VELIDX, kNo, kNo, kNo}},
		{E_RARE, "AMP", "AMP ENV", OWN_PAGE},
		{E_RARE, "AMP", "FILTER ENV", {rare::P_FATTACK, rare::P_FDECAY, rare::P_FSUS, rare::P_ENVAMT, kNo, kNo, kNo, kNo}},
		{E_SCANNED, "AMP", "AMP ENV", OWN_PAGE},
		{E_EIGHTY, "AMP", "AMP ENV", OWN_PAGE},
		{E_EIGHTY, "AMP", "FILTER ENV", {eighty::P_FATTACK, eighty::P_FDECAY, eighty::P_FSUS, eighty::P_ENVAMT, kNo, kNo, kNo, kNo}},
		{E_DIGITAL, "AMP", "AMP ENV", OWN_PAGE},
		{E_DIGITAL, "AMP", "FILTER ENV", {digital::P_FATTACK, digital::P_FDECAY, digital::P_FSUS, digital::P_ENVAMT, digital::P_ENVTONE, kNo, kNo, kNo}},
		// (lot 19) The engines with no envelope page: their own stages, and those CANOPÉE adds
		// (Host::addEnv). The Solina, which has no page at all: arrangePages().
		{E_TINE, "HAMMER+DMP", "AMP ENV", {kEnvA, keys::EPP_DECAY, kEnvS, keys::EPP_RELEASE, keys::EPP_LEVEL, keys::EPP_VELOCITY, kNo, kNo}},
		{E_TINE, "HAMMER+DMP", "HAMMER+DMP", OWN_PAGE},
		{E_REED, "HAMMER+DMP", "AMP ENV", {kEnvA, keys::EPP_DECAY, kEnvS, keys::EPP_RELEASE, keys::EPP_LEVEL, keys::EPP_VELOCITY, kNo, kNo}},
		{E_REED, "HAMMER+DMP", "HAMMER+DMP", OWN_PAGE},
		{E_ORGAN, "PREAMP", "AMP ENV", {kEnvA, keys::OGP_PERCDECAY, kEnvS, kEnvR, keys::OGP_LEVEL, keys::OGP_VELOCITY, keys::OGP_PERC, keys::OGP_CLICK}},
		{E_ORGAN, "PREAMP", "PREAMP", OWN_PAGE},
		{E_BOWED, "BOW", "BOW", OWN_PAGE},
		{E_BOWED, "BOW", "AMP ENV", {bowed::P_ATTACK, bowed::P_RING, kEnvS, bowed::P_RELEASE, bowed::P_VOLUME, bowed::P_ACCENT, kNo, kNo}},
		{E_WINDS, "MOUTH", "MOUTH", OWN_PAGE},
		{E_WINDS, "MOUTH", "AMP ENV", {winds::P_ATTACK, kEnvD, winds::P_BREATH, winds::P_RELEASE, winds::P_VOLUME, winds::P_TONGUE, kNo, kNo}},
		{E_PIANO, "DAMPERS", "AMP ENV", {kEnvA, cordes::piano::PP_DECAY, kEnvS, cordes::piano::PP_RELEASE, cordes::piano::PP_LEVEL, cordes::piano::PP_VELOCITY, kNo, kNo}},
		{E_PIANO, "DAMPERS", "DAMPERS", OWN_PAGE},
		{E_PLUCK, "PLUCK", "PLUCK", OWN_PAGE},
		{E_PLUCK, "PLUCK", "AMP ENV", {kEnvA, cordes::pluck::PL_DECAY, kEnvS, cordes::pluck::PL_RELEASE, cordes::pluck::PL_LEVEL, cordes::pluck::PL_VELOCITY, kNo, kNo}},
		{E_MALLET, "DAMPERS", "AMP ENV", {kEnvA, cordes::mallet::MP_DECAY, kEnvS, cordes::mallet::MP_RELEASE, cordes::mallet::MP_LEVEL, cordes::mallet::MP_VELOCITY, kNo, kNo}},
		{E_MALLET, "DAMPERS", "DAMPERS", OWN_PAGE},
		{E_DRONES, "BELLOWS", "AMP ENV", {drones::P_ATTACK, kEnvD, kEnvS, drones::P_RELEASE, drones::P_LEVEL, kNo, kNo, kNo}},
		{E_DRONES, "BELLOWS", "BELLOWS", OWN_PAGE},
		{E_SPEAK, "VOICE", "VOICE", OWN_PAGE},
		{E_SPEAK, "VOICE", "AMP ENV", {srcvox::speak::P_ATTACK, kEnvD, kEnvS, srcvox::speak::P_RELEASE, srcvox::speak::P_LEVEL, kNo, kNo, kNo}},
		{E_FARFISA, "PREAMP", "AMP ENV", {farfisa::P_ATTACK, farfisa::P_PERCDEC, kEnvS, farfisa::P_RELEASE, farfisa::P_LEVEL, farfisa::P_PERC, kNo, kNo}},
		{E_FARFISA, "PREAMP", "PREAMP", OWN_PAGE},
	};
	// clang-format on
	count = static_cast<int>(sizeof(kRows) / sizeof(kRows[0]));
	return kRows;
}
#undef OWN_PAGE
#undef NO_PAGE

/// The control `id` of the pages `own` (its name, how it reads), or one a host
/// adds to them (Host::viewControl: the operator, the envelope; Host::envControl: the volume
/// envelope CANOPÉE adds); nothing = none.
inline core::DeviceControl shownControl(const Host& h, const core::DeviceMap& own, int id) {
	if (id < 0)
		return core::kDeviceNone;
	core::DeviceControl dc = core::kDeviceNone;
	if (h.viewControl(id, dc) || h.envControl(id, dc))
		return dc;
	for (int pg = 0; pg < own.count; pg++)
		for (const core::DeviceControl& c : own.pages[pg].control)
			if (c.param == id)
				return c;
	return core::kDeviceNone;
}

/// Host::shownPages, made once (makeHost: the UI thread, it allocates).
inline void arrangePages(Host& h) {
	int rows = 0;
	const ShownRow* row = shownRows(rows);
	const int maps = h.pageMaps();
	h.pageSets.clear();
	h.pageSets.resize(static_cast<size_t>(maps > 0 ? maps : 0));
	for (int i = 0; i < maps; i++) {
		const core::DeviceMap& own = h.pageMap(i);
		Host::PageSet& set = h.pageSets[static_cast<size_t>(i)];
		set.own = own.pages;
		for (int k = 0; k < own.count; k++) {
			const core::DevicePage& page = own.pages[k];
			bool stood = false;
			for (int r = 0; r < rows; r++) {
				if (row[r].e != h.engine || std::strcmp(row[r].in, page.name) != 0)
					continue;
				stood = true;
				if (!row[r].name)
					continue;
				core::DevicePage made = page;
				made.name = row[r].name;
				bool any = row[r].p[0] == kOwnPage;
				if (!any)
					for (int e = 0; e < push::kEncoders; e++) {
						made.control[e] = shownControl(h, own, row[r].p[e]);
						any = any || made.control[e].param >= 0;
					}
				if (any)  // a model with no filter (RARE, DIGITAL...) has no FILTER ENV
					set.page.push_back(made);
			}
			if (!stood)
				set.page.push_back(page);
		}
		if (h.engine == E_SOLINA) {  // (lot 19) no page of its own: this one alone
			core::DevicePage made;
			made.name = "AMP ENV";
			for (core::DeviceControl& c : made.control)
				c = core::kDeviceNone;
			made.control[0] = core::DeviceControl{pushsolina::P_CRESCENDO, "Cresc", core::DEV_PERCENT, nullptr};
			made.control[1] = shownControl(h, own, kEnvD);
			made.control[2] = shownControl(h, own, kEnvS);
			made.control[3] = core::DeviceControl{pushsolina::P_SUSTAIN, "Release", core::DEV_PERCENT, nullptr};  // the SUSTAIN of its panel
			made.control[4] = core::DeviceControl{pushsolina::P_VOLUME, "Volume", core::DEV_PERCENT, nullptr};
			set.page.push_back(made);
		}
		// (29/12) Buttons of the instrument that no encoder of its pages has: only its sounds could set them.
		const auto buttons = [&](const char* name, std::initializer_list<core::DeviceControl> list) {
			core::DevicePage made;
			made.name = name;
			for (core::DeviceControl& c : made.control)
				c = core::kDeviceNone;
			std::copy(list.begin(), list.end(), made.control);
			set.page.push_back(made);
		};
		if (h.engine == E_JUNO)
			buttons("WAVES", {{pushjuno::P_SAW, "Saw", core::DEV_SWITCH, "OFF|ON"}, {pushjuno::P_PULSE, "Pulse", core::DEV_SWITCH, "OFF|ON"}});
		if (h.engine == E_SOLINA)
			buttons("REGISTERS", {{pushsolina::P_CONTRA_BASS, "C.Bass", core::DEV_SWITCH, "OFF|ON"}, {pushsolina::P_CELLO, "Cello", core::DEV_SWITCH, "OFF|ON"},
			                      {pushsolina::P_VIOLA, "Viola", core::DEV_SWITCH, "OFF|ON"}, {pushsolina::P_VIOLIN, "Violin", core::DEV_SWITCH, "OFF|ON"},
			                      {pushsolina::P_TRUMPET, "Trumpet", core::DEV_SWITCH, "OFF|ON"}, {pushsolina::P_HORN, "Horn", core::DEV_SWITCH, "OFF|ON"},
			                      {pushsolina::P_MODULATION, "Ensembl", core::DEV_SWITCH, "OFF|ON"}});
		set.map.pages = set.page.data();
		set.map.count = static_cast<int>(set.page.size());
	}
}

/// How many controls of the instrument's own pages the arrangement of map `i`
/// does not show, and how many ids of the table no page of the instrument has,
/// whatever its model (a slip of the table): 0 for every engine.
inline int arrangeMissing(const Host& h, int i) {
	if (i < 0 || i >= static_cast<int>(h.pageSets.size()))
		return -1;
	const core::DeviceMap& own = h.pageMap(i);
	const core::DeviceMap& shown = h.pageSets[static_cast<size_t>(i)].map;
	int missing = 0;
	for (int pg = 0; pg < own.count; pg++)
		for (const core::DeviceControl& c : own.pages[pg].control)
			if (c.param >= 0 && !shown.reaches(c.param) && !h.viewCovers(c.param))
				missing++;
	int rows = 0;
	const ShownRow* row = shownRows(rows);
	for (int r = 0; r < rows; r++)
		if (row[r].e == h.engine && row[r].name && row[r].p[0] != kOwnPage)
			for (int16_t id : row[r].p)
				if (id >= 0 && shownControl(h, own, id).param < 0 && shownControl(h, h.allPages(), id).param < 0)
					missing++;
	return missing;
}

/// The page of the arrangement (1..) that has what page `pg` (1..) of the
/// instrument has: the same name, else its first control; 0 = none.
inline int shownFromOwn(const Host& h, int pg) {
	const core::DevicePage* page = h.pages().at(pg);
	const core::DeviceMap& m = h.shownPages();
	if (!page)
		return 0;
	for (int k = 0; k < m.count; k++)
		if (std::strcmp(m.pages[k].name, page->name) == 0)
			return k + 1;
	for (const core::DeviceControl& c : page->control)
		if (c.param >= 0)
			for (int k = 0; k < m.count; k++)
				for (const core::DeviceControl& d : m.pages[k].control)
					if (d.param == c.param)
						return k + 1;
	return 0;
}

}  // namespace canopee
