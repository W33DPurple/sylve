#pragma once
// (v3-live, 2026-11-23) SYNC LINK: Ableton Link (the tempo and the bar of
// every Link app on the network: Live, other Racks, phones...). This header
// is Rack-free and Link-free; the Link library (dep/link, GPL v2+, asio) is
// only in src/link/LinkClock.cpp, its own translation unit (its Windows and
// socket headers stay there).
//
// Nothing is opened on the network until enable(true) (Core's SYNC LINK): no
// firewall question for whoever never turns it on.
//
// THREADS. enable() / peers(): any thread but the audio one for enable (it
// starts and stops Link's own threads). capture() / setTempo(): the audio
// thread only (Link's realtime-safe calls: no lock, no allocation).
#include <atomic>

namespace linkclock {

struct Clock {
	Clock();
	~Clock();
	Clock(const Clock&) = delete;
	Clock& operator=(const Clock&) = delete;

	/// Joins (true) or leaves (false) the Link session. The UI thread.
	void enable(bool on);
	bool enabled() const;
	/// How many other Link apps are in the session (0 when alone or off).
	int peers() const;
	/// The audio thread: the session's tempo, and the beat (quantum 4: bar
	/// phase) at `aheadSeconds` from now (the output's latency). False when off.
	/// (v6, L7) `playing`: the session's Start / Stop (Link's Start/Stop Sync).
	bool capture(double aheadSeconds, double& tempo, double& beat, bool* playing = nullptr);
	/// The audio thread: the tempo changed here (the Push) for everybody.
	void setTempo(double bpm);
	/// (v6, L7) The audio thread: Play / Stop here, for the apps that sync Start / Stop.
	void setPlaying(bool on);

	struct Impl;

private:
	std::atomic<Impl*> impl_{nullptr};  // made on the first enable(), freed with the Clock
};

/// The phase gap (in beats, -2..2) from Core's beat to Link's, on a bar of 4.
inline double phaseGap(double coreBeat, double linkBeat) {
	double d = linkBeat - coreBeat;
	d -= 4.0 * static_cast<double>(static_cast<long long>(d / 4.0));
	if (d >= 2.0)
		d -= 4.0;
	if (d < -2.0)
		d += 4.0;
	return d;
}
/// How fast Core runs to close the gap: 1 = the tempo, at most 25 % faster
/// or slower. (2026-12-01) Whatever the gap, two beats at most: closed in
/// about eight beats. Before, more than half a beat jumped (silence or a burst).
inline double linkRate(double gap) {
	double r = 1.0 + 2.0 * gap;
	return r < 0.75 ? 0.75 : (r > 1.25 ? 1.25 : r);
}
/// The gap to close, sample after sample. Near half a bar (2 beats) the
/// shortest way changes side with the jitter of the two clocks: Slide keeps
/// the side it took, or Core would be pushed both ways and never get there.
struct Slide {
	double last = 0.0;
	double gap(double coreBeat, double linkBeat) {
		double g = phaseGap(coreBeat, linkBeat);
		if (last > 1.5 && g < -1.5)
			g += 4.0;
		else if (last < -1.5 && g > 1.5)
			g -= 4.0;
		last = g;
		return g;
	}
};

}  // namespace linkclock
