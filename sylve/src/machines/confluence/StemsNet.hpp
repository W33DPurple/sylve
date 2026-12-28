#pragma once
// CONFLUENCE, the network that takes a piece apart: voice, drums, bass and the rest. No Rack here.
//
// It is Spleeter's 4-stem model (Deezer, https://github.com/deezer/spleeter): four U-nets, one a part,
// each reading the sizes of a Fourier transform (512 frames by 1024 bins, two channels) and giving the
// share of its part in each bin. The arithmetic is ours, written for this file; the WEIGHTS are not in
// Sylve: they are taken from Deezer's own release when the user asks for it (StemsGet.hpp), then
// written once in a smaller file of ours (convert()).
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace confluence {

/// A long work on threads of its own, that can wait and that can be given up.
struct Gate {
	std::atomic<bool> stop{false};
	std::atomic<bool> rest{false};  // the sound needs the processor
	/// Here as long as `rest` is on. False: given up.
	bool pass() const;
};

namespace stems {

constexpr int kParts = 4;  // in the order of the model
enum Part { VOICE, DRUMS, BASS, REST };
constexpr int kT = 512, kF = 1024, kWindow = 4096, kHop = 1024, kRate = 44100;
constexpr const char* kModelFile = "stems4.sylve";  // in the folder of CONFLUENCE

/// Some bytes of a file in memory.
struct Slice { const uint8_t* p = nullptr; size_t n = 0; };
/// Deezer's checkpoint (TensorFlow's `model.index` and `model.data-00000-of-00001`), read without
/// TensorFlow: every name and size is checked. Written at `to`, 79 MB.
bool convert(Slice index, Slice data, const std::string& to, std::string& why);

/// The weights of the four networks, ready to be multiplied. Read only: any number of threads.
class Weights {
public:
	Weights();
	~Weights();
	bool load(const std::string& path, std::string& why, bool* damaged = nullptr);  // `damaged`: it is wrong, not only out of reach
	struct Net;
	const Net& net(int part) const;
private:
	std::vector<Net> net_;
};

/// One network at work: its memory (about 50 MB). One thread at a time.
class Runner {
public:
	Runner();
	~Runner();
	/// `in`: kT x kF x 2, the sizes. The result (the same shape, the share 0..1 of each bin) in out().
	/// False: given up.
	bool run(const Weights::Net& net, const float* in, const Gate& gate);
	const float* out() const;
private:
	struct Memory;
	std::unique_ptr<Memory> m_;
};

}  // namespace stems
}  // namespace confluence
