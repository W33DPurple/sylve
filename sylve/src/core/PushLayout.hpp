#pragma once
// Written by tools/make_push_layout.py from ref/push1/layout.json. Do not edit:
// change the reference (or the strips in the script) and run it again.
//
// pushlayout: the top panel of the Ableton Push 1 in millimetres, origin at the
// top-left corner of the 370 x 293 mm outline, x to the right, y towards the
// player. Measured on a straight top photo (ref/push1/SOURCE.txt).
// pushpanel: where Push Core and Push Session put the device and their side
// strips, in module pixels. Pure data, no Rack dependency (tests/).
#include "../push/Push1.hpp"

#include <cstdint>

namespace pushlayout {

/// Bounding box of a control: centre and size, in millimetres.
struct Box {
	float cx, cy, w, h;
};
/// What a cap shows instead of a printed legend.
enum class Icon : uint8_t { None, Play, Record, In, Out, ChevronUp, ChevronDown, ChevronLeft, ChevronRight };
/// The arrow keys are pentagons: the side of the cap named here is cut to a 90
/// degree point (it faces the middle of the cross). None = a plain rectangle.
enum class Point : uint8_t { None, Up, Down, Left, Right };
struct ButtonCap {
	push::Button id;
	Box box;
	const char* legend[2];  // printed on the cap, top-left; one or two lines
	Icon icon;
	Point point;
};
struct EncoderCap {
	push::Encoder id;
	float cx, cy;
	float r;     // the knob seen from above, skirt included
	float capR;  // its top
};

constexpr float kWidth = 370.f, kHeight = 293.f, kCornerRadius = 1.5f;

// Pad grid. Row 0 of the plugin is the BOTTOM row: see padBox() in PushGeometry.hpp.
constexpr float kPadW = 26.1f, kPadH = 19.09f, kPadCornerRadius = 1.5f;
constexpr float kPadCx[push::kPadCols] = {72.72f, 101.84f, 130.96f, 160.09f, 189.21f, 218.33f, 247.46f, 276.58f};
constexpr float kPadCy[push::kPadRows] = {271.64f, 249.52f, 227.41f, 205.29f, 183.17f, 161.06f, 138.94f, 116.83f};  // row 0 first: the bottom row

// The two button rows under the display, left to right.
constexpr Box kUpper[push::kRowButtons] = {
	{72.72f, 86.12f, 26.1f, 9.96f}, {101.84f, 86.12f, 26.1f, 9.96f}, {130.96f, 86.12f, 26.1f, 9.96f}, {160.09f, 86.12f, 26.1f, 9.96f},
	{189.21f, 86.12f, 26.1f, 9.96f}, {218.33f, 86.12f, 26.1f, 9.96f}, {247.46f, 86.12f, 26.1f, 9.96f}, {276.58f, 86.12f, 26.1f, 9.96f},
};
constexpr Box kLower[push::kRowButtons] = {
	{72.72f, 98.98f, 26.1f, 9.96f}, {101.84f, 98.98f, 26.1f, 9.96f}, {130.96f, 98.98f, 26.1f, 9.96f}, {160.09f, 98.98f, 26.1f, 9.96f},
	{189.21f, 98.98f, 26.1f, 9.96f}, {218.33f, 98.98f, 26.1f, 9.96f}, {247.46f, 98.98f, 26.1f, 9.96f}, {276.58f, 98.98f, 26.1f, 9.96f},
};

// Scene buttons, 0 = top, with the note lengths printed on them.
constexpr Box kScene[push::kSceneButtons] = {
	{306.5f, 116.83f, 18.44f, 17.85f}, {306.5f, 139.03f, 18.44f, 18.26f}, {306.5f, 161.03f, 18.44f, 18.26f}, {306.5f, 183.44f, 18.44f, 18.26f},
	{306.5f, 205.64f, 18.44f, 17.85f}, {306.5f, 227.84f, 18.44f, 18.26f}, {306.5f, 250.25f, 18.44f, 18.26f}, {306.5f, 272.66f, 18.44f, 18.26f},
};
constexpr const char* kSceneLegend[push::kSceneButtons] = {"1/32t", "1/32", "1/16t", "1/16", "1/8t", "1/8", "1/4t", "1/4"};

constexpr ButtonCap kButtons[push::kButtonCount] = {
	{push::Button::TapTempo, {16.78f, 48.25f, 17.82f, 18.05f}, {"Tap", "Tempo"}, Icon::None, Point::None},
	{push::Button::Metronome, {16.78f, 65.99f, 17.82f, 10.79f}, {"Metronome", nullptr}, Icon::None, Point::None},
	{push::Button::Undo, {16.78f, 113.09f, 17.82f, 11.21f}, {"Undo", nullptr}, Icon::None, Point::None},
	{push::Button::Delete, {16.78f, 127.62f, 17.82f, 11.21f}, {"Delete", nullptr}, Icon::None, Point::None},
	{push::Button::Double, {16.78f, 142.14f, 17.82f, 11.21f}, {"Double", nullptr}, Icon::None, Point::None},
	{push::Button::Quantize, {16.78f, 156.67f, 17.82f, 11.21f}, {"Quantize", nullptr}, Icon::None, Point::None},
	{push::Button::FixedLength, {16.78f, 179.08f, 17.82f, 11.21f}, {"Fixed", "Length"}, Icon::None, Point::None},
	{push::Button::Automation, {16.78f, 193.6f, 17.82f, 11.21f}, {"Automation", nullptr}, Icon::None, Point::None},
	{push::Button::Duplicate, {16.78f, 208.13f, 17.82f, 11.21f}, {"Duplicate", nullptr}, Icon::None, Point::None},
	{push::Button::New, {16.78f, 227.01f, 17.82f, 18.26f}, {"New", nullptr}, Icon::None, Point::None},
	{push::Button::Record, {16.78f, 249.01f, 17.82f, 18.26f}, {nullptr, nullptr}, Icon::Record, Point::None},
	{push::Button::Play, {16.78f, 271.42f, 17.82f, 18.26f}, {nullptr, nullptr}, Icon::Play, Point::None},
	{push::Button::Volume, {333.54f, 35.9f, 17.4f, 11.21f}, {"Volume", nullptr}, Icon::None, Point::None},
	{push::Button::PanSend, {354.26f, 35.9f, 17.4f, 11.21f}, {"Pan &", "Send"}, Icon::None, Point::None},
	{push::Button::Track, {333.54f, 50.22f, 17.4f, 10.79f}, {"Track", nullptr}, Icon::None, Point::None},
	{push::Button::Clip, {354.26f, 50.22f, 17.4f, 10.79f}, {"Clip", nullptr}, Icon::None, Point::None},
	{push::Button::Device, {333.54f, 64.74f, 17.4f, 10.79f}, {"Device", nullptr}, Icon::None, Point::None},
	{push::Button::Browse, {354.26f, 64.74f, 17.4f, 10.79f}, {"Browse", nullptr}, Icon::None, Point::None},
	{push::Button::In, {333.54f, 86.12f, 17.4f, 8.72f}, {nullptr, nullptr}, Icon::In, Point::None},
	{push::Button::Out, {354.26f, 86.12f, 17.4f, 8.72f}, {nullptr, nullptr}, Icon::Out, Point::None},
	{push::Button::Mute, {333.54f, 99.19f, 17.4f, 9.13f}, {"Mute", nullptr}, Icon::None, Point::None},
	{push::Button::Solo, {354.26f, 99.19f, 17.4f, 9.13f}, {"Solo", nullptr}, Icon::None, Point::None},
	{push::Button::Scales, {333.54f, 113.3f, 17.4f, 10.79f}, {"Scales", nullptr}, Icon::None, Point::None},
	{push::Button::User, {354.26f, 113.3f, 17.4f, 10.79f}, {"User", nullptr}, Icon::None, Point::None},
	{push::Button::Repeat, {333.54f, 127.82f, 17.4f, 10.79f}, {"Repeat", nullptr}, Icon::None, Point::None},
	{push::Button::Accent, {354.26f, 127.82f, 17.4f, 10.79f}, {"Accent", nullptr}, Icon::None, Point::None},
	{push::Button::OctaveDown, {333.54f, 142.45f, 17.4f, 11.f}, {"Octave", "Down"}, Icon::None, Point::None},
	{push::Button::OctaveUp, {354.26f, 142.45f, 17.4f, 11.f}, {"Octave", "Up"}, Icon::None, Point::None},
	{push::Button::AddEffect, {333.54f, 180.12f, 17.4f, 10.79f}, {"Add", "Effect"}, Icon::None, Point::None},
	{push::Button::AddTrack, {354.26f, 180.12f, 17.4f, 10.79f}, {"Add", "Track"}, Icon::None, Point::None},
	{push::Button::Note, {333.54f, 194.85f, 17.4f, 11.21f}, {"Note", nullptr}, Icon::None, Point::None},
	{push::Button::Session, {354.26f, 194.85f, 17.4f, 11.21f}, {"Session", nullptr}, Icon::None, Point::None},
	{push::Button::Select, {333.54f, 209.27f, 17.4f, 11.f}, {"Select", nullptr}, Icon::None, Point::None},
	{push::Button::Shift, {354.26f, 209.27f, 17.4f, 11.f}, {"Shift", nullptr}, Icon::None, Point::None},
	{push::Button::Master, {306.61f, 86.12f, 18.23f, 8.72f}, {"Master", nullptr}, Icon::None, Point::None},
	{push::Button::Stop, {306.61f, 99.19f, 18.23f, 9.13f}, {"Stop", nullptr}, Icon::None, Point::None},
	{push::Button::Up, {343.9f, 239.46f, 14.09f, 14.11f}, {nullptr, nullptr}, Icon::ChevronUp, Point::Down},
	{push::Button::Left, {333.33f, 250.25f, 14.5f, 14.11f}, {nullptr, nullptr}, Icon::ChevronLeft, Point::Right},
	{push::Button::Right, {354.46f, 250.25f, 14.5f, 14.11f}, {nullptr, nullptr}, Icon::ChevronRight, Point::Left},
	{push::Button::Down, {343.9f, 261.04f, 14.09f, 14.11f}, {nullptr, nullptr}, Icon::ChevronDown, Point::Up},
};

// Indexed by push::Encoder.
constexpr EncoderCap kEncoders[static_cast<int>(push::Encoder::Count)] = {
	{push::Encoder::E1, 73.34f, 20.34f, 9.53f, 5.8f},
	{push::Encoder::E2, 102.34f, 20.34f, 9.53f, 5.8f},
	{push::Encoder::E3, 131.34f, 20.34f, 9.53f, 5.8f},
	{push::Encoder::E4, 160.35f, 20.34f, 9.53f, 5.8f},
	{push::Encoder::E5, 189.56f, 20.34f, 9.53f, 5.8f},
	{push::Encoder::E6, 218.56f, 20.34f, 9.53f, 5.8f},
	{push::Encoder::E7, 247.77f, 20.34f, 9.53f, 5.8f},
	{push::Encoder::E8, 276.77f, 20.34f, 9.53f, 5.8f},
	{push::Encoder::Master, 307.02f, 20.34f, 9.53f, 5.8f},
	{push::Encoder::Tempo, 17.32f, 89.64f, 7.87f, 4.56f},
	{push::Encoder::Swing, 43.3f, 89.64f, 7.87f, 4.56f},
};

// Touch strip: the recess, the surface the finger slides on, the LED column.
constexpr Box kStrip = {43.61f, 193.81f, 21.34f, 173.48f};
constexpr Box kStripTouch = {44.13f, 193.6f, 17.82f, 170.57f};
constexpr int kStripLeds = 24;  // 0 = top
constexpr float kStripLedX = 36.88f, kStripLedY0 = 109.15f, kStripLedPitch = 7.31f, kStripLedDiameter = 1.24f;

// Display: four lines of four blocks of 17 characters.
constexpr Box kDisplayWindow = {174.85f, 52.71f, 239.48f, 31.96f};
constexpr Box kDisplayLit = {174.85f, 52.71f, 234.51f, 28.22f};
constexpr float kCharPitch = 3.21f, kCharW = 2.65f, kCharH = 5.19f, kLinePitch = 6.64f;
constexpr float kBlockX0[4] = {60.91f, 118.91f, 176.92f, 234.93f};  // left edge of a block's first character
constexpr float kLineY0[push::kDisplayLines] = {40.67f, 47.31f, 53.95f, 60.59f};  // top of a line's characters

// Debossed wordmark, top-left. There is no other lettering on the top panel.
constexpr Box kLogo = {26.62f, 18.99f, 38.74f, 9.75f};
constexpr const char* kLogoText = "Ableton";

}  // namespace pushlayout

namespace pushpanel {

struct Frame {
	float x, y, w, h;
};

/// Pixels per millimetre: the device takes the whole height of the module.
constexpr float kScale = 380.f / pushlayout::kHeight;
constexpr float kPortRadius = 12.35f, kWellRadius = 14.f;
constexpr float kTitleH = 11.f, kLabelDy = 17.5f;

// Push Core: inputs | the Push | outputs.
constexpr int kCoreHP = 48, kCoreLeftHP = 8, kCoreRightHP = 8;
constexpr float kCoreWidth = 720.f, kDeviceX = 120.07f, kDeviceWidth = 479.86f;
constexpr float kLeftWidth = 120.f, kRightX = 600.f;
constexpr Frame kMixFrame = {2.f, 3.f, 116.f, 247.f};
constexpr Frame kRetFrame = {2.f, 253.f, 116.f, 71.f};
constexpr Frame kClockInFrame = {2.f, 327.f, 57.f, 50.f};
constexpr Frame kQuantInFrame = {61.f, 327.f, 57.f, 50.f};
constexpr Frame kHeaderFrame = {602.f, 3.f, 116.f, 22.f};
constexpr Frame kMainFrame = {602.f, 27.f, 58.f, 47.f};
constexpr Frame kScaleFrame = {660.f, 27.f, 58.f, 47.f};
constexpr Frame kSendAFrame = {602.f, 77.f, 58.f, 47.f};
constexpr Frame kSendBFrame = {660.f, 77.f, 58.f, 47.f};
constexpr Frame kClockFrame = {602.f, 127.f, 116.f, 47.f};
constexpr Frame kQuantOutFrame = {602.f, 177.f, 116.f, 47.f};
// (2026-11-20, volume2) DIRECT a little tighter (no label over each jack: the
// title says the order), SEND C | SEND D under it.
constexpr Frame kDirectFrame = {602.f, 227.f, 116.f, 113.f};
constexpr Frame kSendCFrame = {602.f, 342.f, 58.f, 36.f};
constexpr Frame kSendDFrame = {660.f, 342.f, 58.f, 36.f};
constexpr float kSendCDY = 365.5f;
constexpr float kMixRowY[8] = {29.5f, 58.5f, 87.5f, 116.5f, 145.5f, 174.5f, 203.5f, 232.5f};
constexpr float kMixLX = 71.f;
constexpr float kMixRX = 101.f;
constexpr float kMixNameX0 = 6.f;
constexpr float kMixNameX1 = 54.f;
constexpr float kRetRowY[2] = {278.5f, 307.5f};
// (2026-11-20, volume2) RETURN A-D: two pairs a row (A B, then C D); the levels
// are on the Push (Volume > Device > RETURNS) and in the menu.
constexpr float kRetJackX[4] = {23.f, 47.f, 77.f, 101.f};
constexpr float kRetLetterX[2] = {8.5f, 62.f};
constexpr float kRetLabelX = 14.f;
constexpr float kRetTrimX = 38.f;
constexpr float kLeftJackY = 352.f;
constexpr float kClockInX = 30.5f;
constexpr float kQuantInX = 89.5f;
constexpr float kOutColX[4] = {616.5f, 645.5f, 674.5f, 703.5f};
constexpr float kOutRowY[4] = {51.5f, 101.5f, 151.5f, 201.5f};
constexpr float kDirectRowY[4] = {251.f, 276.5f, 302.f, 327.5f};

// Push Session: a strip, then the pad grid and the scene buttons at Core's
// scale and height. kSessionCropX: millimetre of the device at the strip's edge.
constexpr int kSessionHP = 29;
constexpr float kSessionWidth = 435.f, kSessionStripWidth = 90.f, kSessionCropX = 54.69f;

}  // namespace pushpanel
