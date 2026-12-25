#pragma once
// (corr2 flux F9, analyse finale 2 G36 / F20) THE PANEL BOTH WAYS, once a block.
// Pure C++17, no Rack header (tests/test_corr2_flux_panel.cpp).
//
// A machine kept its panel (Rack params) and its knobs (what the sound reads)
// equal by reading every param at each sample and writing back the ones it
// moved: ~400 reads and compares a sample for RACINE, stopped or playing.
// panelSync does both ways at once and may run once a block: a param that is
// no longer what was last seen was moved outside (the mouse, a preset, a MIDI
// map) and goes to the knob; else a knob that differs was moved by the machine
// (the Push, GEN) and goes to the param. `seen` = each value as last seen or
// written; the first call (ok false) only reads, as the read of before.
namespace core {

template <class Get, class Set>
void panelSync(float* knob, float* seen, int n, bool& ok, Get get, Set set) {
	if (!ok) {
		for (int i = 0; i < n; i++)
			knob[i] = seen[i] = get(i);
		ok = true;
		return;
	}
	for (int i = 0; i < n; i++) {
		const float p = get(i);
		if (p != seen[i])
			knob[i] = seen[i] = p;
		else if (knob[i] != p) {
			set(i, knob[i]);
			seen[i] = knob[i];
		}
	}
}

}  // namespace core
