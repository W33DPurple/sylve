#pragma once
// CONFLUENCE, the parts of a piece: taken apart, kept on the disk, brought back beside the piece.
//
// THREE PARTS ARE KEPT: voice, drums, bass. The fourth, REST, is the piece less the three of them, so
// the four together are the piece itself, sample for sample, whatever the network got wrong.
//
// THE FILE, `<id>.stems` in the folder "Stems" of CONFLUENCE: 16 bits at 44100 Hz, packed as FLAC does
// it (each sample guessed from those before it, only the error written), with the last bits of a loud
// part left out where they are 66 dB under it. No Rack here.
#include "StemsNet.hpp"
#include "Track.hpp"
#include <functional>

namespace confluence {

/// The parts of a Track in memory: as many frames, the same rate. Never changes once given to a deck.
struct Stems {
	static constexpr float kScale = 1.5f / 32768.f;  // of the 16 bits: a part may go over the piece it comes from
	std::vector<int16_t> part[3];  // voice, drums, bass: two channels
};

namespace stems {

/// What the file says of itself.
struct Head {
	int64_t frames = 0;               // at 44100 Hz
	int64_t size = 0, modified = 0;   // of the music file it was made from
	uint32_t model = 0;               // 1: Spleeter 4 stems, 2019
};
bool readHead(const std::string& path, Head& h);
/// Do these parts come from this music file, as both are on the disk now? LATER: they cannot be read at
/// this moment (held by another program): nothing is known, nothing is to be thrown away.
enum class Fit : uint8_t { GOOD, CHANGED, LATER };
Fit fits(const std::string& parts, const std::string& music, std::string& why);

/// This thread after the sound, after the window.
void quietly();

struct Work {
	int threads = 4;
	int overlap = 128;        // frames two windows of the network share, mixed one into the other
	int above = 2;            // over 11 kHz, where the network says nothing: 0 all to REST, 1 the mean of its shares, 2 their mean by strength under it
	bool wiener = true;       // the shares made finer by where each part stands between left and right
};
/// Takes `t` (at 44100 Hz) apart. `head`: size and modified filled by the caller. `done` goes from 0 to 1.
bool separate(const Track& t, const Weights& w, const std::string& to, Head head, const Work& work, const Gate& gate, std::atomic<float>* done, std::string& why);
/// The parts for `like`: its rate, its length. `damaged`: what is written there is wrong, not only out of reach (no memory, a file held).
bool read(const std::string& path, const Track& like, Stems& out, std::string& why, const std::atomic<bool>* stop = nullptr, bool* damaged = nullptr);

}  // namespace stems
}  // namespace confluence
