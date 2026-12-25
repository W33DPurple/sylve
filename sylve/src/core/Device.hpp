#pragma once
// The Device button: pages of a machine's own controls on the eight encoders.
// Pure C++17, no Rack dependency (tests/test_device.cpp).
//
// The first page of a machine is the one its surface has always drawn: nothing
// here touches it. The pages after it are plain data, declared by the machine
// next to its surface (machines/*/Push*.hpp): a name, and for each encoder the
// Rack param it turns, a short name and how its value reads. Every control of
// a front panel is a Rack param of the module already, so a page needs no code
// of its own: the Instrument base class turns the param, the machine reads its
// panel as it always did (a move here is a move of the mouse on the façade).
//
// Automation (core/PlayWrite.hpp) follows: what an encoder turns on the page
// shown is its target, so a lane belongs to the control, whatever page shows
// it, and the marks on the display are those of the page shown.
//
// After the last page comes the Push Knobs module that sits next to the
// machine, when there is one (core/Slots.hpp); then the first page again.
// Push Core decides where a press goes: deviceStep().
#include "Shared.hpp"
#include "Words.hpp"     // (corr surface) the words of the display
#include "Families.hpp"  // (2026-12-24, familles) the long lists
#include "FmtValue.hpp"  // (corr surface) one way to write a value

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace core {

/// How a value reads on the display.
enum DeviceKind : uint8_t {
	DEV_DIAL,     // a knob or a slider: 0.0 to 10.0 over its travel
	DEV_BIPOLAR,  // a knob with a centre: -5.0 to +5.0
	DEV_PERCENT,  // 0 to 100 %
	DEV_SWITCH,   // positions with names ("SAW|SQUARE", from the lowest value)
	DEV_NUMBER,   // a whole number: the value of the param itself
	// (corr surface, B5 / T10) a unit, by the machine's own law, written in `steps`:
	// nullptr = the param is already in the unit; "exp A B" = A at the bottom, B at
	// the top, on an exponential travel (Rack's displayBase); "lin A B" = a straight one.
	DEV_MS,       // milliseconds: "152ms", "1.20s"
	DEV_HZ,       // hertz: "440Hz", "4.7kHz"
	DEV_DB,       // decibels: "-6.0dB"
};

struct DeviceControl {
	int param;          // Rack param of the module, -1 = nothing on this encoder
	const char* name;   // on the display, <= 8 ASCII characters
	uint8_t kind;
	const char* steps;  // DEV_SWITCH: the names of the positions, '|' between them
};

constexpr DeviceControl kDeviceNone = {-1, "", DEV_DIAL, nullptr};

struct DevicePage {
	const char* name;  // "OSC", "MIXER", "FILTER"...: <= 10 characters
	DeviceControl control[push::kEncoders];
};

/// The pages of a machine after its own first page.
struct DeviceMap {
	const DevicePage* pages = nullptr;
	int count = 0;

	/// Pages in all, the machine's own first one included.
	int total() const { return 1 + count; }
	/// `page`: 0 = the machine's own page (nullptr), 1.. = these.
	const DevicePage* at(int page) const { return page >= 1 && page <= count ? &pages[page - 1] : nullptr; }
	const DeviceControl* control(int page, int encoder) const {
		const DevicePage* p = at(page);
		if (!p || encoder < 0 || encoder >= push::kEncoders || p->control[encoder].param < 0)
			return nullptr;
		return &p->control[encoder];
	}
	/// What encoder `encoder` turns on `page`, -1 = nothing (or the first page:
	/// the machine says it itself).
	int target(int page, int encoder) const {
		const DeviceControl* c = control(page, encoder);
		return c ? c->param : -1;
	}
	/// A page shows this param.
	bool reaches(int param) const {
		for (int p = 0; p < count; p++)
			for (const DeviceControl& c : pages[p].control)
				if (c.param == param)
					return true;
		return false;
	}
};

/// The params behind the pages: the module's own (Instrument), or an array in
/// the tests.
struct DeviceParams {
	virtual ~DeviceParams() = default;
	virtual float deviceMin(int param) const = 0;
	virtual float deviceMax(int param) const = 0;
	virtual float deviceGet(int param) const = 0;
	virtual void deviceSet(int param, float value) = 0;
};

/// Name `index` of "A|B|C" into `out`; false when there is none.
inline bool deviceStepName(const char* steps, int index, char* out, size_t size) {
	if (!steps || index < 0)
		return false;
	const char* p = steps;
	for (int i = 0; i < index; i++) {
		p = std::strchr(p, '|');
		if (!p)
			return false;
		p++;
	}
	const char* end = std::strchr(p, '|');
	size_t n = end ? static_cast<size_t>(end - p) : std::strlen(p);
	if (n >= size)
		n = size - 1;
	std::memcpy(out, p, n);
	out[n] = 0;
	return true;
}
inline int deviceStepCount(const char* steps) {
	if (!steps || !steps[0])
		return 0;
	int n = 1;
	for (const char* p = steps; *p; p++)
		n += *p == '|';
	return n;
}

/// (corr surface, B5) The value in its unit of a DEV_MS / DEV_HZ / DEV_DB control:
/// the law of `steps` ("exp A B", "lin A B") over `norm`, else the raw value.
inline float deviceUnitValue(const char* law, float v, float norm) {
	if (!law || (std::strncmp(law, "exp ", 4) && std::strncmp(law, "lin ", 4)))
		return v;
	char* end = nullptr;
	float a = std::strtof(law + 4, &end);
	float b = std::strtof(end, nullptr);
	if (law[0] == 'e' && a > 0.f && b > 0.f)
		return a * std::pow(b / a, norm);
	return a + (b - a) * norm;
}

/// The value of a control, in the eight characters under its name.
inline void deviceValue(const DeviceControl& c, const DeviceParams& p, char* out, size_t size) {
	float lo = p.deviceMin(c.param), hi = p.deviceMax(c.param), v = p.deviceGet(c.param);
	float norm = hi > lo ? (v - lo) / (hi - lo) : 0.f;
	norm = norm < 0.f ? 0.f : (norm > 1.f ? 1.f : norm);
	switch (c.kind) {
		case DEV_BIPOLAR:  // (corr surface, B4 / T9) in percent, as every page (was -5.0..+5.0)
			fmtValue(FMT_BIP, 2.f * norm - 1.f, out, size);
			break;
		case DEV_PERCENT:
			std::snprintf(out, size, "%d%%", static_cast<int>(std::lround(norm * 100.f)));
			break;
		case DEV_SWITCH:
			if (!deviceStepName(c.steps, static_cast<int>(std::lround(v - lo)), out, size))
				std::snprintf(out, size, "%d", static_cast<int>(std::lround(v)));
			break;
		case DEV_NUMBER:
			std::snprintf(out, size, "%d", static_cast<int>(std::lround(v)));
			break;
		case DEV_MS: fmtValue(FMT_MS, deviceUnitValue(c.steps, v, norm), out, size); break;
		case DEV_HZ: fmtValue(FMT_HZ, deviceUnitValue(c.steps, v, norm), out, size); break;
		case DEV_DB: fmtValue(FMT_DB, deviceUnitValue(c.steps, v, norm), out, size); break;
		default:  // (corr surface, B4 / T9) a percent (was the dial 0.0-10.0)
			fmtValue(FMT_PCT, norm, out, size);
			break;
	}
}

/// An encoder turned on a page: the law of every machine (2 % of the travel
/// per accelerated step, a tenth of that with Shift); a switch or a number
/// moves one position per turn event.
inline void deviceNudge(const DeviceControl& c, DeviceParams& p, int delta, bool fine) {
	if (c.param < 0 || delta == 0)
		return;
	float lo = p.deviceMin(c.param), hi = p.deviceMax(c.param), v = p.deviceGet(c.param);
	int at = static_cast<int>(std::lround(v - lo));
	if (c.kind == DEV_SWITCH && families::stepsTurn(c.steps, at, delta, fine))  // (2026-12-24, familles) a long list: in its family, Shift = the next one
		v = lo + static_cast<float>(at);
	else if (c.kind == DEV_SWITCH || c.kind == DEV_NUMBER)
		v = std::round(v) + (delta > 0 ? 1.f : -1.f);
	else
		v += (hi - lo) * 0.02f * static_cast<float>(delta) * (fine ? 0.1f : 1.f);
	p.deviceSet(c.param, v < lo ? lo : (v > hi ? hi : v));
}

/// The name of a control over its value: the FAMILY where a long list stands (line 1
/// ANALOG, line 2 PROPHET, as the inserts), else its own.
inline const char* deviceName(const DeviceControl& c, const DeviceParams& p) {
	if (c.param < 0 || c.kind != DEV_SWITCH || !c.steps)
		return c.name;
	const char* fam = families::stepsFamily(c.steps, static_cast<int>(std::lround(p.deviceGet(c.param) - p.deviceMin(c.param))));
	return fam ? fam : c.name;
}

/// The page on the display: its number and name at the left of the first
/// line, the eight names on the second line, the eight values on the third.
inline void deviceDraw(Canvas& cv, const DeviceMap& map, int page, const DeviceParams& p) {
	const DevicePage* pg = map.at(page);
	if (!pg)
		return;
	char buf[24];
	std::snprintf(buf, sizeof(buf), "%d/%d %s", page + 1, map.total(), pg->name);
	cv.setBlock(0, 0, buf);
	for (int e = 0; e < push::kEncoders; e++) {
		const DeviceControl& c = pg->control[e];
		cv.setColumn(1, e, c.param >= 0 ? deviceName(c, p) : "");
		buf[0] = 0;
		if (c.param >= 0)
			deviceValue(c, p, buf, push::kDisplayColumnWidth + 1);
		cv.setColumn(2, e, buf);
	}
}

/// Where a press of Device goes. The places are the pages 0 .. pages-1 of the
/// machine, then the Knobs next door when there is one.
struct DevicePlace {
	int page = 0;        // of the machine
	bool guest = false;  // the Knobs next door has the Push
};
inline int devicePlaces(int pages, bool hasGuest) {
	return (pages < 1 ? 1 : pages) + (hasGuest ? 1 : 0);
}
/// `back`: Shift + Device. From the last place a press comes round to the
/// first page.
inline DevicePlace deviceStep(DevicePlace now, int pages, bool hasGuest, bool back) {
	if (pages < 1)
		pages = 1;
	int places = devicePlaces(pages, hasGuest);
	int at = now.guest && hasGuest ? pages : (now.page < 0 ? 0 : (now.page >= pages ? pages - 1 : now.page));
	at = (at + (back ? places - 1 : 1)) % places;
	DevicePlace next;
	next.guest = at >= pages;
	next.page = next.guest ? 0 : at;
	return next;
}

}  // namespace core
