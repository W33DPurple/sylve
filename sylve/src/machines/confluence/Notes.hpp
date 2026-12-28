#pragma once
// CONFLUENCE, the notes of a piece: what each part plays, found by ear, and the MIDI file.
//
//   drums    each stroke is given to a kick (36), a snare (38), a closed (42) or an open hat (46)
//   bass     one note at a time
//   melody   any number of notes: the voice, the rest, a sound on its own (NotesNet.hpp)
//
// Sounds are mono at 44100 Hz. Slow work, never on the audio thread nor the window's.
#include "Stems.hpp"
#include "Track.hpp"
#include <string>
#include <vector>

namespace confluence {
namespace notes {

constexpr double kRate = 44100.0;
struct Note {
	double at = 0.0, len = 0.0;  // seconds
	int key = 60;                // MIDI
	float force = 0.8f;          // 0..1
};
enum What : uint8_t { PARTS, MELODY, BASSLINE, BEAT };  // the four parts of a piece taken apart; or all of it as one thing

std::vector<Note> drums(const std::vector<float>& x, const Gate& gate);
std::vector<Note> bass(const std::vector<float>& x, int threads, const Gate& gate);
std::vector<Note> melody(const std::vector<float>& x, int threads, const Gate& gate, std::atomic<float>* done = nullptr);

/// The notes of one part, a track of the file.
struct Line { std::string name; bool drums = false; std::vector<Note> notes; };
/// Between two times of the piece (`to` 0: its end). `s`: its parts, wanted by PARTS only. Times are the piece's. Empty: given up.
std::vector<Line> listen(const Track& t, const Stems* s, What what, double from, double to, int threads, const Gate& gate, std::atomic<float>* done = nullptr);

/// On the lines of 1/16 of the grid; two notes that fall together are one.
void toSixteenths(std::vector<Line>& lines, const Grid& g);
/// A file of type 1: a track a line, the tempo and the bars of the grid, its start on the first bar line
/// (one bar before, when something is played before it). No grid: 120, from the start of the sound.
std::string midiFile(const std::vector<Line>& lines, const Grid& g);

/// For the bench: the file is read, its parts too (`parts`: their file), and listened to between two times.
struct Order { std::string path, parts, to; What what = PARTS; bool sixteenths = false; Grid grid; int threads = 4; double from = 0.0, until = 0.0; };
bool hear(const Order& o, std::vector<Line>& lines, const Gate& gate, std::atomic<float>& done, std::string& said);
/// And the MIDI file written at `to`.
bool write(const Order& o, const Gate& gate, std::atomic<float>& done, std::string& said);

}  // namespace notes
}  // namespace confluence
