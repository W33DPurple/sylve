#pragma once
// CONFLUENCE on the Push. Rack-free: it writes the table's settings and asks its decks.
//
//   PADS (Note)     two decks side by side, A and B, or C and D (Octave ▲ ▼):
//     8, 7          the eight hot cues (empty: kept here; Delete held: taken away)
//     6             a roll while it is held: 1/8 1/4 1/2 1 beat
//     5             the loop: half, on or off, twice, backwards while it is held
//     4             jump back, jump on, held back, pushed (while they are held)
//     3             low, mid, high cut out, the effects
//     2             SYNC, KEY LOCK, SLIP, load the piece chosen (Browse)
//     1             CUE, PLAY, headphones, this deck under the encoders
//   SCENE BUTTONS   1-4 the deck under the encoders and the strip, 5-8 the headphones of each
//   STRIP           the record of that deck: touched, it is held; with Shift, only pushed
//   ENCODERS        the four volumes, the crossfader, its curve, the headphones; the pages under the display
//   STEMS (page)    encoders 1-4 the voice, drums, bass and rest of the left deck, 5-8 of the right one; under
//                   them, row 3 cuts each (in place of low, mid, high), row 4 leaves it alone (in place of the jump).
//                   A piece not taken apart yet: any of these pads asks for it
//   BROWSE          the pieces, four at a time, their whole title: encoder 1 goes through them, the pads of
//                   the bottom row put the one chosen on a deck; Browse again closes it
#include "../../core/Guide.hpp"
#include "../../core/Tabs.hpp"
#include "../../push/Push1.hpp"
#include "Seat.hpp"
#include <cstdio>
#include <cstring>

namespace pushconfluence {
using namespace confluence;
using push::ButtonColor;
using push::Led;
using push::PushColor;

constexpr const char* kTabTitles[core::TAB_COUNT] = {"DECK", "EQ", "MIX", "FX", "LOOP", "SESSION", "TABLE", "STEMS"};
constexpr core::TabSet kTabs = {{1, 1, 1, 2, 1, 1, 1, 1}, "", kTabTitles};
enum Page { PG_NOTE, PG_DECK, PG_EQ, PG_MIX, PG_FX, PG_FX2, PG_LOOP, PG_SESSION, PG_TABLE, PG_STEMS, PG_COUNT };
constexpr PushColor kPartColor[kStemParts] = {PushColor::Pink, PushColor::Yellow, PushColor::Sky, PushColor::Lime};
constexpr const char* kFxPages = "EFFECT|EFFECT 2";
constexpr PushColor kDeckColor[kDecks] = {PushColor::Cyan, PushColor::Amber, PushColor::Spring, PushColor::Magenta};
constexpr const char* kDeckName[kDecks] = {"A", "B", "C", "D"};

struct Surface {
	Seat& seat;
	Table* t;
	core::Insert* fx;  // the four decks'
	core::Guide guide;
	core::TabNav nav;
	int page = 0, deck = 0, pair = 0;
	bool shift = false, del = false, strip = false;
	float stripAt = 0.5f;
	bool nudging = false;
	bool browsing = false;
	int chosen = 0;

	explicit Surface(Seat& s) : seat(s), t(&s.table), fx(s.fx) {}
	int deckAt(int col) const { return (col < 4 ? 0 : 1) + 2 * pair; }
	void ask(Do what, int d, double v = 0.0, int n = 0) { t->ask({what, int8_t(d), int16_t(n), v}); }
	void flip(int id) { t->v[id] = t->v[id] > 0.5f ? 0.f : 1.f, t->turned(id); }

	// --- the pages --------------------------------------------------------------------------------
	/// The setting under an encoder, -1 none (the effects are the insert's own).
	int under(int e) const {
		if (e < 0 || e >= push::kEncoders) return -1;
		static const int mix[8] = {-1, -1, -1, -1, G_XFADE, G_CURVE, G_CUEMIX, G_CUELEVEL};
		static const int deckP[8] = {D_TEMPO, D_RANGE, D_KEY, D_KEYLOCK, D_SYNC, D_QUANT, D_START, D_BRAKE};
		static const int eq[8] = {D_TRIM, D_LOW, D_MID, D_HIGH, D_FILTER, D_RESO, D_FADER, D_SIDE};
		static const int loop[8] = {D_LOOP, D_JUMP, D_SLIP, D_QUANT, D_KLOW, D_KMID, D_KHIGH, D_CUE};
		static const int session[8] = {S_TRIM, S_LOW, S_MID, S_HIGH, S_FILTER, S_FADER, S_SIDE, S_CUE};
		static const int table[8] = {G_MASTER, G_AUTOGAIN, G_LEAD, G_PLAYAT, G_CURVE, G_CUEMIX, G_CUELEVEL, G_SPLIT};
		switch (page) {
			case PG_NOTE: return e < 4 ? deckParam(e, D_FADER) : globalParam(mix[e]);
			case PG_DECK: return deckParam(deck, deckP[e]);
			case PG_EQ: return deckParam(deck, eq[e]);
			case PG_MIX: return e < 4 ? deckParam(e, D_FILTER) : deckParam(e - 4, D_LOW);
			case PG_LOOP: return deckParam(deck, loop[e]);
			case PG_SESSION: return sessionParam(session[e]);
			case PG_TABLE: return globalParam(table[e]);
			case PG_STEMS: return stemParam(deckAt(e), e & 3);
			default: return -1;
		}
	}
	bool fxPage() const { return page == PG_FX || page == PG_FX2; }
	void show(int p) { nav.show(kTabs, p < 0 ? 0 : p > kTabs.total() ? kTabs.total() : p), page = nav.shown; }
	void tab(int k) {
		if (!kTabs.active(k)) return;
		if (page > 0 && kTabs.tabOf(page) == k) show(nav.next(kTabs, false));
		else if (nav.press(kTabs, k)) page = nav.shown;
	}
	void turn(int id, int delta, bool fine) {
		if (id < 0) return;
		const ParamDef& d = def(id);
		float v = t->v[id];
		if (d.unit == U_SWITCH) v += delta > 0 ? 1.f : -1.f;
		else if (d.unit == U_TEMPO) {  // 0.05 BPM a click, 0.01 with Shift
			const int k = deckOf(id);
			const double bpm = t->deck[k].grid.ok() ? t->deck[k].grid.bpm : 120.0;
			v += float(delta * (fine ? 0.01 : 0.05) / bpm / t->rangeOf(k));
		}
		else v += (d.max - d.min) * (fine ? 0.002f : 0.02f) * float(delta);
		t->v[id] = clampParam(id, v), t->turned(id);
	}

	// --- the hands --------------------------------------------------------------------------------
	void onEvent(const push::PushEvent& e) {
		using T = push::PushEvent::Type;
		guide.onEvent(e, shift);
		switch (e.type) {
			case T::PadDown: pad(e.row, e.col, true); break;
			case T::PadUp: pad(e.row, e.col, false); break;
			case T::LowerButton: if (e.down) tab(e.index), guide.flash = core::Guide::Flash::None; break;
			case T::SceneButton:
				if (!e.down) break;
				if (e.index < 4) deck = e.index, pair = deck / 2, guide.say("DECK %s", kDeckName[deck]);
				else if (e.index < 8) flip(deckParam(e.index - 4, D_CUE)), guide.say("PHONES %s %s", kDeckName[e.index - 4], t->on(e.index - 4, D_CUE) ? "ON" : "OFF");
				break;
			case T::Encoder: {
				const int i = int(e.encoder);
				if (browsing) {
					if (i < 2) choose(chosen + e.delta * (shift ? 16 : i ? 4 : 1));
					break;
				}
				if (fxPage()) {
					fx[deck].turn(page - PG_FX, i, e.delta, shift);
					char m[64];
					fx[deck].sayText(m, sizeof(m));
					guide.say("%s: %s", kDeckName[deck], m);
				}
				else turn(under(i), e.delta, shift);
				break;
			}
			case T::StripTouch:
				strip = e.down, stripAt = -1.f;
				if (shift || !e.down) { if (nudging) ask(A_NUDGE, deck, 0.0), nudging = false; }
				if (!shift || !e.down) ask(A_TOUCH, deck, e.down ? 1.0 : 0.0);
				break;
			case T::Strip:
				if (!strip) break;
				if (shift) ask(A_NUDGE, deck, (e.strip - 0.5) * 0.12), nudging = true;
				else if (stripAt >= 0.f) ask(A_DRAG, deck, (e.strip - stripAt) * 1.8);  // the whole strip: one turn of a record
				stripAt = e.strip;
				break;
			case T::Button:
				if (e.button == push::Button::Shift) shift = e.down;
				else if (e.button == push::Button::Delete) del = e.down;
				else if (e.down && e.button == push::Button::Browse) {
					browsing = !browsing;
					if (browsing) seat.shelfAsk.fetch_add(1);
				}
				else if (e.down && browsing && (e.button == push::Button::Up || e.button == push::Button::Down)) choose(chosen + (e.button == push::Button::Down ? 1 : -1));
				else if (e.down && (e.button == push::Button::OctaveUp || e.button == push::Button::OctaveDown)) {
					pair = e.button == push::Button::OctaveUp ? 1 : 0;
					deck = pair * 2 + (deck & 1);
					guide.say("DECKS %s", pair ? "C D" : "A B");
				}
				else if (e.down && e.button == push::Button::Left) ask(A_JUMP, deck, -kSizes[int(t->at(deck, D_JUMP) + 0.5f)]);
				else if (e.down && e.button == push::Button::Right) ask(A_JUMP, deck, kSizes[int(t->at(deck, D_JUMP) + 0.5f)]);
				break;
			default: break;
		}
	}
	void pad(int row, int col, bool down) {
		const int d = deckAt(col), c = col & 3;
		const double held = down ? 1.0 : 0.0;
		if (browsing && row == 0) {
			const Shelf* s = seat.shelf();
			if (down && s && chosen < int(s->row.size())) load(d, s->row[chosen].id), browsing = false;
			return;
		}
		if (page == PG_STEMS && (row == 2 || row == 3)) {
			if (down) stem(d, c, row == 3);
			return;
		}
		switch (row) {
			case 7: case 6:
				if (down) ask(del ? A_HOT_CLEAR : A_HOT, d, 0.0, c + (row == 6 ? 4 : 0));
				break;
			case 5: ask(A_ROLL, d, held, 2 + c); break;
			case 4:
				if (c == 3) ask(A_CENSOR, d, held);
				else if (down) ask(c == 0 ? A_LOOP_HALF : c == 1 ? A_LOOP_TOGGLE : A_LOOP_TWICE, d);
				break;
			case 3:
				if (c >= 2) ask(A_NUDGE, d, down ? (c == 2 ? -0.03 : 0.03) : 0.0);
				else if (down) ask(A_JUMP, d, (c ? 1.0 : -1.0) * kSizes[int(t->at(d, D_JUMP) + 0.5f)]);
				break;
			case 2:
				if (!down) break;
				if (c < 3) flip(deckParam(d, D_KLOW + c));
				else fx[d].s.mix > 0.f ? void((mix[d] = fx[d].s.mix, fx[d].s.mix = 0.f)) : void(fx[d].s.mix = mix[d] > 0.f ? mix[d] : 1.f);
				break;
			case 1:
				if (!down) break;
				if (c == 0) flip(deckParam(d, D_SYNC));
				else if (c == 1) flip(deckParam(d, D_KEYLOCK));
				else if (c == 2) flip(deckParam(d, D_SLIP));
				else load(d, 0);
				break;
			default:
				if (c == 0) ask(A_CUE, d, held);
				else if (!down) break;
				else if (c == 1) ask(A_PLAY, d);
				else if (c == 2) flip(deckParam(d, D_CUE));
				else deck = d, guide.say("DECK %s", kDeckName[d]);
		}
	}
	/// A part cut or given back, or left alone; the piece taken apart if it is not.
	void stem(int d, int part, bool alone) {
		static const char* const kPart[kStemParts] = {"VOICE", "DRUMS", "BASS", "REST"};
		const Deck& k = t->deck[d];
		if (k.apart()) {
			ask(alone ? A_STEM_ONLY : A_STEM, d, alone ? 1.0 : -1.0, part);
			if (alone) guide.say(t->only(d, part) ? "DECK %s: everything" : "DECK %s: %s ALONE", kDeckName[d], kPart[part]);
			else guide.say("DECK %s: %s %s", kDeckName[d], kPart[part], t->cut(d, part) ? "BACK" : "CUT");
			return;
		}
		const uint32_t s = seat.stemState.load() >> (8 * d) & 255u;
		if (!k.loaded()) return guide.say("DECK %s: no piece", kDeckName[d]);
		if (s & 3u) return guide.say((s & 3u) == 3 ? "DECK %s: its parts are being read" : s & 8u ? "DECK %s: it waits for the model" : (s & 3u) == 1 ? "DECK %s: it waits its turn" : "DECK %s: being taken apart", kDeckName[d]);
		if (s & 4u) return guide.say("STEMS: ask for the model in the page of CONFLUENCE");
		seat.stemAsk.fetch_or(1u << d);
		guide.say(s & 8u ? "DECK %s: the model is coming, then its parts" : "DECK %s: taken apart now, a few seconds", kDeckName[d]);
	}
	void load(int d, uint64_t id) {
		if (t->deck[d].playing) return guide.say("DECK %s PLAYS: stop it first", kDeckName[d]);
		seat.loadAsk.store(int64_t(id << 3) | d << 1 | 1);
		guide.say("DECK %s: loading", kDeckName[d]);
	}
	void choose(int n) {
		const Shelf* s = seat.shelf();
		chosen = std::max(0, std::min(s ? int(s->row.size()) - 1 : 0, n));
	}
	void letGo() {
		if (strip) ask(A_TOUCH, deck, 0.0);
		for (int d = 0; d < kDecks; d++) {
			ask(A_NUDGE, d, 0.0), ask(A_CENSOR, d, 0.0), ask(A_ROLL, d, 0.0);
			if (t->deck[d].holding()) ask(A_CUE, d, 0.0);
		}
		shift = del = strip = nudging = browsing = false;
	}

	// --- the picture ------------------------------------------------------------------------------
	void render(core::Canvas& cv) {
		char b[80];
		const bool beat = t->clock.alive && t->clock.at - std::floor(t->clock.at) < 0.25;
		for (int col = 0; col < 8; col++) {
			const int d = deckAt(col), c = col & 3;
			const Deck& k = t->deck[d];
			const PushColor own = kDeckColor[d], low = push::dark(own), mid = push::dim(own);
			auto put = [&](int row, bool on, PushColor lit) { cv.setPad(row, col, on ? lit : k.loaded() ? push::dark(lit) : PushColor::Off); };
			for (int r = 0; r < 2; r++) {
				const Cue& q = k.hot[c + 4 * r];
				static const PushColor hue[8] = {PushColor::Green, PushColor::Sky, PushColor::Orchid, PushColor::Pink, PushColor::Yellow, PushColor::Red, PushColor::Turquoise, PushColor::Lime};
				cv.setPad(7 - r, col, q.used ? hue[q.colour & 7] : k.loaded() ? PushColor::DarkGrey : PushColor::Off);
			}
			put(5, false, PushColor::Orchid);
			put(4, c == 1 ? k.loopOn : c == 3 && k.reverse, c == 3 ? PushColor::Red : PushColor::Green);
			if (page == PG_STEMS) {  // the four parts: what is heard is lit; alone, above
				const uint32_t s = seat.stemState.load() >> (8 * d) & 3u;
				const bool wink = (s == 1 || s == 2) && beat;
				cv.setPad(2, col, !k.loaded() ? PushColor::Off : !k.apart() ? wink ? kPartColor[c] : PushColor::DarkGrey : t->cut(d, c) ? push::dark(kPartColor[c]) : kPartColor[c]);
				cv.setPad(3, col, k.apart() ? t->only(d, c) ? PushColor::WhiteVerified : push::dark(kPartColor[c]) : PushColor::Off);
			}
			else put(3, false, c < 2 ? PushColor::Sky : PushColor::Turquoise);
			if (page == PG_STEMS) {}
			else if (c < 3) cv.setPad(2, col, t->on(d, D_KLOW + c) ? PushColor::Red : PushColor::RedDark);
			else cv.setPad(2, col, fx[d].s.fx == core::IFX_NONE ? PushColor::DarkGrey : fx[d].s.mix > 0.f ? PushColor::Magenta : PushColor::MagentaDark);
			static const PushColor sw[3] = {PushColor::Yellow, PushColor::Cyan, PushColor::Lime};
			if (c < 3) cv.setPad(1, col, t->on(d, c == 0 ? D_SYNC : c == 1 ? D_KEYLOCK : D_SLIP) ? sw[c] : push::dark(sw[c]));
			else cv.setPad(1, col, k.playing ? PushColor::DarkGrey : PushColor::WhiteVerified);
			if (c == 0) put(0, k.holding() || (!k.playing && beat), PushColor::Amber);
			else if (c == 1) put(0, k.playing, PushColor::Green);
			else if (c == 2) cv.setPad(0, col, t->on(d, D_CUE) ? PushColor::Sky : PushColor::SkyDark);
			else cv.setPad(0, col, d == deck ? own : k.loaded() ? mid : low);
		}
		for (int i = 0; i < core::TAB_COUNT; i++) cv.setLower(i, kTabs.active(i) ? ButtonColor::Amber : ButtonColor::Off, kTabs.tabOf(page) == i ? Led::Full : Led::Dim);
		for (int i = 0; i < 4; i++) {
			cv.setScene(i, i == deck ? ButtonColor::Green : ButtonColor::Amber, i == deck ? Led::Full : t->deck[i].loaded() ? Led::Dim : Led::Off);
			cv.setScene(i + 4, ButtonColor::Yellow, t->on(i, D_CUE) ? Led::Full : Led::Dim);
		}
		// line 1: who plays; lines 2-3: the encoders
		for (int i = 0; i < 4; i++) {
			const Deck& k = t->deck[i];
			if (k.loaded()) std::snprintf(b, sizeof(b), "%s%s%.11s", kDeckName[i], k.playing ? ">" : " ", seat.title(i));
			else std::snprintf(b, sizeof(b), "%s  empty", kDeckName[i]);
			cv.setBlock(0, i, b);
		}
		if (browsing) {
			const Shelf* s = seat.shelf();
			const int n = s ? int(s->row.size()) : 0;
			choose(chosen);
			for (int r = 0; r < 4; r++) {
				const int i = std::max(0, std::min(n - 4, chosen - 1)) + r;
				if (i < n) std::snprintf(b, sizeof(b), "%c%s", i == chosen ? '>' : ' ', s->row[i].line);
				else std::snprintf(b, sizeof(b), "%s", r || n ? "" : "No piece yet: add a folder in the page of CONFLUENCE");
				b[68] = 0;
				if (r < 3) cv.setLine(r, b);
				else cv.setBottom(b);
			}
			for (int c = 0; c < 8; c++) cv.setPad(0, c, t->deck[deckAt(c)].playing ? PushColor::Off : kDeckColor[deckAt(c)]);
			cv.setButton(push::Button::Browse, Led::Full);
			return;
		}
		if (fxPage()) fx[deck].draw(cv, page - PG_FX);
		else
			for (int i = 0; i < push::kEncoders; i++) {
				const int id = under(i), k = deckOf(id);
				if (id < 0) { cv.setColumn(1, i, ""), cv.setColumn(2, i, ""); continue; }
				if (page == PG_NOTE && i < 4) std::snprintf(b, sizeof(b), "Vol %s", kDeckName[i]);
				else if (page == PG_MIX) std::snprintf(b, sizeof(b), i < 4 ? "Filt %s" : "Low %s", kDeckName[i & 3]);
				else if (page == PG_STEMS) std::snprintf(b, sizeof(b), "%s %s", def(id).shortName, kDeckName[deckAt(i)]);
				else std::snprintf(b, sizeof(b), "%s", def(id).shortName);
				cv.setColumn(1, i, b);
				valueText(id, t->v[id], k >= 0 ? float(t->rangeOf(k)) : 1.f, b, sizeof(b));
				if (page == PG_STEMS) {
					const uint32_t s = seat.stemState.load() >> (8 * deckAt(i)) & 3u;
					if (!t->deck[deckAt(i)].apart()) std::snprintf(b, sizeof(b), "%s", s == 2 ? "at work" : s == 1 ? "waits" : s == 3 ? "comes" : "whole");
					else if (t->cut(deckAt(i), i & 3)) std::snprintf(b, sizeof(b), "CUT");
				}
				cv.setColumn(2, i, b);
			}
		guide.apply(cv, shift, [&](core::Legend& l, bool s) { legend(l, s); });
	}
	void legend(core::Legend& l, bool shiftLayer) const {
		for (int k = 0; k < core::TAB_COUNT; k++) l.setLower(k, kTabs.active(k) ? kTabTitles[k] : "", kTabs.tabOf(page) == k ? "here" : "");
		for (int i = 0; i < 4; i++) {
			char b[9];
			std::snprintf(b, sizeof(b), "DECK %s", kDeckName[i]), l.setScene(i, b, i == deck ? "here" : "");
			std::snprintf(b, sizeof(b), "PHON %s", kDeckName[i]), l.setScene(i + 4, b, t->on(i, D_CUE) ? "on" : "");
		}
		if (shiftLayer) l.setHint("SHIFT+encoder: fine  +strip: push the record"), l.setHint2("Octave: decks A B / C D   Left Right: jump");
		else if (page == PG_STEMS) l.setHint("Row 3: VOICE DRUMS BASS REST cut or back   Row 4: that one alone"), l.setHint2("Encoders: their levels   Octave: decks A B / C D");
		else l.setHint("CUES  ROLL  LOOP  JUMP PUSH  KILL FX  SYNC KEY SLIP LOAD  CUE PLAY"), l.setHint2("Delete+cue: gone   strip: the record   Browse: the pieces");
	}

private:
	float mix[kDecks] = {};
};

}  // namespace pushconfluence
