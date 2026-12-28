#include "Screen.hpp"

#include <algorithm>
#include <cstring>

namespace push {

namespace {
struct Glyph {
	uint8_t w, h;
	int8_t x, y;       // from the pen, y from the baseline
	uint16_t advance;  // sixteenths of a pixel
	uint16_t at;
};
struct Face {
	const Glyph* glyphs;
	const char* pixels;
	int size;
};
#include "ScreenFont.inc"

constexpr uint32_t kText = 0xF4ECDA;
constexpr uint32_t kSoft = 0xB9AD96;
constexpr uint32_t kTrack = 0x3A352C;
constexpr uint32_t kStrip = 0x1D1A15;
constexpr uint32_t kBlack = 0x000000;

constexpr int kColumn = kScreenWidth / 8;
constexpr int kPad = 8;  // from the edge of a column to its text

struct Canvas {
	uint8_t* rgb;
	void fill(int x, int y, int w, int h, uint32_t c) {
		const int x1 = std::min(x + w, kScreenWidth), y1 = std::min(y + h, kScreenHeight);
		x = std::max(x, 0), y = std::max(y, 0);
		for (int j = y; j < y1; j++)
			for (int i = x; i < x1; i++) {
				uint8_t* p = rgb + (j * kScreenWidth + i) * 3;
				p[0] = uint8_t(c >> 16), p[1] = uint8_t(c >> 8), p[2] = uint8_t(c);
			}
	}
	void mix(int x, int y, uint32_t c, int a) {  // a: 0..15
		if (x < 0 || y < 0 || x >= kScreenWidth || y >= kScreenHeight || a <= 0)
			return;
		uint8_t* p = rgb + (y * kScreenWidth + x) * 3;
		for (int k = 0; k < 3; k++) {
			const int to = (c >> (16 - 8 * k)) & 255;
			p[k] = uint8_t(p[k] + (to - p[k]) * a / 15);
		}
	}
};

const Glyph& glyph(const Face& f, char c) { return f.glyphs[(c < 32 || c > 126 ? '?' : c) - 32]; }

int widthOf(const Face& f, const char* t, int n) {
	int w = 0;
	for (int i = 0; i < n; i++)
		w += glyph(f, t[i]).advance;
	return (w + 15) / 16;
}

/// The biggest of `faces` that holds the text in `room` pixels; the last one is cut if it has to be.
/// The first `lead` characters in their own colour.
void text(Canvas& cv, std::initializer_list<const Face*> faces, int x, int base, int room, const char* t, int n, uint32_t c, int lead = 0, uint32_t leadColor = 0) {
	const Face* f = nullptr;
	for (const Face* k : faces) {
		f = k;
		if (widthOf(*k, t, n) <= room)
			break;
	}
	while (n > 0 && widthOf(*f, t, n) > room)
		n--;
	int pen = x * 16;
	for (int i = 0; i < n; i++) {
		const Glyph& g = glyph(*f, t[i]);
		const char* px = f->pixels + g.at;
		const int gx = (pen + 8) / 16 + g.x, gy = base + g.y;
		for (int j = 0; j < g.h; j++)
			for (int k = 0; k < g.w; k++)
				cv.mix(gx + k, gy + j, i < lead ? leadColor : c, *px++ - 'a');
		pen += g.advance;
	}
}

struct Field {
	const char* at;
	int size;
};
Field trimmed(const char* t, int n) {
	while (n > 0 && t[n - 1] == ' ')
		n--;
	while (n > 0 && *t == ' ')
		t++, n--;
	return {t, n};
}

int columnStart(int col) { return (col / 2) * 17 + (col % 2) * 9; }
/// The eight columns hold when nothing is written on the four separators inside the blocks.
bool inColumns(const char* line) {
	for (int b = 0; b < 4; b++)
		if (line[b * 17 + 8] != ' ')
			return false;
	return true;
}
/// Where character `i` of a line falls: the ninths of a block open on an encoder.
int charX(int i) {
	const int block = i / 17, in = i % 17;
	return block * 2 * kColumn + (in < 9 ? in * kColumn / 9 : kColumn + (in - 9) * kColumn / 8);
}

/// A line that is not in columns: each group of words where the line has it, never one over the next.
/// `blocks`: written by blocks of 17, a full one does not run into the next. `first`: the colour of the first word.
void words(Canvas& cv, const char* line, int base, std::initializer_list<const Face*> faces, bool blocks, uint32_t first, uint32_t rest) {
	struct Run { int at, size; };
	Run runs[34];
	int n = 0;
	for (int i = 0; i < 68;) {
		if (line[i] == ' ') {
			i++;
			continue;
		}
		int e = i;
		while (e < 68 && !(line[e] == ' ' && (e + 1 >= 68 || line[e + 1] == ' ')) && !(blocks && e > i && e % 17 == 0))
			e++;
		runs[n++] = {i, e - i - (line[e - 1] == ' ' ? 1 : 0)};
		i = e;
	}
	int least = 0;
	for (int k = 0; k < n; k++) {
		const int x = std::max(charX(runs[k].at) + kPad, least);
		// Written smaller rather than pushed: up to the next group, or the edge.
		const int room = (k + 1 < n ? charX(runs[k + 1].at) + kPad - 10 : kScreenWidth - kPad) - x;
		int lead = 0;
		while (!k && lead < runs[0].size && line[runs[0].at + lead] != ' ')
			lead++;
		text(cv, faces, x, base, room, line + runs[k].at, runs[k].size, rest, lead, first);
		least = x + std::min(room, widthOf(**(faces.end() - 1), line + runs[k].at, runs[k].size)) + 10;
	}
}

/// The names beside a row of buttons: one a column, [NAME] = the one chosen.
void labels(Canvas& cv, const char* line, const uint32_t* led, bool above, uint32_t accent) {
	const int top = above ? 0 : kScreenHeight - 27;
	cv.fill(0, top, kScreenWidth, 27, kStrip);
	for (int c = 0; c < 8; c++) {
		Field f = trimmed(line + columnStart(c), 8);
		const bool chosen = f.size > 1 && f.at[0] == '[';
		if (chosen) {
			f.at++, f.size--;
			if (f.at[f.size - 1] == ']')
				f.size--;
			cv.fill(c * kColumn + 2, top, kColumn - 4, 27, accent);
		}
		if (led[c])  // the light of the button, on its side of the picture
			cv.fill(c * kColumn + 2, above ? 0 : kScreenHeight - 4, kColumn - 4, 4, led[c]);
		if (f.size == 1 && f.at[0] == '-')
			continue;
		text(cv, {&kStrong, &kSmall}, c * kColumn + kPad, top + (above ? 22 : 18), kColumn - kPad - 4, f.at, f.size, chosen ? kBlack : kText);
	}
}

bool blank(const char* t, int n) {
	for (int i = 0; i < n; i++)
		if (t[i] != ' ')
			return false;
	return true;
}
}  // namespace

ScreenState::ScreenState() {
	std::memset(line, ' ', sizeof(line));
	std::memset(above, ' ', sizeof(above));
	std::memset(below, ' ', sizeof(below));
}

bool ScreenState::operator==(const ScreenState& o) const {
	return !std::memcmp(line, o.line, sizeof(line)) && !std::memcmp(above, o.above, sizeof(above)) && !std::memcmp(below, o.below, sizeof(below))
		&& role == o.role && apart == o.apart && touched == o.touched && accent == o.accent && !std::memcmp(aboveLed, o.aboveLed, sizeof(aboveLed))
		&& !std::memcmp(belowLed, o.belowLed, sizeof(belowLed));
}

bool barOf(const char* text, int size, float& value, bool& centred) {
	const Field f = trimmed(text, size);
	if (f.size == 1 && f.at[0] == 'C') {
		value = 0.f, centred = true;
		return true;
	}
	int i = 0;
	float sign = 1.f;
	const bool side = f.size > 1 && (f.at[0] == 'L' || f.at[0] == 'R');
	centred = side || (f.size && (f.at[0] == '+' || f.at[0] == '-'));
	if (centred) {
		sign = f.at[0] == '-' || f.at[0] == 'L' ? -1.f : 1.f;
		i = 1;
	}
	float v = 0.f, unit = 0.f;
	int digits = 0;
	for (; i < f.size; i++) {
		const char c = f.at[i];
		if (c >= '0' && c <= '9') {
			digits++;
			if (unit > 0.f)
				v += unit * float(c - '0'), unit *= 0.1f;
			else
				v = v * 10.f + float(c - '0');
		}
		else if (c == '.' && unit == 0.f)
			unit = 0.1f;
		else
			break;
	}
	while (i < f.size && f.at[i] == ' ')
		i++;
	const bool percent = i + 1 == f.size && f.at[i] == '%';
	if (!digits || !(percent || (side && i == f.size)))
		return false;
	value = std::min(v / 100.f, 1.f) * sign;
	return true;
}

void drawScreen(const ScreenState& s, uint8_t* rgb) {
	Canvas cv{rgb};
	std::memset(rgb, 0, size_t(kScreenWidth) * kScreenHeight * 3);

	labels(cv, s.role == Line4::Above ? s.line[3] : s.above, s.aboveLed, true, s.accent);
	words(cv, s.line[0], 51, {&kHead, &kStrong, &kSmall}, s.apart, s.accent, kText);

	const bool columns = inColumns(s.line[1]) && inColumns(s.line[2]);
	if (columns) {
		for (int c = 0; c < 8; c++) {
			const Field name = trimmed(s.line[1] + columnStart(c), 8), value = trimmed(s.line[2] + columnStart(c), 8);
			const int x = c * kColumn, room = kColumn - kPad - 4;
			const bool held = s.touched >> c & 1;
			if (held)
				cv.fill(x + 2, 58, kColumn - 4, 72, kStrip);
			text(cv, {&kLabel, &kSmall}, x + kPad, 77, room, name.at, name.size, held ? s.accent : kSoft);
			text(cv, {&kValue, &kHead, &kStrong, &kSmall}, x + kPad, 107, room, value.at, value.size, kText);
			float v = 0.f;
			bool centred = false;
			if (name.size && barOf(value.at, value.size, v, centred)) {
				const int w = kColumn - 2 * kPad, y = 117, h = 8;
				cv.fill(x + kPad, y, w, h, kTrack);
				if (centred) {
					const int len = int(v * float(w / 2) + (v < 0.f ? -0.5f : 0.5f)), mid = x + kPad + w / 2;
					cv.fill(len < 0 ? mid + len : mid, y, len < 0 ? -len : len, h, s.accent);
					cv.fill(mid - 1, y - 2, 2, h + 4, kText);
				}
				else
					cv.fill(x + kPad, y, int(v * float(w) + 0.5f), h, s.accent);
			}
		}
	}
	else {
		words(cv, s.line[1], 79, {&kHead, &kStrong, &kSmall}, false, kText, kText);
		words(cv, s.line[2], 108, {&kHead, &kStrong, &kSmall}, false, kText, kText);
	}

	if (s.role == Line4::Sentence && !blank(s.line[3], 68)) {
		cv.fill(0, kScreenHeight - 27, kScreenWidth, 27, kText);
		words(cv, s.line[3], kScreenHeight - 8, {&kHead, &kStrong, &kSmall}, false, kBlack, kBlack);
	}
	else
		labels(cv, s.role == Line4::Below ? s.line[3] : s.below, s.belowLed, false, s.accent);
}

}  // namespace push
