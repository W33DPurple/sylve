// CANOPEE - the INSTRUMENTS the Engine encoder walks (2026-12-25). Included by Hosts.hpp, inside
// namespace canopee, after kEngines.
//
// An entry = (engine, value of its MODEL). Most engines are one instrument and one entry; a host of
// several (RARITIES, EIGHTIES, the plucked strings of the world...) has a line a model below, so that each
// is found under its own name, in the family of its SOUND. Nothing of this is saved: the patches, the
// locks, the seeds of GEN, the links keep the engine's number and its MODEL as they always did.
//
// TO ADD A MODEL: one line in kModelRows (and Host::modelParam(), presetModel() on a new host). A host
// whose model 0 has a line is never shown under its own name (RARITIES); one whose model 0 has none
// keeps its entry for the models without a line (PLUCK: the guitars, the harp, the clavinet...).
enum EngineGroup : uint8_t { EG_ANALOG, EG_VIRTUAL, EG_FM, EG_WAVES, EG_CHIPS, EG_KEYS, EG_TOYS, EG_STRINGS, EG_WINDS, EG_WORLD, EG_VOICES, EG_COUNT };
/// (2026-12-24, familles) The walk of core/Families.hpp: a turn = the next of the group, then the next
/// group; Shift + a turn = the next / previous group. A dozen in a group at most.
constexpr const char* kEngineGroups[EG_COUNT] = {"ANALOG", "VIRTUAL", "FM PD", "WAVES", "CHIPS", "KEYS", "TOYS", "STRINGS", "WINDS", "WORLD", "VOICES"};
/// The group of an engine that is one instrument (or keeps an entry of its own).
constexpr uint8_t engineGroupOf(int f) {
	switch (f) {
		case E_JUNO: case E_PROPHET5: case E_JUPITER8: case E_POLYSIX: case E_PS3100: case E_MONOPOLY: case E_POLYSEM: case E_CS80:
			return EG_ANALOG;
		case E_VIRUS: case E_JP8000: case E_NORDLEAD: case E_HOOVER:
			return EG_VIRTUAL;
		case E_DX7: case E_CZ101: case E_TX81Z:
			return EG_FM;
		case E_PPG: case E_VECTOR: case E_ADDITIVE: case E_TERRAIN: case E_ONDE: case E_GRAINS: case E_SCANNED:
			return EG_WAVES;
		case E_CHIP:
			return EG_CHIPS;
		case E_TINE: case E_REED: case E_ORGAN: case E_PIANO: case E_FARFISA: case E_MALLET:
			return EG_KEYS;
		case E_SOLINA: case E_BOWED: case E_PLUCK:
			return EG_STRINGS;
		case E_WINDS: case E_DRONES:
			return EG_WINDS;
		case E_CHOIR: case E_VOCODER: case E_SPEAK: case E_HARMO:
			return EG_VOICES;
		default: return core::families::NO_FAMILY;  // a host of instruments: its lines below
	}
}
struct ModelRow {
	int8_t engine, model;  // `model`: the value of the host's MODEL, as it is saved
	uint8_t group;
	const char* label;  // on the display, the panel, the menus: 8 characters at most
	const char* tag;    // 4 characters
	const char* word;   // 6 letters: the tab 8, the header ("S1:NOVA")
};
constexpr ModelRow kModelRows[] = {
	{E_RARE, 0, EG_FM, "FORMANT", "FORM", "FORMNT"},
	{E_RARE, 1, EG_ANALOG, "CROSS PW", "XPW", "CRSSPW"},
	{E_RARE, 2, EG_KEYS, "NOVA", "NOVA", "NOVA"},
	{E_RARE, 3, EG_KEYS, "ONDIO", "ONDI", "ONDIO"},
	{E_RARE, 4, EG_TOYS, "VAL TONE", "VAL", "VALTON"},
	{E_RARE, 5, EG_TOYS, "ADD 8BIT", "8BIT", "ADD8BT"},
	{E_RARE, 6, EG_ANALOG, "VOX HUM", "VOX", "VOXHUM"},
	{E_RARE, 7, EG_STRINGS, "ENSEMBLE", "ENS", "ENSMBL"},
	{E_RARE, 8, EG_TOYS, "STYLO", "STYL", "STYLO"},
	{E_RARE, 9, EG_TOYS, "OPTI", "OPTI", "OPTI"},
	{E_EIGHTY, 0, EG_WAVES, "LINEAR", "LIN", "LINEAR"},
	{E_EIGHTY, 1, EG_KEYS, "HOUSE", "HOUS", "HOUSE"},
	{E_EIGHTY, 2, EG_FM, "HYBRID", "HYBR", "HYBRID"},
	{E_EIGHTY, 3, EG_ANALOG, "MEMORY", "MEM", "MEMORY"},
	{E_EIGHTY, 4, EG_WAVES, "WAVE SEQ", "WSEQ", "WAVSEQ"},
	{E_EIGHTY, 5, EG_ANALOG, "TRIDENT", "TRID", "TRIDNT"},
	{E_EIGHTY, 6, EG_TOYS, "OMNI", "OMNI", "OMNI"},
	{E_DIGITAL, 0, EG_FM, "FM DAC", "FMDC", "FM DAC"},
	{E_DIGITAL, 1, EG_CHIPS, "TRACKER", "TRKR", "TRACKR"},
	{E_DIGITAL, 2, EG_CHIPS, "RASP", "RASP", "RASP"},
	{E_DIGITAL, 3, EG_CHIPS, "BUZZER", "BUZZ", "BUZZER"},
	{E_DIGITAL, 4, EG_CHIPS, "WAVE RAM", "WRAM", "WAVRAM"},
	{E_DIGITAL, 5, EG_CHIPS, "1 BIT", "1BIT", "1 BIT"},
	{E_DIGITAL, 6, EG_CHIPS, "GENDY", "GNDY", "GENDY"},
	{E_DIGITAL, 7, EG_CHIPS, "CHAIN", "CHN", "CHAIN"},
	{E_WINDS, 5, EG_WINDS, "DUDUK", "DUDK", "DUDUK"},
	{E_WINDS, 6, EG_WINDS, "SHAKU", "SHAK", "SHAKU"},
	{E_WINDS, 7, EG_WINDS, "BANSURI", "BANS", "BANSRI"},
	{E_WINDS, 8, EG_WINDS, "NEY", "NEY", "NEY"},
	{E_WINDS, 9, EG_WINDS, "ZURNA", "ZURN", "ZURNA"},
	{E_BOWED, 9, EG_WORLD, "ERHU", "ERHU", "ERHU"},
	{E_PLUCK, 6, EG_WORLD, "SITAR", "SITR", "SITAR"},
	{E_PLUCK, 7, EG_WORLD, "OUD", "OUD", "OUD"},
	{E_PLUCK, 8, EG_WORLD, "KOTO", "KOTO", "KOTO"},
	{E_PLUCK, 9, EG_STRINGS, "BANJO", "BANJ", "BANJO"},
	{E_PLUCK, 12, EG_WORLD, "KORA", "KORA", "KORA"},
	{E_PLUCK, 13, EG_WORLD, "GUZHENG", "GUZH", "GUZHNG"},
	{E_PLUCK, 14, EG_WORLD, "PIPA", "PIPA", "PIPA"},
	{E_PLUCK, 15, EG_WORLD, "SHAMISEN", "SHAM", "SHAMSN"},
	{E_PLUCK, 16, EG_WORLD, "SANTUR", "SANT", "SANTUR"},
	{E_PLUCK, 17, EG_WORLD, "BOUZOUKI", "BOUZ", "BOUZKI"},
	{E_PLUCK, 18, EG_WORLD, "MANDOLIN", "MAND", "MANDLN"},
	{E_PLUCK, 19, EG_WORLD, "SAZ", "SAZ", "SAZ"},
	// (lot 2612) at the end: the entries before keep their place. ANALOG has its dozen.
	{E_EIGHTY, 7, EG_VIRTUAL, "GRUNGE", "GRNG", "GRUNGE"},
	{E_EIGHTY, 8, EG_WAVES, "PARTIALS", "PART", "PARTLS"},
};
constexpr int kModelRowCount = static_cast<int>(sizeof(kModelRows) / sizeof(kModelRows[0]));
constexpr int instrumentCount() {
	int n = E_COUNT;
	for (const ModelRow& r : kModelRows)
		n += r.model != 0;
	return n;
}
constexpr int kInstrumentCount = instrumentCount();
/// Entry i < E_COUNT is engine i (a host's model 0 when that one has a line), then the other models.
struct InstrumentInfo {
	int16_t engine, model;  // `model` -1: the engine, whatever its model without a line
	const char* name;       // on the panel
	const char* label;
	const char* tag;
	const char* word;       // nullptr: the engine's (engineWord)
};
struct InstrumentTable {
	InstrumentInfo at[kInstrumentCount] = {};
	uint8_t fam[kInstrumentCount] = {};
	constexpr core::families::List list() const { return core::families::List{fam, kInstrumentCount, EG_COUNT, kEngineGroups}; }
	constexpr bool complete() const {
		for (int f = 0; f < EG_COUNT; f++) {
			int n = 0;
			for (int i = 0; i < kInstrumentCount; i++)
				n += fam[i] == f;
			if (n < 1 || n > 12)  // the rule of the list: a dozen a family
				return false;
		}
		for (int i = 0; i < kInstrumentCount; i++)
			if (fam[i] >= EG_COUNT)
				return false;
		return kInstrumentCount <= core::families::kMax;
	}
	/// The entry of engine `e` on its model `m`.
	constexpr int find(int e, int m) const {
		for (int i = 0; i < kInstrumentCount; i++)
			if (at[i].model >= 0 && at[i].engine == e && at[i].model == m)
				return i;
		return e >= 0 && e < E_COUNT ? e : 0;
	}
};
constexpr InstrumentTable instrumentTable() {
	InstrumentTable t;
	for (int e = 0; e < E_COUNT; e++) {
		t.at[e] = InstrumentInfo{static_cast<int16_t>(e), -1, kEngines[e].name, kEngines[e].label, kEngines[e].tag, nullptr};
		t.fam[e] = engineGroupOf(e);
	}
	int n = E_COUNT;
	for (const ModelRow& r : kModelRows) {
		const int i = r.model == 0 ? r.engine : n++;
		t.at[i] = InstrumentInfo{r.engine, r.model, r.label, r.label, r.tag, r.word};
		t.fam[i] = r.group;
	}
	return t;
}
inline constexpr InstrumentTable kInstruments = instrumentTable();
static_assert(kInstruments.complete(), "an engine without a group (engineGroupOf, kModelRows), an empty group, or more than twelve in one");
constexpr const InstrumentInfo& instrumentAt(int i) { return kInstruments.at[i < 0 || i >= kInstrumentCount ? 0 : i]; }
