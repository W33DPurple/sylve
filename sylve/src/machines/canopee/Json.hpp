#pragma once
// CANOPÉE — a small JSON reader and writer, so that the patch and the preset
// files of the hosted instruments are read and written by the same code in the
// tests and in Rack (the module hands the text to jansson, or takes it from
// it). Used off the audio thread only: it allocates.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

namespace canopee {
namespace json {

struct Value {
	enum Type { Null, Bool, Number, String, Array, Object } type = Null;
	bool b = false;
	double n = 0.0;
	std::string s;
	std::vector<Value> a;
	std::vector<std::pair<std::string, Value>> o;

	const Value* get(const char* key) const {
		if (type != Object)
			return nullptr;
		for (const auto& kv : o)
			if (kv.first == key)
				return &kv.second;
		return nullptr;
	}
	double num(const char* key, double def) const {
		const Value* v = get(key);
		return v && v->type == Number ? v->n : (v && v->type == Bool ? (v->b ? 1.0 : 0.0) : def);
	}
	bool flag(const char* key, bool def) const {
		const Value* v = get(key);
		return v && v->type == Bool ? v->b : (v && v->type == Number ? v->n != 0.0 : def);
	}
	std::string str(const char* key, const char* def) const {
		const Value* v = get(key);
		return v && v->type == String ? v->s : std::string(def);
	}
};

struct Reader {
	const char* p;
	const char* end;
	bool ok = true;
	explicit Reader(const std::string& text) : p(text.c_str()), end(text.c_str() + text.size()) {}
	void ws() {
		while (p < end && (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r'))
			p++;
	}
	bool lit(const char* w) {
		size_t n = std::strlen(w);
		if (static_cast<size_t>(end - p) >= n && !std::strncmp(p, w, n)) {
			p += n;
			return true;
		}
		return false;
	}
	std::string string() {
		std::string out;
		if (p >= end || *p != '"') {
			ok = false;
			return out;
		}
		p++;
		while (p < end && *p != '"') {
			if (*p == '\\' && p + 1 < end) {
				p++;
				switch (*p) {
					case 'n': out += '\n'; break;
					case 't': out += '\t'; break;
					case 'r': out += '\r'; break;
					case 'b': out += '\b'; break;
					case 'f': out += '\f'; break;
					case 'u': {
						// Kept as UTF-8 for the code points below 0x800 (names).
						unsigned cp = 0;
						for (int i = 0; i < 4 && p + 1 < end; i++) {
							p++;
							char c = *p;
							cp = cp * 16 + static_cast<unsigned>(c >= 'a' ? c - 'a' + 10 : c >= 'A' ? c - 'A' + 10 : c - '0');
						}
						if (cp < 0x80)
							out += static_cast<char>(cp);
						else if (cp < 0x800) {
							out += static_cast<char>(0xC0 | (cp >> 6));
							out += static_cast<char>(0x80 | (cp & 0x3F));
						}
						else {
							out += static_cast<char>(0xE0 | (cp >> 12));
							out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
							out += static_cast<char>(0x80 | (cp & 0x3F));
						}
						break;
					}
					default: out += *p; break;
				}
				p++;
				continue;
			}
			out += *p++;
		}
		if (p < end)
			p++;
		else
			ok = false;
		return out;
	}
	Value value(int depth = 0) {
		Value v;
		ws();
		if (p >= end || depth > 32) {
			ok = false;
			return v;
		}
		if (*p == '{') {
			p++;
			v.type = Value::Object;
			ws();
			if (p < end && *p == '}') {
				p++;
				return v;
			}
			while (ok) {
				ws();
				std::string k = string();
				ws();
				if (p >= end || *p != ':') {
					ok = false;
					break;
				}
				p++;
				v.o.emplace_back(k, value(depth + 1));
				ws();
				if (p < end && *p == ',') {
					p++;
					continue;
				}
				if (p < end && *p == '}') {
					p++;
					break;
				}
				ok = false;
			}
			return v;
		}
		if (*p == '[') {
			p++;
			v.type = Value::Array;
			ws();
			if (p < end && *p == ']') {
				p++;
				return v;
			}
			while (ok) {
				v.a.push_back(value(depth + 1));
				ws();
				if (p < end && *p == ',') {
					p++;
					continue;
				}
				if (p < end && *p == ']') {
					p++;
					break;
				}
				ok = false;
			}
			return v;
		}
		if (*p == '"') {
			v.type = Value::String;
			v.s = string();
			return v;
		}
		if (lit("true")) {
			v.type = Value::Bool;
			v.b = true;
			return v;
		}
		if (lit("false")) {
			v.type = Value::Bool;
			return v;
		}
		if (lit("null"))
			return v;
		char* stop = nullptr;
		std::string number;
		while (p < end && (std::strchr("+-0123456789.eE", *p) != nullptr))
			number += *p++;
		v.n = std::strtod(number.c_str(), &stop);
		v.type = Value::Number;
		if (number.empty())
			ok = false;
		return v;
	}
};

/// Parses `text`; false when it is not JSON.
inline bool parse(const std::string& text, Value& out) {
	Reader r(text);
	out = r.value();
	r.ws();
	return r.ok;
}

/// A writer: the caller writes the commas.
struct Writer {
	std::string out;
	void raw(const char* s) { out += s; }
	void str(const char* s) {
		out += '"';
		for (const char* c = s; *c; c++) {
			if (*c == '"' || *c == '\\') {
				out += '\\';
				out += *c;
			}
			else if (*c == '\n')
				out += "\\n";
			else if (static_cast<unsigned char>(*c) < 0x20)
				continue;
			else
				out += *c;
		}
		out += '"';
	}
	void key(const char* k) {
		str(k);
		out += ':';
	}
	void num(double v) {
		char buf[40];
		if (!std::isfinite(v))
			v = 0.0;
		// Enough digits for a float to come back exactly.
		std::snprintf(buf, sizeof(buf), "%.9g", v);
		out += buf;
	}
	void integer(long v) {
		char buf[24];
		std::snprintf(buf, sizeof(buf), "%ld", v);
		out += buf;
	}
	void boolean(bool v) { out += v ? "true" : "false"; }
};

}  // namespace json
}  // namespace canopee
