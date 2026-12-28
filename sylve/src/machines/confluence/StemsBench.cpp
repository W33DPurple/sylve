// CONFLUENCE, the bench of the stems: one thread that works, one that fetches the model.
#include "StemsBench.hpp"
#include "Bytes.hpp"
#include <cstdlib>

namespace confluence {

namespace fs = std::filesystem;

namespace {
void drop(const std::string& path) { std::error_code e; fs::remove(fs::u8path(path), e); }
}  // namespace

StemsBench::StemsBench(const std::string& home) : home_(home + "/Stems") {
	try {
		fs::create_directories(fs::u8path(home_));
		for (const auto& f : fs::directory_iterator(fs::u8path(home_))) {
			const std::string name = f.path().filename().u8string();
			if (name == stems::kModelFile) model_ = THERE;
			else if (bytes::extension(name) == "part" && name.find("4stems.tar.gz") == std::string::npos) drop(home_ + "/" + name);  // left by a stop in the middle; the archive goes on from there
			else if (bytes::extension(name) == "stems") if (const uint64_t id = std::strtoull(name.c_str(), nullptr, 10)) there_.insert(id);
		}
	}
	catch (std::exception&) {}
	awake();
}
bool StemsBench::awake() {
	if (bench_.joinable()) return true;
	try { bench_ = std::thread([this] { work(); }); }
	catch (std::exception&) { return false; }
	return true;
}
void StemsBench::leave() {
	{
		std::lock_guard<std::mutex> l(lock_);
		quit_ = true, line_.clear();
		gate_.stop = true;
	}
	if (get_) get_->stop = true;
	bell_.notify_all();
}
StemsBench::~StemsBench() {
	leave();
	if (bench_.joinable()) bench_.join();
}
void StemsBench::tell(News n) {
	std::lock_guard<std::mutex> l(lock_);
	news_.push_back(std::move(n));
}

// ---------------------------------------------------------------- the model

static const char* const kFull = "too big for the memory left";

void StemsBench::get(Model from, std::function<bool(Getting&)> f) {
	auto g = std::make_shared<Getting>();
	g->at = from, get_ = g;
	try {
		std::thread([g, f] {
			stems::quietly();
			try { g->ok = f(*g); }
			catch (std::exception&) { g->ok = false, g->why = kFull; }
			g->over = true;
		}).detach();
	}
	catch (std::exception&) { g->why = kFull, g->over = true; }
}
void StemsBench::getModel() {
	if (model() != NONE) return;
	get(COMING, [part = home_ + "/4stems.tar.gz.part", to = modelFile()](Getting& g) {
		if (!stems::fetch(part, g.got, g.stop, g.why)) {
			if (g.unwanted) drop(part);  // else what came stays: the next time goes on from there
			return false;
		}
		g.at = MAKING;
		bool wrong = false;
		const bool ok = stems::unpackModel(part, to, g.why, &wrong, &g.stop);
		if (ok || wrong) drop(part);  // the disk full, or no memory: it is good, it is kept
		return ok;
	});
}
void StemsBench::stopModel() { if (get_) get_->unwanted = true, get_->stop = true; }
void StemsBench::useModel(const std::string& path) {
	if (model() == COMING || model() == MAKING) return;
	get(MAKING, [path, to = modelFile()](Getting& g) {
		if (bytes::extension(path) != "sylve") return stems::unpackModel(path, to, g.why, nullptr, &g.stop);
		auto w = std::make_unique<stems::Weights>();  // ours, made on another machine
		if (!w->load(path, g.why)) return false;
		std::error_code e;
		fs::copy_file(fs::u8path(path), fs::u8path(to + ".part"), fs::copy_options::overwrite_existing, e);
		if (!e) fs::rename(fs::u8path(to + ".part"), fs::u8path(to), e);
		if (e) drop(to + ".part"), g.why = "cannot write in its folder";
		return !e;
	});
}

// ---------------------------------------------------------------- the line

std::string StemsBench::file(uint64_t id) const { return home_ + "/" + std::to_string(id) + ".stems"; }
int StemsBench::placeOf(uint64_t id, Kind k) const {
	std::lock_guard<std::mutex> l(lock_);
	if (busy_ && now_.id == id && now_.kind == k) return 0;
	for (size_t n = 0; n < line_.size(); n++)
		if (line_[n].id == id && line_[n].kind == k) return int(n) + (busy_ ? 1 : 0);
	return -1;
}
int StemsBench::place(uint64_t id) const { return placeOf(id, STEMS); }
int StemsBench::alsoPlace(uint64_t id) const { return placeOf(id, ALSO); }
int StemsBench::waiting() const {
	std::lock_guard<std::mutex> l(lock_);
	return int(line_.size()) + (busy_ ? 1 : 0);
}
void StemsBench::take(const Facts& f, bool first) {
	if (has(f.id) || place(f.id) >= 0) return;
	if (!awake()) return tell({STEMS, f.id, false, kFull, 0});
	{
		std::lock_guard<std::mutex> l(lock_);
		Job j;
		j.id = f.id, j.facts = f;
		first ? line_.push_front(std::move(j)) : line_.push_back(std::move(j));
	}
	bell_.notify_all();
}
uint32_t StemsBench::also(uint64_t id, Work work) {
	if (alsoPlace(id) >= 0) return 0;
	const uint32_t number = ++number_;
	if (!awake()) return tell({ALSO, id, false, kFull, number}), number;
	{
		std::lock_guard<std::mutex> l(lock_);
		Job j;
		j.kind = ALSO, j.id = id, j.number = number, j.work = std::move(work);
		line_.push_back(std::move(j));
	}
	bell_.notify_all();
	return number;
}
void StemsBench::giveUp(uint64_t id, Kind kind) {
	std::lock_guard<std::mutex> l(lock_);
	if (busy_ && now_.id == id && now_.kind == kind) gate_.stop = true;
	for (size_t n = 0; n < line_.size();) line_[n].id == id && line_[n].kind == kind ? void(line_.erase(line_.begin() + std::ptrdiff_t(n))) : void(n++);
}
void StemsBench::forget(uint64_t id) {
	if (there_.erase(id)) drop(file(id));
}
int StemsBench::threads() { return std::max(1, std::min(4, int(std::thread::hardware_concurrency()) / 3)); }  // the sound, the window and the rest of the machine keep theirs
void StemsBench::rest(bool on) { gate_.rest = on; }
bool StemsBench::step(News& n) {
	if (get_ && get_->over) {
		n = {MODEL, 0, get_->ok, get_->stop ? "" : get_->why, 0};
		if (n.ok) model_ = THERE;  // else the one that was there, if any, still is
		return get_.reset(), true;
	}
	std::unique_lock<std::mutex> l(lock_, std::try_to_lock);
	if (!l || news_.empty()) return false;
	n = std::move(news_.front()), news_.pop_front();
	if (n.kind == STEMS && n.ok) there_.insert(n.id);
	return true;
}

bool StemsBench::separate(const Job& j, std::unique_ptr<stems::Weights>& w, std::string& why) {
	if (model_ != THERE) return why = "the model of the stems is not here yet", false;
	if (!w) {
		auto fresh = std::make_unique<stems::Weights>();
		bool damaged = false;
		if (!fresh->load(modelFile(), why, &damaged)) {
			if (damaged) drop(modelFile()), model_ = NONE;  // to be fetched again
			return false;
		}
		w = std::move(fresh);
	}
	int64_t size = 0, modified = 0;  // as it is now, not as the library saw it last: what the parts are compared with later
	bytes::stamp(j.facts.path, size, modified);
	Track t;
	if (!decodeFile(j.facts.path, float(stems::kRate), t, why, &gate_.stop)) return false;
	stems::Work how;
	how.threads = threads();
	return stems::separate(t, *w, file(j.id), {t.frames, size, modified, 1}, how, gate_, &done_, why);
}
void StemsBench::work() {
	stems::quietly();
	std::unique_ptr<stems::Weights> w;
	for (;;) {
		Job j;
		{
			std::unique_lock<std::mutex> l(lock_);
			busy_ = false;
			if (line_.empty() && w) l.unlock(), w.reset(), l.lock();  // 160 MB given back
			bell_.wait(l, [&] { return quit_ || !line_.empty(); });
			if (quit_) return;
			j = std::move(line_.front()), line_.pop_front();
			now_.id = j.id, now_.kind = j.kind, busy_ = true;
			gate_.stop = false, done_ = 0.f;
		}
		News n;
		n.kind = j.kind, n.id = j.id, n.number = j.number;
		try { n.ok = j.kind == STEMS ? separate(j, w, n.said) : j.work(gate_, done_, n.said); }
		catch (std::exception&) { n.ok = false, n.said = kFull; }
		if (!n.ok && gate_.stop) n.said.clear();  // given up by the hand: nothing to say
		if (!quit_) tell(std::move(n));
	}
}

}  // namespace confluence
