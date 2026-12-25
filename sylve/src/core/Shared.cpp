#include "Shared.hpp"
#include "Words.hpp"  // (corr2 surface, S7) the buses by their real word

#include <algorithm>
#include <cstring>

namespace core {

void Canvas::clear() {
	for (auto& p : pads)
		p = push::PadState();
	for (auto& b : lower)
		b = push::TriState();
	for (auto& b : scene)
		b = push::TriState();
	for (auto& b : buttons)
		b = push::Led::Off;
	std::memset(lines, ' ', sizeof(lines));
	std::memset(bottom, ' ', sizeof(bottom));
	bottomSet = false;
	arrows = false;
}

void Canvas::setBottom(const char* text) {
	push::writeField(bottom, text, push::kDisplayWidth);
	bottomSet = true;
}

void Canvas::setBottomColumn(int col, const char* text) {
	if (col < 0 || col >= push::kDisplayColumns)
		return;
	push::writeField(bottom + push::displayColumnOffset(col), text, push::kDisplayColumnWidth);
	bottomSet = true;
}

void Canvas::setPad(int row, int col, push::PushColor color, push::PadAnim anim, push::PushColor color2) {
	if (row < 0 || row >= push::kPadRows || col < 0 || col >= push::kPadCols)
		return;
	pads[row * push::kPadCols + col] = push::PadState{color, anim, color2};
}

void Canvas::setLower(int index, push::ButtonColor color, push::Led led) {
	if (index < 0 || index >= push::kRowButtons)
		return;
	lower[index] = push::TriState{color, led};
}

void Canvas::setScene(int index, push::ButtonColor color, push::Led led) {
	if (index < 0 || index >= push::kSceneButtons)
		return;
	scene[index] = push::TriState{color, led};
}

void Canvas::setButton(push::Button b, push::Led led) {
	if (b != push::Button::None)
		buttons[static_cast<uint8_t>(b)] = led;
}

void Canvas::setLine(int line, const char* text) {
	if (line < 0 || line >= 3)
		return;
	push::writeField(lines[line], text, push::kDisplayWidth);
}

void Canvas::setColumn(int line, int col, const char* text) {
	if (line < 0 || line >= 3 || col < 0 || col >= push::kDisplayColumns)
		return;
	// (corr2 surface, S7 / G4, contract 5) a name of the four buses (REVERB ECHO GRAINS
	// SHIMMER: capitals are Core's, README_charte) says the bus's real TYPE now, the word
	// Core's own pages say ("C DELAY" there, DELAY on every machine's send page)
	if (line == 1)
		text = words::liveBusName(text);
	push::writeField(lines[line] + push::displayColumnOffset(col), text, push::kDisplayColumnWidth);
}

void Canvas::setColumnAsIs(int line, int col, const char* text) {
	if (line < 0 || line >= 3 || col < 0 || col >= push::kDisplayColumns)
		return;
	push::writeField(lines[line] + push::displayColumnOffset(col), text, push::kDisplayColumnWidth);
}

void Canvas::setBlock(int line, int block, const char* text) {
	if (line < 0 || line >= 3 || block < 0 || block >= 4)
		return;
	push::writeField(lines[line] + block * push::kDisplayBlockWidth, text, push::kDisplayBlockWidth);
}

Registry& Registry::get() {
	static Registry r;
	return r;
}

void Registry::add(Instrument* i) {
	if (!i || contains(i))
		return;
	for (int c = 0; c < kMaxInstruments; c++) {
		// Only the UI thread adds (module constructors, onAdd), so a cell seen
		// empty here stays empty: the stamp can be written before the pointer,
		// which is what resolve() relies on.
		if (entries[c].load(std::memory_order_acquire))
			continue;
		stamps[c].fetch_add(1, std::memory_order_acq_rel);
		Instrument* expected = nullptr;
		if (entries[c].compare_exchange_strong(expected, i, std::memory_order_acq_rel)) {
			generation.fetch_add(1, std::memory_order_acq_rel);
			return;
		}
	}
	// More than kMaxInstruments Push instruments: the extra one stays unreachable.
}

void Registry::remove(Instrument* i) {
	for (auto& e : entries) {
		Instrument* expected = i;
		if (e.compare_exchange_strong(expected, nullptr, std::memory_order_acq_rel))
			generation.fetch_add(1, std::memory_order_acq_rel);
	}
}

bool Registry::contains(const Instrument* i) const {
	if (!i)
		return false;
	for (const auto& e : entries)
		if (e.load(std::memory_order_acquire) == i)
			return true;
	return false;
}

}  // namespace core
