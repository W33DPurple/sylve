#pragma once
// The machine's own bank (the unified charter, § 4): User saves what is being
// edited, with a name of its own ("USER 01"...); Browse lists the FACTORY
// sounds, then User in Browse = the USER page; Delete + a sound of the USER
// page = deleted (Undo, the list still up, brings it back while the session
// lasts). Pure C++17, no Rack dependency (tests/test_charter.cpp).
//
// THREADS. The disk is never touched on the audio thread:
//   audio thread  askSave() / askLoad(i) / askDelete(i) / askRestore(): an
//                 atomic each, nothing else; reads the published list (fixed
//                 buffers behind an atomic index) and takeIncoming().
//   UI thread     service(dir, encode, decode), from a widget's step(): writes
//                 the file asked for (encode() gives its text), reads one
//                 (decode() turns its text into the machine's incoming buffer),
//                 moves a deleted one to dir/.trash (emptied at the first
//                 service of the session) and back, rescans the folder.
// The machine keeps two plain buffers of its own: the snapshot it took on the
// audio thread when User was pressed (encode() reads it, the bank says when it
// is free again), and the incoming one decode() fills (the audio thread copies
// it in when takeIncoming() says so). Instrument does all this for a machine
// that answers its user*() hooks (core/Instrument.hpp).
//
// FAMILIES (2026-11-03, FORÊT's): a machine may give service() a `tagOf`
// (the family of a file, from its text) and a `retag` (the text with another
// family). The list is then sorted by family, then by name, and carries the
// family of each (List::tag); askTag(i, tag) moves a file to another family
// (its text rewritten by `retag`), and takeMoved() says where it went in the
// list. Without them (every other machine) nothing changes: sorted by name,
// every tag -1.
//
// NAMES (2026-11-04): a file of the bank can be given a name of its own, eight
// characters at most (a column of the display), of " A-Z 0-9 - _ + ! #" (safe
// in a Windows file name; lower case is taken as upper case).
//   audio thread  askRename(from, to) -> a ticket; renameResult(ticket) says
//                 how it went (kNameOk...) once the UI thread has served it.
//                 takeSaved(name, ok): the save just written and its name, once
//                 (the NAME page opens on it, core/NamePage.hpp).
//                 takeNamedAsk() / askSaveNamed(): a save asked from the panel
//                 with its name (the snapshot is taken on the audio thread, as
//                 for User).
//   UI thread     renameNow(from, to), deleteNow(name), checkName(to, except),
//                 askSaveNamed(name): the Rack menu (core/BankMenu.hpp), on
//                 the thread that serves the bank, so done at once.
// A rename keeps the file's text as it is (FORET's family is in the text: it
// stays). Old files ("USER 01.json") are read as before.
//
// SHARED FOLDERS (2026-11-04): two machines of the same kind (two RACINE) use
// one folder. Before a save or a rename the folder is read again and every
// file on the disk counts (not only the 64 the list shows), so no file is
// written over; each bank has its own drawer in .trash, and .trash is emptied
// only by the first bank of a folder (none other of it alive).
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <mutex>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>

namespace core {

struct UserBank {
	static constexpr int kMax = 64;      // eight pages of the Browse list
	static constexpr int kNameLen = 8;   // "USER 01": a column of the display

	UserBank() {
		static std::atomic<uint32_t> serial{0};
		char b[16];
		std::snprintf(b, sizeof(b), "b%u", static_cast<unsigned>(serial.fetch_add(1) + 1));
		drawer_ = b;
	}
	~UserBank() {
		if (started_)
			leave(dir_);
	}
	UserBank(const UserBank&) = delete;
	UserBank& operator=(const UserBank&) = delete;

	/// How a rename went (renameResult, renameNow, checkName).
	enum NameResult : int {
		kNameOk = 0,     // renamed (or, for checkName, free)
		kNameKept = 1,   // empty, or the same name: nothing changed
		kNameTaken = 2,  // another file (or one deleted this session) has it
		kNameBad = 3,    // a character not allowed, or a name Windows keeps (CON, NUL...)
		kNameGone = 4,   // the file to rename is not there any more
		kNameFailed = 5  // the disk said no
	};
	/// The characters of a name, in the order the NAME page steps through them.
	static constexpr const char* kNameChars = " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_+!#";

	/// `in` as a name of the bank: upper case, trimmed of the spaces around it,
	/// eight characters at most. kNameOk (`out` = it), kNameKept (nothing left)
	/// or kNameBad (a character not allowed, or a device name of Windows).
	static int cleanName(const char* in, std::string& out) {
		out.clear();
		std::string s = in ? in : "";
		size_t a = s.find_first_not_of(' '), b = s.find_last_not_of(' ');
		if (a == std::string::npos)
			return kNameKept;
		s = s.substr(a, b - a + 1);
		for (char& c : s) {
			if (c >= 'a' && c <= 'z')
				c = static_cast<char>(c - 'a' + 'A');
			if (!c || !std::strchr(kNameChars, c))
				return kNameBad;
		}
		if (s.size() > static_cast<size_t>(kNameLen)) {
			s.resize(kNameLen);
			s.erase(s.find_last_not_of(' ') + 1);
		}
		static const char* const kReserved[] = {"CON", "PRN", "AUX", "NUL"};
		for (const char* r : kReserved)
			if (s == r)
				return kNameBad;
		if (s.size() == 4 && (s.compare(0, 3, "COM") == 0 || s.compare(0, 3, "LPT") == 0) && s[3] >= '0' && s[3] <= '9')
			return kNameBad;
		out = s;
		return kNameOk;
	}
	/// A name as the list shows it (printable ASCII, eight at most).
	static std::string shown(const std::string& n) {
		std::string o;
		for (char ch : n)
			if (o.size() < static_cast<size_t>(kNameLen) && static_cast<unsigned char>(ch) >= 32 && static_cast<unsigned char>(ch) < 128)
				o += ch;
		return o;
	}

	struct List {
		int count = 0;
		char name[kMax][kNameLen + 1] = {};
		int8_t tag[kMax] = {};  // the family of each (tagOf), -1 = none
	};

	// --- audio thread -------------------------------------------------------------
	/// User pressed: the machine has just taken its snapshot. False: the save
	/// before is still being written (the machine says so, keeps nothing).
	bool askSave() {
		if (saveBusy_.load(std::memory_order_acquire))
			return false;
		namedFor_.store(0, std::memory_order_relaxed);  // no name asked: USER nn
		saveBusy_.store(true, std::memory_order_release);
		return true;
	}
	/// The snapshot taken for a save may be overwritten again.
	bool saving() const { return saveBusy_.load(std::memory_order_acquire); }
	/// The panel asked for a save with a name (askSaveNamed(name), UI thread):
	/// true once; the machine takes its snapshot and calls askSaveNamed().
	bool takeNamedAsk() {
		uint32_t g = namedAsk_.load(std::memory_order_acquire);
		if (g == namedAskSeen_)
			return false;
		namedAskSeen_ = g;
		return true;
	}
	/// askSave() for the save takeNamedAsk() announced: it gets that name.
	bool askSaveNamed() {
		if (saveBusy_.load(std::memory_order_acquire))
			return false;
		namedFor_.store(namedAskSeen_, std::memory_order_relaxed);
		saveBusy_.store(true, std::memory_order_release);
		return true;
	}
	/// The save written last and its name ("USER 03"), once; `ok` false: it
	/// could not be written (or there was nothing to write).
	bool takeSaved(char* name, size_t size, bool& ok) {
		uint32_t g = savedGen_.load(std::memory_order_acquire);
		if (g == savedSeen_)
			return false;
		savedSeen_ = g;
		if (size)
			std::snprintf(name, size, "%s", saved_[g & 1u]);
		ok = savedOk_[g & 1u];
		return true;
	}
	/// File `from` (as the list shows it) renamed `to`: a ticket for renameResult().
	uint32_t askRename(const char* from, const char* to) {
		uint32_t g = (renameGen_.load(std::memory_order_relaxed) + 1) & 0xFFFFFFu;
		if (!g)
			g = 1;
		RenameAsk& a = renameSlot_[g & 1u];
		std::snprintf(a.from, sizeof(a.from), "%s", from ? from : "");
		std::snprintf(a.to, sizeof(a.to), "%s", to ? to : "");
		renameGen_.store(g, std::memory_order_release);
		return g;
	}
	/// How rename `ticket` went (kNameOk...), -1 = not served yet.
	int renameResult(uint32_t ticket) const {
		uint32_t d = renameDone_.load(std::memory_order_acquire);
		return (d >> 8) == ticket ? static_cast<int>(d & 0xFFu) : -1;
	}
	// Keep the destination with this request, including while its sound is being decoded.
	void askLoad(int index, int track = -1) {
		const uint32_t seq = (loadAsk_.load(std::memory_order_relaxed) >> 16) + 1;
		loadAsk_.store((seq << 16) | (((track + 1) & 255) << 8) | (index & 255), std::memory_order_release);
	}
	int incomingTrack() const { return incomingTrack_; }
	void askDelete(int index) { post(deleteAsk_, index); }
	void askRestore() { post(restoreAsk_, 0); }
	/// File `index` of the list into family `tag` (0..255; a machine with `retag`).
	void askTag(int index, int tag) {
		uint32_t r = tagAsk_.load(std::memory_order_relaxed);
		tagAsk_.store((((r >> 16) + 1) << 16) | (static_cast<uint32_t>(tag & 0xFF) << 8) | static_cast<uint32_t>(index & 0xFF),
		              std::memory_order_release);
	}
	/// Where the file askTag() moved is in the list now: once, -1 = nothing new.
	int takeMoved() { return moved_.exchange(-1, std::memory_order_acq_rel); }
	/// The incoming buffer holds a sound decode() read: true once, the audio
	/// thread copies it in now (`index` = which one of the list).
	bool takeIncoming(int& index) {
		if (!incoming_.load(std::memory_order_acquire))
			return false;
		index = incomingIndex_;
		incoming_.store(false, std::memory_order_release);
		return true;
	}
	/// (2026-11-04) As takeIncoming(), but the buffer stays the audio thread's
	/// while it copies it in: incomingDone() hands it back (before, a second
	/// load could be decoded into it during the copy).
	bool holdIncoming(int& index) {
		if (!incoming_.load(std::memory_order_acquire))
			return false;
		index = incomingIndex_;
		return true;
	}
	void incomingDone() { incoming_.store(false, std::memory_order_release); }
	/// The decode buffer is free (nothing waits for the audio thread).
	bool incomingFree() const { return !incoming_.load(std::memory_order_acquire); }
	const List& list() const { return list_[front_.load(std::memory_order_acquire)]; }
	int count() const { return list().count; }
	const char* name(int i) const { return i >= 0 && i < list().count ? list().name[i] : ""; }
	/// The family of file `i` (tagOf), -1 = none.
	int tag(int i) const { return i >= 0 && i < list().count ? list().tag[i] : -1; }
	/// Something deleted this session can come back.
	bool canRestore() const { return trashed_.load(std::memory_order_relaxed) > 0; }
	/// What the UI thread has to say ("USER 03 SAVED"), once: the text, or nullptr.
	const char* takeSaid() {
		uint32_t g = saidGen_.load(std::memory_order_acquire);
		if (g == saidSeen_)
			return nullptr;
		saidSeen_ = g;
		std::memcpy(saidCopy_, said_[g & 1u], sizeof(saidCopy_));
		return saidCopy_;
	}

	// --- UI thread -------------------------------------------------------------
	/// From a widget's step(). `dir`: the machine's folder (created when a sound
	/// is saved). `encode(text)`: the snapshot as text, false = nothing to save.
	/// `decode(text)`: into the machine's incoming buffer, false = unreadable.
	/// `tagOf(text)`: the family of a file (optional); `retag(text, tag)`: its
	/// text in family `tag` (optional; false = it cannot be moved).
	void service(const std::string& dir, const std::function<bool(std::string&)>& encode,
	             const std::function<bool(const std::string&)>& decode,
	             const std::function<int(const std::string&)>& tagOf = nullptr,
	             const std::function<bool(std::string&, int)>& retag = nullptr) {
		namespace fs = std::filesystem;
		std::error_code ec;
		fs::path root = fs::u8path(dir);
		tagOf_ = tagOf;
		if (!started_ || dir != dir_) {
			// A new session (or folder): what was deleted before is gone for good,
			// unless another bank of the folder is alive (its Undo still waits).
			if (started_)
				leave(dir_);
			started_ = true;
			dir_ = dir;
			if (join(dir))
				fs::remove_all(root / ".trash", ec);
			trash_.clear();
			trashed_.store(0, std::memory_order_relaxed);
			rescan(root);
		}
		if (saveBusy_.load(std::memory_order_acquire)) {
			std::string text;
			if (encode && encode(text)) {
				fs::create_directories(root, ec);
				rescan(root);  // another bank of the folder may have written since
				std::string name = freeName(), asked;
				bool named = !pendingName_.empty() && namedFor_.load(std::memory_order_relaxed) == pendingGen_;
				if (named) {
					asked = pendingName_;
					pendingName_.clear();
					if (checkName(asked.c_str(), nullptr) == kNameOk)
						name = asked;
				}
				std::ofstream f(root / fs::u8path(name + ".json"), std::ios::binary);
				f << text;
				bool ok = f.good();
				f.close();
				rescan(root);
				if (named && name != asked && ok) {
					std::string t = asked + " TAKEN: saved as " + name;
					say("%s", t.c_str());
				}
				else
					say(ok ? "%s SAVED (Browse > User)" : "USER: could not write %s", name.c_str());
				publishSaved(name, ok);
			}
			else
				publishSaved("", false);
			saveBusy_.store(false, std::memory_order_release);
		}
		int i;
		if (incomingFree() && take(loadAsk_, loadSeen_, i)) {
			std::string text;
			if (i >= 0 && i < static_cast<int>(names_.size()) && read(root / fs::u8path(names_[i] + ".json"), text) && decode && decode(text)) {
				incomingIndex_ = i;
				incomingTrack_ = int((loadSeen_ >> 8) & 255) - 1;
				incoming_.store(true, std::memory_order_release);
			}
			else
				say("USER: could not read %s", i >= 0 && i < static_cast<int>(names_.size()) ? names_[i].c_str() : "?");
		}
		if (take(deleteAsk_, deleteSeen_, i) && i >= 0 && i < static_cast<int>(names_.size()))
			trashFile(root, names_[i]);
		uint32_t rg = renameGen_.load(std::memory_order_acquire);
		if (rg != renameSeen_) {
			renameSeen_ = rg;
			const RenameAsk& a = renameSlot_[rg & 1u];
			std::string from = a.from, to = a.to;
			int r = rename(root, from, to);
			renameDone_.store((rg << 8) | static_cast<uint32_t>(r), std::memory_order_release);
		}
		if (take(restoreAsk_, restoreSeen_, i) && !trash_.empty()) {
			std::string n = trash_.back();
			trash_.pop_back();
			trashed_.store(static_cast<int>(trash_.size()), std::memory_order_relaxed);
			fs::path back = root / fs::u8path(n + ".json");
			// The name taken meanwhile (another bank of the folder): nothing is
			// written over, the file stays in the trash.
			if (fs::exists(back, ec))
				ec = std::make_error_code(std::errc::file_exists);
			else
				fs::rename(drawer(root) / fs::u8path(n + ".json"), back, ec);
			rescan(root);
			say(ec ? "USER: could not bring %s back" : "%s BACK", n.c_str());
		}
		uint32_t tr = tagAsk_.load(std::memory_order_acquire);
		if (tr != tagSeen_) {
			tagSeen_ = tr;
			int ti = static_cast<int>(tr & 0xFFu), tt = static_cast<int>((tr >> 8) & 0xFFu);
			std::string text;
			if (retag && ti < static_cast<int>(names_.size()) && read(root / fs::u8path(names_[ti] + ".json"), text) && retag(text, tt)) {
				std::string n = names_[ti];
				std::ofstream f(root / fs::u8path(n + ".json"), std::ios::binary);
				f << text;
				f.close();
				rescan(root);
				for (int k = 0; k < static_cast<int>(names_.size()); k++)
					if (names_[k] == n)
						moved_.store(k, std::memory_order_release);
			}
		}
	}
	/// The names on the disk, sorted (UI thread; the tests read it).
	const std::vector<std::string>& names() const { return names_; }

	// --- UI thread, the Rack menu (after a first service(): the folder is known) ---
	/// Could `to` be the name of a file (`except`: the one being renamed, as the
	/// list shows it, or nullptr)? kNameOk, kNameKept (empty), kNameTaken, kNameBad.
	int checkName(const char* to, const char* except) const {
		std::string n;
		int r = cleanName(to, n);
		if (r != kNameOk)
			return r;
		std::string self = except ? except : "";
		for (const std::string& o : onDisk_)  // every file, beyond the 64 of the list too
			if (same(o, n) && !(except && shown(o) == self))
				return kNameTaken;
		for (const std::string& o : trash_)
			if (same(o, n))
				return kNameTaken;
		return kNameOk;
	}
	/// File `from` renamed `to` now (the message is said as for the Push).
	int renameNow(const char* from, const char* to) {
		if (!started_)
			return kNameFailed;
		return rename(std::filesystem::u8path(dir_), from ? from : "", to ? to : "");
	}
	/// File `name` (as the list shows it) to the trash now: Undo in Browse > User brings it back.
	bool deleteNow(const char* name) {
		if (!started_ || !name)
			return false;
		int k = find(name);
		if (k < 0)
			return false;
		return trashFile(std::filesystem::u8path(dir_), names_[k]);
	}
	/// A save with this name: the machine's audio thread takes the snapshot
	/// (takeNamedAsk), the next service() writes it under `name` (cleaned; when
	/// it is taken by then, the next USER nn, and the message says so).
	void askSaveNamed(const char* name) {
		std::string n;
		cleanName(name, n);
		pendingName_ = n;
		pendingGen_ = namedAsk_.load(std::memory_order_relaxed) + 1;
		if (!pendingGen_)
			pendingGen_ = 1;
		namedAsk_.store(pendingGen_, std::memory_order_release);
	}

private:
	static void post(std::atomic<uint32_t>& a, int index) {
		uint32_t r = a.load(std::memory_order_relaxed);
		a.store((((r >> 8) + 1) << 8) | static_cast<uint32_t>(index & 0xFF), std::memory_order_release);
	}
	static bool take(std::atomic<uint32_t>& a, uint32_t& seen, int& index) {
		uint32_t r = a.load(std::memory_order_acquire);
		if (r == seen)
			return false;
		seen = r;
		index = static_cast<int>(r & 0xFFu);
		return true;
	}
	static bool read(const std::filesystem::path& p, std::string& out) {
		std::ifstream f(p, std::ios::binary);
		if (!f)
			return false;
		std::ostringstream ss;
		ss << f.rdbuf();
		out = ss.str();
		return true;
	}
	struct RenameAsk {
		char from[kNameLen + 1] = {};
		char to[kNameLen * 2 + 1] = {};
	};
	static bool same(const std::string& a, const std::string& b) {
		if (a.size() != b.size())
			return false;
		for (size_t i = 0; i < a.size(); i++) {
			char x = a[i], y = b[i];
			if (x >= 'a' && x <= 'z')
				x = static_cast<char>(x - 'a' + 'A');
			if (y >= 'a' && y <= 'z')
				y = static_cast<char>(y - 'a' + 'A');
			if (x != y)
				return false;
		}
		return true;
	}
	/// The file the list shows as `name`, -1 = none.
	int find(const std::string& name) const {
		for (int k = 0; k < static_cast<int>(names_.size()); k++)
			if (shown(names_[k]) == name)
				return k;
		return -1;
	}
	bool trashFile(const std::filesystem::path& root, std::string n) {
		namespace fs = std::filesystem;
		std::error_code ec;
		fs::create_directories(drawer(root), ec);
		fs::rename(root / fs::u8path(n + ".json"), drawer(root) / fs::u8path(n + ".json"), ec);
		bool ok = !ec;
		if (ok) {
			trash_.push_back(n);
			trashed_.store(static_cast<int>(trash_.size()), std::memory_order_relaxed);
			say("%s DELETED (Undo = back)", n.c_str());
		}
		rescan(root);
		return ok;
	}
	/// File `from` (as the list shows it) to `to`: the text untouched.
	int rename(const std::filesystem::path& root, const std::string& from, const std::string& to) {
		namespace fs = std::filesystem;
		rescan(root);  // another bank of the folder may have written since
		int k = find(from);
		if (k < 0) {
			say("%s: not in the bank any more", from.c_str());
			return kNameGone;
		}
		std::string n;
		int r = checkName(to.c_str(), from.c_str());
		if (r == kNameOk)
			cleanName(to.c_str(), n);
		if (r == kNameKept || (r == kNameOk && n == names_[k])) {
			say("%s KEPT", from.c_str());
			return kNameKept;
		}
		if (r == kNameTaken) {
			cleanName(to.c_str(), n);
			say("NAME TAKEN: %s", n.c_str());
			return r;
		}
		if (r == kNameBad) {
			say("NAME NOT ALLOWED (%s)", "A-Z 0-9 - _ + ! #");
			return r;
		}
		std::error_code ec;
		fs::path to2 = root / fs::u8path(n + ".json");
		// Never onto a file that is there (a rename replaces it on Windows); the
		// same file in other letters (a case-blind disk) is not another one.
		if (!same(names_[k], n) && fs::exists(to2, ec))
			ec = std::make_error_code(std::errc::file_exists);
		else
			fs::rename(root / fs::u8path(names_[k] + ".json"), to2, ec);
		rescan(root);
		if (ec) {
			say("USER: could not rename %s", from.c_str());
			return kNameFailed;
		}
		say("%s SAVED", n.c_str());
		return kNameOk;
	}
	void publishSaved(const std::string& name, bool ok) {
		uint32_t g = savedGen_.load(std::memory_order_relaxed) + 1;
		std::snprintf(saved_[g & 1u], sizeof(saved_[0]), "%s", shown(name).c_str());
		savedOk_[g & 1u] = ok;
		savedGen_.store(g, std::memory_order_release);
	}
	void say(const char* fmt, const char* arg) {
		uint32_t g = saidGen_.load(std::memory_order_relaxed) + 1;
		std::snprintf(said_[g & 1u], sizeof(said_[0]), fmt, arg);
		saidGen_.store(g, std::memory_order_release);
	}
	/// "USER 01", the first number free.
	std::string freeName() const {
		auto in = [](const std::vector<std::string>& v, const char* b) {
			for (const std::string& o : v)
				if (same(o, b))
					return true;
			return false;
		};
		for (int n = 1; n < 1000; n++) {
			char buf[16];
			std::snprintf(buf, sizeof(buf), "USER %02d", n);
			if (!in(onDisk_, buf) && !in(trash_, buf))
				return buf;
		}
		return "USER 999";
	}
	/// This bank's drawer of the trash (one per bank: two banks of a folder
	/// never take back each other's files).
	std::filesystem::path drawer(const std::filesystem::path& root) const { return root / ".trash" / drawer_; }
	/// The banks alive per folder (UI thread, but a lock costs nothing there).
	static std::map<std::string, int>& folders() {
		static std::map<std::string, int> m;
		return m;
	}
	static std::mutex& foldersLock() {
		static std::mutex m;
		return m;
	}
	/// One more bank on `dir`: true when it is the only one.
	static bool join(const std::string& dir) {
		std::lock_guard<std::mutex> l(foldersLock());
		return ++folders()[dir] == 1;
	}
	static void leave(const std::string& dir) {
		std::lock_guard<std::mutex> l(foldersLock());
		auto it = folders().find(dir);
		if (it != folders().end() && --it->second <= 0)
			folders().erase(it);
	}
	void rescan(const std::filesystem::path& root) {
		namespace fs = std::filesystem;
		names_.clear();
		std::error_code ec;
		if (fs::is_directory(root, ec))
			for (fs::directory_iterator it(root, ec), end; !ec && it != end; it.increment(ec)) {
				if (!it->is_regular_file(ec) || it->path().extension() != ".json")
					continue;
				names_.push_back(it->path().stem().u8string());
			}
		std::sort(names_.begin(), names_.end());
		onDisk_ = names_;  // all of them: a name is free only when no file has it
		// By family, then by name (a machine with tagOf).
		std::vector<int> tags(names_.size(), -1);
		if (tagOf_) {
			std::vector<std::pair<int, std::string>> byTag;
			for (const std::string& n : names_) {
				std::string text;
				byTag.emplace_back(read(root / fs::u8path(n + ".json"), text) ? tagOf_(text) : -1, n);
			}
			std::stable_sort(byTag.begin(), byTag.end(), [](const std::pair<int, std::string>& a, const std::pair<int, std::string>& b) {
				return a.first != b.first ? a.first < b.first : a.second < b.second;
			});
			for (size_t i = 0; i < byTag.size(); i++) {
				tags[i] = byTag[i].first;
				names_[i] = byTag[i].second;
			}
		}
		if (static_cast<int>(names_.size()) > kMax)
			names_.resize(kMax);
		int back = 1 - front_.load(std::memory_order_relaxed);
		List& l = list_[back];
		l.count = static_cast<int>(names_.size());
		for (int i = 0; i < l.count; i++) {
			l.tag[i] = static_cast<int8_t>(tags[i] < -1 || tags[i] > 127 ? -1 : tags[i]);
			int n = 0;
			for (char ch : names_[i])
				if (n < kNameLen && static_cast<unsigned char>(ch) >= 32 && static_cast<unsigned char>(ch) < 128)
					l.name[i][n++] = ch;
			l.name[i][n] = 0;
		}
		front_.store(back, std::memory_order_release);
	}

	// The audio thread's side.
	std::atomic<bool> saveBusy_{false};
	std::atomic<uint32_t> loadAsk_{0}, deleteAsk_{0}, restoreAsk_{0};
	std::atomic<uint32_t> tagAsk_{0};
	std::atomic<int> moved_{-1};
	std::atomic<bool> incoming_{false};
	int incomingIndex_ = 0, incomingTrack_ = -1;
	List list_[2];
	std::atomic<int> front_{0};
	std::atomic<int> trashed_{0};
	char said_[2][64] = {};
	std::atomic<uint32_t> saidGen_{0};
	uint32_t saidSeen_ = 0;
	char saidCopy_[64] = {};
	// The UI thread's.
	uint32_t loadSeen_ = 0, deleteSeen_ = 0, restoreSeen_ = 0, tagSeen_ = 0;
	// Names (2026-11-04). Audio side: what was saved, the renames asked.
	char saved_[2][kNameLen + 1] = {};
	bool savedOk_[2] = {};
	std::atomic<uint32_t> savedGen_{0};
	uint32_t savedSeen_ = 0;
	RenameAsk renameSlot_[2];
	std::atomic<uint32_t> renameGen_{0}, renameDone_{0};
	std::atomic<uint32_t> namedAsk_{0}, namedFor_{0};
	uint32_t namedAskSeen_ = 0;
	// UI side.
	uint32_t renameSeen_ = 0;
	std::string pendingName_;
	uint32_t pendingGen_ = 0;
	std::function<int(const std::string&)> tagOf_;
	bool started_ = false;
	std::string dir_;
	std::vector<std::string> names_;
	std::vector<std::string> onDisk_;  // every file of the folder (names_ stops at kMax)
	std::vector<std::string> trash_;
	std::string drawer_;  // this bank's drawer in .trash
};

}  // namespace core
