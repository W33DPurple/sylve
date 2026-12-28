#pragma once
// CONFLUENCE, the notes: the network Basic Pitch (Spotify, 2022, Apache License 2.0; Bittner, Bosch,
// Rubinstein, Meseguer-Brocal, Ewert: "A lightweight instrument-agnostic model for polyphonic note
// transcription and multipitch estimation"), computed here without TensorFlow. Its 16702 numbers are in
// NotesWeights.cpp.
#include <memory>
#include <vector>

namespace confluence {
namespace notes {

constexpr int kNetRate = 22050, kNetHop = 256, kNetIn = 43844, kNetFrames = 172, kKeys = 88;  // key 0: A0, note 21

/// One window of 43844 samples (mono, 22050 Hz). One thread at a time: it holds its memory (6 MB).
class Net {
public:
	Net();
	~Net();
	/// `note`, `onset`: kNetFrames x kKeys, how sure it is (0..1) that the key sounds, that it starts.
	/// `level`: what the transform finds at the key itself, dB.
	void run(const float* in, float* note, float* onset, float* level = nullptr);
private:
	struct Memory;
	std::unique_ptr<Memory> m_;
};

}  // namespace notes
}  // namespace confluence
