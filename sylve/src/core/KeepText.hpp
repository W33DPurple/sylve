#pragma once
// (corrlis) What a machine has under way when its patch is saved, as a line of numbers: the
// level of a GEN still being matched. One keep(a) names its fields for both ways: KeepOut
// writes them, KeepIn reads them back in the same order. No Rack.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <type_traits>

namespace core {

struct KeepOut {
	static constexpr bool reads = false;
	std::string text;
	template <typename T>
	void operator()(T& v) {
		char b[40];
		if (std::is_floating_point<T>::value)
			std::snprintf(b, sizeof(b), "%.*g ", sizeof(T) > 4 ? 17 : 9, static_cast<double>(v));
		else
			std::snprintf(b, sizeof(b), "%lld ", static_cast<long long>(v));
		text += b;
	}
	template <typename T, size_t N>
	void operator()(T (&v)[N]) {
		for (T& x : v)
			(*this)(x);
	}
};

struct KeepIn {
	static constexpr bool reads = true;
	const char* p;
	bool ok = true;  // false: a number short, or none (nan, inf)
	explicit KeepIn(const char* text) : p(text ? text : "") {}
	template <typename T>
	void operator()(T& v) {
		char* end = nullptr;
		if (std::is_floating_point<T>::value) {
			const double d = std::strtod(p, &end);
			if (end == p || !std::isfinite(d))
				ok = false;
			else
				v = static_cast<T>(d);
		}
		else {
			const long long d = std::strtoll(p, &end, 10);
			if (end == p)
				ok = false;
			else
				v = static_cast<T>(d);
		}
		p = end;
	}
	template <typename T, size_t N>
	void operator()(T (&v)[N]) {
		for (T& x : v)
			(*this)(x);
	}
	/// All read, and nothing after.
	bool whole() const {
		const char* q = p;
		while (*q == ' ')
			q++;
		return ok && !*q;
	}
};

/// The value a measure wrote last, as the patch gives it back (its text rounds it). False:
/// it is not that one any more, the hand's.
inline bool keptValue(float now, float& wrote, float within = 1e-3f) {
	if (!(std::fabs(now - wrote) <= within))
		return false;
	wrote = now;
	return true;
}

}  // namespace core
