#include "Push23.hpp"

#include <cstring>

namespace push {

// ---------------------------------------------------------------------------
// The tables
// ---------------------------------------------------------------------------

const ButtonPlace kPlaces[kButtonCount] = {
	{Button::TapTempo, 3, 3, false, "Tap Tempo", "Tap Tempo"},
	{Button::Metronome, 9, 9, false, "Metronome", "Metronome"},
	{Button::Master, 28, 28, false, "Master", "Main Track"},
	{Button::Stop, 29, 29, true, "Stop Clip", "Stop Clip"},
	{Button::Left, 44, 44, false, "Left", "D-pad left"},
	{Button::Right, 45, 45, false, "Right", "D-pad right"},
	{Button::Up, 46, 46, false, "Up", "D-pad up"},
	{Button::Down, 47, 47, false, "Down", "D-pad down"},
	{Button::Select, 48, 48, false, "Select", "Select"},
	{Button::Shift, 49, 49, false, "Shift", "Shift"},
	{Button::Note, 50, 50, false, "Note", "Note"},
	{Button::Session, 51, 51, false, "Session", "Session"},
	{Button::AddEffect, 52, 32, false, "Add Device", "Add"},
	{Button::AddTrack, 53, 81, false, "Add Track", "Learn"},
	{Button::OctaveDown, 54, 54, false, "Octave Down", "Octave Down"},
	{Button::OctaveUp, 55, 55, false, "Octave Up", "Octave Up"},
	{Button::Repeat, 56, 56, false, "Repeat", "Repeat"},
	{Button::Accent, 57, 57, false, "Accent", "Accent"},
	{Button::Scales, 58, 58, false, "Scale", "Scale"},
	{Button::User, 59, 59, false, "User", "User"},
	{Button::Mute, 60, 60, true, "Mute", "Mute"},
	{Button::Solo, 61, 61, true, "Solo", "Solo"},
	{Button::In, 62, 62, false, "Page Left", "Page Left"},
	{Button::Out, 63, 63, false, "Page Right", "Page Right"},
	{Button::Play, 85, 85, true, "Play", "Play"},
	{Button::Record, 86, 86, true, "Record", "Record"},
	{Button::New, 87, 92, false, "New", "New"},
	{Button::Duplicate, 88, 88, false, "Duplicate", "Duplicate"},
	{Button::Automation, 89, 89, true, "Automate", "Automate"},
	{Button::FixedLength, 90, 90, false, "Fixed Length", "Fixed Length"},
	{Button::Device, 110, 110, false, "Device", "Device"},
	{Button::Browse, 111, 33, false, "Browse", "Swap"},
	{Button::Track, 31, 31, false, "Layout", "Layout"},
	{Button::Clip, 113, 113, false, "Clip", "Clip"},
	{Button::Volume, 112, 112, false, "Mix", "Mix"},
	{Button::PanSend, 35, 35, false, "Convert", "Convert"},
	{Button::Quantize, 116, 116, false, "Quantize", "Quantize"},
	{Button::Double, 117, 117, false, "Double Loop", "Double Loop"},
	{Button::Delete, 118, 118, false, "Delete", "Delete"},
	{Button::Undo, 119, 119, false, "Undo", "Undo"},
};
const ButtonPlace& placeOf(Button b) {
	for (const ButtonPlace& p : kPlaces)
		if (p.button == b)
			return p;
	return kPlaces[0];
}

namespace {
constexpr uint8_t kHead[6] = {0xF0, 0x00, 0x21, 0x1D, 0x01, 0x01};
constexpr uint8_t kIdentityAsk[6] = {0xF0, 0x7E, 0x01, 0x06, 0x01, 0xF7};
enum : uint8_t { kSetEntry = 0x03, kGetEntry = 0x04, kReapply = 0x05, kMidiMode = 0x0A, kStrip = 0x17, kPressure = 0x1E };
constexpr uint8_t kStripFactory = 0x68;  // a bend, a point of light, back to the centre
constexpr int kStripMax = 16320;
constexpr uint8_t kKnobTurn = 14, kKnobPress3 = 15, kSets3 = 80;

uint8_t ccOf(const ButtonPlace& p, PushModel m) { return m == PushModel::Push3 ? p.push3 : p.push2; }
bool isRow(uint8_t cc) { return (cc >= 20 && cc <= 27) || (cc >= 102 && cc <= 109); }
bool isLight(uint8_t cc, PushModel m) {
	if (isRow(cc) || isSceneCC(cc))
		return true;
	for (const ButtonPlace& p : kPlaces)
		if (ccOf(p, m) == cc)
			return true;
	return false;
}
uint32_t rgbOf(const uint8_t* v) {
	return uint32_t((v[0] & 127) | (v[1] & 1) << 7) << 16 | uint32_t((v[2] & 127) | (v[3] & 1) << 7) << 8 | uint32_t((v[4] & 127) | (v[5] & 1) << 7);
}
}  // namespace

PushModel identityOf(const uint8_t* b, int n) {
	// F0 7E 01 06 02 | 00 21 1D | family, 2 bytes | member, 2 bytes | ...
	if (n < 13 || b[0] != 0xF0 || b[1] != 0x7E || b[3] != 0x06 || b[4] != 0x02 || b[5] != 0x00 || b[6] != 0x21 || b[7] != 0x1D || b[9] != 0x32)
		return PushModel::None;
	return b[8] == 0x67 ? PushModel::Push2 : b[8] == 0x69 ? PushModel::Push3 : PushModel::None;
}

bool allowed(PushModel m, const uint8_t* b, int n) {
	if ((m != PushModel::Push2 && m != PushModel::Push3) || !b || n < 1)
		return false;
	const bool two = m == PushModel::Push2;
	for (int i = 1; i < n - (b[0] == 0xF0 ? 1 : 0); i++)
		if (b[i] & 0x80)
			return false;
	if (n == 1)  // Start, Clock: the animations of the Push 2 (ASC, "LED Animation")
		return two && (b[0] == 0xFA || b[0] == 0xF8);
	if (n == 3 && (b[0] & 0xF0) == 0x90)  // a pad (MAP); the channel is the animation, Push 2 only
		return isPadNote(b[1]) && (two || b[0] == 0x90);
	if (n == 3 && (b[0] & 0xF0) == 0xB0)  // the light of a button (MAP; DBM for the Push 3)
		return isLight(b[1], m) && (two || b[0] == 0xB0);
	if (n == 6 && !std::memcmp(b, kIdentityAsk, 6))  // universal device inquiry
		return true;
	if (n < 8 || std::memcmp(b, kHead, 6) || b[n - 1] != 0xF7)
		return false;
	switch (b[6]) {
		case kSetEntry: return n == 17 && b[9] <= 1 && b[11] <= 1 && b[13] <= 1 && b[15] <= 1;  // ASC 2.6; DBM
		case kGetEntry: return n == 9;                                                         // ASC 2.6; DBM
		case kReapply: return n == 8;                                                          // ASC 2.6; DBM
		case kMidiMode: return two && n == 9 && b[7] <= 1;                                     // ASC 2.4
		case kStrip: return two && n == 9 && b[7] == kStripFactory;                            // ASC 2.10
		case kPressure: return n == 9 && b[7] <= 1;                                            // ASC 2.8; DBM
		default: return false;
	}
}

static bool standsAlone(const char* at, int size) { return !(at[size] >= '0' && at[size] <= '9'); }

PushModel portModel(const char* name, bool input) {
	PushModel m = PushModel::None;
	if (const char* p = std::strstr(name, "Push 2"); p && standsAlone(p, 6))
		m = PushModel::Push2;
	else if (const char* q = std::strstr(name, "Push 3"); q && standsAlone(q, 6))
		m = PushModel::Push3;
	if (m == PushModel::None)
		return m;
	const bool second = std::strstr(name, input ? "MIDIIN2" : "MIDIOUT2") || std::strstr(name, "User") || std::strstr(name, "MIDI 2");
	if (m == PushModel::Push2)
		return second ? m : PushModel::None;
	// The Push 3 plays on its first port: every other one is told by its name.
	const bool other = second || std::strstr(name, "MIDIIN") || std::strstr(name, "MIDIOUT") || std::strstr(name, "External") || std::strstr(name, "MIDI 3");
	return other ? PushModel::None : m;
}

// ---------------------------------------------------------------------------
// The link: who it is, its mode, its palette, then the lights
// ---------------------------------------------------------------------------

void Push23::enter(Phase p) {
	phase_ = p;
	step_ = tries_ = 0;
	since_ = 0.f;
}

void Push23::start(PushModel expected) {
	if (model_ != expected)
		savedSet_ = false;  // the same one that comes back may still have the machines' palette: its own stays kept
	model_ = expected;
	stranger_ = ownPalette_ = false;
	takes_ = 0;
	touched_ = 0;
	knobSwing_ = false;
	knobSaid_ = 0.f;
	clock_ = blink_ = beat_ = 0.f;
	clockStarted_ = false;
	std::memset(lines_, ' ', sizeof(lines_));
	linesVersion_++;
	for (int i = 0; i < 128; i++)
		map_[i] = uint8_t(i), known_[i] = false;
	for (int i = 0; i < kLights; i++)
		want_[i] = has_[i] = Light(), sent_[i] = false;
	wantsAll_ = true;
	enter(expected == PushModel::Push2 || expected == PushModel::Push3 ? Phase::Asking : Phase::Off);
}

const char* Push23::phaseText() const {
	if (stranger_)
		return "another device answered";
	switch (phase_) {
		case Phase::Off: return "off";
		case Phase::Asking: return "no answer yet";
		case Phase::Opening: return "opening";
		case Phase::Reading: return "reading its colours";
		case Phase::Writing: return "setting the colours";
		case Phase::Ready: return ownPalette_ ? "ready" : "ready, with its own colours";
		case Phase::Closing: return "closing";
	}
	return "";
}

void Push23::give(MidiSink& out, const uint8_t* bytes, int size) {
	if (!allowed(model_, bytes, size)) {
		refused_++;
		return;
	}
	out.send(bytes, size);
}

void Push23::command(MidiSink& out, std::initializer_list<uint8_t> args) {
	uint8_t b[24];
	std::memcpy(b, kHead, 6);
	int n = 6;
	for (uint8_t a : args)
		b[n++] = a;
	b[n++] = 0xF7;
	give(out, b, n);
	since_ = 0.f;
}

uint8_t Push23::nearest(uint32_t rgb, const uint32_t* palette, const bool* known) {
	if (!rgb)
		return 0;
	auto part = [](uint32_t c, int s) { return int(c >> s & 255); };
	int best = 0;
	long least = 0x7FFFFFFF;
	for (int i = 1; i < 128; i++) {
		if (!known[i] || !palette[i])
			continue;
		const int r = part(rgb, 16) - part(palette[i], 16), g = part(rgb, 8) - part(palette[i], 8), b = part(rgb, 0) - part(palette[i], 0);
		const long d = 2L * r * r + 4L * g * g + 3L * b * b;
		if (d < least)
			least = d, best = i;
	}
	return uint8_t(best);
}

/// The palette could not be read whole: nothing is written, each colour takes the nearest entry known.
void Push23::nearestMap() {
	uint32_t rgb[128] = {};
	for (int i = 0; i < 128; i++)
		if (known_[i])
			rgb[i] = rgbOf(palette_[i].v);
	// ASC, "Default Color Palettes": the end of the factory palette.
	static const struct { uint8_t at; uint32_t rgb; } factory[] = {{122, 0xCCCCCC}, {123, 0x404040}, {124, 0x141414}, {125, 0x0000FF}, {126, 0x00FF00}, {127, 0xFF0000}};
	for (const auto& f : factory)
		if (!known_[f.at])
			known_[f.at] = true, rgb[f.at] = f.rgb;
	for (int i = 0; i < 128; i++)
		map_[i] = nearest(paletteRgb(uint8_t(i)), rgb, known_);
}

/// All 128 entries are there: kept as the device's own, unless they are the machines' already.
void Push23::paletteRead() {
	int ours = 0;
	for (int i = 0; i < 128; i++)
		ours += rgbOf(palette_[i].v) == paletteRgb(uint8_t(i));
	if (ours < 100) {
		std::memcpy(saved_, palette_, sizeof(saved_));
		savedSet_ = true;
	}
	for (int i = 0; i < 128; i++)
		map_[i] = uint8_t(i);
	ownPalette_ = true;
	enter(ours == 128 ? Phase::Ready : Phase::Writing);
}

void Push23::close() {
	if (phase_ == Phase::Off || phase_ == Phase::Asking || stranger_) {
		phase_ = Phase::Off;  // nothing was sent that has to be undone
		return;
	}
	if (phase_ != Phase::Closing)
		enter(Phase::Closing);
}

void Push23::tick(float dt, MidiSink& out) {
	if (phase_ == Phase::Off || stranger_)
		return;
	since_ += dt;
	if (knobSaid_ > 0.f)
		knobSaid_ -= dt;
	const bool two = model_ == PushModel::Push2;
	switch (phase_) {
		case Phase::Off: return;
		case Phase::Asking:
			if (!step_ || since_ >= 2.f) {
				step_ = 1;
				give(out, kIdentityAsk, 6);
				since_ = 0.f;
			}
			return;
		case Phase::Opening:
			// The Push 2 goes to its User mode and says so; the Push 3 is played on its first port.
			if (step_ == 0) {
				if (!two)
					step_ = 1;
				else if (!tries_ || since_ >= 0.5f) {
					if (tries_++ < 4)
						command(out, {kMidiMode, 1});
					else if (since_ >= 2.f)
						tries_ = 4, command(out, {kMidiMode, 1});  // still silent: every two seconds, no light meanwhile
				}
			}
			else if (step_ == 1) {
				command(out, {kPressure, 1});  // each pad its own pressure
				step_ = 2;
			}
			else if (step_ == 2 && since_ >= 0.01f) {
				if (two)
					command(out, {kStrip, kStripFactory});
				step_ = 3;
			}
			else if (step_ == 3 && since_ >= 0.01f) {
				enter(Phase::Reading);
				std::memset(known_, 0, sizeof(known_));
			}
			return;
		case Phase::Reading:
			if (step_ < 128 && (!tries_ || since_ >= 0.2f)) {
				if (tries_++ < 3)
					command(out, {kGetEntry, uint8_t(step_)});
				else {
					nearestMap();
					ownPalette_ = false;
					enter(Phase::Ready);
				}
			}
			return;
		case Phase::Writing:
			for (int k = 0; k < 2 && step_ < 128; k++, step_++) {
				const uint32_t c = paletteRgb(uint8_t(step_));
				const uint8_t r = uint8_t(c >> 16), g = uint8_t(c >> 8), b = uint8_t(c);
				const uint8_t* w = palette_[step_].v + 6;  // the white levels stay the device's
				command(out, {kSetEntry, uint8_t(step_), uint8_t(r & 127), uint8_t(r >> 7), uint8_t(g & 127), uint8_t(g >> 7), uint8_t(b & 127), uint8_t(b >> 7), w[0], w[1]});
			}
			if (step_ >= 128) {
				command(out, {kReapply});
				enter(Phase::Ready);
			}
			return;
		case Phase::Ready:
			if ((beat_ += dt) >= 2.f) {  // still there? its answer says so
				beat_ = 0.f;
				give(out, kIdentityAsk, 6);
			}
			if (two) {
				if (!clockStarted_) {
					const uint8_t go = 0xFA;
					give(out, &go, 1);
					clockStarted_ = true;
				}
				// 24 a beat, 120 beats a minute: the pace the Push 1 blinks at.
				for (clock_ += dt; clock_ >= 1.f / 48.f; clock_ -= 1.f / 48.f) {
					const uint8_t beat = 0xF8;
					give(out, &beat, 1);
				}
			}
			else
				blink_ += dt;
			lightsStep(out, 2);
			return;
		case Phase::Closing: {
			if (step_ < kLights) {
				for (int k = 0; k < 2 && step_ < kLights; step_++)
					if (step_ < kPadCount || isLight(uint8_t(step_ - kPadCount), model_)) {
						light(out, step_, Light(), true);
						k++;
					}
				return;
			}
			int e = step_ - kLights;
			if (e < 128 && savedSet_) {
				for (int k = 0; k < 2 && e < 128; k++, e++, step_++) {
					const uint8_t* v = saved_[e].v;
					command(out, {kSetEntry, uint8_t(e), v[0], v[1], v[2], v[3], v[4], v[5], v[6], v[7]});
				}
				if (e >= 128) {
					command(out, {kReapply});
					savedSet_ = false;
				}
				return;
			}
			if (two)
				command(out, {kMidiMode, 0});
			phase_ = Phase::Off;
			return;
		}
	}
}

// ---------------------------------------------------------------------------
// The lights
// ---------------------------------------------------------------------------

void Push23::light(MidiSink& out, int item, const Light& l, bool force) {
	const bool pad = item < kPadCount;
	uint8_t b[3] = {uint8_t(pad ? 0x90 : 0xB0), uint8_t(pad ? raw::kPadNoteFirst + item : item - kPadCount), 0};
	const bool white = !pad && [&] {
		for (const ButtonPlace& p : kPlaces)
			if (ccOf(p, model_) == b[1])
				return !p.coloured;
		return false;
	}();
	auto colour = [&](uint8_t c) { return white ? c : map_[c & 127]; };
	const bool two = model_ == PushModel::Push2;
	Light now = l;
	if (!two && l.anim) {
		// The Push 3: the two colours in turn, by plain messages. 4, 6, 12, 24, 48 clocks at 120 bpm.
		static const float length[5] = {4.f / 48.f, 6.f / 48.f, 12.f / 48.f, 24.f / 48.f, 48.f / 48.f};
		if (l.anim < 6)
			now.a = l.b;  // a fade that ends there
		else {
			const float t = blink_ / length[(l.anim - 1) % 5];
			if ((t - float(int(t))) >= 0.5f)
				now.a = l.b;
		}
		now.b = now.anim = 0;
	}
	if (!force && sent_[item] && !(has_[item] != now))
		return;
	has_[item] = now;
	sent_[item] = true;
	b[2] = colour(now.a);
	give(out, b, 3);
	if (now.anim) {
		b[0] = uint8_t(b[0] | now.anim);
		b[2] = colour(now.b);
		give(out, b, 3);
	}
}

bool Push23::lightsStep(MidiSink& out, int budget) {
	const bool two = model_ == PushModel::Push2;
	for (int seen = 0; seen < kLights && budget > 0; seen++) {
		const int i = cursor_;
		cursor_ = (cursor_ + 1) % kLights;
		if (i >= kPadCount && !isLight(uint8_t(i - kPadCount), model_))
			continue;
		const Light& w = want_[i];
		if (sent_[i] && !(w != has_[i]) && !(w.anim && !two))
			continue;
		const bool was = sent_[i];
		const Light had = has_[i];
		light(out, i, w, false);
		if (!was || had != has_[i])
			budget--;
	}
	return budget > 0;
}

void Push23::setLight(int cc, const Light& l) { want_[kPadCount + (cc & 127)] = l; }

void Push23::send(const uint8_t* b, int n) {
	if (!b || n < 3)
		return;
	if (n == 3 && (b[0] & 0xF0) == 0x90 && isPadNote(b[1])) {
		// As the surface writes them: the still colour first, then the second one on its channel.
		Light& l = want_[b[1] - raw::kPadNoteFirst];
		const uint8_t anim = b[0] & 15;
		if (!anim)
			l = Light{uint8_t(b[2] & 127), 0, 0};
		else
			l.b = b[2] & 127, l.anim = anim;
		return;
	}
	if (n == 3 && b[0] == 0xB0) {
		const uint8_t cc = b[1], v = b[2];
		if (isRow(cc) || isSceneCC(cc)) {
			// PushSurface::triColorValue(): four colours of six states each.
			Light l;
			if (v >= 1 && v <= 24) {
				static const PushColor full[4] = {PushColor::Red, PushColor::Amber, PushColor::Yellow, PushColor::Green};
				const PushColor c = full[(v - 1) / 6];
				const int how = (v - 1) % 6;
				l.a = uint8_t(how < 3 ? dim(c) : c);
				if (how % 3)
					l.anim = how % 3 == 1 ? 13 : 14;  // half a beat, a beat
			}
			setLight(cc, l);
			return;
		}
		for (const ButtonPlace& p : kPlaces)
			if (uint8_t(p.button) == cc) {
				Light l;
				const Led led = static_cast<Led>(v);
				const bool on = led != Led::Off, faint = led == Led::Dim || led == Led::DimBlinkSlow || led == Led::DimBlinkFast;
				if (p.coloured) {
					const PushColor c = p.button == Button::Play ? PushColor::Green : p.button == Button::Record ? PushColor::Red : PushColor::White;
					l.a = uint8_t(!on ? PushColor::Off : !faint ? c : c == PushColor::White ? PushColor::DarkGrey : dim(c));
				}
				else
					l.a = !on ? 0 : faint ? 16 : 127;
				if (led == Led::Blink)
					l.anim = 13;
				setLight(ccOf(p, model_), l);
				return;
			}
		return;
	}
	// The four lines: never sent, they make the picture.
	if (n >= 8 && b[0] == 0xF0 && !std::memcmp(b, raw::kSysexHeader, raw::kSysexHeaderLen)) {
		const int line = b[4] - raw::kSysexWriteLineBase, clear = b[4] - raw::kSysexClearLineBase;
		if (line >= 0 && line < kDisplayLines && n == raw::kSysexLineLen)
			std::memcpy(lines_[line], b + 8, kDisplayWidth);
		else if (clear >= 0 && clear < kDisplayLines)
			std::memset(lines_[clear], ' ', kDisplayWidth);
		else
			return;
		linesVersion_++;
	}
}

uint32_t Push23::rowLight(bool above, int index) const {
	const Light& l = want_[kPadCount + (above ? raw::kLowerRowCCFirst : raw::kUpperRowCCFirst) + (index & 7)];
	return paletteRgb(l.a);
}

// ---------------------------------------------------------------------------
// What comes from the device
// ---------------------------------------------------------------------------

bool Push23::receive(const uint8_t* b, int n, PushEvent& e) {
	if (!b || n < 2 || phase_ == Phase::Off)
		return false;
	if (b[0] == 0xF0) {
		if (b[1] == 0x7E) {
			const PushModel who = identityOf(b, n);
			if (phase_ == Phase::Asking && n >= 6 && b[3] == 0x06 && b[4] == 0x02) {
				stranger_ = who != model_;
				if (!stranger_)
					enter(Phase::Opening);
			}
			if (who != model_)
				return false;
			e = PushEvent();
			e.type = PushEvent::Type::InquiryReply;
			return true;
		}
		if (n < 8 || std::memcmp(b, kHead, 6))
			return false;
		if (b[6] == kMidiMode && n == 9 && model_ == PushModel::Push2) {
			if (b[7] == 1 && phase_ == Phase::Opening && step_ == 0)
				step_ = 1;
			else if (b[7] == 0 && phase_ != Phase::Closing && phase_ != Phase::Asking && phase_ != Phase::Opening && takes_ < 8) {
				// Live took it: taken back, everything said again (its colours may be Live's now).
				takes_++;
				forget();
				clockStarted_ = false;
				enter(Phase::Opening);
			}
			return false;
		}
		if (b[6] == kGetEntry && n == 17 && phase_ == Phase::Reading && b[7] == step_) {
			std::memcpy(palette_[step_].v, b + 8, 8);
			known_[step_] = true;
			step_++;
			tries_ = 0;
			if (step_ == 128)
				paletteRead();
		}
		return false;
	}
	if (stranger_ || phase_ == Phase::Asking || (b[0] & 0x0F) || n < 2)  // channel 1 only: the others are MPE
		return false;
	const uint8_t status = b[0], d1 = b[1] & 127, d2 = n >= 3 ? b[2] & 127 : 0;
	if (status == 0xE0 && n >= 3) {
		const float v = float(d1 | d2 << 7) / float(kStripMax);
		e = PushEvent::stripValue(v > 1.f ? 1.f : v);
		return true;
	}
	if (status == 0xB0 && n >= 3) {
		if (model_ == PushModel::Push3) {
			if (d1 == kKnobPress3) {
				if (d2) {
					knobSwing_ = !knobSwing_;
					knobSaid_ = 2.f;
				}
				return false;
			}
			if (d1 == kKnobTurn && knobSwing_) {
				e = PushEvent::encoderTurn(Encoder::Swing, encoderDelta(d2));
				return e.delta != 0;
			}
			if (d1 == kSets3) {
				e = PushEvent::buttonPress(Button::User, d2 > 0);
				return true;
			}
		}
		const bool shared = (d1 >= 71 && d1 <= 79) || d1 == 14 || (d1 == 15 && model_ == PushModel::Push2) || isRow(d1) || isSceneCC(d1) || d1 == raw::kPedal1CC || d1 == raw::kPedal2CC;
		if (!shared) {
			for (const ButtonPlace& p : kPlaces)
				if (ccOf(p, model_) == d1) {
					e = PushEvent::buttonPress(p.button, d2 > 0);
					return true;
				}
			return false;
		}
	}
	if (!decode(b, n, e))
		return false;
	if (e.type == PushEvent::Type::EncoderTouch) {
		if (model_ == PushModel::Push3 && e.encoder == Encoder::Tempo && knobSwing_)
			e.encoder = Encoder::Swing;
		if (int(e.encoder) < kEncoders)
			touched_ = uint8_t(e.down ? touched_ | 1 << int(e.encoder) : touched_ & ~(1 << int(e.encoder)));
	}
	return true;
}

}  // namespace push
