#pragma once
// The machines Push Knobs knows by itself.
//
// Put a Knobs module directly next to one of these modules and its eight
// encoders take the eight controls a player touches most on that machine,
// with nothing to learn. The table is plain data, free of <rack.hpp>, so that
// tests/ checks it with the host compiler; Knobs.cpp does the Rack side (the
// neighbour, its paramQuantities).
//
// One entry per module: the slugs of its plugin and of its model (as in the
// plugin.json of the replica), the name of the hardware, and eight controls.
// A control is the id of a Rack param of that module AND the name the module
// gives that param: Knobs takes a control only when the neighbour has a param
// with that id and exactly that name, so a replica whose params have moved
// loses that encoder instead of having a wrong control turned. The ids and the
// names were read in each replica's source (src/<Model>.cpp in its folder
// under "Desktop/machines vcv": the ParamId enum and its configParam /
// configSwitch calls).
//
// To add a machine: one more entry, anywhere in the table. A slot left empty
// is {-1, "", ""}. Momentary buttons are never mapped: an encoder has nothing
// to do with them.
//
// What the user learned by hand always wins: see source().
#include "Guide.hpp"

#include <cstdint>
#include <cstdio>
#include <cstring>

namespace knobsmap {

constexpr int kControls = 8;

struct Control {
	int paramId;        // -1 = nothing on this encoder
	const char* name;   // the param's name in the module, byte for byte
	const char* label;  // on the Push display, <= 8 ASCII characters
};

struct Machine {
	const char* plugin;  // plugin slug
	const char* model;   // model slug
	const char* slot;    // on Core's instrument line, <= 8 characters
	const char* title;   // on the display of Knobs, <= 17 characters
	Control controls[kControls];
};

constexpr Control kNone = {-1, "", ""};

constexpr Machine kMachines[] = {
	// --- effects ------------------------------------------------------------------
	{"SpaceEcho201", "SpaceEcho201", "RE-201", "RE-201 Space Echo", {
		{7, "Repeat rate (vitesse de la bande)", "Rate"}, {8, "Intensity (nombre de répétitions)", "Intens"},
		{9, "Echo volume", "Echo Vol"}, {6, "Reverb volume", "Reverb"},
		{4, "Bass (graves de l'écho)", "Bass"}, {5, "Treble (aigus de l'écho)", "Treble"},
		{3, "Mode selector", "Mode"}, {2, "Instrument volume", "Input"}}},
	// No knob on a Dimension D: its four mode keys and its switches.
	{"ClassicFX", "Dimension320", "DIM D", "Dimension D", {
		{1, "Dimension mode 1", "Mode 1"}, {2, "Dimension mode 2", "Mode 2"},
		{3, "Dimension mode 3", "Mode 3"}, {4, "Dimension mode 4", "Mode 4"},
		{5, "Bypass", "Bypass"}, {7, "Input mode", "Mono"}, kNone, kNone}},
	{"ClassicFX", "Phase90", "PHASE 90", "MXR Phase 90", {
		{0, "Speed", "Speed"}, {1, "Foot switch", "On"}, kNone, kNone, kNone, kNone, kNone, kNone}},
	{"ClassicFX", "Delay2", "DM-2", "Boss DM-2 Delay", {
		{0, "Repeat rate (retard)", "Rate"}, {2, "Intensity (nombre de répétitions)", "Intens"},
		{1, "Echo (volume de l'écho)", "Echo"}, {3, "Pedal switch", "On"}, kNone, kNone, kNone, kNone}},
	{"DriveFX", "Screamer808", "TS808", "Tube Screamer", {
		{0, "Overdrive", "Drive"}, {1, "Tone", "Tone"}, {2, "Level", "Level"},
		{3, "Interrupteur au pied", "On"}, kNone, kNone, kNone, kNone}},
	{"DriveFX", "Rat", "RAT", "ProCo Rat", {
		{0, "Distortion", "Dist"}, {1, "Filter", "Filter"}, {2, "Volume", "Volume"},
		{3, "Interrupteur au pied", "On"}, kNone, kNone, kNone, kNone}},
	{"DriveFX", "LowPass101", "MF-101", "MF-101 Lowpass", {
		{0, "Cutoff", "Cutoff"}, {1, "Resonance", "Reso"}, {4, "Envelope amount", "Env Amt"}, {3, "Drive", "Drive"},
		{2, "Mix", "Mix"}, {5, "Pente du filtre", "Poles"}, {6, "Enveloppe", "Env Spd"},
		{7, "Interrupteur au pied", "On"}}},
	{"ModFX", "Vibe", "UNI-VIBE", "Uni-Vibe", {
		{3, "Speed (pédale)", "Speed"}, {1, "Intensity", "Intens"}, {0, "Volume", "Volume"},
		{2, "Chorus / Vibrato", "Cho/Vib"}, kNone, kNone, kNone, kNone}},
	{"ModFX", "MemoryDelay", "MEM MAN", "Deluxe Memory Man", {
		{3, "Delay", "Delay"}, {2, "Feedback", "Feedback"}, {1, "Blend", "Blend"},
		{4, "Chorus-Vibrato (profondeur)", "Mod Dpth"}, {0, "Level (gain du préampli)", "Level"},
		{5, "Chorus-Vibrato (vitesse)", "Cho/Vib"}, {6, "Footswitch", "On"}, kNone}},
	{"StudioFX", "Leveler2A", "LA-2A", "Teletronix LA-2A", {
		{1, "Peak reduction", "Peak Red"}, {0, "Gain", "Gain"}, {2, "Limit / Compress", "Lim/Comp"},
		{3, "Meter", "Meter"}, kNone, kNone, kNone, kNone}},
	{"StudioFX", "ProgramEQ1A", "EQP-1A", "Pultec EQP-1A", {
		{0, "Low boost", "Lo Boost"}, {1, "Low attenuation", "Lo Atten"}, {5, "Low frequency", "Lo Freq"},
		{2, "High boost", "Hi Boost"}, {4, "Bandwidth", "Bandwdth"}, {6, "High frequency", "Hi Freq"},
		{3, "High attenuation", "Hi Atten"}, {7, "Attenuation select", "Attn Sel"}}},
	// Two stepped cut-offs and two switches: the whole panel of the Altec.
	{"StudioFX", "CutFilter9067B", "9067B", "Altec 9067B", {
		{1, "Lo freq cut off", "Lo Cut"}, {2, "Hi freq cut off", "Hi Cut"}, {3, "Sections", "Sections"},
		{0, "Filter", "In"}, kNone, kNone, kNone, kNone}},
	{"StudioFX", "Limiter2254", "2254", "Neve 2254/A", {
		{0, "Compress threshold", "Thresh"}, {1, "Compress ratio", "Ratio"}, {2, "Compress recovery", "Cmp Rec"},
		{3, "Gain make up", "Make Up"}, {4, "Limit level", "Lim Lvl"}, {5, "Limit recovery", "Lim Rec"},
		{7, "Compress", "Compress"}, {6, "Limit", "Limit"}}},
	// The four bands from the lowest, each with its frequency then its gain.
	{"StudioFX", "Equalizer550B", "550B", "API 550B", {
		{6, "Low frequency", "Lo Freq"}, {7, "Low gain", "Lo Gain"}, {4, "Low-mid frequency", "LM Freq"},
		{5, "Low-mid gain", "LM Gain"}, {2, "Mid-high frequency", "HM Freq"}, {3, "Mid-high gain", "HM Gain"},
		{0, "High frequency", "Hi Freq"}, {1, "High gain", "Hi Gain"}}},
	// The six sliders of the remote head, then the two that set the balance.
	{"Reverb224", "Reverb224", "LEX 224", "Lexicon 224", {
		{0, "Bass (durée de réverbération des graves)", "Bass"},
		{1, "Mid (durée de réverbération des médiums et aigus)", "Mid"},
		{2, "Crossover (fréquence de partage Bass / Mid)", "Crossovr"},
		{3, "Treble decay (fréquence au-dessus de laquelle le son s'éteint vite)", "Treble"},
		{4, "Depth (distance apparente) ; Shift allumé : Diffusion", "Depth"},
		{5, "Pre-delay (retard avant la réverbération)", "PreDelay"},
		{30, "Mix son direct / réverbération (ajouté)", "Mix"}, {29, "Output level (niveau de sortie)", "Out Lvl"}}},

	// --- synthesizers -------------------------------------------------------------
	{"Poly6", "Poly6", "POLYSIX", "Korg Polysix", {
		{2, "VCF Cutoff (fréquence de coupure)", "Cutoff"}, {3, "VCF Resonance (résonance)", "Reso"},
		{4, "VCF EG Intensity (modulation par l'enveloppe)", "EG Int"}, {9, "EG Attack (attaque)", "Attack"},
		{10, "EG Decay (chute)", "Decay"}, {11, "EG Sustain (maintien)", "Sustain"},
		{12, "EG Release (extinction)", "Release"}, {8, "MG Level (profondeur)", "MG Level"}}},
	{"StringEnsemble", "StringEnsemble", "SOLINA", "Solina Strings", {
		{7, "Crescendo", "Cresc"}, {8, "Sustain Length (durée du maintien)", "Sustain"}, {9, "Volume", "Volume"},
		{6, "Volume Bass (volume de la basse)", "Bass Vol"}, {2, "Viola (alto, 8')", "Viola"},
		{3, "Violin (violon, 4')", "Violin"}, {4, "Trumpet (trompette, 8')", "Trumpet"},
		{10, "Modulation (ensemble)", "Ensemble"}}},
	{"Mono101", "Mono101", "SH-101", "Roland SH-101", {
		{12, "VCF Freq (fréquence de coupure, KYBD à 0)", "Cutoff"}, {13, "VCF Res (résonance)", "Reso"},
		{14, "VCF Env", "Env Mod"}, {19, "Env A (attaque)", "Attack"},
		{20, "Env D (déclin, constante de temps)", "Decay"}, {21, "Env S (niveau de maintien)", "Sustain"},
		{22, "Env R (relâchement, constante de temps)", "Release"}, {1, "LFO / Clock rate (vitesse)", "LFO Rate"}}},
	{"Mono20", "Mono20", "MS-20", "Korg MS-20", {
		{10, "Passe-haut : Cutoff frequency (fréquence de coupure)", "HP Cut"}, {11, "Passe-haut : Peak (résonance)", "HP Peak"},
		{12, "Passe-bas : Cutoff frequency (fréquence de coupure)", "LP Cut"}, {13, "Passe-bas : Peak (résonance)", "LP Peak"},
		{19, "Passe-bas, cutoff frequency modulation : EG2/EXT", "LP EG2"},
		{27, "EG 2 : Decay time (constante de temps du déclin)", "EG2 Dec"},
		{18, "Passe-bas, cutoff frequency modulation : MG/T.EXT", "LP MG"},
		{21, "Modulation generator : Frequency (vitesse)", "MG Freq"}}},
	{"Expander2", "Expander2", "SEM", "Oberheim SEM", {
		{9, "VCF Frequency (fréquence de coupure)", "Cutoff"}, {10, "VCF Resonance (résonance, Q)", "Reso"},
		{13, "Notch (type de filtre)", "LP-N-HP"}, {11, "VCF Modulation", "VCF Mod"},
		{21, "ENV 2 Decay (constante de temps du déclin et du relâchement)", "Env2 Dec"},
		{17, "ENV 1 Attack (temps de montée)", "Env1 Atk"},
		{18, "ENV 1 Decay (constante de temps du déclin et du relâchement)", "Env1 Dec"}, {23, "LFO (vitesse)", "LFO Rate"}}},
	{"Easel", "Easel208", "EASEL", "Buchla Easel", {
		{39, "Hauteur", "Pitch"}, {41, "Timbre", "Timbre"}, {36, "Waveshape", "Waveshap"},
		{30, "Fréquence de l'oscillateur de modulation", "ModFreq"}, {32, "Indice de modulation", "ModIndx"},  // (corr surface, B2) the Push's labels
		{46, "Level 1", "Gate 1"}, {17, "Chute", "Decay"}, {22, "Période", "Period"}}},
	{"Subharmonicon", "Subharmonicon", "SUBHARM", "Subharmonicon", {
		{26, "VCO 1 : fréquence", "VCO 1"}, {27, "VCO 2 : fréquence", "VCO 2"}, {48, "Cutoff", "Cutoff"},
		{49, "Resonance", "Reso"}, {50, "VCF EG amount", "EG Amt"}, {53, "VCF decay", "VCF Dec"},
		{55, "VCA decay", "VCA Dec"}, {20, "Tempo", "Tempo"}}},
	{"Labyrinth", "Labyrinth", "LABYRNTH", "Moog Labyrinth", {
		{0, "VCO FREQUENCY", "VCO Freq"}, {4, "MOD VCO FREQUENCY", "Mod Freq"}, {3, "MOD→VCO FM AMT", "FM Amt"},
		{12, "VCW FOLD", "Fold"}, {16, "VCF CUTOFF", "Cutoff"}, {19, "RESONANCE", "Reso"},
		{32, "EG2 (VCA) DECAY", "VCA Dec"}, {26, "CORRUPT (SEQ1)", "Corrupt1"}}},
	{"Lead2", "Lead2", "NORDLEAD", "Nord Lead 2", {
		{9, "Filter frequency", "Freq"}, {10, "Filter resonance", "Reso"}, {11, "Filter env amount", "Env Amt"},
		{17, "Filter decay", "F Decay"}, {21, "Amp decay", "A Decay"}, {23, "Amp release", "A Rel"},
		{39, "Portamento", "Porta"}, {4, "FM amount", "FM Amt"}}},
	{"Prophet5", "Prophet5", "PROPHET5", "Prophet-5", {
		{16, "Cutoff", "Cutoff"}, {17, "Resonance", "Reso"}, {18, "Env Amount", "Env Amt"}, {21, "Filter Decay", "F Decay"},
		{24, "Amp Attack", "A Attack"}, {27, "Amp Release", "A Rel"}, {39, "PMod OscB", "PM OscB"}, {32, "LFO Freq", "LFO Freq"}}},
	{"Jupiter8", "Jupiter8", "JUPITER8", "Roland Jupiter-8", {
		{16, "VCF cutoff", "Cutoff"}, {17, "VCF resonance", "Reso"}, {19, "VCF env mod", "VCF Env"},
		{25, "ENV-1 decay", "Decay 1"}, {28, "ENV-2 attack", "Attack 2"}, {29, "ENV-2 decay", "Decay 2"},
		{31, "ENV-2 release", "Rel 2"}, {63, "Voice spread", "Spread"}}},
	{"Ps3100", "Ps3100", "PS-3100", "Korg PS-3100", {
		{0, "Cutoff", "Cutoff"}, {1, "Peak", "Peak"}, {2, "Expand", "Expand"}, {4, "Attack", "Attack"},
		{5, "Decay", "Decay"}, {8, "Reso Intensity", "ResoInt"}, {21, "MG2 Freq", "MG2Freq"}, {50, "Final Volume", "Fin Vol"}}},
	// The two controls of oscillator 1 change meaning with its waveform (Detune
	// and Mix on the Super Saw): Knobs does not know it, and names them as the
	// params do.
	{"Jp8000", "Jp8000", "JP-8000", "Roland JP-8000", {
		{16, "Cutoff Freq", "Cutoff"}, {17, "Resonance", "Reso"}, {19, "Filter Env Depth", "Flt Env"},
		{25, "Filter Decay", "F Decay"}, {1, "Osc 1 Control 1", "Ctrl 1"}, {2, "Osc 1 Control 2", "Ctrl 2"},
		{31, "Amp Release", "A Rel"}, {54, "Delay Level", "Dly Lvl"}}},
	{"Model2600", "Model2600", "ARP 2600", "ARP 2600", {
		{24, "VCF Freq", "Cutoff"}, {26, "VCF Resonance", "Reso"}, {32, "VCF Ctl ADSR", "Env Amt"}, {40, "ADSR Attack", "Attack"},
		{41, "ADSR Decay", "Decay"}, {42, "ADSR Sustain", "Sustain"}, {43, "ADSR Release", "Release"}, {64, "Portamento", "Porta"}}},
	{"Odyssey", "Odyssey", "ODYSSEY", "ARP Odyssey", {
		{38, "VCF Freq", "VCF Freq"}, {39, "VCF Resonance", "Reso"}, {44, "VCF Mod 3", "VCF Env"}, {52, "ADSR Decay", "ADSRDec"},
		{50, "AR Release", "AR Rel"}, {36, "Mix VCO2", "MixVCO2"}, {20, "Portamento", "Portamnt"}, {24, "LFO Freq", "LFO Freq"}}},
	{"Wasp", "Wasp", "WASP", "EDP Wasp", {
		{8, "Filter freq", "Freq"}, {9, "Filter Q", "Q"}, {10, "Filter band", "Band"}, {12, "Filter env", "Env>Flt"},
		{20, "Ctrl decay", "C Decay"}, {17, "VCA decay", "Decay"}, {11, "Filter LFO", "LFO>Flt"}, {13, "LFO freq", "LFO Freq"}}},

	// --- rhythm boxes -------------------------------------------------------------
	{"RhythmBoxes", "Compu78", "CR-78", "Roland CR-78", {
		{34, "Tempo", "Tempo"}, {28, "Volume", "Volume"}, {29, "Balance", "Balance"}, {33, "Accent", "Accent"},
		{30, "Cymbal/Hi-hat metallic beat", "Metal"}, {31, "Add voice: tambourine", "Tamb"},
		{32, "Add voice: guiro", "Guiro"}, {24, "Variation", "Variatn"}}},
	{"RhythmBoxes", "Drumatix606", "TR-606", "Roland TR-606", {
		{6, "Tempo", "Tempo"}, {0, "Accent", "Accent"}, {1, "Bass Drum", "BD"}, {2, "Snare Drum", "SD"},
		{3, "L.H. Tom", "Toms"}, {4, "Cymbal", "Cymbal"}, {5, "O.C. Hihat", "Hihat"}, {9, "Volume", "Volume"}}},

	// --- drones (folder DRONES) -----------------------------------------------------
	// The four sliders, then the three switches of the Poti expander. The MODE
	// button is momentary.
	{"DroneTools", "Batumi", "BATUMI", "Batumi", {
		{0, "Curseur 1", "Freq 1"}, {1, "Curseur 2", "Freq 2"}, {2, "Curseur 3", "Freq 3"}, {3, "Curseur 4", "Freq 4"},
		{5, "Poti — RESET / SYNC", "Rst/Sync"}, {6, "Poti — forme d'onde assignable, interrupteur du haut", "Assign 1"},
		{7, "Poti — forme d'onde assignable, interrupteur du bas", "Assign 2"}, kNone}},
	// Two controls in all.
	{"DroneTools", "Ochd", "OCHD", "Ochd", {
		{0, "Rate (vitesse des huit LFO)", "Rate"}, {1, "Atténuverteur du CV", "CV Att"}, kNone, kNone, kNone, kNone, kNone, kNone}},
	// ROTATE is an endless knob (its param has no travel an encoder could cover)
	// and the LOCK buttons are momentary: neither is here.
	{"DroneTools", "SMR", "SMR", "4ms SMR", {
		{14, "RES (Q) : résonance", "Res Q"}, {17, "Spread : écart entre les canaux", "Spread"},
		{16, "Morph : durée du fondu", "Morph"}, {12, "Freq Nudge, canaux impairs", "Nudge135"},
		{13, "Freq Nudge, canaux pairs", "Nudge246"}, {18, "135 | 1", "135 | 1"}, {19, "6 | 246", "6 | 246"},
		{22, "Fast | Slow", "Env Spd"}}},

	// --- Buchla 200 (folder BUCHLA200) ----------------------------------------------
	{"Series200", "Uncertainty266", "266", "Buchla 266", {
		{0, "Fluctuating 1 : probable rate of change", "Fluct 1"}, {1, "Fluctuating 2 : probable rate of change", "Fluct 2"},
		{2, "Quantized : quantization (états)", "States"}, {3, "Stored : probability (low - high)", "Stored P"},
		{4, "Integrator : time constant", "Integr"}, kNone, kNone, kNone}},
	{"Series200", "Function281", "281", "Buchla 281", {
		{0, "A : attack", "A Attack"}, {4, "A : decay", "A Decay"}, {1, "B : attack", "B Attack"}, {5, "B : decay", "B Decay"},
		{2, "C : attack", "C Attack"}, {6, "C : decay", "C Decay"}, {3, "D : attack", "D Attack"}, {7, "D : decay", "D Decay"}}},
	{"Series200", "Gate292", "292", "Buchla 292", {
		{0, "A : control (zero - max)", "Level A"}, {1, "B : control (zero - max)", "Level B"},
		{2, "C : control (zero - max)", "Level C"}, {3, "D : control (zero - max)", "Level D"},
		{4, "A : mode", "Mode A"}, {5, "B : mode", "Mode B"}, {6, "C : mode", "Mode C"}, {7, "D : mode", "Mode D"}}},
	{"Series200", "Complex259", "259", "Buchla 259", {
		{15, "Principal osc. : pitch", "Pitch"}, {19, "Timbre", "Timbre"}, {21, "Symmetry (even - odd)", "Symmetry"},
		{22, "Order (low - high)", "Order"}, {0, "Modulation osc. : frequency", "Mod Freq"}, {10, "Mod. index", "Mod Indx"},
		{5, "Waveshape", "Waveshap"}, {16, "Principal osc. : fine tune", "Fine"}}},
	// What moves a function that plays: the two time multipliers and the two
	// stage addresses, then the levels of the first four stages.
	{"Series200", "Marf248", "248", "Buchla 248 MARF", {
		{55, "Sortie 1 : time multiplier", "Time 1"}, {56, "Sortie 2 : time multiplier", "Time 2"},
		{67, "Sortie 1 : stage address", "Stage 1"}, {68, "Sortie 2 : stage address", "Stage 2"},
		{0, "Stage 1 : output voltage level", "Level 1"}, {1, "Stage 2 : output voltage level", "Level 2"},
		{2, "Stage 3 : output voltage level", "Level 3"}, {3, "Stage 4 : output voltage level", "Level 4"}}},
	// The program control (a window that travels over the sixteen bands) rather
	// than eight of the sixteen attenuators.
	{"Series200", "Spectral296", "296", "Buchla 296", {
		{17, "Program control : frequency", "Prg Freq"}, {19, "Program control : width", "Prg Wdth"},
		{18, "Program control : frequency CV (- / +)", "Freq CV"}, {20, "Even pre-emphasis", "Even Pre"},
		{21, "Odd pre-emphasis", "Odd Pre"}, {16, "Envelope decay time", "Decay"},
		{22, "Spectrum transfer : even vers odd", "Even>Odd"}, {23, "Spectrum transfer : odd vers even", "Odd>Even"}}},

	// --- Serge (folder SERGE) -------------------------------------------------------
	{"SergeBlocks", "SlopeGen", "DUSG", "Serge DUSG", {
		{0, "RISE A", "Rise A"}, {2, "FALL A", "Fall A"}, {4, "VC IN A (dosage)", "VC A"}, {6, "VC IN A agit sur", "VC>A"},
		{1, "RISE B", "Rise B"}, {3, "FALL B", "Fall B"}, {5, "VC IN B (dosage)", "VC B"}, {7, "VC IN B agit sur", "VC>B"}}},
	{"SergeBlocks", "SmoothStepped", "SSG", "Serge SSG", {
		{1, "Smooth RATE", "Smth Rat"}, {0, "Smooth VC (dosage)", "Smth VC"}, {3, "Stepped RATE", "Step Rat"},
		{2, "Stepped VC (dosage)", "Step VC"}, kNone, kNone, kNone, kNone}},
	// Three knobs and a switch: the whole panel.
	{"SergeBlocks", "WaveMultipliers", "WAVEMULT", "Wave Multipliers", {
		{0, "VC (haut)", "Top"}, {2, "VC (milieu)", "Middle"}, {3, "VC (bas)", "Bottom"}, {1, "LO / HI", "Lo/Hi"},
		kNone, kNone, kNone, kNone}},

	// --- Roland System 100M (folder SYSTEM100M) -------------------------------------
	// The dual modules: the left-hand unit on encoders 1-4, the right-hand one on 5-8.
	{"System100M", "M112", "100M VCO", "100M 112 Dual VCO", {
		{8, "PITCH", "Pitch L"}, {2, "MANUAL (largeur d'impulsion)", "PW L"}, {4, "Forme d'onde", "Wave L"}, {6, "RANGE", "Range L"},
		{9, "PITCH", "Pitch R"}, {3, "MANUAL (largeur d'impulsion)", "PW R"}, {5, "Forme d'onde", "Wave R"}, {7, "RANGE", "Range R"}}},
	{"System100M", "M121", "100M VCF", "100M 121 Dual VCF", {
		{6, "CUTOFF FREQ", "Cutoff L"}, {8, "RES (résonance)", "Reso L"}, {12, "MOD IN 1", "Mod 1 L"}, {10, "FIXED HPF", "HPF L"},
		{7, "CUTOFF FREQ", "Cutoff R"}, {9, "RES (résonance)", "Reso R"}, {15, "MOD IN 1", "Mod 1 R"}, {11, "FIXED HPF", "HPF R"}}},
	{"System100M", "M130", "100M VCA", "100M 130 Dual VCA", {
		{6, "INITIAL GAIN", "Gain L"}, {0, "SIG IN 1", "Sig 1 L"}, {10, "MOD IN 1", "Mod 1 L"}, {8, "Réponse", "Law L"},
		{7, "INITIAL GAIN", "Gain R"}, {3, "SIG IN 1", "Sig 1 R"}, {13, "MOD IN 1", "Mod 1 R"}, {9, "Réponse", "Law R"}}},
	// The two envelopes; the LFO of the module is not here.
	{"System100M", "M140", "100M ENV", "100M 140 Dual Env", {
		{4, "ATTACK TIME (ENV-1)", "Attack 1"}, {5, "DECAY TIME (ENV-1)", "Decay 1"},
		{6, "SUSTAIN LEVEL (ENV-1)", "Sustain1"}, {7, "RELEASE TIME (ENV-1)", "Releas 1"},
		{8, "ATTACK TIME (ENV-2)", "Attack 2"}, {9, "DECAY TIME (ENV-2)", "Decay 2"},
		{10, "SUSTAIN LEVEL (ENV-2)", "Sustain2"}, {11, "RELEASE TIME (ENV-2)", "Releas 2"}}},
	{"System100M", "M150", "100M 150", "100M 150 S&H LFO", {
		{1, "CLOCK RATE", "Clock"}, {2, "LAG TIME", "Lag"}, {0, "Source du S&H", "S&H Src"}, {4, "FREQ", "LFO Freq"},
		{3, "FREQ RANGE", "LFO Rng"}, {6, "WAVE FORM", "LFO Wave"}, {5, "DELAY", "LFO Dly"}, {7, "OUTPUT LEVEL", "LFO Lvl"}}},
	// What a player moves while it runs; the sixteen step knobs are the program.
	{"System100M", "M182", "100M SEQ", "100M 182 Seq", {
		{16, "TEMPO", "Tempo"}, {19, "STEP NUMBER", "Steps"}, {18, "GATE TIME", "Gate"}, {17, "PORTAMENTO", "Porta"},
		{20, "Mode", "Mode"}, {21, "Rangées", "Par/Ser"}, {23, "RANGE CH-1", "Range 1"}, {24, "RANGE CH-2", "Range 2"}}},

	// --- generative (folder GENERATIVE) ---------------------------------------------
	// Three controls: the WRITE switch springs back.
	{"Generators", "Turing", "TURING", "Turing Machine", {
		{0, "Grand bouton", "Change"}, {1, "LENGTH", "Length"}, {2, "SCALE", "Scale"}, kNone, kNone, kNone, kNone, kNone}},
	{"Generators", "TuringVolts", "VOLTS", "Turing Volts", {
		{0, "Bouton 1", "Volt 1"}, {1, "Bouton 2", "Volt 2"}, {2, "Bouton 3", "Volt 3"}, {3, "Bouton 4", "Volt 4"},
		{4, "Bouton 5", "Volt 5"}, kNone, kNone, kNone}},

	// --- rhythm generators (folder RHYTHMGEN) ---------------------------------------
	{"RhythmGen", "Zularic", "ZULARIC", "Zularic Repetitor", {
		{0, "Mother", "Mother"}, {1, "Child 1", "Child 1"}, {2, "Child 2", "Child 2"}, {3, "Child 3", "Child 3"},
		{4, "World", "World"}, kNone, kNone, kNone}},
	{"RhythmGen", "Numeric", "NUMERIC", "Numeric Repetitor", {
		{0, "Prime", "Prime"}, {1, "Factor 1", "Factor 1"}, {2, "Factor 2", "Factor 2"}, {3, "Factor 3", "Factor 3"},
		{4, "Set", "Set"}, kNone, kNone, kNone}},

	// --- pitch tools (folder PITCHTOOLS) --------------------------------------------
	{"PitchTools", "Harmonaig", "HARMON", "Harmonaig", {
		{6, "Chord Quality (qualité de l'accord)", "Quality"}, {7, "Inversion (renversement)", "Inversn"},
		{8, "Voicing (disposition)", "Voicing"}, {1, "Transpose", "Transpos"}, {0, "Atténuverteur de l'entrée CV", "CV Att"},
		{2, "Slew de la sortie R (fondamentale)", "Slew R"}, {3, "Slew de la sortie 3 (tierce)", "Slew 3"},
		{4, "Slew de la sortie 5 (quinte)", "Slew 5"}}},
	// Channels 1 and 4, in the order of the panel.
	{"PitchTools", "Maths", "MATHS", "Make Noise Maths", {
		{0, "Rise, canal 1 (temps de montée)", "Rise 1"}, {1, "Fall, canal 1 (temps de descente)", "Fall 1"},
		{2, "Vari-Response, canal 1", "Resp 1"}, {3, "Cycle, canal 1", "Cycle 1"},
		{4, "Rise, canal 4 (temps de montée)", "Rise 4"}, {5, "Fall, canal 4 (temps de descente)", "Fall 4"},
		{6, "Vari-Response, canal 4", "Resp 4"}, {7, "Cycle, canal 4", "Cycle 4"}}},
};

constexpr int kMachineCount = sizeof(kMachines) / sizeof(kMachines[0]);

/// The entry of a module, or nullptr when Knobs does not know it.
inline const Machine* find(const char* plugin, const char* model) {
	if (!plugin || !model)
		return nullptr;
	for (const Machine& m : kMachines)
		if (!std::strcmp(m.plugin, plugin) && !std::strcmp(m.model, model))
			return &m;
	return nullptr;
}

// --- next to a PushRack machine ---------------------------------------------------
// The machines of this plugin are not in the table above: they carry their own
// pages of controls (core/Device.hpp, the Device button). A Knobs directly
// next to one of them is reached from that machine with the Device button,
// after the machine's own pages, and takes no button of the instrument row
// (core/Slots.hpp). Its eight encoders are then only what was learned by hand.

constexpr const char* kOwnPlugin = "PushRack";
/// The models of this plugin that are played from the Push (not Push Core,
/// Session, Knobs itself or Motion, which have nothing a Knobs page belongs to).
constexpr const char* kOwnPlayed[] = {
	"Acid", "Rhythm", "Metro", "Mini", "Juno", "Easel", "Polysix", "Solina", "SH101", "CR78", "MS20", "SEM", "TR606", "ProOne",
	"Taurus",
	"DX7",
	"Virus",
	"NordLead",
	"MonoPoly",
	"CZ101",
	"Prophet5",
	"Jupiter8",
	"Wave22",
	"PS3100",
	"JP8000",
	"ARP2600",
	"Odyssey",
	"Wasp",
	"Foret",
	"Racine",
	"Orage",
	"Rosee",
	"Brume",
	"Friche",  // (v2 FRICHE)
	"Ecorce",
	"Recolte",
	"Drums", "Chords", "Euclid", "Generative", "Keys", "Steps", "Life", "Turing", "Chance", "Loop", "Grain", "Keybed",
	"Chant",
	"Spore",  // (v2-spore)
	"Sentier",  // (v3 SENTIER)
	"Seve",     // (v3 SEVE)
	"Pollen",  // (v3 POLLEN)
	"Source",  // (v3 SOURCE)
	"Liane",  // (v3 LIANE)
	"Epine",  // (lot 0312 EPINE)
	"Graine",  // (lot 1212 GRAINE)
	"Atelier",  // (lot2012 restes2) a Knobs next to ATELIER: reached with Device, no button of its own
	"Lisiere",
	"Confluence",
};
inline bool ownMachine(const char* plugin, const char* model) {
	if (!plugin || !model || std::strcmp(plugin, kOwnPlugin))
		return false;
	for (const char* m : kOwnPlayed)
		if (!std::strcmp(m, model))
			return true;
	return false;
}

/// What a Knobs is, from its two neighbours.
enum class Role {
	Alone,    // nobody it knows: its own button on the row, eight learned controls
	Replica,  // a replica of the table: as before, its own button, named after the replica
	Guest,    // a PushRack machine: no button, reached with Device from that machine
};
struct Neighbour {
	const char* plugin = nullptr;
	const char* model = nullptr;
};
/// A replica of the table wins (the right-hand one first), so that a Knobs
/// placed for an effect keeps working as before even with a machine on its
/// other side. Then a PushRack machine: the left-hand one first (a Knobs is
/// put after the machine it belongs to). `side`: 0 = right, 1 = left.
inline Role role(const Neighbour& right, const Neighbour& left, int* side = nullptr) {
	const Neighbour* n[2] = {&right, &left};
	for (int i = 0; i < 2; i++)
		if (find(n[i]->plugin, n[i]->model)) {
			if (side)
				*side = i;
			return Role::Replica;
		}
	for (int i = 1; i >= 0; i--)
		if (ownMachine(n[i]->plugin, n[i]->model)) {
			if (side)
				*side = i;
			return Role::Guest;
		}
	return Role::Alone;
}

/// Whether a control of the table may be taken: the neighbour has `paramCount`
/// params, and calls the one at the control's id `name` (nullptr when the id is
/// out of range).
inline bool matches(const Control& c, int paramCount, const char* name) {
	return c.paramId >= 0 && c.paramId < paramCount && name && !std::strcmp(c.name, name);
}

/// Who turns the control of an encoder.
enum class Source { None, Learned, Machine };

/// What the user learned by hand always wins; the machine next door comes
/// after, for the encoders left free.
constexpr Source source(bool learned, bool machineControl) {
	return learned ? Source::Learned : machineControl ? Source::Machine : Source::None;
}

/// The names of Push Knobs' buttons (Select / Shift held: core/Guide.hpp).
/// One bit per knob or snapshot in each mask; `learning` is the knob waiting
/// for a click in Rack, -1 = none.
inline void legend(core::Legend& l, bool shiftLayer, uint32_t mapped, uint32_t lanes, uint32_t muted, uint32_t snapshots,
                   int learning) {
	char name[9];
	for (int i = 0; i < 8; i++) {
		bool lane = (lanes >> i) & 1u, isMapped = (mapped >> i) & 1u;
		// A button with a lane mutes it; the others learn (with Shift, all learn).
		if (lane && !shiftLayer) {
			std::snprintf(name, sizeof(name), "LANE %d", i + 1);
			l.setLower(i, name, (muted >> i) & 1u ? "muted" : "plays");
		}
		else {
			std::snprintf(name, sizeof(name), "LEARN %d", i + 1);
			l.setLower(i, name, learning == i ? "click!" : isMapped ? "mapped" : "free");
		}
	}
	if (shiftLayer) {
		l.setHint("SHIFT + button = learn again   Delete + button = clear lane / forget");
		return;
	}
	for (int s = 0; s < 8; s++) {
		std::snprintf(name, sizeof(name), "SNAP %d", s + 1);
		l.setScene(s, name, (snapshots >> s) & 1u ? "stored" : "empty");
	}
}

}  // namespace knobsmap
