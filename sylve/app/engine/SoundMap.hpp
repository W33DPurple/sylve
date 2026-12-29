#pragma once
// The sound files of the folders the machines look in, and of those the user adds: each heard once by a thread that
// lets everything else pass first, described in a few numbers kept on the disk, and given a place on a map where the
// sounds that are alike are side by side. Nothing else of the disk is ever walked.
#include <array>
#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

namespace appeng {

enum SoundKind : uint8_t { SK_KICK, SK_SNARE, SK_HAT, SK_PERC, SK_BASS, SK_PAD, SK_VOICE, SK_FX, SK_LOOP, SK_OTHER, kSoundKinds };
inline const char* soundKindName(int k) {
	static const char* const n[kSoundKinds] = {"KICK", "SNARE", "HAT", "PERC", "BASS", "PAD", "VOICE", "FX", "LOOP", "OTHER"};
	return n[k < 0 || k >= kSoundKinds ? int(SK_OTHER) : k];
}

/// What is heard in a file, each 0..255.
enum SoundTrait { ST_LENGTH, ST_ATTACK, ST_DECAY, ST_BRIGHT, ST_NOISE, ST_WIDTH, ST_CHANGE, ST_HITS, ST_TONE, ST_PITCH, ST_CREST, ST_STEADY, ST_BAND, kSoundBands = 12, kSoundTraits = ST_BAND + kSoundBands };

struct FoundSound {
	std::string path, name, folder;
	std::string hay;             // where the words are looked for: the name, its folders, its kind; lower case
	uint8_t kind = SK_OTHER;
	bool heard = false;          // its numbers are known: it is on the map
	int8_t note = -1;            // MIDI, -1 = no pitch
	float seconds = 0.f;
	float x = 0.5f, y = 0.5f;    // 0..1
	std::array<uint8_t, kSoundTraits> trait{};
};

struct SoundBook {
	std::vector<FoundSound> s;   // by path
	bool whole = false;          // every file listed was heard, or cannot be read
};

struct SoundMap {
	static SoundMap& get();
	~SoundMap() { close(); }
	struct Root {
		std::string path;
		bool ableton = false;    // its Samples folder: the drums and the drum loops alone, as FORET reads it
	};
	/// UI thread. The first time: `file` (what is kept) is read and the folders walked. After: the folders walked again.
	void open(const std::string& file, const std::vector<Root>& roots);
	bool opened() const { return thread_.joinable(); }
	void close();
	/// The user's own folders. A change walks them again.
	std::vector<std::string> folders();
	void addFolder(const std::string& path);
	void dropFolder(const std::string& path);

	std::shared_ptr<const SoundBook> book();  // never null
	std::atomic<bool> listing{false};         // the folders are being walked
	std::atomic<int> listed{0}, done{0};      // files, and those heard so far
	/// The `n` sounds most like `of`, itself first.
	static std::vector<int> alike(const SoundBook& b, int of, int n);

private:
	struct Known {
		uint64_t size = 0;
		int64_t date = 0;
		bool bad = false;        // it cannot be read, or it is silent
		int8_t byEar = -1;       // the kind it sounds like
		int8_t note = -1;
		uint8_t hits = 0;
		float seconds = 0.f;
		std::array<uint8_t, kSoundTraits> trait{};
	};
	struct File {
		std::string path;
		uint64_t size = 0;
		int64_t date = 0;
		size_t root = 0;         // the length of its folder's path
	};
	void run();
	bool stop() const { return quit_.load(std::memory_order_relaxed) || again_.load(std::memory_order_relaxed); }
	std::vector<File> walk();
	bool listen(const File& f, Known& k);
	void publish(const std::vector<File>& files, bool whole);
	static void place(SoundBook& b);
	void loadFolders();
	void load();
	void save();
	static int kindOf(const File& f, const Known* k);

	std::thread thread_;
	std::mutex m_;               // what follows, and nothing slow under it
	std::condition_variable wake_;
	std::shared_ptr<const SoundBook> book_ = std::make_shared<SoundBook>();
	std::vector<Root> roots_;
	std::vector<std::string> own_;
	std::string file_;           // written once, before the thread
	std::atomic<bool> quit_{false}, again_{false};

	std::unordered_map<std::string, Known> known_;  // the thread's
	std::atomic<bool> dirty_{false};
};

}  // namespace appeng
