#pragma once
// Ableton Push 1 (2013, Akai build) — the only file that knows raw MIDI numbers.
//
// Pure C++17, no Rack dependency, so tests/ can build it with the host compiler.
// Input side : decode(raw MIDI bytes) -> PushEvent
// Output side: PushSurface holds the desired LED/display state, tracks what is
//              dirty and drains changed items as MIDI messages, rate-limited.
//
// Sources: the previous plugin (verified on the device), Ableton's Live 9
// Push remote script (Push/Sysex.py, Push/Colors.py) and community docs.
// Everything not confirmed on hardware is marked TODO(verify).

#include <cstdint>
#include <cstddef>
#include <cstring>

namespace push {

// ---------------------------------------------------------------------------
// Geometry
// ---------------------------------------------------------------------------
constexpr int kPadRows = 8;
constexpr int kPadCols = 8;
constexpr int kPadCount = kPadRows * kPadCols;
constexpr int kRowButtons = 8;      // per row (upper / lower)
constexpr int kSceneButtons = 8;
constexpr int kEncoders = 8;        // the 8 encoders above the display
constexpr int kDisplayLines = 4;
constexpr int kDisplayWidth = 68;   // characters per line
constexpr int kDisplayColumns = 8;  // 8 encoder columns of 8 chars
constexpr int kDisplayColumnWidth = 8;

// ---------------------------------------------------------------------------
// Raw MIDI numbers. Module code must never use these directly.
// ---------------------------------------------------------------------------
namespace raw {
constexpr uint8_t kSysexStart = 0xF0;
constexpr uint8_t kSysexEnd = 0xF7;
// Push 1 sysex header: F0 47 7F 15
constexpr uint8_t kSysexHeader[4] = {0xF0, 0x47, 0x7F, 0x15};
constexpr int kSysexHeaderLen = 4;
constexpr uint8_t kSysexWriteLineBase = 0x18;   // + line (0..3)      VERIFIED
constexpr uint8_t kSysexClearLineBase = 0x1C;   // + line (0..3)      VERIFIED
constexpr uint8_t kSysexLinePayloadLen = 0x45;  // 1 offset byte + 68 VERIFIED
// Aftertouch mode: 5C 00 01 <mode>. The previous plugin verified that <00>
// leaves the device in CHANNEL aftertouch (D0). Ableton's Live 9 script says
// 00 = poly, 01 = mono — the opposite. We follow the device observation.
// TODO(verify): send 01 and check whether pads start sending A0 (poly).
constexpr uint8_t kSysexAftertouchMode = 0x5C;
constexpr uint8_t kAftertouchChannel = 0x00;    // VERIFIED
constexpr uint8_t kAftertouchPoly = 0x01;       // UNVERIFIED
// User/Live mode: 62 00 01 <00 live | 01 user>. VERIFIED. The device echoes
// this message back only when the mode actually changes; a spontaneous echo
// of <00> means Live took the surface.
constexpr uint8_t kSysexModeChange = 0x62;
constexpr uint8_t kModeLive = 0x00;
constexpr uint8_t kModeUser = 0x01;
constexpr uint8_t kSysexHello = 0x01;           // 01 <01 welcome | 00 goodbye> UNVERIFIED
// Universal device inquiry (F0 7E 7F 06 01 F7) — the device answers in both
// modes, so it is the liveness check. VERIFIED. Reply: F0 7E <id> 06 02 47 ...
constexpr uint8_t kSysexNonRealtime = 0x7E;
constexpr uint8_t kInquiryCmd = 0x06;
constexpr uint8_t kInquiryRequest = 0x01;
constexpr uint8_t kInquiryReply = 0x02;
constexpr uint8_t kManufacturerAkai = 0x47;
constexpr int kSysexLineLen = kSysexHeaderLen + 4 + kDisplayWidth + 1;  // 77
constexpr int kSysexMax = kSysexLineLen;

constexpr uint8_t kPadNoteFirst = 36;   // bottom-left  VERIFIED
constexpr uint8_t kPadNoteLast = 99;    // top-right

constexpr uint8_t kEncoderCCFirst = 71;     // 71..78, relative
constexpr uint8_t kMasterEncoderCC = 79;
constexpr uint8_t kTempoEncoderCC = 14;
constexpr uint8_t kSwingEncoderCC = 15;
constexpr uint8_t kEncoderTouchNoteFirst = 0;  // 0..7
constexpr uint8_t kMasterEncoderTouchNote = 8;
constexpr uint8_t kSwingEncoderTouchNote = 9;
constexpr uint8_t kTempoEncoderTouchNote = 10;
constexpr uint8_t kStripTouchNote = 12;

constexpr uint8_t kUpperRowCCFirst = 20;   // 20..27, left to right   VERIFIED
constexpr uint8_t kLowerRowCCFirst = 102;  // 102..109, left to right VERIFIED
constexpr uint8_t kSceneCCTop = 43;        // 43 = top ... 36 = bottom VERIFIED
constexpr uint8_t kSceneCCBottom = 36;

// Touch strip pitch bend: centre 8192, observed range 772..16383 (i.e.
// -7420..+8191), springs back to centre on release. VERIFIED.
constexpr int kStripBendMin = 772;
constexpr int kStripBendMax = 16383;

// Windows port names of the User port (2nd pair). VERIFIED on Windows 11.
constexpr const char* kUserPortInHint = "MIDIIN2";
constexpr const char* kUserPortOutHint = "MIDIOUT2";
constexpr const char* kDeviceNameHint = "Ableton Push";

constexpr uint8_t kStatusNoteOff = 0x80;
constexpr uint8_t kStatusNoteOn = 0x90;
constexpr uint8_t kStatusPolyPressure = 0xA0;
constexpr uint8_t kStatusCC = 0xB0;
// The two footswitch jacks. TODO(verify): never seen on the device. The CC
// numbers are those of Ableton's script (64 = sustain, 69); a pedal is taken
// to be down from 64 up, which is wrong way round for a pedal of the other
// polarity (the Push has no setting for it).
constexpr uint8_t kPedal1CC = 64;
constexpr uint8_t kPedal2CC = 69;
constexpr uint8_t kStatusChannelPressure = 0xD0;
constexpr uint8_t kStatusPitchBend = 0xE0;
}  // namespace raw

// ---------------------------------------------------------------------------
// Named controls
// ---------------------------------------------------------------------------

/// Buttons with a single LED (value = CC number, only used inside Push1.cpp).
enum class Button : uint8_t {
	TapTempo = 3,
	Metronome = 9,
	Master = 28,
	Stop = 29,
	Left = 44,
	Right = 45,
	Up = 46,
	Down = 47,
	Select = 48,
	Shift = 49,
	Note = 50,
	Session = 51,
	AddEffect = 52,
	AddTrack = 53,
	OctaveDown = 54,
	OctaveUp = 55,
	Repeat = 56,
	Accent = 57,
	Scales = 58,
	User = 59,
	Mute = 60,
	Solo = 61,
	In = 62,
	Out = 63,
	Play = 85,
	Record = 86,
	New = 87,
	Duplicate = 88,
	Automation = 89,
	FixedLength = 90,
	Device = 110,
	Browse = 111,
	Track = 112,
	Clip = 113,
	Volume = 114,
	PanSend = 115,
	Quantize = 116,
	Double = 117,
	Delete = 118,
	Undo = 119,
	None = 255,
};
constexpr int kButtonCount = 40;
/// All buttons, in the order above (for iteration / virtual panel).
extern const Button kAllButtons[kButtonCount];
const char* buttonName(Button b);

/// Encoders, indexed for events and for the touch notes.
enum class Encoder : uint8_t {
	E1 = 0, E2, E3, E4, E5, E6, E7, E8,  // above the display
	Master = 8,
	Tempo = 9,
	Swing = 10,
	Count = 11,
};

/// LED state of a single-color button. CC value = enum value.
/// VERIFIED on the device: 0 off, 1 dim, 4 lit, 6 blink. Values 2, 3 and 5
/// showed no distinct effect, so prefer Off / Dim / Full / Blink.
enum class Led : uint8_t {
	Off = 0,
	Dim = 1,
	DimBlinkSlow = 2,   // no visible effect on the device
	DimBlinkFast = 3,   // no visible effect on the device
	Full = 4,
	FullBlinkSlow = 5,  // no visible effect on the device
	Blink = 6,
};

/// Color of a tri-color button (upper row, lower row, scene buttons).
/// TODO(verify): the previous plugin only ever sent 0/1/4/6 to these buttons
/// (which reads as red). The color table comes from Ableton's script.
enum class ButtonColor : uint8_t { Off = 0, Red, Amber, Yellow, Green };

/// Pad color: indices into the fixed 128-entry Push 1 palette (Live 9 script).
/// For each hue: Light (pastel) = full-1, full, Dim = full+1, Dark = full+2.
/// VERIFIED on the device by photo: 0 = off, 1 = dim white, 122 = bright white.
/// TODO(verify): every other index. Core has a "palette test" in its context
/// menu that lights the pads with raw indices so they can be checked.
enum class PushColor : uint8_t {
	Off = 0,
	DarkGrey = 1,
	Grey = 2,
	White = 3,
	RedLight = 4,   Red = 5,      RedDim = 6,      RedDark = 7,
	AmberLight = 8, Amber = 9,    AmberDim = 10,   AmberDark = 11,
	YellowLight = 12, Yellow = 13, YellowDim = 14, YellowDark = 15,
	LimeLight = 16, Lime = 17,    LimeDim = 18,    LimeDark = 19,
	GreenLight = 20, Green = 21,  GreenDim = 22,   GreenDark = 23,
	SpringLight = 24, Spring = 25, SpringDim = 26, SpringDark = 27,
	TurquoiseLight = 28, Turquoise = 29, TurquoiseDim = 30, TurquoiseDark = 31,
	CyanLight = 32, Cyan = 33,    CyanDim = 34,    CyanDark = 35,
	SkyLight = 36,  Sky = 37,     SkyDim = 38,     SkyDark = 39,
	OceanLight = 40, Ocean = 41,  OceanDim = 42,   OceanDark = 43,
	BlueLight = 44, Blue = 45,    BlueDim = 46,    BlueDark = 47,
	OrchidLight = 48, Orchid = 49, OrchidDim = 50, OrchidDark = 51,
	MagentaLight = 52, Magenta = 53, MagentaDim = 54, MagentaDark = 55,
	PinkLight = 56, Pink = 57,    PinkDim = 58,    PinkDark = 59,
	// Extra palette entries used by Live for clip colors.
	Orange = 96,
	Purple = 116,
	// Photographed as bright white on the device (the table says green).
	WhiteVerified = 122,
};
/// RGB (0xRRGGBB) of a palette index, for the virtual Push.
uint32_t paletteRgb(uint8_t index);
inline uint32_t paletteRgb(PushColor c) { return paletteRgb(static_cast<uint8_t>(c)); }
/// Dimmed / brightened variant of a hue (stays inside the same 4-entry group).
PushColor dim(PushColor c);
PushColor dark(PushColor c);
PushColor light(PushColor c);

/// Pad animation = MIDI channel the Note On is sent on (1-based channel).
/// TODO(verify): never used by the previous plugin. Channel numbers come from
/// the Live 9 remote script (Colors.py: pulse = ch 7..11, blink = ch 12..16).
enum class PadAnim : uint8_t {
	Steady = 1,
	FadeInFast = 4,
	FadeInMed = 5,
	FadeInSlow = 6,
	PulseFast = 7,      // Live "speed 4"
	PulseMedFast = 8,   // Live "speed 6"
	PulseQuarter = 9,
	PulseBeat = 10,
	PulseTwoBeats = 11,
	BlinkFast = 12,     // Live "speed 4"
	BlinkMedFast = 13,  // Live "speed 6"
	BlinkQuarter = 14,
	BlinkBeat = 15,
	BlinkTwoBeats = 16,
};

// ---------------------------------------------------------------------------
// Input events
// ---------------------------------------------------------------------------
struct PushEvent {
	enum class Type : uint8_t {
		None,
		PadDown,          // row, col, value = velocity (1..127)
		PadUp,            // row, col
		PadPressure,      // row, col, value = poly pressure (0..127)
		ChannelPressure,  // value (only if the device is in channel-AT mode)
		Encoder,          // encoder, delta (signed steps)
		EncoderTouch,     // encoder, down
		Button,           // button, down
		UpperButton,      // index 0..7, down
		LowerButton,      // index 0..7, down
		SceneButton,      // index 0..7 (0 = top), down
		Strip,            // strip = 0..1 (0.5 = rest position)
		StripTouch,       // down
		ModeEcho,         // down = user mode (device confirmed a mode change)
		InquiryReply,     // device answered the identity request (alive)
		Pedal,            // index 0 = footswitch 1 (CC 64), 1 = footswitch 2 (CC 69), down
	};
	Type type = Type::None;
	uint8_t row = 0;
	uint8_t col = 0;
	uint8_t index = 0;   // upper/lower/scene index
	uint8_t value = 0;   // velocity / pressure
	int8_t delta = 0;    // encoder steps, negative = counter-clockwise
	bool down = false;
	Encoder encoder = Encoder::E1;
	Button button = Button::None;
	float strip = 0.f;   // 0..1
	/// (clavier) A pad pressed or let go: the MIDI note a keyboard plays as it is (60 = C4),
	/// the pad only its place. -1 = the pad's own note: a Push, the mouse, the letters.
	int8_t note = -1;

	static PushEvent padDown(int row, int col, int vel);
	static PushEvent padUp(int row, int col);
	static PushEvent padPressure(int row, int col, int pressure);
	static PushEvent encoderTurn(Encoder e, int delta);
	static PushEvent encoderTouch(Encoder e, bool down);
	static PushEvent buttonPress(Button b, bool down);
	static PushEvent upperButton(int index, bool down);
	static PushEvent lowerButton(int index, bool down);
	static PushEvent sceneButton(int index, bool down);
	static PushEvent stripValue(float v);
	static PushEvent stripTouch(bool down);
	static PushEvent pedal(int index, bool down);
};

/// (clavier) The pads that hold a note of a keyboard (PushEvent::note): their release
/// lets that note go whatever the pads show by then.
struct NotePlaces {
	uint64_t at = 0;
	/// True: `e` presses or releases such a place, not a pad.
	bool mine(const PushEvent& e) {
		const uint64_t bit = uint64_t(1) << ((e.row & 7) * kPadCols + (e.col & 7));
		if (e.type == PushEvent::Type::PadDown) {
			at = e.note >= 0 ? at | bit : at & ~bit;
			return e.note >= 0;
		}
		if (e.type != PushEvent::Type::PadUp || !(at & bit))
			return false;
		at &= ~bit;
		return true;
	}
};

/// Decode one raw MIDI message (2/3 bytes or sysex, any channel). Returns
/// false if the message is not a Push control we know about.
bool decode(const uint8_t* bytes, int size, PushEvent& out);

/// CC number of scene button `index` (0 = top).
constexpr uint8_t sceneCC(int index) { return static_cast<uint8_t>(raw::kSceneCCTop - index); }
constexpr bool isSceneCC(uint8_t cc) { return cc >= raw::kSceneCCBottom && cc <= raw::kSceneCCTop; }
constexpr int sceneIndex(uint8_t cc) { return raw::kSceneCCTop - cc; }
/// 14-bit pitch bend -> 0..1 over the physical strip (rest = ~0.5).
float stripValue(int bend14);

// Pad <-> note helpers (row 0 = bottom, col 0 = left).
constexpr uint8_t padNote(int row, int col) {
	return static_cast<uint8_t>(raw::kPadNoteFirst + row * kPadCols + col);
}
constexpr bool isPadNote(uint8_t note) {
	return note >= raw::kPadNoteFirst && note <= raw::kPadNoteLast;
}
constexpr int padRow(uint8_t note) { return (note - raw::kPadNoteFirst) / kPadCols; }
constexpr int padCol(uint8_t note) { return (note - raw::kPadNoteFirst) % kPadCols; }
/// Relative encoder value -> signed steps (1..63 = +, 65..127 = -).
constexpr int encoderDelta(uint8_t value) { return value < 64 ? value : value - 128; }

// ---------------------------------------------------------------------------
// Output side
// ---------------------------------------------------------------------------

/// Receives raw MIDI messages produced by PushSurface::flush().
struct MidiSink {
	virtual ~MidiSink() = default;
	virtual void send(const uint8_t* bytes, int size) = 0;
};

/// Display column placement (VERIFIED by photo): the LCD is 4 physical blocks
/// of 17 chars, |8|_|8|, with a visible gap between blocks. Column c (0..7)
/// covers 8 chars starting at (c/2)*17 + (c%2)*9; char 8 of a block is the
/// separator. Never let a field straddle 17/34/51.
constexpr int displayColumnOffset(int col) { return (col / 2) * 17 + (col % 2) * 9; }
constexpr int kDisplayBlockWidth = 17;

/// Copy `text` into dst[0..width), padding with spaces, replacing anything
/// that is not printable ASCII by '?'. Returns true if dst changed.
bool writeField(char* dst, const char* text, int width);

struct PadState {
	PushColor color = PushColor::Off;
	PadAnim anim = PadAnim::Steady;
	PushColor color2 = PushColor::Off;  // second color of a blink/pulse
	bool operator==(const PadState& o) const {
		return color == o.color && anim == o.anim && color2 == o.color2;
	}
	bool operator!=(const PadState& o) const { return !(*this == o); }
};

struct TriState {
	ButtonColor color = ButtonColor::Off;
	Led led = Led::Off;
	bool operator==(const TriState& o) const { return color == o.color && led == o.led; }
	bool operator!=(const TriState& o) const { return !(*this == o); }
};

/// Desired state of every LED and the display. The hardware output and the
/// virtual Push both read from this, so there is a single source of truth.
class PushSurface {
public:
	PushSurface();

	// --- setters (engine thread) --------------------------------------------
	void setPad(int row, int col, PushColor color, PadAnim anim = PadAnim::Steady,
	            PushColor color2 = PushColor::Off);
	void clearPads();
	void setButton(Button b, Led led);
	void setUpper(int index, ButtonColor color, Led led = Led::Full);
	void setLower(int index, ButtonColor color, Led led = Led::Full);
	void setScene(int index, ButtonColor color, Led led = Led::Full);
	void clearButtons();
	/// Write a full line (0..3). Text is padded with spaces / truncated to 68.
	void setLine(int line, const char* text);
	/// Write one 8-char column of a line (col 0..7). Padded / truncated to 8.
	void setColumn(int line, int col, const char* text);
	/// Write one 17-char physical block (block 0..3). Padded / truncated.
	void setBlock(int line, int block, const char* text);
	void clearLine(int line);
	void clearDisplay();
	/// Clear everything (LEDs off, display blank).
	void clearAll();
	/// Mark everything dirty so the next flushes resend the whole state
	/// (call after (re)connecting the device).
	void invalidateAll();

	// --- getters (any thread, plain reads; used by the virtual Push) --------
	const PadState& pad(int row, int col) const { return pads_[row * kPadCols + col]; }
	Led button(Button b) const { return b == Button::None ? Led::Off : buttons_[static_cast<uint8_t>(b)]; }
	const TriState& upper(int index) const { return upper_[index]; }
	const TriState& lower(int index) const { return lower_[index]; }
	const TriState& scene(int index) const { return scene_[index]; }
	/// 68 chars, not NUL-terminated.
	const char* line(int line) const { return display_[line]; }

	// --- output ---------------------------------------------------------------
	/// Send up to maxMessages changed items. Returns how many were sent.
	/// Remaining dirty items are sent on later calls (fair rotation).
	/// includeDisplay = false skips the display lines (they are sysex and the
	/// device wants them at <= 30 Hz per line).
	int flush(MidiSink& sink, int maxMessages, bool includeDisplay = true);
	bool isDirty() const { return dirtyCount_ > 0; }

	// --- one-shot sysex helpers (write into buf, return size) ---------------
	static int sysexAftertouchMode(uint8_t* buf, bool poly);
	static int sysexUserMode(uint8_t* buf, bool user);
	static int sysexHello(uint8_t* buf, bool welcome);
	static int sysexInquiry(uint8_t* buf);
	static int sysexWriteLine(uint8_t* buf, int line, const char* text68);
	static int sysexClearLine(uint8_t* buf, int line);
	/// Emit "everything off" directly (pads, buttons, display), bypassing the
	/// dirty tracking. Used when shutting down / handing the device back.
	static void sendAllOff(MidiSink& sink);

	// --- encoding helpers exposed for tests ---------------------------------
	static uint8_t triColorValue(ButtonColor color, Led led);
	static uint8_t ledValue(Led led) { return static_cast<uint8_t>(led); }

private:
	enum Item : int {
		ItemPads = 0,
		ItemButtons = ItemPads + kPadCount,           // indexed by CC (0..127)
		ItemUpper = ItemButtons + 128,
		ItemLower = ItemUpper + kRowButtons,
		ItemScene = ItemLower + kRowButtons,
		ItemDisplay = ItemScene + kSceneButtons,
		ItemCount = ItemDisplay + kDisplayLines,
	};
	void markDirty(int item);
	int sendItem(int item, MidiSink& sink);

	PadState pads_[kPadCount];
	Led buttons_[128];
	TriState upper_[kRowButtons];
	TriState lower_[kRowButtons];
	TriState scene_[kSceneButtons];
	char display_[kDisplayLines][kDisplayWidth];
	bool dirty_[ItemCount];
	int dirtyCount_ = 0;
	int cursor_ = 0;
};

}  // namespace push
