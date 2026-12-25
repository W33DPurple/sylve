#pragma once
// (2026-11-19, fix5 panneaux) A paragraph cut into lines, for the menus of
// Rack: a ui::MenuLabel never wraps, so a paragraph of "How to play" (600 to
// 900 characters) made a menu wider than the screen. Pure C++ (tested on the
// host): the width is counted in characters (UTF-8 code points, an accent is
// one), the cut is at a space; a word longer than the width stays whole.
#include <cstddef>
#include <string>
#include <vector>

namespace core {

/// The number of code points of `s` (UTF-8): the bytes that do not continue one.
inline size_t textLength(const std::string& s) {
	size_t n = 0;
	for (unsigned char c : s)
		n += (c & 0xC0) != 0x80;
	return n;
}

/// `text` in lines of `width` characters at most (cut at spaces; runs of spaces
/// between two words become one, the line breaks of the text are kept).
inline std::vector<std::string> wrapText(const char* text, size_t width = 95) {
	std::vector<std::string> lines;
	if (!text)
		return lines;
	if (width < 8)
		width = 8;
	std::string line, word;
	size_t lineLen = 0;
	auto flushWord = [&]() {
		if (word.empty())
			return;
		size_t wl = textLength(word);
		if (lineLen > 0 && lineLen + 1 + wl > width) {
			lines.push_back(line);
			line.clear();
			lineLen = 0;
		}
		if (lineLen > 0) {
			line += ' ';
			lineLen++;
		}
		line += word;
		lineLen += wl;
		word.clear();
	};
	for (const char* p = text; *p; p++) {
		if (*p == ' ' || *p == '\t')
			flushWord();
		else if (*p == '\n') {
			flushWord();
			lines.push_back(line);
			line.clear();
			lineLen = 0;
		}
		else
			word += *p;
	}
	flushWord();
	if (!line.empty() || lines.empty())
		lines.push_back(line);
	return lines;
}

}  // namespace core
