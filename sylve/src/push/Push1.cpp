#include "Push1.hpp"

namespace push {

// ---------------------------------------------------------------------------
// Tables
// ---------------------------------------------------------------------------
const Button kAllButtons[kButtonCount] = {
	Button::TapTempo, Button::Metronome, Button::Master, Button::Stop,
	Button::Left, Button::Right, Button::Up, Button::Down,
	Button::Select, Button::Shift, Button::Note, Button::Session,
	Button::AddEffect, Button::AddTrack, Button::OctaveDown, Button::OctaveUp,
	Button::Repeat, Button::Accent, Button::Scales, Button::User,
	Button::Mute, Button::Solo, Button::In, Button::Out,
	Button::Play, Button::Record, Button::New, Button::Duplicate,
	Button::Automation, Button::FixedLength, Button::Device, Button::Browse,
	Button::Track, Button::Clip, Button::Volume, Button::PanSend,
	Button::Quantize, Button::Double, Button::Delete, Button::Undo,
};

const char* buttonName(Button b) {
	switch (b) {
		case Button::TapTempo: return "Tap";
		case Button::Metronome: return "Metro";
		case Button::Master: return "Master";
		case Button::Stop: return "Stop";
		case Button::Left: return "Left";
		case Button::Right: return "Right";
		case Button::Up: return "Up";
		case Button::Down: return "Down";
		case Button::Select: return "Select";
		case Button::Shift: return "Shift";
		case Button::Note: return "Note";
		case Button::Session: return "Session";
		case Button::AddEffect: return "AddFx";
		case Button::AddTrack: return "AddTrk";
		case Button::OctaveDown: return "Oct-";
		case Button::OctaveUp: return "Oct+";
		case Button::Repeat: return "Repeat";
		case Button::Accent: return "Accent";
		case Button::Scales: return "Scales";
		case Button::User: return "User";
		case Button::Mute: return "Mute";
		case Button::Solo: return "Solo";
		case Button::In: return "In";
		case Button::Out: return "Out";
		case Button::Play: return "Play";
		case Button::Record: return "Rec";
		case Button::New: return "New";
		case Button::Duplicate: return "Dup";
		case Button::Automation: return "Autom";
		case Button::FixedLength: return "FixLen";
		case Button::Device: return "Device";
		case Button::Browse: return "Browse";
		case Button::Track: return "Track";
		case Button::Clip: return "Clip";
		case Button::Volume: return "Volume";
		case Button::PanSend: return "Pan&Snd";
		case Button::Quantize: return "Quant";
		case Button::Double: return "Double";
		case Button::Delete: return "Delete";
		case Button::Undo: return "Undo";
		case Button::None: return "";
	}
	return "";
}

// Push 1 default pad palette, index -> 0xRRGGBB (Live 9 Push/Colors.py
// RGB_COLOR_TABLE). Used only to draw the virtual Push.
static const uint32_t kPaletteRgb[128] = {
	0x000000, 0x1E1E1E, 0x7F7F7F, 0xFFFFFF, 0xFF4C4C, 0xFF0000, 0x590000, 0x190000,
	0xFFBD6C, 0xFF5400, 0x591D00, 0x271B00, 0xFFFF4C, 0xFFFF00, 0x595900, 0x191900,
	0x88FF4C, 0x54FF00, 0x1D5900, 0x142B00, 0x4CFF4C, 0x00FF00, 0x005900, 0x001900,
	0x4CFF5E, 0x00FF19, 0x00590D, 0x001902, 0x4CFF88, 0x00FF55, 0x00591D, 0x001F12,
	0x4CFFB7, 0x00FF99, 0x005935, 0x001912, 0x4CC3FF, 0x00A9FF, 0x004152, 0x001019,
	0x4C88FF, 0x0055FF, 0x001D59, 0x000819, 0x4C4CFF, 0x0000FF, 0x000059, 0x000019,
	0x874CFF, 0x5400FF, 0x190064, 0x0F0030, 0xFF4CFF, 0xFF00FF, 0x590059, 0x190019,
	0xFF4C87, 0xFF0054, 0x59001D, 0x220013, 0xFF1500, 0x993500, 0x795100, 0x436400,
	0x033900, 0x005735, 0x00547F, 0x0000FF, 0x00454F, 0x2500CC, 0x7F7F7F, 0x202020,
	0xFF0000, 0xBDFF2D, 0xAFED06, 0x64FF09, 0x108B00, 0x00FF87, 0x00A9FF, 0x002AFF,
	0x3F00FF, 0x7A00FF, 0xB21A7D, 0x402100, 0xFF4A00, 0x88E106, 0x72FF15, 0x00FF00,
	0x3BFF26, 0x59FF71, 0x38FFCC, 0x5B8AFF, 0x3151C6, 0x877FE9, 0xD31DFF, 0xFF005D,
	0xFF7F00, 0xB9B000, 0x90FF00, 0x835D07, 0x392B00, 0x144C10, 0x0D5038, 0x15152A,
	0x16205A, 0x693C1C, 0xA8000A, 0xDE513D, 0xD86A1C, 0xFFE126, 0x9EE12F, 0x67B50F,
	0x1E1E30, 0xDCFF6B, 0x80FFBD, 0x9A99FF, 0x8E66FF, 0x404040, 0x757575, 0xE0FFFF,
	0xA00000, 0x350000, 0x1AD000, 0x074200, 0xB9B000, 0x3F3100, 0xB35F00, 0x4B1502,
};

uint32_t paletteRgb(uint8_t index) {
	return kPaletteRgb[index & 0x7F];
}

// Hue groups are 4 entries starting at index 4: Light, Full, Dim, Dark.
static PushColor shade(PushColor c, int slot) {
	uint8_t v = static_cast<uint8_t>(c);
	if (v < 4 || v >= 60)
		return c;
	uint8_t base = static_cast<uint8_t>(4 + ((v - 4) / 4) * 4);
	return static_cast<PushColor>(base + slot);
}
PushColor light(PushColor c) { return shade(c, 0); }
PushColor dim(PushColor c) { return shade(c, 2); }
PushColor dark(PushColor c) { return shade(c, 3); }

// ---------------------------------------------------------------------------
// Events
// ---------------------------------------------------------------------------
PushEvent PushEvent::padDown(int row, int col, int vel) {
	PushEvent e;
	e.type = Type::PadDown;
	e.row = static_cast<uint8_t>(row);
	e.col = static_cast<uint8_t>(col);
	e.value = static_cast<uint8_t>(vel);
	e.down = true;
	return e;
}
PushEvent PushEvent::padUp(int row, int col) {
	PushEvent e;
	e.type = Type::PadUp;
	e.row = static_cast<uint8_t>(row);
	e.col = static_cast<uint8_t>(col);
	return e;
}
PushEvent PushEvent::padPressure(int row, int col, int pressure) {
	PushEvent e;
	e.type = Type::PadPressure;
	e.row = static_cast<uint8_t>(row);
	e.col = static_cast<uint8_t>(col);
	e.value = static_cast<uint8_t>(pressure);
	return e;
}
PushEvent PushEvent::encoderTurn(Encoder enc, int delta) {
	PushEvent e;
	e.type = Type::Encoder;
	e.encoder = enc;
	e.delta = static_cast<int8_t>(delta);
	return e;
}
PushEvent PushEvent::encoderTouch(Encoder enc, bool down) {
	PushEvent e;
	e.type = Type::EncoderTouch;
	e.encoder = enc;
	e.down = down;
	return e;
}
PushEvent PushEvent::buttonPress(Button b, bool down) {
	PushEvent e;
	e.type = Type::Button;
	e.button = b;
	e.down = down;
	return e;
}
PushEvent PushEvent::upperButton(int index, bool down) {
	PushEvent e;
	e.type = Type::UpperButton;
	e.index = static_cast<uint8_t>(index);
	e.down = down;
	return e;
}
PushEvent PushEvent::lowerButton(int index, bool down) {
	PushEvent e;
	e.type = Type::LowerButton;
	e.index = static_cast<uint8_t>(index);
	e.down = down;
	return e;
}
PushEvent PushEvent::sceneButton(int index, bool down) {
	PushEvent e;
	e.type = Type::SceneButton;
	e.index = static_cast<uint8_t>(index);
	e.down = down;
	return e;
}
PushEvent PushEvent::stripValue(float v) {
	PushEvent e;
	e.type = Type::Strip;
	e.strip = v;
	return e;
}
PushEvent PushEvent::stripTouch(bool down) {
	PushEvent e;
	e.type = Type::StripTouch;
	e.down = down;
	return e;
}
PushEvent PushEvent::pedal(int index, bool down) {
	PushEvent e;
	e.type = Type::Pedal;
	e.index = static_cast<uint8_t>(index);
	e.down = down;
	return e;
}

static bool isKnownButton(uint8_t cc) {
	for (Button b : kAllButtons)
		if (static_cast<uint8_t>(b) == cc)
			return true;
	return false;
}

static bool decodeNote(uint8_t note, uint8_t vel, bool on, PushEvent& out) {
	if (isPadNote(note)) {
		if (on && vel > 0)
			out = PushEvent::padDown(padRow(note), padCol(note), vel);
		else
			out = PushEvent::padUp(padRow(note), padCol(note));
		return true;
	}
	if (note < kEncoders) {
		out = PushEvent::encoderTouch(static_cast<Encoder>(note), on && vel > 0);
		return true;
	}
	switch (note) {
		case raw::kMasterEncoderTouchNote:
			out = PushEvent::encoderTouch(Encoder::Master, on && vel > 0);
			return true;
		case raw::kSwingEncoderTouchNote:
			out = PushEvent::encoderTouch(Encoder::Swing, on && vel > 0);
			return true;
		case raw::kTempoEncoderTouchNote:
			out = PushEvent::encoderTouch(Encoder::Tempo, on && vel > 0);
			return true;
		case raw::kStripTouchNote:
			out = PushEvent::stripTouch(on && vel > 0);
			return true;
		default:
			return false;
	}
}

static bool decodeCC(uint8_t cc, uint8_t value, PushEvent& out) {
	if (cc >= raw::kEncoderCCFirst && cc < raw::kEncoderCCFirst + kEncoders) {
		int d = encoderDelta(value);
		if (d == 0)
			return false;
		out = PushEvent::encoderTurn(static_cast<Encoder>(cc - raw::kEncoderCCFirst), d);
		return true;
	}
	if (cc == raw::kMasterEncoderCC || cc == raw::kTempoEncoderCC || cc == raw::kSwingEncoderCC) {
		int d = encoderDelta(value);
		if (d == 0)
			return false;
		Encoder e = cc == raw::kMasterEncoderCC ? Encoder::Master
		          : cc == raw::kTempoEncoderCC  ? Encoder::Tempo
		                                        : Encoder::Swing;
		out = PushEvent::encoderTurn(e, d);
		return true;
	}
	if (cc == raw::kPedal1CC || cc == raw::kPedal2CC) {
		out = PushEvent::pedal(cc == raw::kPedal2CC ? 1 : 0, value >= 64);
		return true;
	}
	bool down = value > 0;
	if (cc >= raw::kUpperRowCCFirst && cc < raw::kUpperRowCCFirst + kRowButtons) {
		out = PushEvent::upperButton(cc - raw::kUpperRowCCFirst, down);
		return true;
	}
	if (cc >= raw::kLowerRowCCFirst && cc < raw::kLowerRowCCFirst + kRowButtons) {
		out = PushEvent::lowerButton(cc - raw::kLowerRowCCFirst, down);
		return true;
	}
	if (isSceneCC(cc)) {
		out = PushEvent::sceneButton(sceneIndex(cc), down);
		return true;
	}
	if (isKnownButton(cc)) {
		out = PushEvent::buttonPress(static_cast<Button>(cc), down);
		return true;
	}
	return false;
}

float stripValue(int bend14) {
	float v = static_cast<float>(bend14 - raw::kStripBendMin)
	        / static_cast<float>(raw::kStripBendMax - raw::kStripBendMin);
	return v < 0.f ? 0.f : (v > 1.f ? 1.f : v);
}

static bool decodeSysex(const uint8_t* b, int size, PushEvent& out) {
	// Mode echo: F0 47 7F 15 62 00 01 <mode> F7
	if (size == 9 && std::memcmp(b, raw::kSysexHeader, raw::kSysexHeaderLen) == 0
	    && b[4] == raw::kSysexModeChange) {
		PushEvent e;
		e.type = PushEvent::Type::ModeEcho;
		e.down = b[7] == raw::kModeUser;
		out = e;
		return true;
	}
	// Inquiry reply: F0 7E <id> 06 02 47 ...
	if (size >= 7 && b[1] == raw::kSysexNonRealtime && b[3] == raw::kInquiryCmd
	    && b[4] == raw::kInquiryReply && b[5] == raw::kManufacturerAkai) {
		PushEvent e;
		e.type = PushEvent::Type::InquiryReply;
		out = e;
		return true;
	}
	return false;
}

bool decode(const uint8_t* bytes, int size, PushEvent& out) {
	if (size < 2 || bytes == nullptr)
		return false;
	if (bytes[0] == raw::kSysexStart)
		return decodeSysex(bytes, size, out);
	uint8_t status = bytes[0] & 0xF0;
	uint8_t d1 = bytes[1] & 0x7F;
	uint8_t d2 = size >= 3 ? (bytes[2] & 0x7F) : 0;
	switch (status) {
		case raw::kStatusNoteOn:
			return size >= 3 && decodeNote(d1, d2, true, out);
		case raw::kStatusNoteOff:
			return size >= 3 && decodeNote(d1, 0, false, out);
		case raw::kStatusPolyPressure:
			if (size >= 3 && isPadNote(d1)) {
				out = PushEvent::padPressure(padRow(d1), padCol(d1), d2);
				return true;
			}
			return false;
		case raw::kStatusChannelPressure: {
			PushEvent e;
			e.type = PushEvent::Type::ChannelPressure;
			e.value = d1;
			out = e;
			return true;
		}
		case raw::kStatusCC:
			return size >= 3 && decodeCC(d1, d2, out);
		case raw::kStatusPitchBend: {
			if (size < 3)
				return false;
			int v14 = d1 | (d2 << 7);
			out = PushEvent::stripValue(stripValue(v14));
			return true;
		}
		default:
			return false;
	}
}

// ---------------------------------------------------------------------------
// Surface
// ---------------------------------------------------------------------------
PushSurface::PushSurface() {
	for (auto& b : buttons_)
		b = Led::Off;
	std::memset(display_, ' ', sizeof(display_));
	std::memset(dirty_, 0, sizeof(dirty_));
}

void PushSurface::markDirty(int item) {
	if (!dirty_[item]) {
		dirty_[item] = true;
		dirtyCount_++;
	}
}

void PushSurface::setPad(int row, int col, PushColor color, PadAnim anim, PushColor color2) {
	if (row < 0 || row >= kPadRows || col < 0 || col >= kPadCols)
		return;
	PadState s{color, anim, color2};
	int i = row * kPadCols + col;
	if (pads_[i] != s) {
		pads_[i] = s;
		markDirty(ItemPads + i);
	}
}

void PushSurface::clearPads() {
	for (int r = 0; r < kPadRows; r++)
		for (int c = 0; c < kPadCols; c++)
			setPad(r, c, PushColor::Off);
}

void PushSurface::setButton(Button b, Led led) {
	if (b == Button::None)
		return;
	uint8_t cc = static_cast<uint8_t>(b);
	if (buttons_[cc] != led) {
		buttons_[cc] = led;
		markDirty(ItemButtons + cc);
	}
}

// {Off, anything} and {anything, Off} both mean "LED off": keep one form so
// equal states compare equal and do not trigger a resend.
static TriState normalizeTri(ButtonColor color, Led led) {
	if (color == ButtonColor::Off || led == Led::Off)
		return TriState{ButtonColor::Off, Led::Off};
	return TriState{color, led};
}

void PushSurface::setUpper(int index, ButtonColor color, Led led) {
	if (index < 0 || index >= kRowButtons)
		return;
	TriState s = normalizeTri(color, led);
	if (upper_[index] != s) {
		upper_[index] = s;
		markDirty(ItemUpper + index);
	}
}

void PushSurface::setLower(int index, ButtonColor color, Led led) {
	if (index < 0 || index >= kRowButtons)
		return;
	TriState s = normalizeTri(color, led);
	if (lower_[index] != s) {
		lower_[index] = s;
		markDirty(ItemLower + index);
	}
}

void PushSurface::setScene(int index, ButtonColor color, Led led) {
	if (index < 0 || index >= kSceneButtons)
		return;
	TriState s = normalizeTri(color, led);
	if (scene_[index] != s) {
		scene_[index] = s;
		markDirty(ItemScene + index);
	}
}

void PushSurface::clearButtons() {
	for (Button b : kAllButtons)
		setButton(b, Led::Off);
	for (int i = 0; i < kRowButtons; i++) {
		setUpper(i, ButtonColor::Off, Led::Off);
		setLower(i, ButtonColor::Off, Led::Off);
	}
	for (int i = 0; i < kSceneButtons; i++)
		setScene(i, ButtonColor::Off, Led::Off);
}

bool writeField(char* dst, const char* text, int width) {
	bool changed = false;
	for (int i = 0; i < width; i++) {
		char ch = ' ';
		if (text && *text) {
			unsigned char u = static_cast<unsigned char>(*text++);
			ch = (u >= 0x20 && u < 0x7F) ? static_cast<char>(u) : '?';
		}
		if (dst[i] != ch) {
			dst[i] = ch;
			changed = true;
		}
	}
	return changed;
}

void PushSurface::setLine(int line, const char* text) {
	if (line < 0 || line >= kDisplayLines)
		return;
	if (writeField(display_[line], text, kDisplayWidth))
		markDirty(ItemDisplay + line);
}

void PushSurface::setColumn(int line, int col, const char* text) {
	if (line < 0 || line >= kDisplayLines || col < 0 || col >= kDisplayColumns)
		return;
	if (writeField(display_[line] + displayColumnOffset(col), text, kDisplayColumnWidth))
		markDirty(ItemDisplay + line);
}

void PushSurface::setBlock(int line, int block, const char* text) {
	if (line < 0 || line >= kDisplayLines || block < 0 || block >= 4)
		return;
	if (writeField(display_[line] + block * kDisplayBlockWidth, text, kDisplayBlockWidth))
		markDirty(ItemDisplay + line);
}

void PushSurface::clearLine(int line) {
	setLine(line, "");
}

void PushSurface::clearDisplay() {
	for (int l = 0; l < kDisplayLines; l++)
		clearLine(l);
}

void PushSurface::clearAll() {
	clearPads();
	clearButtons();
	clearDisplay();
}

void PushSurface::invalidateAll() {
	for (int i = 0; i < ItemCount; i++)
		markDirty(i);
}

uint8_t PushSurface::triColorValue(ButtonColor color, Led led) {
	// Verified table (Live remote script / community docs):
	// 0 off; then per color 6 values: dim, dim blink half-beat, dim blink beat,
	// full, full blink half-beat, full blink beat. Red 1..6, Amber 7..12,
	// Yellow 13..18, Green 19..24. Fast blink = half beat, slow = beat.
	// TODO(verify) on the device (never probed by the previous plugin).
	if (color == ButtonColor::Off || led == Led::Off)
		return 0;
	uint8_t base = static_cast<uint8_t>(1 + 6 * (static_cast<uint8_t>(color) - 1));
	uint8_t offset = 0;
	switch (led) {
		case Led::Off: return 0;
		case Led::Dim: offset = 0; break;
		case Led::DimBlinkFast: offset = 1; break;
		case Led::DimBlinkSlow: offset = 2; break;
		case Led::Full: offset = 3; break;
		case Led::Blink: offset = 4; break;
		case Led::FullBlinkSlow: offset = 5; break;
	}
	return static_cast<uint8_t>(base + offset);
}

static int sysexPrefix(uint8_t* buf) {
	std::memcpy(buf, raw::kSysexHeader, raw::kSysexHeaderLen);
	return raw::kSysexHeaderLen;
}

int PushSurface::sysexAftertouchMode(uint8_t* buf, bool poly) {
	int n = sysexPrefix(buf);
	buf[n++] = raw::kSysexAftertouchMode;
	buf[n++] = 0x00;
	buf[n++] = 0x01;
	buf[n++] = poly ? raw::kAftertouchPoly : raw::kAftertouchChannel;
	buf[n++] = raw::kSysexEnd;
	return n;
}

int PushSurface::sysexUserMode(uint8_t* buf, bool user) {
	int n = sysexPrefix(buf);
	buf[n++] = raw::kSysexModeChange;
	buf[n++] = 0x00;
	buf[n++] = 0x01;
	buf[n++] = user ? raw::kModeUser : raw::kModeLive;
	buf[n++] = raw::kSysexEnd;
	return n;
}

int PushSurface::sysexInquiry(uint8_t* buf) {
	int n = 0;
	buf[n++] = raw::kSysexStart;
	buf[n++] = raw::kSysexNonRealtime;
	buf[n++] = 0x7F;  // all devices
	buf[n++] = raw::kInquiryCmd;
	buf[n++] = raw::kInquiryRequest;
	buf[n++] = raw::kSysexEnd;
	return n;
}

void PushSurface::sendAllOff(MidiSink& sink) {
	uint8_t buf[raw::kSysexMax];
	for (int i = 0; i < kPadCount; i++) {
		buf[0] = raw::kStatusNoteOn;
		buf[1] = padNote(i / kPadCols, i % kPadCols);
		buf[2] = 0;
		sink.send(buf, 3);
	}
	auto cc = [&](uint8_t n) {
		buf[0] = raw::kStatusCC;
		buf[1] = n;
		buf[2] = 0;
		sink.send(buf, 3);
	};
	for (Button b : kAllButtons)
		cc(static_cast<uint8_t>(b));
	for (int i = 0; i < kRowButtons; i++) {
		cc(static_cast<uint8_t>(raw::kUpperRowCCFirst + i));
		cc(static_cast<uint8_t>(raw::kLowerRowCCFirst + i));
	}
	for (int i = 0; i < kSceneButtons; i++)
		cc(sceneCC(i));
	for (int l = 0; l < kDisplayLines; l++)
		sink.send(buf, sysexClearLine(buf, l));
}

int PushSurface::sysexHello(uint8_t* buf, bool welcome) {
	int n = sysexPrefix(buf);
	buf[n++] = raw::kSysexHello;
	buf[n++] = welcome ? 0x01 : 0x00;
	buf[n++] = raw::kSysexEnd;
	return n;
}

int PushSurface::sysexWriteLine(uint8_t* buf, int line, const char* text68) {
	int n = sysexPrefix(buf);
	buf[n++] = static_cast<uint8_t>(raw::kSysexWriteLineBase + line);
	buf[n++] = 0x00;
	buf[n++] = raw::kSysexLinePayloadLen;
	buf[n++] = 0x00;
	for (int i = 0; i < kDisplayWidth; i++)
		buf[n++] = static_cast<uint8_t>(text68[i]) & 0x7F;
	buf[n++] = raw::kSysexEnd;
	return n;  // 77
}

int PushSurface::sysexClearLine(uint8_t* buf, int line) {
	int n = sysexPrefix(buf);
	buf[n++] = static_cast<uint8_t>(raw::kSysexClearLineBase + line);
	buf[n++] = 0x00;
	buf[n++] = 0x00;
	buf[n++] = raw::kSysexEnd;
	return n;
}

int PushSurface::sendItem(int item, MidiSink& sink) {
	uint8_t buf[raw::kSysexMax];
	if (item < ItemButtons) {
		int i = item - ItemPads;
		const PadState& s = pads_[i];
		uint8_t note = padNote(i / kPadCols, i % kPadCols);
		int sent = 0;
		// Steady color on channel 1, then the animation color on its channel.
		buf[0] = static_cast<uint8_t>(raw::kStatusNoteOn | 0);
		buf[1] = note;
		buf[2] = static_cast<uint8_t>(s.color);
		sink.send(buf, 3);
		sent++;
		if (s.anim != PadAnim::Steady) {
			buf[0] = static_cast<uint8_t>(raw::kStatusNoteOn | (static_cast<uint8_t>(s.anim) - 1));
			buf[1] = note;
			buf[2] = static_cast<uint8_t>(s.color2);
			sink.send(buf, 3);
			sent++;
		}
		return sent;
	}
	if (item < ItemUpper) {
		uint8_t cc = static_cast<uint8_t>(item - ItemButtons);
		buf[0] = raw::kStatusCC;
		buf[1] = cc;
		buf[2] = ledValue(buttons_[cc]);
		sink.send(buf, 3);
		return 1;
	}
	if (item < ItemDisplay) {
		uint8_t cc;
		TriState s;
		if (item < ItemLower) {
			cc = static_cast<uint8_t>(raw::kUpperRowCCFirst + (item - ItemUpper));
			s = upper_[item - ItemUpper];
		}
		else if (item < ItemScene) {
			cc = static_cast<uint8_t>(raw::kLowerRowCCFirst + (item - ItemLower));
			s = lower_[item - ItemLower];
		}
		else {
			cc = sceneCC(item - ItemScene);
			s = scene_[item - ItemScene];
		}
		buf[0] = raw::kStatusCC;
		buf[1] = cc;
		buf[2] = triColorValue(s.color, s.led);
		sink.send(buf, 3);
		return 1;
	}
	int line = item - ItemDisplay;
	int n = sysexWriteLine(buf, line, display_[line]);
	sink.send(buf, n);
	return 1;
}

int PushSurface::flush(MidiSink& sink, int maxMessages, bool includeDisplay) {
	int sent = 0;
	int visited = 0;
	while (dirtyCount_ > 0 && sent < maxMessages && visited < ItemCount) {
		int item = cursor_;
		cursor_ = (cursor_ + 1) % ItemCount;
		visited++;
		if (!dirty_[item])
			continue;
		if (!includeDisplay && item >= ItemDisplay)
			continue;
		dirty_[item] = false;
		dirtyCount_--;
		sent += sendItem(item, sink);
	}
	return sent;
}

}  // namespace push
