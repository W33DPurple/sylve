#pragma once
// CONFLUENCE, the bench of the stems: pieces wait in a line and are taken apart one after the other,
// their notes are written, and the model is fetched. Every function here is the window's and never waits.
#include "Library.hpp"
#include "Stems.hpp"
#include "StemsGet.hpp"
#include <condition_variable>
#include <deque>
#include <memory>
#include <mutex>
#include <set>
#include <thread>

namespace confluence {

class StemsBench {
public:
	/// `home`: the folder of CONFLUENCE; the parts and the model go in its folder "Stems".
	explicit StemsBench(const std::string& home);
	~StemsBench();  // given up, what is half done taken away
	void leave();   // the application closes: everything stops where it is, nothing is waited for here

	// --- the model
	enum Model { NONE, COMING, MAKING, THERE };
	Model model() const { return get_ ? get_->over ? MAKING : Model(get_->at.load()) : Model(model_.load()); }  // over: step() says how it went
	float coming() const { return get_ ? float(double(get_->got.load()) / double(stems::kSize)) : 0.f; }  // 0..1
	void getModel();
	void stopModel();
	/// A file the user has already: Deezer's archive, or ours. Its kind is seen by what it holds.
	void useModel(const std::string& path);

	// --- the pieces
	bool has(uint64_t id) const { return there_.count(id) > 0; }
	std::string file(uint64_t id) const;
	void take(const Facts& f, bool first = false);  // apart, after those that wait; `first`: before them
	enum Kind : uint8_t { MODEL, STEMS, ALSO };
	void giveUp(uint64_t id, Kind kind);  // STEMS: its separation; ALSO: its notes
	void forget(uint64_t id);         // its parts leave the disk
	int place(uint64_t id) const;     // -1 it does not wait, 0 on the bench, n: so many are before it
	int waiting() const;
	float done() const { return done_.load(); }  // of the one on the bench
	/// Anything long that is not a separation, in the same line (the notes). `work`: false, why.
	typedef std::function<bool(const Gate&, std::atomic<float>& done, std::string& said)> Work;
	uint32_t also(uint64_t id, Work work);  // its number, that comes back with its news; 0: this piece has one already
	int alsoPlace(uint64_t id) const;  // as place()

	static int threads();  // what a job may take of the machine
	void rest(bool on);  // the sound needs the processor
	/// What is new, one at a time, each frame.
	struct News { Kind kind = MODEL; uint64_t id = 0; bool ok = false; std::string said; uint32_t number = 0; };
	bool step(News& n);

private:
	struct Job { Kind kind = STEMS; uint64_t id = 0; uint32_t number = 0; Facts facts; Work work; };
	/// The model on its way, on a thread that nobody waits for: a line that says nothing may hold it
	/// twenty seconds. It shares this, not the bench.
	struct Getting {
		std::atomic<int> at{COMING};
		std::atomic<int64_t> got{0};
		std::atomic<bool> stop{false}, over{false}, unwanted{false};  // unwanted: stopped by the hand, not because Sylve closes
		bool ok = false;      // once over
		std::string why;
	};
	std::shared_ptr<Getting> get_;  // the window's
	std::string home_;
	std::set<uint64_t> there_;
	std::atomic<int> model_{NONE};
	std::atomic<float> done_{0.f};
	std::atomic<bool> quit_{false};
	Gate gate_;
	mutable std::mutex lock_;
	std::condition_variable bell_;
	std::deque<Job> line_;            // under lock_
	Job now_;                         // the one on the bench: its kind and its id only
	bool busy_ = false;
	uint32_t number_ = 0;
	std::deque<News> news_;
	std::thread bench_;
	bool awake();  // the thread of the bench is there
	void work();
	bool separate(const Job& j, std::unique_ptr<stems::Weights>& w, std::string& why);
	void get(Model from, std::function<bool(Getting&)> f);
	void tell(News n);
	int placeOf(uint64_t id, Kind k) const;
	std::string modelFile() const { return home_ + "/" + stems::kModelFile; }
};

}  // namespace confluence
