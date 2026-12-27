#pragma once
// A JSON file read or written at a path in UTF-8. json_load_file and json_dump_file open it in the
// code page of Windows: nothing was read nor written under C:\Users\Jérôme.
#include <rack.hpp>

#include <cstdio>
#include <string>

namespace core {

inline json_t* jsonRead(const std::string& path, json_error_t* error) {
	FILE* f = std::fopen(path.c_str(), "rb");
	if (!f)
		return nullptr;
	json_t* j = json_loadf(f, 0, error);
	std::fclose(f);
	return j;
}
inline bool jsonWrite(const json_t* j, const std::string& path, size_t flags) {
	FILE* f = std::fopen(path.c_str(), "wb");
	if (!f)
		return false;
	const bool ok = json_dumpf(j, f, flags) == 0;
	return std::fclose(f) == 0 && ok;
}

}  // namespace core
