#pragma once
// (lisiere) A sound of ATELIER as JSON: the keys of its patch, of the bank
// (user/Atelier) and of LISIERE's tracks. Moved out of instruments/Atelier.cpp,
// unchanged. Rack side only (jansson): included after plugin.hpp.
#include "Atelier.hpp"

namespace atelier {

// --- (lot2012 atelier5) the sound as JSON: the patch's and the bank's, the same keys ----------
/// Sound `s` (its style, family, seed) into `rootJ`; `pathOf(s, k)`: the file of USER k + 1.
template <class PathOf>
void writeSound(json_t* rootJ, PathOf&& pathOf, const Sound& s, int style, int family, uint32_t seed) {
	json_t* v = json_array();
	for (int p = 0; p < onde::P_COUNT; p++)
		json_array_append_new(v, json_real(s.v[p]));
	json_object_set_new(rootJ, "params", v);
	// The links' sources by key (ONDE's numbers follow the common piece's list).
	json_t* keys = json_array();
	for (int i = 0; i < onde::kLinks; i++)
		for (int k : {onde::linkP(i, onde::LK_SRC), onde::P_LINKAUX + i}) {
			const int src = static_cast<int>(std::lround(s.v[k]));
			if (src <= onde::SRC_OFF || src >= onde::SRC_COUNT)
				continue;
			json_t* kv = json_array();
			json_array_append_new(kv, json_integer(k));
			json_array_append_new(kv, json_string(onde::sourceKey(src)));
			json_array_append_new(keys, kv);
		}
	json_object_set_new(rootJ, "srcKeys", keys);
	char b[2048];
	s.fx.writeOrder(b, sizeof(b));
	json_object_set_new(rootJ, "fxOrder", json_string(b));
	json_t* fx = json_array();
	for (const core::InsertState& sl : s.fx.slot) {
		sl.write(b, sizeof(b));
		json_array_append_new(fx, json_string(b));
	}
	json_object_set_new(rootJ, "fx", fx);
	json_t* ct = json_array();  // (parts D, E) the times of the points, the options
	for (const auto& c : s.ct)
		for (float x : c)
			json_array_append_new(ct, json_real(x));
	json_object_set_new(rootJ, "curveTimes", ct);
	json_t* op = json_array();
	for (uint8_t o : s.opt)
		json_array_append_new(op, json_integer(o));
	json_object_set_new(rootJ, "options", op);
	if (s.duck[0] > 0.f || s.duck[1] != core::kDuckUnderRelease)  // (corrlis) absent: no duck
		json_object_set_new(rootJ, "duck", json_pack("[ff]", static_cast<double>(s.duck[0]), static_cast<double>(s.duck[1])));
	if (s.trim != 1.f)  // (corrfiltres, S2) the gain of GEN's match, absent: 1
		json_object_set_new(rootJ, "trim", json_real(s.trim));
	json_object_set_new(rootJ, "style", json_integer(style));
	json_object_set_new(rootJ, "family", json_integer(family));
	json_object_set_new(rootJ, "seed", json_integer(seed));
	{  // (lot2012 atelier3) USER 1-8: [{"slot": 1, "path": "..."}], absent = all empty
		json_t* list = nullptr;
		for (int k = 0; k < onde::kUserSlots; k++) {
			const std::string path = pathOf(s, k);
			if (path.empty())
				continue;
			if (!list)
				list = json_array();
			json_t* t = json_object();
			json_object_set_new(t, "slot", json_integer(k + 1));
			json_object_set_new(t, "path", json_stringn(path.c_str(), path.size()));
			json_array_append_new(list, t);
		}
		if (list)
			json_object_set_new(rootJ, "userTables", list);
	}
	if (!s.drawn.isDefault()) {  // (lot2012 atelier3) DRAWN, absent = the default (two sines)
		const Drawn& d = s.drawn;
		json_t* dj = json_object();
		json_object_set_new(dj, "frames", json_integer(d.frames));
		json_object_set_new(dj, "points", json_integer(d.pts));
		json_t* kj = json_array();
		json_t* wj = json_array();
		json_t* hj = json_array();
		for (int f = 0; f < kDrawFrames; f++) {
			json_array_append_new(kj, json_integer(d.kind[f]));
			for (int i = 0; i < kDrawPts; i++)
				json_array_append_new(wj, json_real(d.w[f][i]));
			for (int i = 0; i < kDrawHarm; i++)
				json_array_append_new(hj, json_real(d.h[f][i]));
		}
		json_object_set_new(dj, "kind", kj);
		json_object_set_new(dj, "wave", wj);
		json_object_set_new(dj, "harm", hj);
		json_object_set_new(rootJ, "drawn", dj);
	}
}
/// `rootJ` into sound `s` (absent keys: the defaults, as a patch of before); `intern(path)`: its index for Sound::user.
template <class Intern>
void readSound(json_t* rootJ, Intern&& intern, Sound& s, int& style, int& family, uint32_t& seed) {
	const onde::ParamDef* d = onde::params();
	for (int p = 0; p < onde::P_COUNT; p++)
		s.v[p] = d[p].def;
	if (json_t* v = json_object_get(rootJ, "params"))
		for (size_t p = 0; p < json_array_size(v) && p < static_cast<size_t>(onde::P_COUNT); p++)
			s.v[p] = onde::clampf(static_cast<float>(json_number_value(json_array_get(v, p))), d[p].lo, d[p].hi);
	if (json_array_size(json_object_get(rootJ, "params")) <= static_cast<size_t>(onde::P_SHAPES))
		s.v[onde::P_SHAPES] = 0.f;  // (lot2012 onde) a sound of before: ANALOG's frames of then
	for (int i = 0; i < onde::kLinks; i++) {
		s.v[onde::linkP(i, onde::LK_SRC)] = 0.f;
		s.v[onde::P_LINKAUX + i] = 0.f;
	}
	if (json_t* keys = json_object_get(rootJ, "srcKeys"))
		for (size_t i = 0; i < json_array_size(keys); i++) {
			json_t* kv = json_array_get(keys, i);
			const int k = static_cast<int>(json_integer_value(json_array_get(kv, 0)));
			const char* key = json_string_value(json_array_get(kv, 1));
			const int src = key ? onde::sourceOfKey(key) : -1;
			if (k >= 0 && k < onde::P_COUNT)
				s.v[k] = static_cast<float>(src < 0 ? onde::SRC_OFF : src);
		}
	s.fx = onde::FxState();
	if (json_t* o = json_object_get(rootJ, "fxOrder"))
		s.fx.readOrder(json_string_value(o));
	if (json_t* fx = json_object_get(rootJ, "fx"))
		for (size_t k = 0; k < json_array_size(fx) && k < static_cast<size_t>(onde::kFxSlots); k++)
			if (const char* t = json_string_value(json_array_get(fx, k)))
				s.fx.slot[k].read(t);
	{  // (parts D, E) absent: the defaults (no time of its own, no oversampling)
		const Sound fresh;
		std::memcpy(s.ct, fresh.ct, sizeof(s.ct));
		std::memset(s.opt, 0, sizeof(s.opt));
		std::memcpy(s.duck, fresh.duck, sizeof(s.duck));
		if (json_t* dk = json_object_get(rootJ, "duck"))
			for (size_t k = 0; k < 2 && k < json_array_size(dk); k++)
				s.duck[k] = math::clamp(static_cast<float>(json_number_value(json_array_get(dk, k))), 0.f, 1.f);
		if (json_t* ct = json_object_get(rootJ, "curveTimes"))
			for (size_t k = 0; k < json_array_size(ct) && k < static_cast<size_t>(kExtraTimes); k++)
				s.ct[k / onde::kCurvePts][k % onde::kCurvePts] = math::clamp(static_cast<float>(json_number_value(json_array_get(ct, k))), 0.f, 1.f);
		if (json_t* op = json_object_get(rootJ, "options"))
			for (size_t k = 0; k < json_array_size(op) && k < static_cast<size_t>(kOpts); k++)
				s.opt[k] = static_cast<uint8_t>(math::clamp(static_cast<int>(json_integer_value(json_array_get(op, k))), 0, kOptMax[k]));
	}
	auto geti = [&](json_t* j, const char* key, int def) {
		json_t* x = json_object_get(j, key);
		return x ? static_cast<int>(json_integer_value(x)) : def;
	};
	{
		json_t* tj = json_object_get(rootJ, "trim");
		s.trim = tj ? math::clamp(static_cast<float>(json_number_value(tj)), Atelier::kTrimMin, Atelier::kTrimMax) : 1.f;
		s.match = 0;
		s.settled = s.hand = 0;
	}
	style = math::clamp(geti(rootJ, "style", 0), 0, kStyles - 1);
	family = math::clamp(geti(rootJ, "family", 0), 0, onde::R_COUNT - 1);
	seed = static_cast<uint32_t>(geti(rootJ, "seed", 1));
	std::memset(s.user, 0, sizeof(s.user));  // (lot2012 atelier3) absent: USER 1-8 empty
	if (json_t* list = json_object_get(rootJ, "userTables"))
		for (size_t k = 0; k < json_array_size(list); k++) {
			json_t* t = json_array_get(list, k);
			json_t* sj = json_object_get(t, "slot");
			json_t* pj = json_object_get(t, "path");
			if (!json_is_integer(sj) || !json_is_string(pj) || json_integer_value(sj) < 1 || json_integer_value(sj) > onde::kUserSlots)
				continue;
			const int slot = static_cast<int>(json_integer_value(sj)) - 1;
			const std::string path = json_string_value(pj);
			if (!path.empty() && path.size() < 4096)
				s.user[slot] = intern(path);
		}
	s.drawn = Drawn();  // (lot2012 atelier3) absent: the default
	if (json_t* dj = json_object_get(rootJ, "drawn")) {
		Drawn& d = s.drawn;
		d.frames = static_cast<uint8_t>(math::clamp(geti(dj, "frames", 2), 1, kDrawFrames));
		d.pts = static_cast<uint8_t>(geti(dj, "points", 16) > 16 ? kDrawPts : 16);
		json_t* kj = json_object_get(dj, "kind");
		json_t* wj = json_object_get(dj, "wave");
		json_t* hj = json_object_get(dj, "harm");
		for (int f = 0; f < kDrawFrames; f++) {
			if (json_t* k = json_array_get(kj, f))
				d.kind[f] = json_integer_value(k) == DK_HARM ? DK_HARM : DK_WAVE;
			for (int i = 0; i < kDrawPts; i++)
				if (json_t* x = json_array_get(wj, static_cast<size_t>(f * kDrawPts + i)))
					d.w[f][i] = math::clamp(static_cast<float>(json_number_value(x)), -1.f, 1.f);
			for (int i = 0; i < kDrawHarm; i++)
				if (json_t* x = json_array_get(hj, static_cast<size_t>(f * kDrawHarm + i)))
					d.h[f][i] = math::clamp(static_cast<float>(json_number_value(x)), 0.f, 1.f);
		}
	}
}
/// ATELIER's own (its paths; `bench` held).
inline void soundToJson(json_t* rootJ, const Atelier& a, const Sound& s, int style, int family, uint32_t seed) {
	writeSound(rootJ, [&](const Sound& x, int k) { return a.userPathOf(x, k); }, s, style, family, seed);
}
inline void soundFromJson(json_t* rootJ, Atelier& a, Sound& s, int& style, int& family, uint32_t& seed) {
	readSound(rootJ, [&](const std::string& p) { return a.internPath(p); }, s, style, family, seed);
}

}  // namespace atelier
