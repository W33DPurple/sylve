#include "Dj.hpp"
#include "Control.hpp"
#include "Keys.hpp"
#include "../../src/core/DeckBus.hpp"
#include "../../src/plugin.hpp"
#include <atomic>
#include <fstream>
#include <map>
#include <sstream>

using namespace rack;
using namespace confluence;
using core::DeckHand;

namespace dj {
enum W : uint8_t {
	W_NONE, W_PLAY, W_CUE, W_SYNC, W_HOT, W_CLEAR, W_IN, W_OUT, W_LOOP, W_HALF, W_TWICE, W_LOOPOF, W_ROLL, W_JUMP, W_REVERSE, W_FASTER, W_SLOWER, W_KEYLOCK, W_QUANT, W_SLIP, W_PHONES,
	W_GRID, W_START, W_EJECT, W_KLOW, W_KMID, W_KHIGH, W_LOAD, W_LOADFREE, W_NEXT, W_PREVIOUS,
	W_TOUCH, W_JOG, W_LIST, W_FXMIX, W_XFADE, W_PHMIX, W_PHLEVEL, W_MASTER, W_TEMPO, W_KEY, W_TRIM, W_LOW, W_MID, W_HIGH, W_FILTER, W_FADER, W_COUNT
};
/// In the order of W, W_NONE left out.
const std::vector<Word>& words() {
	static const std::vector<Word> w = {
		{"play", "Play", 0}, {"cue", "Cue", 0}, {"sync", "Sync", 0}, {"hot", "Hot cue", 8}, {"clear", "Hot cue taken away", 8}, {"in", "Loop in", 0}, {"out", "Loop out", 0}, {"loop", "Loop on, off", 0},
		{"half", "Loop half as long", 0}, {"twice", "Loop twice as long", 0}, {"loopof", "A loop of a size", 12}, {"roll", "A roll while held", 12}, {"jump", "Jump", 0}, {"reverse", "Backwards while held", 0},
		{"faster", "Pushed while held", 0}, {"slower", "Held back while held", 0}, {"keylock", "Key lock", 0}, {"quant", "Quantize", 0}, {"slip", "Slip", 0}, {"phones", "In the headphones", 0}, {"grid", "The bar is here", 0},
		{"start", "Back to the start", 0}, {"eject", "The piece off", 0}, {"KLOW", "Low cut out", 0}, {"KMID", "Mid cut out", 0}, {"KHIGH", "High cut out", 0}, {"load", "Load the piece chosen", 0},
		{"loadfree", "Load it on a free deck", 0}, {"next", "Next piece in the list", 0}, {"previous", "The piece before", 0}, {"touch", "The platter: touched", 0}, {"jog", "The platter: turned", 0}, {"list", "Turn through the list", 0},
		{"fxmix", "Mix of the effect", 0}, {"xfade", "Crossfader", 0}, {"phonesmix", "Headphones: cue to mix", 0}, {"phoneslevel", "Headphones: level", 0}, {"master", "Level of the table", 0}, {"TEMPO", "Tempo", 0}, {"KEY", "Key", 0},
		{"TRIM", "Gain", 0}, {"LOW", "Low", 0}, {"MID", "Mid", 0}, {"HIGH", "High", 0}, {"FILTER", "Filter", 0}, {"FADER", "Volume", 0},
	};
	return w;
}
static uint8_t wordOf(const std::string& s) {
	for (size_t n = 0; n < words().size(); n++) if (s == words()[n].key) return uint8_t(n + 1);
	return W_NONE;
}

struct Row { uint8_t what = W_NONE, deck = 0; int8_t arg = 0; uint8_t flags = 0; };  // flags: 1 inverted, 2 the fine half, 4 it has a fine half
struct Line { int status = 0, number = 0; Row row; };
struct Light { int status = 0, number = 0; Row row; int on = 127, off = 0; int now = -1; };
struct Model { std::string name, plain; int turn = 0; std::vector<Line> line; std::vector<Light> light; };

static std::string plain(const std::string& s) {
	std::string o;
	for (char c : string::lowercase(s)) if (std::isalnum(uint8_t(c))) o += c;
	return o;
}
static bool readLine(std::istringstream& in, Line& l) {
	std::string status, number, word, arg, flags;
	int deck = 0;
	if (!(in >> status >> number >> word >> deck)) return false;
	in >> arg >> flags;
	l.status = std::strtol(status.c_str(), nullptr, 16), l.number = std::strtol(number.c_str(), nullptr, 16) & 127;
	l.row.what = wordOf(word), l.row.deck = uint8_t(math::clamp(deck, 0, kDecks));
	l.row.arg = int8_t(arg == "+" ? 1 : arg == "-" ? -1 : math::clamp(std::atoi(arg.c_str()), -99, 99));
	if (arg == "+" || arg == "-") l.row.flags |= 8;  // the deck's own size of jump
	for (char c : flags) l.row.flags |= c == 'i' ? 1 : c == 'f' ? 2 : 0;
	return l.row.what && l.status >= 0x80 && l.status < 0xF0;
}
static const std::vector<Model>& all() {
	static std::vector<Model> v;
	static bool read = false;
	if (read) return v;
	read = true;
	std::ifstream f(asset::plugin(pluginInstance, "res/dj/controllers.txt"));
	static const char* const brands[] = {"pioneer", "numark", "herculesdjconsole", "hercules", "denondn", "denon", "reloop", "roland", "behringer", "vestax", "americanaudio", "gemini", "stanton", "novation", "ion", "korg", "maudio", "mixvibes", "djtech", "evolution"};
	for (std::string s; std::getline(f, s);) {
		if (s.empty() || s[0] == '#') continue;
		std::istringstream in(s);
		if (s[0] == '=') {
			Model m;
			const size_t bar = s.find(" | ");
			m.name = s.substr(2, bar == std::string::npos ? bar : bar - 2), m.turn = bar == std::string::npos ? 0 : std::atoi(s.c_str() + bar + 3);
			for (char& c : m.name) if (c == '-') c = ' ';
			m.plain = plain(m.name);
			for (const char* b : brands)
				if (const std::string t = b; m.plain.rfind(t, 0) == 0 && m.plain.size() > t.size() + 2) { m.plain.erase(0, t.size()); break; }
			v.push_back(m);
		}
		else if (v.empty()) continue;
		else if (s[0] == '>') {
			std::string mark, status, number, word, arg, on, off;
			int deck = 0;
			if (!(in >> mark >> status >> number >> word >> deck >> arg >> on >> off)) continue;
			Light l;
			l.status = std::strtol(status.c_str(), nullptr, 16), l.number = std::strtol(number.c_str(), nullptr, 16) & 127;
			l.row.what = word == "loaded" ? uint8_t(W_LOAD) : wordOf(word), l.row.deck = uint8_t(deck), l.row.arg = int8_t(std::atoi(arg.c_str()));
			l.on = std::strtol(on.c_str(), nullptr, 16) & 127, l.off = std::strtol(off.c_str(), nullptr, 16) & 127;
			if (l.row.what && deck >= 1 && deck <= kDecks) v.back().light.push_back(l);
		}
		else if (Line l; readLine(in, l)) v.back().line.push_back(l);
	}
	return v;
}

// ------------------------------------------------------------------ what the player said of his own

struct Own { std::string model; bool flip = false; std::vector<Line> line; };
static std::map<std::string, Own> own_;
static std::string ownPath() { return asset::user("Confluence/controllers.txt"); }
static std::map<std::string, Own>& own() {
	static bool read = false;
	if (read) return own_;
	read = true;
	std::ifstream f(ownPath());
	std::string at;
	for (std::string s; std::getline(f, s);) {
		if (s.rfind("= ", 0) == 0) at = s.substr(2), own_[at];
		else if (at.empty()) continue;
		else if (s.rfind("is ", 0) == 0) own_[at].model = s.substr(3);
		else if (s == "flip") own_[at].flip = true;
		else if (std::istringstream in(s); true) if (Line l; readLine(in, l)) own_[at].line.push_back(l);
	}
	return own_;
}
static uint32_t change_ = 0;
static void keep() {
	change_++;
	system::createDirectories(asset::user("Confluence"));
	const std::string to = ownPath(), tmp = to + ".tmp";
	{
		std::ofstream f(tmp, std::ios::binary);
		for (auto& o : own()) {
			if (o.second.model.empty() && !o.second.flip && o.second.line.empty()) continue;
			f << "= " << o.first << "\n";
			if (!o.second.model.empty()) f << "is " << o.second.model << "\n";
			if (o.second.flip) f << "flip\n";
			for (const Line& l : o.second.line) f << string::f("%02X %02X %s %d %d%s\n", l.status, l.number, words()[l.row.what - 1].key, l.row.deck, l.row.arg, l.row.flags & 1 ? " i" : "");
		}
		if (!f.good()) return WARN("DJ controllers: %s cannot be written", tmp.c_str());
	}
	system::remove(to), system::rename(tmp, to);
}
static const Model* modelOf(const std::string& port) {
	auto o = own().find(port);
	const std::string asked = o == own().end() ? "" : o->second.model;
	if (asked == "-") return nullptr;
	const std::string p = plain(port);
	const Model* best = nullptr;
	for (const Model& m : all()) {
		if (!asked.empty()) {
			if (m.name == asked) return &m;
			continue;
		}
		const size_t at = p.find(m.plain);
		if (m.plain.size() < 4 || at == std::string::npos || (best && best->plain.size() >= m.plain.size())) continue;
		const std::string rest = p.substr(at + m.plain.size());  // "DDJ-SB" is not "DDJ-SB2"
		if (rest.empty() || rest.rfind("midi", 0) == 0 || rest.rfind("usb", 0) == 0 || rest.rfind("port", 0) == 0 || rest.rfind(m.plain, 0) == 0) best = &m;
	}
	return best;
}
bool known(const std::string& port) { return modelOf(port) != nullptr; }
static bool here_ = false;
static std::atomic<bool> learns_{false};
bool wants(const std::string& port) {
	if (!here_) return false;
	if (learns_ || known(port)) return true;
	auto o = own().find(port);
	return o != own().end() && !o->second.line.empty();
}
std::vector<std::string> models() {
	std::vector<std::string> v;
	for (const Model& m : all()) v.push_back(m.name);
	return v;
}
void choose(const std::string& port, const std::string& model) { own()[port].model = model, keep(); }
void flip(const std::string& port) { own()[port].flip ^= true, keep(); }
bool flipped(const std::string& port) { auto o = own().find(port); return o != own().end() && o->second.flip; }
void forget(const std::string& port) { own()[port].line.clear(), keep(); }

// ------------------------------------------------------------------ the thread that reads the ports

struct Device {
	uint32_t tag = 0;
	bool dj = false;     // a DJ controller: none of its keys is a note
	bool flip = false;
	double turn = 128.0;
	Row row[3][16][128];  // a key, a knob, a bend
	// the reader's
	uint8_t high[16][128] = {}, low[16][128] = {};
	bool known[16][128] = {};  // `high` has come: the fine half alone is not a place (it would read 0, a fader closed)
	bool down[16][128] = {};
	int8_t centred[2] = {};  // how a platter, the list's knob say a turn: 64 + n, or n and 128 - n
};
static constexpr int kDevices = 6;
static std::atomic<Device*> devices[kDevices];
static std::atomic<int> moves_{0}, load_{0};
struct Heard { uint32_t tag = 0; uint8_t status = 0, number = 0, value = 0; };
static SpscQueue<Heard, 64> heard_;
static std::atomic<bool> deaf_{true};

static int ticks(int v, int8_t& vote) {
	const int near = std::abs(v - 64), end = std::min(v, 128 - v);
	if (v) vote = int8_t(math::clamp(vote + (near < end ? 1 : -1), -8, 8));
	return vote > 0 ? v - 64 : v < 64 ? v : v - 128;
}
static void give(uint8_t what, int deck, double v = 0.0, int n = 0) {
	DeckHand h;
	h.what = what, h.deck = int8_t(deck), h.n = int16_t(n), h.v = v;
	core::DeckBus::get().hands.push(h);
}
static void press(const Row& r, bool down) {
	const int d = std::max(0, r.deck - 1);
	auto flips = [&](int p) { if (down) give(DeckHand::FLIP, d, 0.0, deckParam(d, p)); };
	switch (r.what) {
		case W_CUE: return give(A_CUE, d, down);
		case W_HOT: return give(A_HOT, d, down, math::clamp(r.arg - 1, 0, kCues - 1));
		case W_ROLL: return give(A_ROLL, d, down, math::clamp(r.arg - 1, 0, kSizeCount - 1));
		case W_REVERSE: return give(A_CENSOR, d, down);
		case W_FASTER: return give(DeckHand::PUSHED, d, down ? 0.03 : 0.0);
		case W_SLOWER: return give(DeckHand::PUSHED, d, down ? -0.03 : 0.0);
		case W_TOUCH: return give(DeckHand::TOUCH, d, down);
		case W_KEYLOCK: return flips(D_KEYLOCK);
		case W_QUANT: return flips(D_QUANT);
		case W_SLIP: return flips(D_SLIP);
		case W_PHONES: return flips(D_CUE);
		case W_KLOW: return flips(D_KLOW);
		case W_KMID: return flips(D_KMID);
		case W_KHIGH: return flips(D_KHIGH);
		default: break;
	}
	if (!down) return;
	switch (r.what) {
		case W_PLAY: return give(A_PLAY, d);
		case W_SYNC: return give(A_SYNC, d);
		case W_CLEAR: return give(A_HOT_CLEAR, d, 0.0, math::clamp(r.arg - 1, 0, kCues - 1));
		case W_IN: return give(A_LOOP_IN, d);
		case W_OUT: return give(A_LOOP_OUT, d);
		case W_LOOP: return give(A_LOOP_TOGGLE, d);
		case W_HALF: return give(A_LOOP_HALF, d);
		case W_TWICE: return give(A_LOOP_TWICE, d);
		case W_LOOPOF: return give(DeckHand::LOOP_OF, d, 0.0, math::clamp(r.arg - 1, 0, kSizeCount - 1));
		case W_JUMP: return give(A_JUMP, d, r.flags & 8 || !r.arg ? (r.arg < 0 ? -4.0 : 4.0) : (r.arg < 0 ? -1.0 : 1.0) * kSizes[math::clamp(std::abs(int(r.arg)) - 1, 0, kSizeCount - 1)]);
		case W_GRID: return give(A_TAP_GRID, d);
		case W_START: return give(A_SEEK, d, 0.0);
		case W_EJECT: return give(A_EJECT, d);
		case W_LOAD: load_ = d + 1; return;
		case W_LOADFREE: load_ = 5; return;
		case W_NEXT: moves_++; return;
		case W_PREVIOUS: moves_--; return;
		default: return;
	}
}
static void turn(Device& v, const Row& r, int whole, int most) {
	const int d = std::max(0, r.deck - 1), half = (most + 1) / 2;
	double x = double(whole) / most, c = whole <= half ? 0.5 * whole / half : 0.5 + 0.5 * (whole - half) / (most - half);  // c: 0.5 exactly in the middle
	if ((r.flags & 1) && r.what != W_TEMPO) x = 1.0 - x, c = 1.0 - c;
	auto set = [&](int p, double to) { give(A_SET, d, to, p); };
	switch (r.what) {
		case W_TEMPO: return set(deckParam(d, D_TEMPO), (((r.flags & 1) != 0) != v.flip ? 1.0 : -1.0) * (2.0 * c - 1.0));
		case W_KEY: return set(deckParam(d, D_KEY), std::round(24.0 * c - 12.0));
		case W_TRIM: return set(deckParam(d, D_TRIM), 24.0 * c - 12.0);
		case W_LOW: return set(deckParam(d, D_LOW), c);
		case W_MID: return set(deckParam(d, D_MID), c);
		case W_HIGH: return set(deckParam(d, D_HIGH), c);
		case W_FILTER: return set(deckParam(d, D_FILTER), 2.0 * c - 1.0);
		case W_FADER: return set(deckParam(d, D_FADER), x);
		case W_FXMIX: return give(DeckHand::FX_MIX, d, x);
		case W_XFADE: return set(globalParam(G_XFADE), c);
		case W_PHMIX: return set(globalParam(G_CUEMIX), x);
		case W_PHLEVEL: return set(globalParam(G_CUELEVEL), x);
		case W_MASTER: return set(globalParam(G_MASTER), 30.0 * x - 24.0);
		default: return;
	}
}
bool take(uint32_t tag, const midi::Message& m) {
	if (deaf_.load(std::memory_order_relaxed) || m.getSize() < 2) return false;
	const int kind = m.bytes[0] >> 4, ch = m.bytes[0] & 15, a = m.bytes[1] & 127, b = m.getSize() > 2 ? m.bytes[2] & 127 : 0;
	if (kind != 0x8 && kind != 0x9 && kind != 0xB && kind != 0xE) return false;
	if (learns_.load(std::memory_order_relaxed)) {
		if ((kind == 0x9 && b) || kind == 0xB || kind == 0xE) heard_.push({tag, m.bytes[0], uint8_t(kind == 0xE ? 0 : a), uint8_t(b)});
		return true;
	}
	Device* v = nullptr;
	for (auto& p : devices)
		if (Device* q = p.load(std::memory_order_acquire); q && q->tag == tag) v = q;
	if (!v) return false;
	const int k = kind == 0xB ? 1 : kind == 0xE ? 2 : 0;
	const Row r = v->row[k][ch][k == 2 ? 0 : a];
	if (!r.what) return v->dj && k != 1;  // a knob nobody named may still be learnt by the page MIDI
	if (r.what < W_TOUCH + 1) {
		const bool down = k == 0 ? kind == 0x9 && b : b >= 64;
		if (k == 1) {  // a button that speaks as a knob: once a press
			if (v->down[ch][a] == down) return true;
			v->down[ch][a] = down;
		}
		press(r, down);
	}
	else if (r.what == W_JOG) give(DeckHand::JOG, std::max(0, r.deck - 1), ticks(b, v->centred[0]) / v->turn);
	else if (r.what == W_LIST) moves_ += math::clamp(ticks(b, v->centred[1]), -8, 8);
	else if (k == 2) turn(*v, r, b << 7 | a, 16383);
	else if (r.flags & 2) {  // the fine half: with the other one, 32 lower most of the time
		v->low[ch][a] = uint8_t(b);
		if (a >= 32 && (v->row[1][ch][a - 32].flags & 4) && v->known[ch][a - 32]) turn(*v, v->row[1][ch][a - 32], v->high[ch][a - 32] << 7 | b, 16383);
	}
	else {
		v->high[ch][a] = uint8_t(b), v->known[ch][a] = true;
		if (r.flags & 4) turn(*v, r, b << 7 | v->low[ch][a + 32], 16383);
		else turn(*v, r, b, 127);
	}
	return true;
}
int moved() { return moves_.exchange(0); }
int load() { return load_.exchange(0); }

// ------------------------------------------------------------------ the ones plugged in

struct Open {
	std::string port;
	const Model* model = nullptr;
	Device* device = nullptr;
	midi::Output out;
	std::vector<Light> light;
	bool speaks = false;
};
static std::vector<std::unique_ptr<Open>> open_;
static std::vector<std::pair<double, std::unique_ptr<Device>>> old_;
static Row learnt_;
static std::string said_;
static std::vector<Seen> seen_;
std::vector<Seen> seen() { return seen_; }
bool learning() { return learns_; }
void learn(int word, int deck, int arg) {
	Heard h;
	while (heard_.pop(h)) {}
	learnt_ = Row();
	if (word >= 0) learnt_.what = uint8_t(word + 1), learnt_.deck = uint8_t(deck), learnt_.arg = int8_t(arg);
	if (word >= 0 && learnt_.what == W_TEMPO) learnt_.flags = 1;
	learns_ = word >= 0;
}
std::string said() { std::string s; std::swap(s, said_); return s; }

static void putRow(Device& d, const Line& l) {
	const int kind = l.status >> 4, k = kind == 0xB ? 1 : kind == 0xE ? 2 : kind == 0x9 || kind == 0x8 ? 0 : -1;
	if (k >= 0) d.row[k][l.status & 15][k == 2 ? 0 : l.number] = l.row;
}
static Device* make(const std::string& port, const Model* m) {
	Device* d = new Device;
	d->tag = control::tagOf(port), d->dj = m != nullptr, d->flip = flipped(port);
	if (m) {
		if (m->turn) d->turn = m->turn;
		for (const Line& l : m->line) putRow(*d, l);
	}
	if (auto o = own().find(port); o != own().end()) for (const Line& l : o->second.line) putRow(*d, l);
	for (auto& ch : d->row[1])
		for (int n = 0; n < 32; n++)
			if (ch[n].what && (ch[n + 32].flags & 2) && ch[n + 32].what == ch[n].what) ch[n].flags |= 4;
	return d;
}
static void lightsOut(Open& o) {
	if (!o.speaks) return;
	for (Light& l : o.light)
		if (l.now == 1) {
			midi::Message m;
			m.bytes = {uint8_t(l.status), uint8_t(l.number), uint8_t(l.off)}, o.out.sendMessage(m), l.now = 0;
		}
}
static bool lit(const Light& l, const View& v, const float* set) {
	const int d = l.row.deck - 1;
	const DeckView& k = v.deck[d];
	const float* p = set + deckParam(d, 0);
	const bool flash = std::fmod(system::getTime(), 0.6) < 0.3;
	switch (l.row.what) {
		case W_PLAY: return k.playing || (k.waits && flash);
		case W_CUE: return k.loaded && !k.playing;
		case W_SYNC: return p[D_SYNC] > 0.5f;
		case W_PHONES: return p[D_CUE] > 0.5f;
		case W_KEYLOCK: return p[D_KEYLOCK] > 0.5f;
		case W_QUANT: return p[D_QUANT] > 0.5f;
		case W_SLIP: return p[D_SLIP] > 0.5f;
		case W_KLOW: return p[D_KLOW] > 0.5f;
		case W_KMID: return p[D_KMID] > 0.5f;
		case W_KHIGH: return p[D_KHIGH] > 0.5f;
		case W_LOOP: return k.loop;
		case W_LOAD: return k.loaded;
		case W_HOT: return l.row.arg >= 1 && l.row.arg <= kCues && k.cueOn[l.row.arg - 1];
		default: return false;
	}
}
void step(bool here, const View& v, const float* set) {
	const double now = system::getTime();
	static double lookAt = 0.0, lightAt = 0.0;
	static uint32_t change = 0;
	if (here != here_) here_ = here, lookAt = 0.0;
	deaf_ = !here;
	for (size_t n = 0; n < old_.size();) old_[n].first < now ? void(old_.erase(old_.begin() + n)) : void(n++);
	if (Heard h; learns_ && heard_.pop(h)) {
		const std::string port = keys::nameOf(h.tag);
		const bool turns = learnt_.what > W_TOUCH, note = h.status >> 4 == 0x9;
		if (!port.empty() && !(turns && note)) {  // a knob is asked for: a key is not one
			Line l;
			l.status = h.status, l.number = h.number, l.row = learnt_;
			std::vector<Line>& mine = own()[port].line;
			mine.erase(std::remove_if(mine.begin(), mine.end(), [&](const Line& a) { return a.status == l.status && a.number == l.number; }), mine.end());
			mine.push_back(l);
			learns_ = false, keep();
			const Word& w = words()[learnt_.what - 1];
			said_ = string::f("%s: %s%s, %s %d", port.c_str(), w.name, l.row.deck ? string::f(", deck %c", 'A' + l.row.deck - 1).c_str() : "", note ? "key" : "knob", l.number);
		}
	}
	if (now >= lookAt || change != change_) {
		const bool again = change != change_;
		lookAt = now + 2.0, change = change_;
		std::vector<Seen> found;
		if (here)
			for (const std::string& p : keys::inputs()) {
				const Model* m = modelOf(p);
				auto o = own().find(p);
				if (m || (o != own().end() && !o->second.line.empty())) found.push_back({p, m ? m->name : "", !keys::nameOf(control::tagOf(p)).empty()});
			}
		seen_ = found;
		for (size_t n = 0; n < open_.size();) {
			Open& o = *open_[n];
			bool stays = false;
			for (const Seen& s : found) stays = stays || (s.open && s.port == o.port && !again);
			if (stays) { n++; continue; }
			lightsOut(o);
			for (auto& a : devices)
				if (a.load() == o.device) a.store(nullptr, std::memory_order_release);
			old_.push_back({now + 2.0, std::unique_ptr<Device>(o.device)});
			open_.erase(open_.begin() + n);
		}
		for (const Seen& s : found) {
			bool there = !s.open;
			for (auto& o : open_) there = there || o->port == s.port;
			if (there) continue;
			for (auto& a : devices) {
				if (a.load()) continue;
				auto o = std::make_unique<Open>();
				o->port = s.port, o->model = modelOf(s.port), o->device = make(s.port, o->model);
				if (o->model && !o->model->light.empty()) {
					o->light = o->model->light;
					try {
						for (int d : midi::getDriverIds()) {
							midi::Driver* dr = d >= 0 ? midi::getDriver(d) : nullptr;
							if (!dr || o->speaks) continue;
							for (int id : dr->getOutputDeviceIds())
								if (!o->speaks && keys::bare(dr->getOutputDeviceName(id)) == s.port) o->out.setDriverId(d), o->out.setDeviceId(id), o->speaks = o->out.getDeviceId() == id;
						}
					}
					catch (Exception& e) { WARN("DJ controller: %s", e.what()); }
				}
				a.store(o->device, std::memory_order_release);
				INFO("DJ controller: %s as %s%s", s.port.c_str(), s.model.empty() ? "taught" : s.model.c_str(), o->speaks ? ", with its lights" : "");
				said_ = s.port + (s.model.empty() ? ": what you taught it is ready" : " is ready: it plays the decks");
				open_.push_back(std::move(o));
				break;
			}
		}
	}
	if (now < lightAt) return;
	lightAt = now + 0.04;
	for (auto& o : open_)
		if (o->speaks)
			for (Light& l : o->light)
				if (const int on = lit(l, v, set); on != l.now) {
					midi::Message m;
					m.bytes = {uint8_t(l.status), uint8_t(l.number), uint8_t(on ? l.on : l.off)};
					o->out.sendMessage(m), l.now = on;
				}
}
void close() {
	deaf_ = true;
	for (auto& o : open_) lightsOut(*o);
	for (auto& a : devices) a.store(nullptr, std::memory_order_release);
	for (auto& o : open_) old_.push_back({0.0, std::unique_ptr<Device>(o->device)});
	open_.clear();
}
}  // namespace dj
