#pragma once
// What a machine tells its page (app, res/pages: the "state" of appcore::Does): the words of a JSON text.
#include <string>

namespace appcore {
/// `s` between quotes, as JSON has it.
inline std::string quoted(const char* s) {
	std::string o = "\"";
	for (; s && *s; s++) {
		const unsigned char c = static_cast<unsigned char>(*s);
		if (c == '"' || c == '\\')
			o += '\\';
		o += c < 32 ? ' ' : *s;
	}
	return o + '"';
}
}  // namespace appcore
