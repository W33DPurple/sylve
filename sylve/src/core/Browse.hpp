#pragma once
// The Browse button: the sounds the focused instrument holds (the memory places
// of a Juno-106, the programs of a Polysix, the patterns of a 303, the kits of
// Drums...), by name or number, on the display.
// Pure C++17, no Rack dependency, nothing allocated (tests/test_browse.cpp).
//
// The instrument says what it has through a BrowseHost: how many sounds, which
// one is loaded, a short id and a name for each, and how to load one. Loading
// goes through the instrument's own recall, so its own Undo takes it back.
//
//   Browse          a short press latches the list, a second press closes it;
//                   held, the list stays while the button is down.
//   encoder 1       moves the highlight, one sound at a time (Shift: a page of
//                   eight at a time). The other seven encoders stay the
//                   instrument's, and so do the pads and the strip: the sound
//                   is played and retouched while the list is up.
//   row above pads  the eight sounds of the page shown, each under its name: a
//                   press loads it at once.
//   scene buttons   the pages: 1-8 (Shift: 9-16). Paging moves the view, not
//                   the highlight.
//   closing         (releasing Browse after a hold, or the second press) loads
//                   the highlighted sound when the highlight was moved and it is
//                   not the one loaded already (corrjeu: a list only looked at
//                   loads nothing). With Shift held nothing is loaded. Note, Clip,
//                   Track, Device close it too, nothing loaded (Instrument.cpp).
//   Select          held while the list is up: the three lines say all this.
//   User            (the unified charter, § 4) while the list is up: FACTORY
//                   <-> USER, the machine's own bank (core/UserBank.hpp); on
//                   the USER page, Delete + a button under a name = deleted,
//                   Undo = the last one deleted back (while the session lasts).
//                   (2026-11-04) A machine with no FACTORY sound but a bank
//                   of its own: Browse opens on USER, User shows the empty
//                   FACTORY page. Every other host: as before.
//                   (2026-11-04) Shift + a button under a name = the NAME page
//                   on that file (core/NamePage.hpp: a name of its own).
//
// GAPS (2026-11-03, FORÊT's families: a page a family): a FACTORY place the
// host calls a gap (browseGap) is an empty column: the highlight steps over
// it, its button does nothing, nothing is loaded there. A host with no gaps
// (every other one) sees nothing change. The USER page names its pages with
// browseUserPageName (by default what the FACTORY pages say, as before).
//
// While the list is up it owns the three display lines of the instrument, the
// row above the pads and the scene buttons; a button of those rows that was
// already down when the list opened still gets its release.
//
// GENRES (lot 0812C genre, 2026-12-08): a host whose FACTORY sounds say their
// genres (browseGenres, core/Genre.hpp) gets a filter. Encoder 8 while the
// list is up walks ALL and the genres this machine has (none empty); the list
// then shows only that genre, packed (no gap), its first place a "? DICE"
// that draws one of them. The genre chosen becomes GEN's style when GEN's is
// not of it (browseGenrePick); the list opens on the genre of GEN's style
// when a genre was chosen before (it follows GEN), ALL stays ALL. Nothing is
// saved; the USER page is never filtered. A host with no genre (every replica)
// sees nothing change: encoder 8 stays the instrument's.
#include "Genre.hpp"
#include "Shared.hpp"

#include <cstdio>
#include <cstring>

namespace core {

struct BrowseHost {
	virtual ~BrowseHost() = default;
	/// How many sounds: 0 = nothing to browse, the button stays dark.
	virtual int browseCount() const = 0;
	/// The one loaded, -1 = none of them.
	virtual int browseCurrent() const = 0;
	/// What they are, on the display: "SOUND", "PROGRAM", "PATTERN", "KIT".
	virtual const char* browseWhat() const = 0;
	/// Sound `index`: its place as the machine writes it ("A13", "II-B4", "7":
	/// six characters at most are shown) and its name (eight at most; empty
	/// when the machine has none).
	virtual void browseItem(int index, char* id, size_t idSize, char* name, size_t nameSize) const = 0;
	/// What the eight sounds of a page have in common ("group A bank 3"); empty
	/// = "page 3/16".
	virtual void browsePageName(int page, char* out, size_t size) const {
		(void) page;
		if (size)
			out[0] = 0;
	}
	/// Loads it: the instrument's own recall (and its own Undo).
	virtual void browseLoad(int index) = 0;
	/// FACTORY place `index` is empty (a page a family): skipped, never loaded.
	virtual bool browseGap(int index) const {
		(void) index;
		return false;
	}
	/// What the eight sounds of a page of USER have in common; by default the
	/// FACTORY page's name (as before).
	virtual void browseUserPageName(int page, char* out, size_t size) const { browsePageName(page, out, size); }
	// The USER page (an instrument with a bank of its own; all optional).
	virtual bool browseHasUser() const { return false; }
	virtual int browseUserCount() const { return 0; }
	virtual void browseUserItem(int index, char* name, size_t size) const {
		(void) index;
		if (size)
			name[0] = 0;
	}
	virtual void browseUserLoad(int index) { (void) index; }
	virtual void browseUserDelete(int index) { (void) index; }
	/// What an empty USER page says (60 characters at most).
	static constexpr const char* browseUserEmptyText = "nothing saved yet: User (list closed) saves what you edit";
	virtual const char* browseUserEmpty() const { return browseUserEmptyText; }
	/// The last one deleted, back. False: nothing to bring back.
	virtual bool browseUserRestore() { return false; }
	/// (2026-11-04) Shift + the button under it: name it (the NAME page). False: not here.
	virtual bool browseUserRename(int index) {
		(void) index;
		return false;
	}
	// (lot 0812C genre) The genres (all optional).
	/// The genres of FACTORY place `index` (core::genreBit), 0 = none (a DICE,
	/// a scene, a gap: not shown under a genre).
	virtual uint32_t browseGenres(int index) const {
		(void) index;
		return 0;
	}
	/// The genre of GEN's style now, -1 = none (no GEN).
	virtual int browseGenreOfGen() const { return -1; }
	/// Genre `genre` was chosen: GEN's style becomes one of it when it is not.
	virtual void browseGenrePick(int genre) { (void) genre; }
};

struct Browse {
	static constexpr int kPage = push::kRowButtons;  // eight sounds a page: one per column of the display
	static constexpr float kTapSeconds = 0.35f;      // shorter than this, and nothing done: a latch
	/// TODO(verify): the Push encoders have no detents; three (accelerated)
	/// steps of the encoder for one line of the list is a guess, never tried
	/// on the device.
	static constexpr int kTurnsPerItem = 3;

	bool open = false;
	bool held = false;     // the button is down since it opened the list
	bool acted = false;    // something was done while it was held
	bool moved = false;    // the highlight was moved by hand: closing loads it
	float heldFor = 0.f;
	int cursor = 0;        // the highlight
	int page = 0;          // the page shown
	int turn = 0;          // what the encoder has turned towards the next line
	uint8_t lowerTaken = 0, sceneTaken = 0;  // buttons whose press the list took: it takes their release
	bool touchTaken = false;
	bool user = false;        // the USER page (User toggles it)
	bool deleteHeld = false;
	// (lot 0812C genre) The filter: -1 = ALL. The view: the places shown, packed
	// (-1 = the genre's DICE, first); rebuilt at the opening and at a change.
	static constexpr int kViewMax = 1024;
	int genre = -1;
	uint32_t genresHere = 0;  // the genres the FACTORY list has
	int16_t view[kViewMax] = {};
	int viewN = 0, viewOf = -1;  // viewOf: the count the view was built for
	int genreTurn = 0;
	uint32_t genreDie = 0x6E4E5u;
	bool genreTouch = false;

	bool filtered() const { return !user && genre >= 0; }
	/// What the FACTORY list has of each genre, and the view of the genre chosen.
	void buildView(const BrowseHost& h) {
		const int n = h.browseCount();
		genresHere = 0;
		for (int i = 0; i < n; i++)
			if (!h.browseGap(i))
				genresHere |= h.browseGenres(i);
		if (genre >= 0 && !(genresHere & genreBit(genre)))
			genre = -1;
		viewN = 0;
		viewOf = n;
		if (genre < 0)
			return;
		view[viewN++] = -1;
		for (int i = 0; i < n && viewN < kViewMax; i++)
			if (!h.browseGap(i) && (h.browseGenres(i) & genreBit(genre)))
				view[viewN++] = static_cast<int16_t>(i);
	}
	/// The FACTORY place of view place `v` (-1 = the DICE, -2 = none).
	int realOf(int v) const { return v >= 0 && v < viewN ? view[v] : -2; }
	int viewOfReal(int r) const {
		for (int v = 1; v < viewN; v++)
			if (view[v] == r)
				return v;
		return -1;
	}
	/// Encoder 8 walks ALL and the genres here, `dir` steps.
	void genreStep(BrowseHost& h, int dir) {
		int g = genre;
		for (int k = 0; k < (dir < 0 ? -dir : dir); k++) {
			int to = g;
			do
				to += dir > 0 ? 1 : -1;
			while (to >= 0 && to < G_COUNT && !(genresHere & genreBit(to)));
			if (to < -1 || to >= G_COUNT)
				break;
			g = to;
		}
		if (g == genre)
			return;
		genre = g;
		moved = true;
		buildView(h);
		int now = h.browseCurrent();
		cursor = genre < 0 ? (now >= 0 ? now : 0) : (viewOfReal(now) >= 0 ? viewOfReal(now) : (viewN > 1 ? 1 : 0));
		if (genre < 0)
			skipGaps(h, h.browseCount(), 1);
		page = cursor / kPage;
		if (genre >= 0)
			h.browseGenrePick(genre);
	}

	// FACTORY or USER: what the list shows.
	int countOf(const BrowseHost& h) const { return user ? h.browseUserCount() : filtered() ? viewN : h.browseCount(); }
	int currentOf(const BrowseHost& h) const { return user ? -1 : filtered() ? viewOfReal(h.browseCurrent()) : h.browseCurrent(); }
	void itemOf(const BrowseHost& h, int index, char* id, size_t idSize, char* name, size_t nameSize) const {
		if (filtered()) {
			const int r = realOf(index);
			if (r >= 0)
				h.browseItem(r, id, idSize, name, nameSize);
			else {
				std::snprintf(id, idSize, "%s", r == -1 ? "?" : "");
				std::snprintf(name, nameSize, "%s", r == -1 ? "DICE" : "");
			}
			return;
		}
		if (!user) {
			h.browseItem(index, id, idSize, name, nameSize);
			return;
		}
		std::snprintf(id, idSize, "U%d", index + 1);
		h.browseUserItem(index, name, nameSize);
	}
	bool gapOf(const BrowseHost& h, int index) const { return !user && !filtered() && h.browseGap(index); }
	/// The highlight off a gap: on in direction `dir` (+1 / -1), else back the
	/// other way; it stays when everything is a gap.
	void skipGaps(const BrowseHost& h, int n, int dir) {
		if (!gapOf(h, cursor))
			return;
		for (int d : {dir, -dir})
			for (int i = cursor + d; i >= 0 && i < n; i += d)
				if (!gapOf(h, i)) {
					cursor = i;
					return;
				}
	}
	void loadOf(BrowseHost& h, int index) {
		if (gapOf(h, index))
			return;
		if (filtered()) {
			int r = realOf(index);
			if (r == -1 && viewN > 1) {  // the genre's DICE: one of its sounds
				genreDie = genreDie * 1664525u + 1013904223u;
				cursor = 1 + static_cast<int>((genreDie >> 8) % static_cast<uint32_t>(viewN - 1));
				page = cursor / kPage;
				r = realOf(cursor);
			}
			if (r >= 0)
				h.browseLoad(r);
			return;
		}
		if (user)
			h.browseUserLoad(index);
		else
			h.browseLoad(index);
	}

	static int pagesOf(int count) { return count <= 0 ? 0 : (count + kPage - 1) / kPage; }

	void start(const BrowseHost& h) {
		int n = h.browseCount();
		// (2026-11-04) No FACTORY sound but a bank of its own: the list opens on USER.
		user = n <= 0 && h.browseHasUser();
		open = true;
		held = true;
		acted = moved = false;
		heldFor = 0.f;
		turn = 0;
		genreTurn = 0;
		// (lot 0812C genre) A genre chosen before follows GEN's style.
		if (genre >= 0) {
			int g = h.browseGenreOfGen();
			if (g >= 0)
				genre = g;
		}
		buildView(h);
		int now = h.browseCurrent();
		if (filtered()) {
			cursor = viewOfReal(now) >= 0 ? viewOfReal(now) : (viewN > 1 ? 1 : 0);
			page = cursor / kPage;
			return;
		}
		cursor = now >= 0 && now < n ? now : 0;
		skipGaps(h, n, 1);
		page = cursor / kPage;
	}
	/// Closes the list. `load`: the highlighted sound is loaded when the highlight
	/// was moved and it is not the one loaded already.
	void close(bool load, BrowseHost& h) {
		if (!open)
			return;
		open = held = false;
		int n = countOf(h);
		if (load && moved && cursor >= 0 && cursor < n && cursor != currentOf(h))
			loadOf(h, cursor);
	}
	/// The Push went to another instrument: the list goes, nothing is loaded.
	void drop() {
		open = held = false;
		deleteHeld = false;
		lowerTaken = sceneTaken = 0;
		touchTaken = false;
		genreTouch = false;
	}
	void advance(float seconds) {
		if (held && heldFor < 10.f)
			heldFor += seconds;
	}
	void clamp(int n) {
		if (cursor >= n)
			cursor = n > 0 ? n - 1 : 0;
		if (cursor < 0)
			cursor = 0;
		int pages = pagesOf(n);
		if (page >= pages)
			page = pages > 0 ? pages - 1 : 0;
		if (page < 0)
			page = 0;
	}

	/// Every Push event of the instrument, before anything else sees it. True:
	/// the list took it.
	bool onEvent(const push::PushEvent& e, bool shift, BrowseHost& h) {
		using T = push::PushEvent::Type;
		if (e.type == T::Button && e.button == push::Button::Delete)
			deleteHeld = e.down;  // not taken: the instrument sees it too
		if (open && e.type == T::Button && e.button == push::Button::User) {
			if (e.down && h.browseHasUser()) {
				user = !user;
				moved = false;
				cursor = page = turn = 0;
				if (!user)
					buildView(h);
				int now = currentOf(h);
				if (now >= 0)
					cursor = now, page = now / kPage;
				else if (filtered() && viewN > 1)
					cursor = 1;
				skipGaps(h, countOf(h), 1);
				page = cursor / kPage;
			}
			return true;
		}
		if (open && user && e.type == T::Button && e.button == push::Button::Undo && e.down)
			return h.browseUserRestore();
		if (e.type == T::Button && e.button == push::Button::Browse) {
			int n = h.browseCount();
			if (n <= 0 && !h.browseHasUser()) {
				open = held = false;
				return true;  // nothing to browse: the button does nothing
			}
			if (e.down) {
				if (!open)
					start(h);
				else
					close(!shift, h);
			}
			else if (open && held) {
				held = false;
				// A short press with nothing done: the list stays (latched).
				if (!(heldFor < kTapSeconds && !acted))
					close(!shift, h);
			}
			return true;
		}
		// The release of a button the list took goes to the list, open or not.
		if (e.type == T::LowerButton && !e.down && e.index < push::kRowButtons && ((lowerTaken >> e.index) & 1u)) {
			lowerTaken = static_cast<uint8_t>(lowerTaken & ~(1u << e.index));
			return true;
		}
		if (e.type == T::SceneButton && !e.down && e.index < push::kSceneButtons && ((sceneTaken >> e.index) & 1u)) {
			sceneTaken = static_cast<uint8_t>(sceneTaken & ~(1u << e.index));
			return true;
		}
		if (e.type == T::EncoderTouch && !e.down && static_cast<int>(e.encoder) == 7 && genreTouch) {
			genreTouch = false;
			return true;
		}
		if (e.type == T::EncoderTouch && !e.down && static_cast<int>(e.encoder) == 0 && touchTaken) {
			touchTaken = false;
			turn = 0;
			return true;
		}
		if (!open)
			return false;
		int n = countOf(h);
		if (n <= 0 && (user || h.browseHasUser())) {
			// The USER page is empty (or the FACTORY page of a machine with none
			// but a bank of its own): the row and the scenes do nothing yet.
			if ((e.type == T::LowerButton || e.type == T::SceneButton) && e.down)
				return true;
			return false;
		}
		if (n <= 0) {
			open = held = false;  // the sounds went away (a kit folder emptied)
			return false;
		}
		clamp(n);
		// (lot 0812C genre) Encoder 8: the genre (FACTORY, a host that has some).
		if (!user && genresHere && (e.type == T::Encoder || e.type == T::EncoderTouch) && static_cast<int>(e.encoder) == 7) {
			if (e.type == T::EncoderTouch) {
				genreTouch = e.down;
				genreTurn = 0;
				return true;
			}
			acted = true;
			if ((genreTurn > 0 && e.delta < 0) || (genreTurn < 0 && e.delta > 0))
				genreTurn = 0;
			genreTurn += e.delta;
			int steps = genreTurn / kTurnsPerItem;
			genreTurn -= steps * kTurnsPerItem;
			if (steps)
				genreStep(h, steps);
			return true;
		}
		switch (e.type) {
			case T::Encoder: {
				if (static_cast<int>(e.encoder) != 0)
					return false;
				acted = true;
				if ((turn > 0 && e.delta < 0) || (turn < 0 && e.delta > 0))
					turn = 0;
				turn += e.delta;
				int lines = turn / kTurnsPerItem;
				turn -= lines * kTurnsPerItem;
				if (lines != 0) {
					moved = true;
					cursor += lines * (shift ? kPage : 1);
					cursor = cursor < 0 ? 0 : (cursor >= n ? n - 1 : cursor);
					skipGaps(h, n, lines > 0 ? 1 : -1);
					page = cursor / kPage;  // the view follows the highlight
				}
				return true;
			}
			case T::EncoderTouch:
				if (static_cast<int>(e.encoder) != 0)
					return false;
				touchTaken = e.down;
				return true;
			case T::LowerButton: {
				if (!e.down || e.index >= push::kRowButtons)
					return false;  // the release of a button that was down before the list
				lowerTaken = static_cast<uint8_t>(lowerTaken | (1u << e.index));
				acted = true;
				int item = page * kPage + e.index;
				if (gapOf(h, item))
					return true;  // an empty place: nothing
				if (item < n && user && shift && !deleteHeld && h.browseUserRename(item))
					return true;
				if (item < n && user && deleteHeld)
					h.browseUserDelete(item);
				else if (item < n) {
					cursor = item;
					loadOf(h, item);
					moved = false;  // closing the list loads nothing more
				}
				return true;
			}
			case T::SceneButton: {
				if (!e.down || e.index >= push::kSceneButtons)
					return false;
				sceneTaken = static_cast<uint8_t>(sceneTaken | (1u << e.index));
				acted = true;
				int to = e.index + (shift ? push::kSceneButtons : 0);
				if (to < pagesOf(n))
					page = to;
				return true;
			}
			default:
				return false;
		}
	}

	/// The Browse button itself: lit while the list is up, dim when there is
	/// something to browse, dark otherwise. Call it at every redraw.
	void drawButton(Canvas& cv, const BrowseHost& h) const {
		cv.setButton(push::Button::Browse, open ? push::Led::Full : h.browseCount() > 0 || h.browseHasUser() ? push::Led::Dim : push::Led::Off);

	}

	/// What Select shows while the list is up: its gestures, a line each.
	static constexpr const char* kHelp[3] = {
		"BROWSE  encoder 1 = highlight (Shift: a page)   scene = page 1-8",
		"button under a name = load it now   Shift + scene = pages 9-16",
		"Browse again or released = load it if moved (Shift: no)   Undo",
	};
	/// (lot 0812C genre) The second line on a machine whose sounds have genres.
	static constexpr const char* kHelpGenre = "button under a name = load   Shift+scene = 9-16   enc 8 = GENRE";

	/// The list over the instrument's three lines, the row above the pads and
	/// the scene buttons. Call it last in the redraw, while open. `select`:
	/// Select is held, the three lines say what the gestures are.
	void draw(Canvas& cv, bool shift, const BrowseHost& h, bool select = false) {
		using push::ButtonColor;
		using push::Led;
		int n = countOf(h);
		if (open && !user && n <= 0 && h.browseHasUser()) {
			// (2026-11-04) A machine with no FACTORY list, but a bank of its own.
			for (int l = 0; l < 3; l++)
				cv.setLine(l, "");
			cv.setBlock(0, 0, "BROWSE FACTORY");
			cv.setLine(1, "no factory sound on this machine: your own are on USER");
			cv.setLine(2, "User = back to USER");
			for (int i = 0; i < kPage; i++)
				cv.setLower(i, ButtonColor::Off, Led::Off);
			for (int i = 0; i < push::kSceneButtons; i++)
				cv.setScene(i, ButtonColor::Off, Led::Off);
			return;
		}
		if (open && user && n <= 0) {
			for (int l = 0; l < 3; l++)
				cv.setLine(l, "");
			cv.setBlock(0, 0, "BROWSE USER");
			cv.setLine(1, h.browseUserEmpty());
			cv.setLine(2, h.browseCount() > 0 ? "User = back to FACTORY" : "Browse = close");
			for (int i = 0; i < kPage; i++)
				cv.setLower(i, ButtonColor::Off, Led::Off);
			for (int i = 0; i < push::kSceneButtons; i++)
				cv.setScene(i, ButtonColor::Off, Led::Off);
			return;
		}
		if (open && !user && viewOf != h.browseCount()) {
			buildView(h);  // (lot 0812C genre) the list changed under the view
			n = countOf(h);
		}
		if (!open || n <= 0)
			return;
		clamp(n);
		int now = currentOf(h), pages = pagesOf(n);
		char id[16], name[16], buf[40];
		for (int l = 0; l < 3; l++)
			cv.setLine(l, "");
		if (user)
			std::snprintf(buf, sizeof(buf), "BROWSE USER%s", deleteHeld ? " DEL" : "");
		else
			std::snprintf(buf, sizeof(buf), h.browseHasUser() ? "BROWSE FACTORY" : "BROWSE %.8s", h.browseWhat());
		cv.setBlock(0, 0, buf);
		itemOf(h, cursor, id, sizeof(id), name, sizeof(name));
		std::snprintf(buf, sizeof(buf), ">%.6s %.8s", id, name);
		cv.setBlock(0, 1, buf);
		buf[0] = 0;
		if (user)
			h.browseUserPageName(page, buf, sizeof(buf));
		else if (filtered())
			std::snprintf(buf, sizeof(buf), "%s %d/%d", genreName(genre), page + 1, pages);
		else
			h.browsePageName(page, buf, sizeof(buf));
		if (!buf[0])
			std::snprintf(buf, sizeof(buf), "page %d/%d", page + 1, pages);
		cv.setBlock(0, 2, buf);
		if (!user && genresHere)  // (lot 0812C genre) over encoder 8
			std::snprintf(buf, sizeof(buf), "GENRE %s", genreName(genre));
		else if (now >= 0 && now < n) {
			itemOf(h, now, id, sizeof(id), name, sizeof(name));
			std::snprintf(buf, sizeof(buf), "loaded %.6s", id);
		}
		else {
			int real = 0;
			for (int i = 0; i < n; i++)
				real += !gapOf(h, i);
			std::snprintf(buf, sizeof(buf), "%d in all", real);
		}
		cv.setBlock(0, 3, buf);
		for (int i = 0; i < kPage; i++) {
			int item = page * kPage + i;
			if (item >= n || gapOf(h, item)) {
				cv.setLower(i, ButtonColor::Off, Led::Off);
				continue;
			}
			itemOf(h, item, id, sizeof(id), name, sizeof(name));
			// ">" the highlight, "*" the one loaded.
			std::snprintf(buf, sizeof(buf), "%c%.6s%s", item == cursor ? '>' : ' ', id, item == now ? "*" : "");
			cv.setColumn(1, i, buf);
			std::snprintf(buf, sizeof(buf), "%.8s", name);
			cv.setColumn(2, i, buf);
			if (item == now)
				cv.setLower(i, ButtonColor::Green, Led::Full);
			else if (item == cursor)
				cv.setLower(i, ButtonColor::Yellow, Led::Full);
			else
				cv.setLower(i, ButtonColor::Amber, Led::Dim);
		}
		// The pages: the one shown bright, the one that holds the loaded sound
		// in green; with Shift, pages 9-16.
		int base = shift ? push::kSceneButtons : 0;
		for (int s = 0; s < push::kSceneButtons; s++) {
			int p = base + s;
			if (p >= pages)
				cv.setScene(s, ButtonColor::Off, Led::Off);
			else if (p == page)
				cv.setScene(s, now >= 0 && now / kPage == p ? ButtonColor::Green : ButtonColor::Yellow, Led::Full);
			else if (now >= 0 && now / kPage == p)
				cv.setScene(s, ButtonColor::Green, Led::Dim);
			else
				cv.setScene(s, ButtonColor::Amber, Led::Dim);
		}
		if (select)
			for (int l = 0; l < 3; l++)
				cv.setLine(l, l == 1 && !user && genresHere ? kHelpGenre : kHelp[l]);
	}
};

}  // namespace core
