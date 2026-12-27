#pragma once
// LUCIOLE's scenes: one body each, `vec3 scene()` (see Shaders.hpp). The scenes
// of points and lines (LUCIOLES, MYCELIUM, FOUGERE, ATTRACT, SCOPE) have here
// what is behind them. Each one answers its own way to the kick (uKick and
// uKickT, the seconds since), the snare, the hats, the climb and the drop.
#include "Params.hpp"

namespace luciole {
namespace glsl {

constexpr const char* kMandel = R"GLSL(
vec3 scene() {
	vec2 p = P(), c = uCenter + p * uScale * (1.0 - 0.12 * uBass);
	vec2 z = vec2(0.0), d = vec2(0.0); float it = 0.0, m2 = 0.0, maxIt = min(40.0 + uDetail * 200.0, uMaxIt), trap = 1e9, tr2 = 1e9, st = 0.0, sl = 0.0;
	for (int i = 0; i < 240; i++) {
		if (it >= maxIt) break;
		d = 2.0 * vec2(z.x * d.x - z.y * d.y, z.x * d.y + z.y * d.x) + vec2(1.0, 0.0);
		z = vec2(z.x * z.x - z.y * z.y, 2.0 * z.x * z.y) + c;
		m2 = dot(z, z); trap = min(trap, abs(sqrt(m2) - 0.7)); tr2 = min(tr2, abs(z.x + z.y));
		sl = 0.5 + 0.5 * sin(4.0 * atan(z.y, z.x) + uTime * 0.3); st += sl;   // the stripes: J. Harkonen's average along the orbit (On Smooth Fractal Coloring Techniques, 2007)
		if (m2 > 256.0) break;
		it += 1.0;
	}
	vec3 col;
	if (it >= maxIt) {  // inside: a slow lava that the bass lights
		col = pal(tr2 * 0.6 + trap * 0.5 + uTime * 0.05) * (0.05 + 0.5 * uBass * exp(-trap * 5.0) + 0.7 * uKick * exp(-tr2 * 9.0));
	}
	else {
		float sm = it - log2(log2(m2)) + 4.0;
		vec2 u = vec2(z.x * d.x + z.y * d.y, z.y * d.x - z.x * d.y); u /= length(u) + 1e-20;
		float li = clamp((dot(u, vec2(cos(uTime * 0.2), sin(uTime * 0.2))) + 1.3) / 2.3, 0.0, 1.0);
		float de = 0.5 * log(m2) * sqrt(m2 / max(dot(d, d), 1e-30)) / uScale, edge = exp(-de * 90.0);
		float fr = clamp(1.0 - log2(log(m2) / log(256.0)), 0.0, 1.0), sa = mix((st - sl) / max(it, 1.0), st / (it + 1.0), fr);
		col = pal(sqrt(sm) * 0.33 + sa * 0.45 + uTime * 0.04 + uMid * 0.12) * (0.10 + 1.1 * li * li) * (0.35 + 1.9 * sa * sa);
		col += pal(0.35 + sm * 0.01) * edge * (0.35 + 1.3 * uKick + uBuild);
		float w = sm * 0.045 - uKickT * 4.0; col += pal(0.15 + sm * 0.02) * exp(-w * w * 3.0) * uRun * 1.2;   // the kick runs in from outside
		col += pal(0.6) * smoothstep(0.80, 0.97, tri(sm * 0.5)) * uSnare * 0.6;                              // the snare draws the level lines
		col += step(0.988, h21(floor(gl_FragCoord.xy / 3.0) + uHatN * 7.0)) * exp(-de * 14.0) * uHat * 2.5;
	}
	return col;
}
)GLSL";

constexpr const char* kJulia = R"GLSL(
vec3 scene() {
	vec2 p = P() * (2.4 - 1.6 * uZoom);
	p += uWarp * 0.15 * vec2(sin(p.y * 3.0 + uTime), cos(p.x * 3.0 - uTime));
	vec2 z = p, d = vec2(1.0, 0.0); float it = 0.0, m2 = 0.0, maxIt = min(30.0 + uDetail * 140.0, uMaxIt), trap = 1e9, cr = 1e9, st = 0.0, sl = 0.0;
	for (int i = 0; i < 180; i++) {
		if (it >= maxIt) break;
		d = 2.0 * vec2(z.x * d.x - z.y * d.y, z.x * d.y + z.y * d.x);
		z = vec2(z.x * z.x - z.y * z.y, 2.0 * z.x * z.y) + uC;
		m2 = dot(z, z); trap = min(trap, m2); cr = min(cr, min(abs(z.x), abs(z.y))); sl = 0.5 + 0.5 * sin(3.0 * atan(z.y, z.x) - uTime * 0.4); st += sl;
		if (m2 > 256.0) break;
		it += 1.0;
	}
	vec3 col; float stalk = exp(-cr * 38.0);
	if (it >= maxIt) col = pal(0.5 + sqrt(trap) * 1.2 + uTime * 0.03) * (0.12 + 0.6 * uBass) * (0.4 + trap * 2.0);
	else {
		float sm = it - log2(max(1.0, log2(m2))) + 3.0;
		vec2 u = vec2(z.x * d.x + z.y * d.y, z.y * d.x - z.x * d.y); u /= length(u) + 1e-20;
		float li = clamp((dot(u, vec2(0.6, 0.8)) + 1.2) / 2.2, 0.0, 1.0);
		float de = 0.5 * log(m2) * sqrt(m2 / max(dot(d, d), 1e-30));
		float sa = st / max(it + 1.0, 1.0);
		col = pal(sqrt(sm) * 0.30 + sa * 0.5 + uTime * 0.05) * (0.05 + 0.95 * li * li) * (0.2 + 1.5 * sa * sa) * smoothstep(0.0, 7.0, sm);
		col += pal(0.3 + sm * 0.02) * exp(-de * 110.0) * (0.12 + 1.0 * uKick);
	}
	col += pal(sqrt(trap) + 0.15 + uTime * 0.03) * stalk * (0.10 + 0.5 * uMid + 1.2 * uSnare);   // the stalks: medium and snare
	col += pal(0.7) * exp(-abs(sqrt(trap) - uKickT * 1.6) * 22.0) * uRun;
	col += step(0.99, h21(floor(gl_FragCoord.xy / 3.0) + uHatN * 7.0)) * stalk * uHat * 5.0;
	return col;
}
)GLSL";

constexpr const char* kTunnel = R"GLSL(
float relief(vec2 q) {
	if (uVariant < 0.5) return 0.75 * smoothstep(0.35, 0.62, tri(q.y * 0.5)) + 0.25 * smoothstep(0.86, 0.96, tri(q.x + 0.5));
	if (uVariant < 1.5) { vec2 g = floor(q), f = abs(fract(q) - 0.5); return mod(g.x + g.y, 2.0) * smoothstep(0.5, 0.40, max(f.x, f.y)); }
	if (uVariant < 2.5) { vec2 f = fract(q) - 0.5; return sqrt(max(0.0, 0.17 - dot(f, f))) * 2.4; }
	return 0.5 + 0.5 * sin(q.y * 4.0 + sin(q.x * PI * 0.5 + uTime * 0.6) * (1.0 + 4.0 * uWarp));
}
vec3 scene() {
	vec2 p = P();
	p -= uWarp * 0.22 * vec2(sin(uTime * 0.5), cos(uTime * 0.37)) * (1.0 - smoothstep(0.0, 0.9, length(p)));
	p *= 1.0 + uWarp * 0.12 * sin(uTime * 0.7 + length(p) * 6.0);
	float r = length(p) + 0.001, a = atan(p.y, p.x) / (2.0 * PI);
	float z = (0.25 + 0.5 * uZoom) / r, dep = z + uTravel * 1.2, n = 8.0 + 8.0 * floor(uDetail * 2.99);
	vec2 q = vec2(a * n + 0.7 * sin(dep * 0.35) + uTime * 0.12, dep * 2.4), e = vec2(0.03, 0.0);
	float h = relief(q), hx = relief(q + e.xy) - h, hy = relief(q + e.yx) - h;
	vec3 nor = normalize(vec3(-hx * 7.0, -hy * 7.0, 1.0)), li = normalize(vec3(0.35 * sin(uTime * 0.4), 0.85, 0.5));
	float dif = max(dot(nor, li), 0.0), sp = pow(max(dot(nor, normalize(li + vec3(0.0, 0.0, 1.0))), 0.0), 28.0);
	vec2 id = floor(q); id.x = mod(id.x, n); float sector = id.x / n, band = spec(abs(sector * 2.0 - 1.0));
	float fog = exp(-z * 0.30);
	vec3 base = pal(dep * 0.05 + h * 0.18 + uMid * 0.12);
	vec3 col = base * (0.10 + 0.95 * dif) * (0.45 + 0.55 * h) + vec3(0.7) * sp * 0.5;
	col += pal(dep * 0.05 + 0.45) * h * band * band * step(0.55, h21(id + 0.5)) * 1.6;       // panels lit by the spectrum
	float zk = 9.0 * exp(-uKickT * 6.0), ring = exp(-abs(z - zk) * 3.0 / (0.35 + 0.30 * zk)) * uRun;  // the kick: a ring of light from the bottom
	col += pal(0.6 + sector) * mod(id.x, 2.0) * uSnare * h * 0.9;                             // the snare: one sector in two
	col += step(0.93, h21(id + uHatN * 3.1)) * uHat * h * 1.8;                               // the hats: studs
	col *= fog; col += (base * 2.4 + 0.10) * (0.35 + h) * ring;
	col += pal(0.1 + uTime * 0.02) * (0.10 + 0.6 * uKick + 2.2 * uBuild) * exp(-r * (9.0 - 5.0 * uBuild));
	return col;
}
)GLSL";

constexpr const char* kPlasma = R"GLSL(
float ph;
float plas(vec2 p) {
	float t = uTime; vec2 w = vec2(fbm(p * 1.1 + t * 0.12), fbm(p * 1.1 + 7.0 - t * 0.10)) - 0.5, q = p + w * uWarp * 4.0;
	float v = sin(q.x * 2.0 + t) + sin(q.y * 2.3 - t * 1.3) + sin((q.x + q.y) * 1.7 + t * 0.7) + sin(length(q) * 3.0 - t * 2.0);
	v += 0.7 * sin(q.x * 5.0 + v * 1.5 + uBass * 2.0) * uWarp;
	float r = length(p), k = r - uKickT * 3.0; v += 1.6 * uRun * sin(k * 7.0) * exp(-k * k * 1.2);   // the kick: a drop in the liquid
	if (uVariant > 0.5 && uVariant < 1.5) v += 1.3 * sin(length(p - vec2(sin(t * 0.3), cos(t * 0.4)) * 2.0) * 5.0);
	if (uVariant > 1.5 && uVariant < 2.5) v = 2.6 - 1.6 * abs(v);
	if (uVariant > 2.5) { float s = v * 2.0; v = (floor(s) + smoothstep(0.35, 0.65, fract(s))) * 0.5; }
	return v;
}
vec3 scene() {
	vec2 p = P() * (1.0 + 4.0 * (1.0 - uZoom)), e = vec2(0.02, 0.0);
	float v = plas(p), x = plas(p + e.xy) - v, y = plas(p + e.yx) - v;
	vec3 n = normalize(vec3(-x, -y, 0.055)), l = normalize(vec3(cos(uTime * 0.3), sin(uTime * 0.3), 0.9));
	float dif = max(dot(n, l), 0.0), sp = pow(max(dot(n, normalize(l + vec3(0.0, 0.0, 1.0))), 0.0), 34.0), rim = 1.0 - n.z;
	vec3 col = pal(v * 0.11 + uMid * 0.2 + uTime * 0.02) * (0.05 + 0.75 * dif * dif) * (0.5 + 0.4 * uDetail + 0.4 * uBass);
	col += pal(v * 0.11 + 0.4) * rim * rim * 0.7;                                             // an oily sheen on the slopes
	col += (0.35 + 0.65 * pal(0.1)) * sp * (0.7 + 1.5 * uHat);
	col += pal(0.65 + v * 0.05) * smoothstep(0.80, 0.98, tri(v * 0.8 + uTime * 0.2)) * (0.10 + 1.4 * uSnare);
	return col;
}
)GLSL";

constexpr const char* kSpectre = R"GLSL(
vec3 scene() {
	vec2 p = screen(); vec3 col = vec3(0.0);
	if (uVariant < 0.5 || uVariant > 2.5) {
		vec2 k = kal(p, uSym);
		float r = length(k), u = abs(atan(k.x, -k.y)) / PI, r0 = 0.15 + 0.10 * uZoom + 0.05 * uBass;
		float cells = 48.0, cu = (floor(u * cells) + 0.5) / cells, s = spec(uVariant > 2.5 ? cu : u);
		float top = r0 + s * s * 0.42 + s * 0.05, in1 = step(r0, r) * smoothstep(0.004, 0.0, r - top);
		float bar = uVariant > 2.5 ? in1 * smoothstep(0.10, 0.22, tri(u * cells + 0.5) ) * step(0.35, fract((r - r0) * 55.0)) : in1;
		float t = clamp((r - r0) / max(top - r0, 0.001), 0.0, 1.0);
		col = pal(u * 0.6 + t * 0.35 + uTime * 0.03) * bar * (0.15 + 1.1 * t * t + 0.4 * s);
		col += pal(u * 0.6 + 0.35) * exp(-abs(r - top) * 160.0) * (0.4 + 2.0 * s);                 // the crest
		if (r > top) for (int i = 1; i < 5; i++) {                                             // what was heard leaves outward
			float a = float(i) * 0.13, o = r0 + a * 1.1 + 0.20 * hist(u, a);
			col += pal(u * 0.6 + a + uTime * 0.03) * exp(-abs(r - o) * 230.0) * (0.75 - a) * (0.35 + 2.4 * hist(u, a));
		}
		float core = smoothstep(r0, r0 - 0.03, r), w = wave(clamp(u, 0.0, 1.0));
		col += pal(0.05 + r * 1.5 - uTime * 0.1) * core * (0.10 + 1.0 * uKick) * (0.5 + 0.5 * sin(r * 90.0 - uTime * 6.0));
		col += pal(0.3) * exp(-abs(r - r0 + 0.018 - 0.05 * w) * 260.0) * (0.7 + 1.5 * uSnare);
		col += pal(0.5) * step(0.985, h21(vec2(floor(u * 180.0), floor(r * 90.0) + uHatN))) * uHat * 2.0 * smoothstep(0.7, 0.2, r);
	}
	else if (uVariant < 1.5) {  // a wall of lamps over still water
		vec2 q = p / vec2(uRes.x / uRes.y, 1.0) + 0.5; float u = abs(q.x * 2.0 - 1.0), y = q.y - 0.30, water = step(y, 0.0);
		if (y < 0.0) { y = -y * 1.35; q.x += 0.006 * sin(y * 90.0 + uTime * 4.0) * (1.0 + 3.0 * uBass); u = abs(q.x * 2.0 - 1.0); }
		float cu = floor(u * 32.0) / 32.0, s = spec(cu), top = s * 0.62;
		vec2 f = vec2(fract(u * 32.0), fract(y * 42.0)); float lamp = smoothstep(0.08, 0.2, f.x) * smoothstep(0.92, 0.8, f.x) * smoothstep(0.1, 0.25, f.y) * smoothstep(0.95, 0.8, f.y);
		float on = step(floor(y * 42.0) / 42.0, top), pk = 0.0;
		for (int i = 1; i < 6; i++) pk = max(pk, hist(cu, float(i) * 0.05) * (1.0 - float(i) * 0.12));
		float cap = step(abs(floor(y * 42.0) - floor(pk * 0.62 * 42.0)), 0.5);
		col = pal(u * 0.4 + y * 0.7 + uTime * 0.02) * lamp * (on * (0.35 + 1.4 * y + 0.5 * uKick) + 0.018 + cap * (0.8 + uHat * 2.0));
		col += pal(0.2 + u * 0.3) * exp(-abs(y) * 26.0) * (0.12 + 0.8 * uKick) + pal(0.6) * exp(-y * 3.0) * 0.5 * uSnare * (1.0 - water);
		col *= mix(1.0, 0.45 * exp(-y * 3.5), water);
	}
	else {  // the last seconds as rings
		vec2 k = kal(p, max(uSym, 1.0)); float r = length(k) * (1.5 - uZoom * 0.8), u = abs(atan(k.x, -k.y)) / PI, s = hist(u, r * 1.1), s2 = hist(u + 0.012, r * 1.1), s3 = hist(u, r * 1.1 + 0.012);
		float li = clamp(0.6 + (s - s2) * 4.0 + (s - s3) * 5.0, 0.0, 2.0);
		col = pal(s * 0.7 + u * 0.3 + uTime * 0.03) * s * s * 1.9 * li * smoothstep(1.0, 0.5, r);
		col += pal(0.1) * exp(-r * 14.0) * (0.3 + 2.0 * uKick) + pal(0.6) * uSnare * 0.6 * smoothstep(0.9, 1.0, tri(r * 6.0)) * s;
		col += step(0.99, h21(floor(gl_FragCoord.xy / 3.0) + uHatN)) * s * uHat * 3.0;
	}
	return col;
}
)GLSL";

/// Behind MYCELIUM: the soil, seen from the side, lit where the roots glow.
constexpr const char* kSoil = R"GLSL(
vec3 scene() {
	vec2 p = screen(); float n = fbm(p * 3.0 + 5.0), g = fbm(p * 17.0), y = p.y;
	vec3 col = pal(0.55 + n * 0.25) * (0.03 + 0.10 * n * n) * (0.5 + g);
	vec2 c = floor(p * 7.0), f = fract(p * 7.0) - 0.5; float st = h21(c + 3.0);
	float s = length(f + (h22(c) - 0.5) * 0.5) - 0.10 - 0.14 * st; col *= 1.0 - 0.6 * step(0.6, st) * smoothstep(0.02, -0.02, s);
	col += pal(0.3) * step(0.6, st) * exp(-abs(s) * 60.0) * 0.05;
	col += pal(0.15 + n) * n * n * 0.35 * uBass + pal(0.4) * exp(-abs(length(p) - uSnareT * 1.6) * 14.0) * uSnare * 0.35 * n;
	return col;
}
)GLSL";

/// Behind LUCIOLES: a clearing at night.
constexpr const char* kClearing = R"GLSL(
float trunk(vec2 p, float k, float sc) {
	float x = p.x * sc + k * 13.7, id = floor(x), f = x - id - 0.5, r = h11(id + k * 7.0);
	if (r < 0.30) return 0.0;
	float lean = (h11(id + 3.3 + k) - 0.5) * 0.35, w = 0.05 + 0.10 * h11(id + 9.1), bark = 0.018 * (n2(vec2(p.y * 14.0, id)) - 0.5);
	f += lean * p.y + (r - 0.5) * 0.3 + bark * sc * 0.4;
	float br = p.y - (0.12 + 0.2 * r), b = step(0.0, br) * smoothstep(0.012 * sc, 0.0, abs(abs(f) - br * (0.5 + r) * sc * 0.4)) * step(br, 0.22);
	return max(smoothstep(w + 0.02, w - 0.01, abs(f) + p.y * 0.05), b);
}
vec3 scene() {
	vec2 p = screen(); float mx = uTime * 0.012, build = uBuild;
	vec3 sky = pal(0.55 + p.y * 0.15) * (0.10 + 0.20 * smoothstep(-0.5, 0.5, p.y));
	// 1 the moon, 2 a large one that rises, 3 the lights of the north, 4 a crescent over a thin wood
	float big = step(0.5, uVariant) * step(uVariant, 1.5), north = step(1.5, uVariant) * step(uVariant, 2.5), thin = step(2.5, uVariant), R = 0.082 + 0.12 * big;
	vec2 m = p - (big > 0.5 ? vec2(-0.30, -0.02 + 0.03 * sin(uTime * 0.05)) : vec2(0.42 - 0.66 * thin, 0.24)); float d = length(m), disk = smoothstep(R + 0.003, R - 0.004, d) * mix(1.0, smoothstep(R - 0.012, R + 0.002, length(m - vec2(0.035, 0.014))), thin);
	sky += (1.0 - north) * mix(0.6 + 0.4 * pal(0.2), 0.30 + 0.75 * pal(0.12), big) * (disk * (0.35 + 0.35 * fbm(m * 18.0)) + 0.07 * exp(-max(d - R, 0.0) * 5.0) * (1.0 + 2.0 * uKick + 3.0 * build));
	float cu = p.x * 2.2 + 0.7 * fbm(vec2(p.x * 1.7, uTime * 0.12)) + uTime * 0.05, hb = p.y - 0.02 - 0.10 * sin(cu * 2.0) - 0.05 * sin(cu * 5.1 + uTime * 0.2);
	sky += north * pal(0.30 + 0.9 * max(hb, 0.0) + 0.1 * sin(cu)) * smoothstep(-0.01, 0.03, hb) * exp(-max(hb, 0.0) * 5.5) * (0.35 + 0.65 * n2(vec2(cu * 14.0, uTime * 0.4))) * (0.45 + 0.8 * uMid + 0.7 * uKick + build);
	sky += step(0.9965, h21(floor(gl_FragCoord.xy / 2.5))) * (0.15 + 0.5 * uHat) * smoothstep(0.0, 0.4, p.y);
	vec3 col = sky; float fogn = fbm(vec2(p.x * 1.6 + uTime * 0.05, p.y * 3.0));
	for (int i = 0; i < 4; i++) {
		float k = float(i), s = (5.5 - k * 1.25) * (1.0 + 0.9 * thin), t = trunk(vec2(p.x + mx * (0.4 + k), p.y), k + 1.0, s);
		vec3 far = pal(0.5 + 0.05 * k) * (0.10 - 0.024 * k) * (1.0 + 1.6 * uBass * (1.0 - 0.2 * k));
		col = mix(col, far * (0.6 + 0.6 * fogn), t);
		float gy = -0.22 - 0.075 * k + 0.045 * n2(vec2(p.x * (3.0 + k) + k * 9.0, 1.0)) ;
		float gr = smoothstep(0.01, -0.01, p.y - gy - 0.03 * n2(vec2(p.x * 90.0 + k * 31.0, k)) * (1.0 + 0.4 * k));
		col = mix(col, far * 0.7, gr);
		float fog = exp(-abs(p.y - gy) * 9.0) * (0.35 + fogn);
		col += pal(0.42 + 0.03 * k) * fog * 0.10 * (1.0 + 1.5 * uMid);
	}
	float w = length((p - vec2(0.0, -0.42)) * vec2(0.6, 2.2)) - uKickT * 1.5;                    // the kick: a glow runs over the grass
	col += pal(0.25) * exp(-w * w * 26.0) * uKick * 0.35 * smoothstep(-0.12, -0.3, p.y);
	return col;
}
)GLSL";

/// Behind FOUGERE: the undergrowth, its rays of light.
constexpr const char* kUnder = R"GLSL(
vec3 scene() {
	vec2 p = screen(); float n = fbm(p * 1.7 + vec2(uTime * 0.03, 0.0));
	vec2 s = p - vec2(-0.35, 0.75); float a = atan(s.x, -s.y), rays = pow(fbm(vec2(a * 7.0 + uTime * 0.03, uTime * 0.05)), 2.0) * exp(-length(s) * 1.1);
	vec3 col = pal(0.5 + 0.2 * n) * (0.012 + 0.05 * n * n) + pal(0.22) * rays * (0.22 + 0.55 * uMid + 0.7 * uBuild);
	col += pal(0.3) * 0.10 * exp(-length(p - vec2(0.0, -0.25)) * 3.0) * (0.4 + uBass);
	for (int i = 0; i < 3; i++) {  // pollen
		float k = float(i); vec2 q = p * (5.0 + 3.0 * k) + vec2(sin(uTime * 0.2 + k), -uTime * (0.10 + 0.05 * k)), c = floor(q), f = fract(q) - 0.5 - (h22(c + k * 17.0) - 0.5) * 0.7;
		col += pal(0.15) * exp(-dot(f, f) * 260.0) * step(0.6, h21(c + 5.0 + k)) * (0.10 + 0.6 * rays * 4.0 + 1.2 * uHat * step(0.6, h21(c + uHatN)));
	}
	return col;
}
)GLSL";

constexpr const char* kNight = R"GLSL(
vec3 scene() {  // behind the points and the beam: nearly nothing
	vec2 p = screen(); float n = fbm(p * 2.0 + uTime * 0.03);
	return pal(0.55 + 0.3 * n) * n * n * (0.035 + 0.10 * uBass) + pal(0.1) * exp(-dot(p, p) * 5.0) * (0.015 + 0.12 * uKick + 0.2 * uBuild);
}
)GLSL";

// --- the second row: volumes, liquids, the sky -------------------------------------------------------
/// BULBE. 1 the bulb of D. White and P. Nylander (distances: J. Hart's bound), 2 a folded cube, 3 inside an
/// Apollonian packing (after I. Quilez's articles), 4 a sponge crossed.
constexpr const char* kBulbe = R"GLSL(
// A grain of light on a surface at `q`: about one cell in `rare`, another at each hat.
float spark(vec3 q, float n, float rare) { vec3 c = floor(q * n), f = fract(q * n) - 0.5; return step(1.0 - rare, h31(c + uHatN * 1.7)) * exp(-dot(f, f) * 34.0); }
vec4 orb;
float map(vec3 p) {
	orb = vec4(1e9);
	if (uVariant < 0.5) {
		vec3 z = p; float dr = 1.0, r = length(z), pw = 7.0 + 1.6 * sin(uTime * 0.13) + 1.2 * uMid + 0.5 * uKick;
		if (r > 1.6) return r - 1.3;
		for (int i = 0; i < 6; i++) {
			r = length(z); if (r > 2.0) break;
			orb = min(orb, vec4(abs(z), r));
			float th = acos(clamp(z.z / r, -1.0, 1.0)) * pw + uTime * 0.2, ph = atan(z.y, z.x) * pw, zr = pow(r, pw);
			dr = pow(r, pw - 1.0) * pw * dr + 1.0;
			z = zr * vec3(sin(th) * cos(ph), sin(ph) * sin(th), cos(th)) + p;
		}
		return 0.5 * log(max(r, 1e-4)) * r / dr;
	}
	if (uVariant < 1.5) {
		vec3 z = p; float s = 1.0; float an = 0.45 + 0.25 * sin(uTime * 0.11) + 0.25 * uWarp + 0.08 * uKick;
		for (int i = 0; i < 6; i++) {
			z = abs(z); if (z.x < z.y) z.xy = z.yx; if (z.x < z.z) z.xz = z.zx; if (z.y < z.z) z.yz = z.zy;
			z.xy = rot2(z.xy, an * 0.35); z.yz = rot2(z.yz, an * 0.3);
			orb = min(orb, vec4(abs(z), length(z)));
			z = z * 2.05 - vec3(1.25, 0.95 + 0.1 * uBass, 0.62); s *= 2.05;
		}
		return (length(max(abs(z) - vec3(0.85, 0.55, 0.30), 0.0)) - 0.04) / s;
	}
	if (uVariant < 2.5) {
		float s = 1.0, k = 1.12 + 0.12 * sin(uTime * 0.15) + 0.05 * uBass;
		for (int i = 0; i < 8; i++) {
			p = -1.0 + 2.0 * fract(0.5 * p + 0.5);
			float r2 = dot(p, p); orb = min(orb, vec4(abs(p), r2));
			float q = k / r2; p *= q; s *= q;
		}
		return 0.25 * abs(p.y) / s;
	}
	vec3 q = p; q.xy = rot2(q.xy, q.z * 0.12 * (0.3 + uWarp)); float d = -1.0, s = 0.5;
	for (int i = 0; i < 4; i++) {
		vec3 a = mod(q * s, 2.0) - 1.0; s *= 3.0; vec3 r = abs(1.0 - 3.0 * abs(a));
		float c = (min(max(r.x, r.y), min(max(r.y, r.z), max(r.z, r.x))) - 1.0 - 0.10 * uBass) / s;
		orb = min(orb, vec4(r, c * s)); d = max(d, c);
	}
	return max(d, 0.42 - length(q.xy));
}
vec3 scene() {
	vec2 p = P(); vec3 ro, rd; float inside = step(1.5, uVariant);
	if (inside < 0.5) {
		float a = uTime * 0.25, el = 0.5 * sin(uTime * 0.17), di = 3.1 - 1.5 * uZoom;
		ro = di * vec3(cos(a) * cos(el), sin(el), sin(a) * cos(el));
		vec3 f = normalize(-ro), r = normalize(cross(f, vec3(0.0, 1.0, 0.0))), u = cross(r, f); rd = normalize(p.x * r + p.y * u + 1.35 * f);
	}
	else {
		ro = uVariant < 2.5 ? vec3(0.35 * sin(uTime * 0.11), 0.25, uTravel * 0.22) : vec3(0.0, 0.0, uTravel * 0.6);
		rd = normalize(vec3(p, 1.15 - 0.5 * uZoom)); rd.xy = rot2(rd.xy, uTime * 0.07); rd.xz = rot2(rd.xz, 0.45 * sin(uTime * 0.09) * (0.3 + uWarp));
	}
	float t = 0.02, d = 0.0, glow = 0.0, far = inside > 0.5 ? 9.0 : 5.5, n = 0.0;
	for (int i = 0; i < 110; i++) {
		if (float(i) >= uSteps * 1.2) break;
		d = map(ro + rd * t); glow += exp(-d * 26.0);
		if (d < 0.0009 * (1.0 + t) || t > far) break;
		t += d * 0.92; n += 1.0;
	}
	vec3 col = pal(0.6 + 0.3 * p.y) * 0.03;
	if (t < far) {
		vec3 q = ro + rd * t, e = vec3(0.0015 * (1.0 + t), 0.0, 0.0), nn; map(q); vec4 o = orb;
		nn = normalize(vec3(map(q + e.xyy) - map(q - e.xyy), map(q + e.yxy) - map(q - e.yxy), map(q + e.yyx) - map(q - e.yyx)));
		vec3 l = normalize(vec3(0.6, 0.8, -0.4)); float ao = clamp(1.0 - n / (uSteps * 1.05), 0.0, 1.0); ao *= ao;
		float dif = max(dot(nn, l), 0.0), back = max(dot(nn, -l), 0.0), fre = pow(1.0 + dot(rd, nn), 3.0), h = o.x * 0.5 + o.w * 0.45 + uTime * 0.03;
		col = pal(h) * (0.22 + 1.5 * dif + 0.35 * back) * (0.25 + ao) + pal(h + 0.35) * fre * 0.9 * ao;
		col += pow(max(dot(reflect(rd, nn), l), 0.0), 24.0) * 0.45 * ao;
		col += pal(0.12 + o.y) * exp(-o.z * (9.0 - 3.0 * uMid)) * (0.15 + 1.6 * uSnare);                           // the snare: the veins
		float w = (inside > 0.5 ? t * 0.5 : length(q)) - uKickT * 2.6; col += pal(h + 0.2) * exp(-w * w * 30.0) * uRun * 2.0;  // the kick: a shell of light
		col += spark(q, inside > 0.5 ? 24.0 / (1.0 + t) : 46.0, 0.06) * uHat * 2.6 * ao;
		col *= uVariant < 0.5 ? 1.0 : uVariant < 1.5 ? 1.7 : uVariant < 2.5 ? 0.30 : 1.25;
		col *= exp(-t * (inside > 0.5 ? 0.30 : 0.06));
	}
	col += pal(0.25 + uTime * 0.02) * glow * (0.008 + 0.03 * uBass + 0.03 * uBuild);
	return col;
}
)GLSL";

/// GROTTE. 1 rock, 2 crystals, 3 ice and stalactites, 4 a living throat.
constexpr const char* kGrotte = R"GLSL(
// A grain of light on a surface at `q`: about one cell in `rare`, another at each hat.
float spark(vec3 q, float n, float rare) { vec3 c = floor(q * n), f = fract(q * n) - 0.5; return step(1.0 - rare, h31(c + uHatN * 1.7)) * exp(-dot(f, f) * 34.0); }
vec2 path(float z) { return vec2(0.55 * sin(z * 0.37) + 0.3 * sin(z * 0.71), 0.35 * cos(z * 0.29)) * (0.4 + 1.2 * uWarp); }
float gem;
float map(vec3 p) {
	vec2 c = p.xy - path(p.z); float r = 0.95 - 0.10 * uBass - 0.06 * uKick * exp(-abs(p.z - uTravel - 6.0 + uKickT * 14.0)), d, n;
	gem = 0.0;
	if (uVariant > 2.5) {  // rings of flesh
		float a = atan(c.y, c.x); n = 0.16 * sin(p.z * 5.5 + 0.8 * sin(a * 3.0 + p.z)) + 0.05 * sin(a * 9.0 + p.z * 2.0);
		d = r - length(c) + n * 0.6; return d * 0.55;
	}
	n = n3(p * 1.5) * 0.62 + n3(p * 3.4) * 0.28 + 0.10 * n3(p * 8.0) * (0.5 + uDetail);
	d = r + 0.12 - length(c * vec2(0.85, 1.0)) - (n - 0.35) * 0.95;
	if (uVariant > 1.5) {  // stalactites
		vec2 g = p.xz * 2.2, i = floor(g), f = fract(g) - 0.5; float h = h21(i), l = 0.75 * h * h, y = path(p.z).y + 0.85 - p.y;
		d = min(d, max(length(f) / 2.2 - 0.12 * (1.0 - y / (l + 0.02)), y - l) * 0.7);
	}
	else if (uVariant > 0.5) {  // crystals
		vec3 g = p * 1.25, i = floor(g), f = fract(g) - 0.5; float h = h31(i);
		if (h > 0.55) {
			f.xy = rot2(f.xy, h * 40.0); f.yz = rot2(f.yz, h * 23.0); vec3 q = abs(f);
			float k = max(max(q.x * 0.866 + q.y * 0.5, q.y) - 0.075, q.z * 0.7 + max(q.x, q.y) - 0.34) / 1.25 * 0.75;
			if (k < d) { d = k; gem = h; }
		}
	}
	return d * 0.62;
}
vec3 scene() {
	vec2 p = P(); float z0 = uTravel * 1.15; vec3 ro = vec3(path(z0), z0), ta = vec3(path(z0 + 1.6), z0 + 1.6);
	vec3 f = normalize(ta - ro), r = normalize(cross(vec3(0.0, 1.0, 0.0), f)), u = cross(f, r), rd = normalize(p.x * r + p.y * u + (1.05 - 0.45 * uZoom) * f);
	float t = 0.05, d = 0.0, n = 0.0, gl = 0.0;
	for (int i = 0; i < 90; i++) {
		if (float(i) >= uSteps) break;
		d = map(ro + rd * t); if (gem > 0.0) gl += exp(-d * 30.0) * 0.05;
		if (d < 0.0016 * (1.0 + t) || t > 11.0) break;
		t += d; n += 1.0;
	}
	vec3 q = ro + rd * t; float fog = exp(-t * 0.26); vec3 deep = pal(0.55 + uTime * 0.01) * (0.05 + 0.10 * uBass), col = deep;
	if (t < 11.0) {
		map(q); float g = gem; vec2 e = vec2(0.012 + 0.004 * t, 0.0);
		vec3 nn = normalize(vec3(map(q + e.xyy) - map(q - e.xyy), map(q + e.yxy) - map(q - e.yxy), map(q + e.yyx) - map(q - e.yyx)));
		vec3 lp = ro + f * (1.4 + 0.5 * sin(uTime)) + u * 0.25, l = lp - q; float ld = length(l); l /= ld;
		float dif = max(dot(nn, l), 0.0) / (1.5 + 0.45 * ld * ld), ao = clamp(1.0 - n / (uSteps * 1.1), 0.1, 1.0), fre = pow(clamp(1.0 + dot(rd, nn), 0.0, 1.0), 2.5);
		float h = n3(q * 0.8) * 0.9 + q.z * 0.03; vec3 alb = (pal(h) * 0.85 + 0.03) * (0.35 + 0.9 * n3(q * 6.0));
		col = alb * (dif * 1.5 + 0.06 * ao) + pal(h + 0.4) * fre * 0.22 * ao;
		col += pow(max(dot(reflect(-l, nn), -rd), 0.0), 30.0) * (uVariant > 1.5 ? 0.8 : 0.3) / (0.4 + ld);
		if (uVariant > 1.5 && uVariant < 2.5) col += pal(0.5) * 0.10 * (1.0 + 2.0 * uMid);
		if (g > 0.0) col += pal(g * 3.0) * (0.25 + 1.4 * spec(fract(g * 7.0)) + 0.8 * fre);                 // each crystal hears a band
		float vein = smoothstep(0.06, 0.0, abs(n3(q * 2.1 + 9.0) - 0.5)); col += pal(0.45 + h) * vein * (0.04 + 0.25 * uMid + 1.1 * uSnare) * smoothstep(0.2, 1.2, t);
		float w = q.z - z0 - 9.0 + uKickT * 16.0; col += pal(0.12 + h) * exp(-w * w * 1.4) * uRun * 1.3;         // the kick comes from the depth
		col += spark(q, 17.0, 0.07) * uHat * 3.0 * ao;
		col = mix(deep, col * 1.3, fog);
	}
	col += pal(0.25) * gl * (0.6 + 2.0 * uMid) + pal(0.1) * (0.05 + 1.0 * uBuild) * exp(-dot(p, p) * 9.0);
	return col;
}
)GLSL";

/// CHAMPIS. 1 a field, 2 giants, 3 a ceiling and a floor, 4 seen from above.
constexpr const char* kChampis = R"GLSL(
float cellH, part; vec2 cid;
float ground(vec2 p) { return 0.16 * n2(p * 0.9) + 0.05 * n2(p * 3.1); }
float shroom(vec3 p, vec2 id, float g) {
	float h = h21(id + 7.0), big = uVariant > 0.5 && uVariant < 1.5 ? 1.75 : 1.0, s = spec(h);
	if (h21(id) > (big > 1.5 ? 0.62 : 0.80)) return 1e3;
	vec2 o = (h22(id) - 0.5) * 0.42; float H = (0.28 + 0.62 * h * h) * big + 0.12 * s, R = (0.15 + 0.13 * h21(id + 1.7)) * big * (1.0 + 0.10 * uKick);
	p.xz -= o; p.y -= g; float k = clamp(p.y / H, 0.0, 1.3); p.xz += 0.10 * vec2(sin(id.x * 3.0 + uTime * 0.8), cos(id.y * 2.0 + uTime * 0.7)) * k * k * (0.5 + uWarp);
	float st = max(length(p.xz) - (0.035 + 0.02 * (1.0 - k) + 0.02 * smoothstep(0.75, 1.0, k)) * big, abs(p.y - H * 0.5) - H * 0.5);
	vec3 c = p - vec3(0.0, H - 0.02 * uKick, 0.0); float a = length(c.xz), dome = length(vec3(c.x, c.y * 1.55, c.z)) - R;
	float cap = max(dome * 0.72, -(c.y + 0.10 * R + 0.16 * R * cos(min(a / R, 1.0) * 3.0)));
	part = cap < st ? (c.y < 0.03 * R + 0.10 * R * (a / R) ? 2.0 : 1.0) : 0.0; cellH = h; cid = id;
	return min(cap, st);
}
float map(vec3 p) {
	float up = 0.0;
	if (uVariant > 1.5 && uVariant < 2.5 && p.y > 1.15) { p.y = 2.3 - p.y; p.x += 0.5; up = 5.0; }
	float g = ground(p.xz + up), d = p.y - g, sc = uVariant > 0.5 && uVariant < 1.5 ? 1.6 : 0.95; vec2 id = floor(p.xz / sc); part = 3.0;
	vec3 q = vec3(p.x - (id.x + 0.5) * sc, p.y, p.z - (id.y + 0.5) * sc); float pt, gc = ground((id + 0.5) * sc + up);
	float m = shroom(q, id + up * 3.0, gc); pt = part;
	m = min(m, 0.30 * sc + 0.02 + min(min(sc * 0.5 - abs(q.x), sc * 0.5 - abs(q.z)), 0.3));
	part = m < d ? pt : 3.0; return min(d * 0.8, m);
}
vec3 scene() {
	vec2 p = P(); float z0 = uTravel * 0.45; vec3 ro, f;
	if (uVariant > 2.5) { ro = vec3(0.5 * sin(uTime * 0.1), 2.9 - 1.2 * uZoom, z0); f = normalize(vec3(0.05, -1.0, 0.55)); }
	else { ro = vec3(0.35 * sin(uTime * 0.13), 0.62 + 0.08 * sin(uTime * 0.21), z0); ro.y += ground(ro.xz) * 0.5; f = normalize(vec3(0.22 * sin(uTime * 0.09), 0.02 - 0.10 * uZoom, 1.0)); }
	vec3 r = normalize(cross(vec3(0.0, 1.0, 0.0), f)), u = cross(f, r), rd = normalize(p.x * r + p.y * u + (0.95 + 0.8 * uZoom) * f);
	float t = 0.08, d = 0.0, n = 0.0;
	for (int i = 0; i < 90; i++) {
		if (float(i) >= uSteps) break;
		d = map(ro + rd * t); if (d < 0.0015 * (1.0 + t) || t > 13.0) break;
		t += d * 0.85; n += 1.0;
	}
	vec3 fogc = pal(0.52 + 0.15 * p.y) * (0.07 + 0.10 * uBass) + pal(0.25) * exp(-abs(p.y - 0.03) * 7.0) * (0.05 + 0.10 * uMid + 0.5 * uBuild), col = fogc;
	if (t < 13.0) {
		vec3 q = ro + rd * t; map(q); float pt = part, h = cellH, s = spec(h); vec2 id = cid, e = vec2(0.004 + 0.002 * t, 0.0);
		vec3 nn = normalize(vec3(map(q + e.xyy) - map(q - e.xyy), map(q + e.yxy) - map(q - e.yxy), map(q + e.yyx) - map(q - e.yyx)));
		vec3 l = normalize(vec3(-0.5, 0.75, 0.35)); float dif = max(dot(nn, l), 0.0), fre = pow(clamp(1.0 + dot(rd, nn), 0.0, 1.0), 3.0), ao = clamp(1.0 - n / (uSteps * 1.15), 0.15, 1.0);
		float wk = length(q.xz - ro.xz) - uKickT * 9.0, puls = exp(-wk * wk * 0.8) * uRun;                         // the kick goes from one to the next
		if (pt > 2.5) col = pal(0.45 + 0.2 * n2(q.xz * 4.0)) * (0.05 + 0.14 * dif + 0.10 * ao) * (0.5 + n2(q.xz * 23.0)) + pal(0.2) * puls * 0.35;
		else if (pt > 1.5) col = pal(h * 0.5 + 0.2) * (0.5 + 2.6 * s * s + 2.2 * puls) * (0.55 + 0.45 * sin(atan(nn.z, nn.x) * 26.0));   // the gills: the light of its band
		else if (pt > 0.5) {
			float sp = smoothstep(0.42, 0.62, n3(q * 13.0 + h * 9.0)); vec3 a = pal(h * 0.5 + uTime * 0.01);
			col = a * (0.10 + 0.75 * dif + 0.15 * ao) + pal(h * 0.5 + 0.45) * sp * (0.12 + 0.35 * dif + 1.8 * uSnare) + a * fre * (0.4 + 1.2 * s) + a * puls * 0.8;
			col += pow(max(dot(reflect(rd, nn), l), 0.0), 30.0) * 0.4;
		}
		else col = (pal(h * 0.5 + 0.1) * 0.4 + 0.12) * (0.12 + 0.5 * dif + 0.8 * s * smoothstep(0.0, 0.8, q.y)) + fre * 0.10;
		col = mix(fogc, col, exp(-t * t * 0.022));
	}
	for (int i = 0; i < 3; i++) {  // the spores rise
		float k = float(i); vec2 q = p * (4.0 + 3.0 * k) + vec2(0.5 * sin(uTime * 0.3 + k * 2.0), -uTime * (0.25 + 0.1 * k)), c = floor(q), g = fract(q) - 0.5 - (h22(c + k * 7.0) - 0.5) * 0.7;
		col += pal(0.15 + 0.2 * k) * exp(-dot(g, g) * 340.0) * step(0.55, h21(c + k)) * (0.25 + 2.0 * uSnare + 1.6 * uHat * step(0.5, h21(c + uHatN)));
	}
	return col;
}
)GLSL";

/// ETOILES. 1 a drift, 2 at full speed, 3 a galaxy, 4 the constellation of the machines.
constexpr const char* kEtoiles = R"GLSL(
float star(vec2 d, float s) { float r = length(d); return s * s / (r * r + s * s * 0.15) * smoothstep(0.45, 0.0, r); }
vec3 scene() {
	vec2 p = P(); vec3 col = vec3(0.0); float t = uTime * 0.05;
	vec2 w = vec2(fbm(p * 1.4 + t), fbm(p * 1.4 - t + 5.0)); float n = fbm(p * 1.8 + 2.2 * w * (0.5 + uWarp) + vec2(0.0, t)), n1 = fbm(p * 5.0 + 3.0 * w - t), dk = smoothstep(0.35, 0.75, fbm(p * 2.6 + w * 3.0 + 9.0));
	float neb = pow(clamp(n * 1.55 - 0.12, 0.0, 1.0), 2.2) * (0.6 + 1.2 * n1);
	if (uVariant > 1.5 && uVariant < 2.5) {  // a galaxy
		vec2 g = rot2(p, uTime * 0.05); g.y *= 1.9; float r = length(g), a = atan(g.y, g.x), arm = 0.5 + 0.5 * cos(2.0 * a - 7.5 * log(r + 0.05) - uTime * 0.25);
		float disk = exp(-r * (2.6 - 1.6 * uZoom)), dust = fbm(rot2(g, 1.6 * log(r + 0.05)) * 9.0);
		neb = disk * (0.20 + 3.4 * pow(arm, 2.5) * (0.25 + 1.3 * dust * dust)); col += pal(0.12) * exp(-r * 14.0) * (1.4 + 2.5 * uKick + 2.0 * uBuild); dk = 0.0;
		float wv = r - uKickT * 1.0; neb += disk * 1.5 * exp(-wv * wv * 90.0) * uRun;
	}
	col += pal(n * 0.9 + 0.15 + uTime * 0.01) * neb * (1.9 + 2.0 * uBass) * (1.0 - 0.6 * dk);
	col += pal(n1 * 0.6 + 0.55) * pow(n1 * 1.5, 3.0) * n * (0.8 + 2.0 * uMid + 1.4 * uSnare);
	float wk = length(p) - uKickT * 1.5; col += (pal(n * 0.9 + 0.35) * (0.10 + 1.6 * neb + 0.9 * n1 * n)) * exp(-wk * wk * 22.0) * uRun;  // the kick lights the gas, from the middle out
	float v = uVariant > 0.5 && uVariant < 1.5 ? 1.0 : 0.0, tr = uTravel * (0.10 + 0.35 * v), ln = 0.02 + v * (0.35 + 0.7 * uKick + 1.2 * uBuild);
	for (int i = 0; i < 7; i++) {  // layers that come toward us
		float k = float(i), z = fract(k / 7.0 - tr), sc = mix(0.8, 14.0, z), fade = smoothstep(0.0, 0.25, z) * smoothstep(1.0, 0.65, z);
		vec2 q = p * sc + k * 17.3, c = floor(q);
		vec2 h = h22(c + k * 31.0), d = q - c - 0.5 - (h - 0.5) * 0.6; float m = h21(c + k * 5.0 + 1.0);
		if (m < 0.35) continue;
		vec2 dir = normalize(p + 1e-4); float al = dot(d, dir); d -= dir * clamp(al, -ln * 0.4 * (1.0 - z) - 0.001, ln * 0.4 * (1.0 - z) + 0.001);
		float tw = 0.65 + 0.35 * sin(uTime * 3.0 + m * 50.0) + 1.3 * uKick + 2.5 * uHat * step(0.75, h21(c + uHatN));
		col += mix(vec3(0.9), pal(m * 2.0), 0.55) * star(d, 0.018 + 0.03 * m * m) * fade * tw * 0.5;
	}
	if (uVariant > 2.5) {  // the machines
		vec2 last = vec2(0.0);
		for (int i = 0; i < 17; i++) {
			float k = float(i), e = uMach[i]; vec2 h = h22(vec2(k * 3.7 + 1.0, 5.0)), s = vec2((k - 8.0) / 8.0 * 0.78, 0.0) + (h - 0.5) * vec2(0.16, 0.72); s = rot2(s, 0.10 * sin(uTime * 0.07));
			if (i > 0) { vec2 a = p - last, b = s - last; float u = clamp(dot(a, b) / dot(b, b), 0.0, 1.0); col += pal(k / 17.0) * exp(-length(a - b * u) * 420.0) * (0.10 + 0.6 * e + 0.8 * uSnare); }
			vec2 d = p - s; col += pal(k / 17.0) * (star(d, 0.010 + 0.020 * e) * (0.5 + 2.0 * e) + exp(-abs(length(d) - 0.03 - 0.05 * e) * 260.0) * e); last = s;
		}
	}
	return col;
}
)GLSL";

/// ENCRE: uSim is the ink. 1 ink in black water, 2 smoke, 3 on paper, 4 the two halves alike.
constexpr const char* kEncre = R"GLSL(
vec3 ink(vec2 q) { return texture2D(uSim, abs(1.0 - mod(q + 1.0, 2.0))).rgb; }
vec3 scene() {
	vec2 a = vec2(uRes.x / uRes.y, 1.0), p = P(); if (uVariant > 2.5) p.x = abs(p.x);
	vec2 q = p * (1.15 - 0.5 * uZoom) / a + 0.5, e = vec2(0.0022, 0.0);
	vec3 c = ink(q); float h = lum(c), x = lum(ink(q + e.xy)) - h, y = lum(ink(q + e.yx * a.x)) - h;
	vec3 n = normalize(vec3(-x, -y, 0.10)); float dif = max(dot(n, normalize(vec3(-0.5, 0.6, 0.7))), 0.0), sp = pow(max(dot(n, normalize(vec3(-0.35, 0.45, 1.2))), 0.0), 60.0);
	if (uVariant > 1.5 && uVariant < 2.5) {  // on paper: the ink takes light away
		float g = 0.92 + 0.05 * fbm(gl_FragCoord.xy * 0.11) + 0.03 * h21(gl_FragCoord.xy);
		vec3 k = max(pal(0.1) + 0.12, 0.15); return vec3(0.93, 0.90, 0.83) * g * exp(-(1.35 - c / (0.25 + max(c.r, max(c.g, c.b)))) * h * (1.6 + 0.8 * uDetail)) * (0.82 + 0.18 * dif) * (1.0 + 0.3 * uKick);
	}
	vec3 col = c * (0.35 + 0.95 * dif) + (0.5 * c + 0.12) * sp * smoothstep(0.05, 0.4, h) * (0.8 + 2.0 * uHat);
	col += pal(0.5) * length(vec2(x, y)) * (0.8 + 4.0 * uSnare);
	return col + pal(0.6) * 0.012;
}
)GLSL";

/// SOUSBOIS. 1 the moon, 2 the dawn, 3 birches, 4 the flooded wood.
constexpr const char* kSousbois = R"GLSL(
float bark, tid;
float soil(vec2 p) { return uVariant > 2.5 ? 0.0 : 0.22 * n2(p * 0.55) + 0.05 * n2(p * 2.3); }
float map(vec3 p) {
	vec2 g = p.xz / 1.7, id = floor(g), f = (fract(g) - 0.5 - (h22(id) - 0.5) * 0.36) * 1.7; float h = h21(id + 4.0);
	f += (h22(id + 8.0) - 0.5) * 0.12 * p.y + 0.05 * sin(p.y * 1.3 + h * 20.0);
	float a = atan(f.y, f.x), w = (0.10 + 0.17 * h * h) * (1.0 + 0.55 * exp(-p.y * 2.6)) + 0.03 * exp(-p.y * 2.0) * sin(a * 5.0 + h * 9.0);
	if (uVariant > 1.5 && uVariant < 2.5) w *= 0.6;
	float d = abs(id.x + 0.5) < 0.6 && h > -1.0 ? 1.7 * 0.5 : length(f) - w;   // the path in the middle
	bark = a; tid = h;
	float s = uVariant > 2.5 ? 1e3 : p.y - soil(p.xz); if (s < d) { tid = -1.0; return s * 0.8; }
	return min(d, 0.62) * 0.9;
}
vec3 scene() {
	vec2 p = P(); float z0 = uTravel * 0.55; vec3 ro = vec3(0.25 * sin(uTime * 0.12), 0.85 + 0.05 * sin(uTravel * 3.0), z0); ro.y += uVariant > 2.5 ? 0.0 : 0.15;
	vec3 f = normalize(vec3(0.16 * sin(uTime * 0.09), 0.10, 1.0)), r = normalize(cross(vec3(0.0, 1.0, 0.0), f)), u = cross(f, r), rd = normalize(p.x * r + p.y * u + (0.85 + 0.7 * uZoom) * f);
	vec3 md = normalize(vec3(0.25, 0.30, 1.0)); float moon = max(dot(rd, md), 0.0), refl = 0.0, wet = 0.0;
	if (uVariant > 2.5 && rd.y < -0.002) {  // water: the ray comes back up
		float tw = -ro.y / rd.y, s0 = 0.05; vec3 q = ro + rd * tw; float k = length(q.xz - ro.xz) - uKickT * 8.0;
		for (int i = 0; i < 48; i++) { float d0 = map(ro + rd * s0); if (d0 < 0.002 * (1.0 + s0) || s0 > min(tw, 22.0)) break; s0 += d0; }
		if (s0 >= min(tw, 22.0)) {  // no trunk before the water
		vec2 nn = (vec2(n2(q.xz * 5.0 + uTime), n2(q.xz * 5.0 - uTime + 9.0)) - 0.5) * 0.05 + 0.10 * uKick * cos(k * 9.0) * exp(-k * k * 0.5) * normalize(q.xz - ro.xz + 1e-3);
		ro = q; rd = normalize(vec3(rd.x + nn.x, -rd.y, rd.z + nn.y)); refl = 1.0; wet = tw; ro.y += 0.01; moon = max(dot(rd, md), 0.0);
		}
	}
	vec3 sky = pal(0.52 + 0.12 * rd.y) * (0.10 + 0.16 * smoothstep(0.5, -0.05, rd.y)) * (uVariant > 0.5 && uVariant < 1.5 ? 2.6 : 1.5);
	vec3 lc = 0.16 + 0.95 * pal(0.18); sky += lc * (smoothstep(0.9986, 0.9990, moon) * 1.6 + pow(moon, 24.0) * (0.35 + 0.5 * uKick + 0.8 * uBuild) + pow(moon, 5.0) * 0.32);
	float t = 0.05, d = 0.0, n = 0.0, vol = 0.0, dith = h21(gl_FragCoord.xy + uTime) * 0.5;
	for (int i = 0; i < 90; i++) {
		if (float(i) >= uSteps) break;
		vec3 q = ro + rd * t; d = map(q); if (d < 0.002 * (1.0 + t) || t > 22.0) break;
		t += d; n += 1.0;
	}
	vec3 col = sky;
	if (t < 22.0) {
		vec3 q = ro + rd * t; map(q); float id = tid, b = bark; vec2 e = vec2(0.01 + 0.002 * t, 0.0);
		vec3 nn = normalize(vec3(map(q + e.xyy) - map(q - e.xyy), map(q + e.yxy) - map(q - e.yxy), map(q + e.yyx) - map(q - e.yyx)));
		float rough = n2(vec2(b * 6.0 + 20.0, q.y * 2.5)) * 0.6 + n2(vec2(b * 16.0 + 50.0, q.y * 9.0)) * 0.4, rim = pow(clamp(1.0 + dot(rd, nn), 0.0, 1.0), 2.0) * (0.4 + moon), dif = max(dot(nn, md), 0.0), ao = smoothstep(0.0, 0.5, q.y) * 0.5 + 0.5;
		if (id < 0.0) col = pal(0.42 + 0.2 * n2(q.xz * 3.0)) * (0.05 + 0.30 * dif) * (0.4 + n2(q.xz * 21.0));
		else {
			vec3 a = uVariant > 1.5 && uVariant < 2.5 ? mix(vec3(1.1), vec3(0.05), smoothstep(0.62, 0.72, n2(vec2(b * 1.5 + 10.0, q.y * 7.0 + id * 40.0)))) : pal(0.38 + 0.1 * id) * (0.35 + rough);
			col = a * (0.05 + 0.75 * dif) * ao * (0.45 + 0.55 * smoothstep(1.0, 7.0, t)) + lc * rim * 0.45 * exp(-t * 0.12) + pal(0.3 + id) * smoothstep(0.55, 0.75, rough) * exp(-q.y * 0.8) * (0.15 + 0.9 * uMid + 1.6 * uSnare);   // the lichen
		}
		float w = q.z - z0 - uKickT * 16.0; col += pal(0.22) * exp(-w * w * 0.25) * uRun * (id < 0.0 ? 0.35 : 0.5);                       // the kick goes away between the trunks
		col = mix(sky, col, exp(-(t + wet) * (t + wet) * 0.0075 - t * 0.02));
	}
	t = max(t, min(wet, 21.9));  // far on the water: the fog before it too
	for (int i = 0; i < 10; i++) {  // the light between the trunks
		float s = (float(i) + dith * 2.0) * 0.95; if (s > t) break;
		vec3 q = ro + rd * s, sh = q + md * 1.2; float open = smoothstep(0.02, 0.35, map(sh)) * smoothstep(0.02, 0.35, map(q + md * 2.6));
		vol += open * exp(-s * 0.10) * (0.35 + 0.9 * n3(q * 0.9 + vec3(0.0, 0.0, uTime * 0.2)));
	}
	vol *= 0.22; vol = vol * vol * 1.7; vol /= 1.0 + 1.3 * vol;
	col += mix(lc, pal(0.42), 0.35) * vol * (0.10 + 1.0 * pow(moon, 5.0)) * (0.95 + 0.50 * uBass + 0.30 * uBuild) + lc * smoothstep(0.9986, 0.9990, moon) * step(22.0, t) * 0.8;
	col = mix(col, col * col * (3.0 - 2.0 * min(col, 1.0)), 0.55);
	for (int i = 0; i < 12; i++) {  // the fireflies: at their place in the wood
		float k = float(i); vec3 o = vec3((h11(k + 1.0) - 0.5) * 5.0 + 0.4 * sin(uTime * 0.5 + k), 0.45 + 1.1 * h11(k + 5.0) + 0.2 * sin(uTime * 0.7 + k * 2.0), z0 + 1.5 + mod(h11(k + 9.0) * 9.0 - uTravel * 0.55, 9.0));
		vec3 v = o - ro; float s = dot(v, rd); if (s < 0.0 || s > t) continue;
		float q = length(v - rd * s); col += (pal(0.12 + 0.03 * k) + 0.05) * (0.0016 / (q * q + 0.0006)) * (0.35 + 1.2 * uMach[i] + 2.2 * uHat * step(0.5, h11(k + uHatN)));
	}
	return col * mix(1.0, 0.72, refl * smoothstep(26.0, 6.0, wet));
}
)GLSL";

// --- the third row: the figures --------------------------------------------------------------------
/// KALEIDO. 1 leaves, 2 a flower that opens, 3 feathers in a spiral, 4 splinters of glass. SYM turns 1-5 into six mirrors and more.
constexpr const char* kKaleido = R"GLSL(
vec2 leaf(vec2 p, float w) {  // x the distance to the edge (negative inside), y the veins
	float y = clamp(p.y, 0.0, 1.0), sh = uVariant < 0.5 ? sin(PI * pow(y, 0.72)) * w : w * 0.62 * (1.0 - y * 0.6) * (0.70 + 0.30 * tri(y * 17.0 - abs(p.x) * 12.0));
	if (uVariant < 0.5) sh *= 0.93 + 0.07 * tri(y * 17.0);
	float d = max(abs(p.x) - sh, max(-p.y, p.y - 1.0)), v = min(abs(p.x) * 1.8, 0.16 * tri(y * 9.0 - abs(p.x) * 5.0 + 0.5));
	return vec2(d, v);
}
vec3 flower(vec2 p, float n) {  // petals one over the other, light at their tip, no vein
	float r = length(p), a = atan(p.y, p.x), sg = 6.2831853 / n; vec3 col = pal(0.62) * 0.05 * exp(-r);
	for (int i = 0; i < 9; i++) {  // the outer ring first
		float k = float(i), z = fract(1.0 - (k + 0.0) / 9.0 + uTravel * 0.05), id = k - 9.0 * floor(1.0 - k / 9.0 + uTravel * 0.05), R = 0.10 + 1.75 * (1.0 - k / 9.0) + 0.19 * (fract(uTravel * 0.45)) + 0.05 * uBass;
		float at = a + k * sg * 0.5 + 0.10 * sin(uTime * 0.3 + k) + 0.10 * uSnare, u = mod(at + sg * 0.5, sg) / sg * 2.0 - 1.0, cell = floor((at + sg * 0.5) / sg);
		float edge = R * pow(max(1.0 - u * u, 0.0), 0.42) * (0.93 + 0.07 * cos(u * 3.0 + uWarp * 6.0 * u * r)), d = r - edge, in1 = smoothstep(0.008, -0.008, d), y = clamp(r / R, 0.0, 1.0);
		float glow = pow(y, 3.0) * (0.55 + 0.45 * sqrt(max(1.0 - u * u, 0.0))) + 0.10; vec3 c = pal(0.10 + 0.075 * k + 0.22 * y + uTime * 0.02) * glow * (0.75 + 0.7 * spec(k / 9.0));
		c *= 0.35 + 0.65 * smoothstep(0.0, 0.10, -d); c += pal(0.35 + 0.075 * k) * exp(-abs(d) * 70.0) * (0.35 + 0.9 * uSnare);
		c += step(0.90, h21(vec2(cell + 20.0 * k, uHatN))) * pow(y, 6.0) * uHat * 1.2; float w = r - uKickT * 2.4; c += pal(0.2 + 0.05 * k) * exp(-w * w * 14.0) * uRun * 0.8 * y;
		col = mix(col * (1.0 - 0.55 * smoothstep(0.12, 0.0, d)), c, in1);
	}
	return col + pal(0.15) * exp(-r * 16.0) * (0.5 + 1.5 * uKick);
}
vec3 glass(vec2 p) {  // a wedge folded five times: splinters, lead between them, light behind
	vec2 q = p * 1.25 + vec2(0.22 * sin(uTravel * 0.21), 0.18 * cos(uTravel * 0.17)); float s = 1.0, lead = 1e3, id = 0.0;
	for (int i = 0; i < 5; i++) {
		float k = float(i); q = rot2(q, 0.55 + 0.35 * sin(uTime * 0.05 + k * 1.7) + 0.15 * uWarp); lead = min(lead, min(abs(q.x), abs(q.y)) / s);
		id += step(0.0, q.x) * exp2(k) + step(0.0, q.y) * exp2(k + 5.0); q = abs(q) - vec2(0.42, 0.27) * (1.0 + 0.10 * uBass); q *= 1.32; s *= 1.32;
	}
	float h = h11(id * 0.37 + 1.0), li = 0.5 + 0.5 * dot(normalize(q + 1e-4), vec2(cos(uTime * 0.4 + h * 6.0), sin(uTime * 0.4 + h * 6.0))), r = length(p);
	vec3 col = pal(h + 0.15 * li + uTime * 0.015) * (0.10 + 0.95 * li * li) * (0.55 + 1.1 * spec(h)) * (0.6 + 0.4 * n2(q * 6.0));
	col += pal(h + 0.3) * step(0.78, h11(id + 3.0 * uSnareN)) * uSnare * 1.1 + step(0.93, h11(id * 1.7 + uHatN)) * uHat * 1.3; float w = r - uKickT * 2.2; col += pal(0.2 + h) * exp(-w * w * 16.0) * uRun * 0.9;
	float ld = smoothstep(0.004, 0.012, lead); return col * ld + pal(0.4) * (1.0 - ld) * (0.02 + 0.6 * uKick * exp(-r * 2.0)) + pal(0.12) * exp(-r * 10.0) * (0.3 + uBuild);
}
vec3 scene() {
	float n = uSym < 5.5 ? 6.0 + 2.0 * floor(uSym * 0.5) : uSym, wide = (1.35 - 0.6 * uZoom) / sqrt(max(1.0, uRes.x / uRes.y / 1.78));
	if (uVariant > 0.5 && uVariant < 1.5) return flower(screen() * wide, n + 2.0);
	if (uVariant > 2.5) return glass(kal(screen(), n) * wide);
	vec2 s0 = screen(); if (uVariant > 1.5) { s0 = rot2(s0, 1.15 * log(length(s0) + 0.03) - uTime * 0.05); n += 4.0; }   // the feathers wind
	vec2 p = kal(s0, n) * wide; vec3 col = pal(0.55) * 0.03; float r0 = length(p);
	for (int i = 0; i < 6; i++) {  // six wreaths, always opening
		float k = float(i), z = fract(k / 6.0 + uTravel * 0.09), s = exp2(mix(3.2, -1.8, z)), fade = smoothstep(0.0, 0.15, z) * smoothstep(1.0, 0.8, z), id = k + 6.0 * floor(k / 6.0 + uTravel * 0.09);
		float seg = 6.2831853 / n; vec2 q = rot2(p, (h11(id) - 0.5) * 0.8 + 0.25 * sin(uTime * 0.2 + id) + 0.12 * uSnare * (mod(id, 2.0) * 2.0 - 1.0)) * s;
		q = vec2(q.y, q.x - 0.32 - 0.05 * uBass); q.x = mod(id, 2.0) > 0.5 ? q.x : abs(q.x) - 0.14; q.x += uWarp * 0.25 * sin(q.y * 4.0 + uTime);
		vec2 l = leaf(q, 0.24 + 0.06 * uMid); float in1 = smoothstep(0.015 * s + 0.004, 0.0, l.x) * fade, li = 0.55 + 0.9 * q.x * 2.0 * (mod(id, 2.0) - 0.5) + 0.35 * q.y;
		vec3 c = pal(id * 0.13 + q.y * 0.25 + uTime * 0.02) * clamp(li, 0.12, 1.4) + pal(id * 0.13 + 0.4) * exp(-l.y * 60.0) * (0.25 + 1.2 * spec(clamp(q.y, 0.0, 1.0)));
		float w = z - uKickT * 1.8; c += pal(0.2 + id * 0.1) * exp(-w * w * 40.0) * uRun * 0.9;
		col = mix(col * (1.0 - 0.45 * smoothstep(0.10, 0.0, l.x) * fade), c * (0.35 + 0.75 * z), in1);
		col += pal(id * 0.13 + 0.3) * exp(-abs(l.x) * 90.0) * fade * (0.18 + 0.5 * uSnare);
		vec2 g = floor(q * 9.0); col += in1 * step(0.95, h21(g + id + uHatN)) * exp(-dot(fract(q * 9.0) - 0.5, fract(q * 9.0) - 0.5) * 30.0) * uHat * 3.0;
	}
	col += pal(0.12) * exp(-r0 * 9.0) * (0.35 + 1.5 * uKick + 2.0 * uBuild);
	return col;
}
)GLSL";

/// CHLADNI: sand on a plate that sings the note (E. Chladni, 1787: cos nx cos my +- cos mx cos ny).
/// uMode: n and m of the note before, then of the note; uCenter.x how far from one to the other.
constexpr const char* kChladni = R"GLSL(
float plate(vec2 p, vec2 k) {
	if (uVariant < 0.5 || uVariant > 2.5) return cos(k.x * PI * p.x) * cos(k.y * PI * p.y) - cos(k.y * PI * p.x) * cos(k.x * PI * p.y);
	float r = length(p), a = atan(p.y, p.x);
	if (uVariant < 1.5) return cos(k.y * a) * cos(k.x * PI * r * 1.25 - k.y * PI * 0.25) * mix(1.0, 1.0 / sqrt(1.0 + 3.0 * r), 0.7) * smoothstep(0.0, 0.05 * k.y + 0.01, r) - 0.25 * cos(k.x * PI * r * 0.8);
	float s = 0.0, n = 3.0 + floor(mod(k.x + k.y, 5.0)); for (int i = 0; i < 8; i++) { if (float(i) >= n) break; vec2 d = vec2(cos(float(i) * PI / n), sin(float(i) * PI / n)); s += cos(dot(p, d) * k.x * 5.0); }
	return s / n * 1.6;
}
float fig(vec2 p) { return mix(plate(p, uMode.xy), plate(p, uMode.zw), uCenter.x); }
vec3 scene() {
	vec2 p = P() * (2.6 - 1.4 * uZoom); p += uWarp * 0.10 * vec2(sin(p.y * 3.0 + uTime), cos(p.x * 3.0 - uTime));
	float e = 0.006, v = fig(p), gx = fig(p + vec2(e, 0.0)) - v, gy = fig(p + vec2(0.0, e)) - v, g = length(vec2(gx, gy)) / e, amp = 0.35 + 0.65 * uLevel;
	float edge = uVariant < 0.5 || uVariant > 2.5 ? 1.0 : mix(0.30, 1.0, smoothstep(1.04, 1.0, length(p)));
	float dist = abs(v) / (g + 0.6), thick = 0.020 + 0.030 * uKick * exp(-uKickT * 5.0) + 0.010 * (1.0 - amp);
	vec2 gr = floor(gl_FragCoord.xy / max(1.0, uRes.y / 620.0)); float grain = h21(gr), jump = h21(gr + uHatN * 3.0), line = exp(-dist * dist / (thick * thick));
	vec3 col;
	if (uVariant > 2.5) {  // a skin of metal
		vec3 n = normalize(vec3(-gx, -gy, 0.045)); float k = v * 0.35 + uTime * 0.02, dif = max(dot(n, normalize(vec3(cos(uTime * 0.3), sin(uTime * 0.3), 0.8))), 0.0);
		col = pal(k) * (0.08 + 0.85 * dif) + pow(dif, 22.0) * (0.5 + 0.8 * uHat) + pal(k + 0.4) * line * (0.15 + 1.2 * uSnare);
	}
	else {
		col = pal(0.55 + v * 0.18 + uTime * 0.01) * (0.03 + 0.16 * v * v * amp * (0.6 + 0.8 * sin(uTime * 9.0 + v * 6.0) * uMid));   // the plate, moving where there is no sand
		float sand = step(1.0 - line * (0.55 + 0.4 * uDetail), grain) + 0.45 * line; col += (pal(0.18 + 0.2 * v) * 0.8 + 0.12) * sand * (0.55 + 0.9 * uKick + 0.6 * grain);
		col += pal(0.7) * step(0.988, jump) * exp(-dist * 9.0) * uHat * 1.8;                                                  // the hats: grains that jump
		col += pal(0.45) * exp(-dist * 7.0) * uSnare * 0.6;
	}
	float w = length(p) - uKickT * 3.2; col += pal(0.3) * exp(-w * w * 30.0) * uRun * 0.35;
	return col * edge + (1.0 - step(0.999, edge)) * pal(0.2) * exp(-abs(length(p) - 1.02) * 90.0) * 0.4;
}
)GLSL";

/// GRILLE. 1 the sun, 2 the city, 3 two planes, 4 the sea.
constexpr const char* kGrille = R"GLSL(
float land(vec2 q) {  // q.x across, q.y from the eye
	float a = abs(q.x), u = clamp((a - 1.6) / 9.0, 0.0, 1.0), s = hist(u, clamp(q.y / 26.0, 0.0, 1.0));
	if (uVariant > 2.5) return 0.28 * sin(q.x * 1.1 + uTime) * sin((q.y + uTravel * 3.0) * 0.9) + 0.35 * s * s + 0.12 * uKick * sin(q.y * 2.0 - uKickT * 20.0);
	return smoothstep(1.2, 4.5, a) * (0.25 + 2.6 * s * s + 0.9 * n2(vec2(q.x, floor(q.y + uTravel * 3.0)) * 0.7));
}
vec3 sun(vec2 p) {
	vec2 c = p - vec2(0.0, 0.17); float r = length(c), R = 0.235 + 0.02 * uKick + 0.03 * uBuild, cut = step(0.42 - 0.9 * (c.y + 0.10), tri(c.y * 17.0 + uTime * 0.25)) ;
	cut = c.y > 0.10 ? 1.0 : cut; float d = smoothstep(R + 0.003, R - 0.003, r) * cut;
	return (pal(0.10 + (c.y + R) * 0.55) + 0.05) * d * 1.3 + pal(0.18) * 0.22 * exp(-max(r - R, 0.0) * 6.5) * (0.6 + 1.6 * uKick);
}
float gl1(float x, float w, float aa) { float d = 0.5 - abs(fract(x) - 0.5); return smoothstep(w + aa, w, d) * w / (w + 0.5 * aa); }
vec3 scene() {
	vec2 p = P(); vec3 col = pal(0.55 + p.y * 0.35) * (0.05 + 0.10 * smoothstep(0.6, 0.0, p.y)); float hz = 0.02;
	if (uVariant > 1.5 && uVariant < 2.5) { p.y = -abs(p.y); hz = 0.0; col *= 0.5; }
	else {
		col += step(0.9975, h21(floor(gl_FragCoord.xy / 2.0))) * smoothstep(0.05, 0.5, p.y) * (0.4 + 1.6 * uHat);
		if (uVariant < 0.5 || uVariant > 2.5) col += sun(p) * smoothstep(-0.004, 0.004, p.y - hz + 0.012);
		else {
			float u = p.x * 9.0, id = floor(u), b = spec(abs(id) / 9.0), h = 0.05 + 0.22 * h11(id + 3.0) + 0.24 * b * b; vec2 w = vec2(fract(u) * 5.0, p.y * 60.0);
			float in1 = step(p.y - hz, h) * step(0.06, fract(u)) * step(0.0, p.y - hz), lit = step(0.52, h21(floor(w) + id * 7.0)) * step(0.25, fract(w.x)) * step(0.35, fract(w.y));
			col = mix(col + pal(0.15) * exp(-abs(p.y) * 6.0) * (0.25 + uKick), pal(0.3 + id * 0.07) * (0.02 + lit * (0.25 + 1.3 * b + uSnare)), in1);
		}
	}
	vec3 ro = vec3(0.35 * sin(uTime * 0.2) * uWarp, 0.75, 0.0), rd = normalize(vec3(p.x, p.y - hz, 0.75 + 0.5 * uZoom)); float t = 0.3, hit = 0.0, y = 0.0;
	if (p.y < 0.45) for (int i = 0; i < 80; i++) {
		if (float(i) >= uSteps) break;
		vec3 q = ro + rd * t; y = q.y - land(q.xz); if (y < 0.004 * t) { hit = 1.0; break; }
		t += max(y * 0.45, 0.02 * t); if (t > 28.0) break;
	}
	if (hit > 0.5) {
		vec3 q = ro + rd * t; vec2 g = vec2(q.x, q.z + uTravel * 3.0) * 1.25, f = abs(fract(g) - 0.5); float h = land(q.xz), px = t * 1.6 / uRes.y;
		float l = clamp(gl1(g.x, 0.022, px * 1.5) + gl1(g.y, 0.022, px * (1.0 + t * 1.3)), 0.0, 1.0) * 1.3, gl = exp(-(0.5 - max(f.x, f.y)) * 11.0), fog = exp(-t * 0.085);
		vec3 c = pal(0.30 + h * 0.16 + uTime * 0.01); float k = q.z - uKickT * 26.0;
		vec3 gc = pal(0.62) * 0.025 + c * (l * (0.75 + 0.8 * h) + gl * 0.16) + c * exp(-k * k * 0.12) * uKick * (0.25 + 1.4 * l);                 // the kick runs on the lines
		gc += pal(0.75) * step(0.93, h21(floor(g) + uHatN)) * uHat * 0.8 + pal(0.5) * uSnare * gl * 0.6 * step(1.5, abs(q.x));
		col = mix(col, gc, fog);
	}
	col += pal(0.15) * exp(-abs(p.y - hz) * 34.0) * (0.25 + 0.6 * uBass + 1.5 * uBuild);
	return col;
}
)GLSL";

/// CORAIL: uSim is the reaction (x the food, y the coral). 1 coral, 2 spots that split, 3 rings and crescents, 4 fingerprints.
constexpr const char* kCorail = R"GLSL(
float mat(vec2 q) { return texture2D(uSim, abs(1.0 - mod(q + 1.0, 2.0))).y; }
vec3 scene() {
	vec2 a = vec2(uRes.x / uRes.y, 1.0), p = P(), q = p * (1.05 - 0.55 * uZoom) / a + 0.5; q += uWarp * 0.02 * vec2(sin(p.y * 9.0 + uTime), cos(p.x * 9.0 - uTime));
	vec2 e = vec2(0.0024, 0.0); float h = mat(q), x = mat(q + e.xy) - mat(q - e.xy), y = mat(q + e.yx * a.x) - mat(q - e.yx * a.x), b = smoothstep(0.10, 0.32, h);
	vec3 n = normalize(vec3(-x, -y, 0.085)), l = normalize(vec3(-0.55, 0.65, 0.55)); float dif = max(dot(n, l), 0.0), sp = pow(max(dot(n, normalize(l + vec3(0.0, 0.0, 1.0))), 0.0), 40.0), rim = 1.0 - n.z;
	float r = length(p), sh = mat(q + vec2(-0.008, 0.010));
	vec3 deep = pal(0.6 + 0.15 * fbm(p * 3.0)) * (0.05 + 0.12 * uBass) * (1.0 - 0.6 * smoothstep(0.1, 0.3, sh)), body = pal(0.12 + h * 0.7 + r * 0.25 + uTime * 0.015);
	vec3 col = mix(deep, body * (0.12 + 0.95 * dif) + 0.35 * sp * (0.6 + 2.0 * uHat), b) + pal(0.42 + r * 0.2) * rim * b * (0.35 + 0.6 * uMid);
	float w = r - uKickT * 1.7; col += pal(0.25 + h) * exp(-w * w * 45.0) * uRun * (0.08 + (0.3 + 0.9 * dif) * b);                                                 // the kick lights the polyps
	col += pal(0.7) * smoothstep(0.05, 0.0, abs(h - 0.17)) * uSnare * 0.9 + step(0.985, h21(floor(gl_FragCoord.xy / 4.0) + uHatN)) * b * uHat * 1.4;
	return col;
}
)GLSL";

/// CELLULE. 1 living cells, 2 stained glass, 3 cracks of lava, 4 bubbles.
constexpr const char* kCellule = R"GLSL(
vec2 site(vec2 g) { vec2 h = h22(g); return 0.5 + 0.42 * sin(uTime * (0.35 + 0.4 * h.yx) + 6.2831853 * h) * (0.5 + 0.7 * uWarp); }
vec3 scene() {
	vec2 p = P() * (7.5 - 5.0 * uZoom); p += 0.10 * uBass * normalize(p + 1e-3) * sin(length(p) * 2.0 - uTime * 4.0);
	vec2 g = floor(p), f = p - g, mr, mg; float md = 9.0, e = 9.0;
	for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) { vec2 o = vec2(float(i), float(j)), r = o + site(g + o) - f; float d = dot(r, r); if (d < md) { md = d; mr = r; mg = o; } }
	for (int j = -2; j <= 2; j++) for (int i = -2; i <= 2; i++) { vec2 o = mg + vec2(float(i), float(j)), r = o + site(g + o) - f; vec2 dd = r - mr; if (dot(dd, dd) > 0.0001) { float q = dot(0.5 * (mr + r), normalize(dd)); e = min(e, q); } }
	vec2 id = g + mg; float h = h21(id + 2.0), s = spec(h), c = sqrt(md); vec3 col, a = pal(h * 0.7 + uTime * 0.015); float w = length(id) - uKickT * 8.0, k = exp(-w * w * 0.45) * uRun;
	if (uVariant < 0.5) {
		float wall = smoothstep(0.035, 0.09, e), depth = smoothstep(0.0, 0.38, e), nuc = length(mr - 0.12 * vec2(sin(uTime + h * 9.0), cos(uTime * 1.3 + h * 5.0))) - 0.10 - 0.09 * s - 0.05 * k;
		col = a * (0.07 + 0.30 * depth + (0.9 * s * s + 1.5 * k) * depth) * wall * (0.65 + 0.7 * n2(p * 9.0 + id * 3.0)); col += pal(h * 0.7 + 0.35) * (smoothstep(0.02, -0.02, nuc) * (0.35 + 1.6 * s + 1.6 * k) + exp(-abs(nuc) * 26.0) * 0.30);
		col += pal(0.45) * exp(-e * 30.0) * (0.22 + 1.1 * uSnare) + a * exp(-abs(e - 0.10) * 60.0) * 0.22;
		col += step(0.93, h21(floor(p * 8.0) + uHatN)) * exp(-dot(fract(p * 8.0) - 0.5, fract(p * 8.0) - 0.5) * 24.0) * uHat * 1.6 * wall;
	}
	else if (uVariant < 1.5) {  // glass, the sun behind
		float lead = smoothstep(0.045, 0.06, e), sl = dot(h22(id + 5.0) - 0.5, mr) * 0.9; col = a * (0.28 + 0.4 * n2(p * 3.0 + id) + sl) * (0.65 + 1.5 * s * s + 1.6 * k + 0.6 * exp(-length(p) * 0.45));
		col += a * uSnare * step(0.6, h21(id + uSnareN)) * 1.2 + step(0.97, h21(floor(p * 14.0) + uHatN)) * uHat; col *= lead; col += (1.0 - lead) * 0.08 * smoothstep(0.0, 0.03, e) * vec3(0.7, 0.75, 0.9);
	}
	else if (uVariant < 2.5) {  // a crust, the fire under it
		float cr = e + 0.05 * (n2(p * 7.0) - 0.5), hot = exp(-max(cr, 0.0) * (15.0 - 7.0 * uBass)); col = pal(0.55) * (0.035 + 0.10 * fbm(p * 4.0 + id)) * smoothstep(0.0, 0.2, cr) * (0.6 + 0.8 * dot(mr, vec2(0.6, 0.8)));
		col += pal(0.08 + 0.10 * hot + 0.03 * h) * hot * hot * (0.75 + 1.6 * uKick + 1.2 * s) + pal(0.12) * exp(-max(cr, 0.0) * 42.0) * (0.9 + 1.8 * k) + pal(0.2) * uSnare * hot * 0.7;
		col += step(0.985, h21(floor(p * 11.0 + vec2(0.0, -uTime * 3.0)) + floor(uHatN))) * uHat * 1.5 * hot;
	}
	else {  // bubbles: a thin film, its colours
		float R = 0.40 + 0.06 * s + 0.05 * k, q = c / R, in1 = smoothstep(1.0, 0.97, q), z = sqrt(max(1.0 - q * q, 0.0)); vec3 n = vec3(mr / R, z); float fr = pow(1.0 - z, 2.2);
		col = pal(0.6 + 0.1 * p.y * 0.2) * 0.05; col = mix(col, col * 1.4 + pal(z * 1.3 + h + uTime * 0.05 + 0.2 * n.y) * (0.10 + 0.95 * fr) * (0.6 + 1.6 * s + k), in1);
		col += in1 * (pow(max(dot(n, normalize(vec3(-0.5, -0.5, 0.75))), 0.0), 60.0) * 1.3 + pow(max(dot(n, normalize(vec3(0.5, 0.55, 0.7))), 0.0), 26.0) * 0.25 * (1.0 + 4.0 * uHat)) + pal(h) * exp(-abs(q - 1.0) * 24.0) * uSnare;
	}
	return col;
}
)GLSL";

/// DUNES: the last three seconds of the spectrum, line behind line. 1 lines, 2 a land, 3 a flower, 4 two shores.
constexpr const char* kDunes = R"GLSL(
float crest(float x, float age, float k) {
	float u = abs(x), env = exp(-x * x * 5.5), s = hist(clamp(u * 1.25, 0.0, 1.0), age); return env * (s * s * 0.62 + 0.02 * n2(vec2(x * 22.0, k * 3.1))) * (0.45 + 0.5 * uZoom) * (1.0 + 0.2 * uKick * exp(-age * 9.0));
}
vec3 scene() {
	vec2 p = P(); vec3 col = pal(0.55 + 0.2 * p.y) * 0.02; float hidden = 0.0, n = 24.0 + 20.0 * uDetail, rn = floor(uTravel * 3.0), ft = fract(uTravel * 3.0);
	bool ring = uVariant > 1.5 && uVariant < 2.5; if (uVariant > 2.5) p.y = -abs(p.y) + 0.04;
	float r = length(p), a = atan(p.x, p.y) / PI; vec2 q = ring ? vec2(a * 0.8, r) : p;
	for (int i = 0; i < 46; i++) {
		float k = float(i); if (k >= n) break;
		float f = (k + 0.5) / n, age = f * 0.96, y0, h, y;
		if (ring) { y0 = 0.08 + 0.46 * (1.0 - f); h = 0.34 * crest(q.x * 0.8, age, k) * (1.0 - 0.5 * f); y = y0 + h - q.y; h *= 2.0; }
		else { float per = pow(f, 0.85); y0 = -0.46 + 0.74 * per; float x = q.x * (0.80 + 0.45 * f) + uWarp * 0.12 * sin(f * 5.0 + uTime); h = crest(x, age, k) * (1.0 - 0.45 * f); y = y0 + h - q.y; }
		if (!ring && y < -0.004) continue;
		if (ring && y < -0.004) break;
		float w = 0.0016 + 0.0012 * (1.0 - f), line = smoothstep(w * 1.9, w * 0.5, abs(y)), glow = exp(-abs(y) * 85.0), b = f - uKickT * 1.5, kk = exp(-b * b * 60.0) * uRun;
		vec3 c = pal(0.08 + f * 0.45 + h * 0.8 + uTime * 0.01);
		if (uVariant > 0.5 && uVariant < 1.5) col = c * (0.05 + 0.75 * exp(-max(y, 0.0) * 9.0) * (0.35 + 4.0 * h)) * (1.0 - 0.75 * f) + c * (line * 0.8 + glow * 0.25) * (0.5 + 2.0 * kk);
		else col = (ring ? col : vec3(0.0)) * (ring ? 1.0 : 0.0) + c * (line * (0.55 + 5.0 * h) + glow * (0.10 + 1.2 * h)) * (1.0 - 0.6 * f) * (1.0 + 2.6 * kk) + c * 0.012;
		col += c * line * (uSnare * step(0.5, fract(k * 0.5)) * 1.3 + step(0.95, h21(vec2(floor(q.x * 90.0), k + uHatN))) * uHat * 3.0);
		if (!ring) { hidden = 1.0; break; }
	}
	if (!ring && hidden < 0.5) { float s = length(p - vec2(0.0, 0.30)); col += pal(0.15) * (smoothstep(0.10, 0.095, s) * (0.20 + 0.8 * uKick) + 0.10 * exp(-s * 5.0)) * step(uVariant, 1.5) + step(0.997, h21(floor(gl_FragCoord.xy / 2.0))) * 0.4; }
	if (uVariant > 2.5) col *= smoothstep(0.0, 0.10, abs(P().y) + 0.02);
	return col;
}
)GLSL";

/// MOIRE. 1 circles, 2 lines, 3 dots, 4 spirals.
constexpr const char* kMoire = R"GLSL(
float ln(float x, float w) { float d = max(fwidth(x), 1e-4) * 0.75; d = min(d, 0.5); return smoothstep(-d, d, tri(x) - w); }
float grid(vec2 p, float k) {
	float s = 14.0 + 26.0 * uDetail;
	if (uVariant < 0.5) return ln(length(p) * s, 0.5);
	if (uVariant < 1.5) return ln(p.x * s + 0.8 * uWarp * sin(p.y * 5.0 + uTime + k), 0.5);
	if (uVariant < 2.5) { vec2 q = p * s * 0.8, a = fract(vec2(q.x + q.y * 0.5774, q.y * 1.1547)) - 0.5; float d = length(vec2(a.x - a.y * 0.5, a.y * 0.866)); float w = max(fwidth(q.x), 0.02); return smoothstep(0.32 + 0.12 * uBass + w, 0.32 + 0.12 * uBass - w, d); }
	return ln(log(length(p) + 0.02) * s * 0.32 + atan(p.y, p.x) / (2.0 * PI) * (6.0 + k * 1.0), 0.5);
}
vec3 scene() {
	vec2 p = P() * (1.35 - 0.7 * uZoom); float t = uTime * 0.35, k = length(p) - uKickT * 1.7; p += normalize(p + 1e-4) * 0.035 * uRun * exp(-k * k * 40.0); vec3 col = vec3(0.0);
	float sp = 0.05 + 0.22 * uWarp + 0.06 * uBass, n = 0.0;
	float g[3];
	for (int i = 0; i < 3; i++) {
		float f = float(i); vec2 o = sp * vec2(cos(t * (1.0 + 0.13 * f) + f * 2.0944), sin(t * (1.0 - 0.09 * f) + f * 2.0944)), q = rot2(p - (uVariant > 2.5 ? o * 0.5 : o), (uVariant > 0.5 && uVariant < 1.5 ? 0.16 * (f - 1.0) + 0.05 * sin(t) : 0.0) + 0.10 * sin(t * 0.7 + f * 2.0)) * (1.0 + 0.05 * f + 0.03 * sin(t + f) + 0.05 * uSnare * f);
		g[i] = grid(q, f); n += g[i];
	}
	float x = abs(g[0] - g[1]), y = abs(g[1] - g[2]), r = length(p), all = g[0] * g[1] * g[2];   // black where the lines agree
	col = pal(0.10 + r * 0.45 + uTime * 0.03) * x * (0.22 + 0.9 * spec(clamp(r, 0.0, 1.0))) + pal(0.60 + r * 0.45 - uTime * 0.02) * y * (1.0 - 0.7 * x) * (0.16 + 0.5 * uMid);
	col += (pal(0.35 + r * 0.3) + 0.1) * all * (0.03 + 1.3 * uSnare);
	col += pal(0.2) * exp(-k * k * 30.0) * uKick * (0.1 + 0.5 * n) + step(0.965, h21(floor(P() * 60.0) + uHatN)) * all * uHat * 2.5;
	return col * (1.0 - 0.35 * smoothstep(0.4, 1.1, r));
}
)GLSL";

/// GLITCH. 1 the bits of the coordinates, 2 the image before broken, 3 signs that fall, 4 a lost signal.
constexpr const char* kGlitch = R"GLSL(
float bits(vec2 a) {  // a.x XOR a.y, eight bits, 0..1
	float s = 0.0, v = 1.0; a = mod(floor(a), 256.0);
	for (int i = 0; i < 8; i++) { s += v * mod(mod(a.x, 2.0) + mod(a.y, 2.0), 2.0); a = floor(a * 0.5); v *= 2.0; }
	return s / 255.0;
}
vec3 scene() {
	vec2 p = P(), q = gl_FragCoord.xy / uRes; float beat = uKickN, tear = h21(vec2(floor(p.y * 11.0), beat)), bk = floor(uSnareN); vec3 col;
	p.x += (tear - 0.5) * 0.5 * uKick * step(0.55, tear) + 0.02 * uWarp * (h11(floor(p.y * 90.0) + floor(uTime * 12.0)) - 0.5);
	if (uVariant < 0.5) {
		float z = exp2(floor(mix(4.0, 7.0, 1.0 - uZoom))) ; vec2 g = floor(p * z * 2.0), o = floor(vec2(uTravel * 9.0, uTime * 3.0)); float v = bits(g + o + 128.0), b = bits(floor(g / 8.0) + floor(o / 4.0) + bk), s = spec(v);
		vec2 f = fract(p * z * 2.0); float px = smoothstep(0.02, 0.14, f.x) * smoothstep(0.02, 0.14, f.y); col = pal(v * 0.6 + b * 0.3 + uTime * 0.02) * step(0.35 - 0.25 * uBass, v) * (0.18 + 1.7 * s * s + 0.6 * b * b) * px;
		col += pal(0.6 + b) * step(0.80, b) * (0.12 + 1.6 * uSnare) + pal(0.2) * step(0.96, h21(g + uHatN)) * uHat * 1.8 * px + pal(0.1) * step(abs(b - fract(uBeat)), 0.05) * uKick * 1.6;
	}
	else if (uVariant < 1.5) {  // the old image, its blocks misplaced, fed by a strip of spectrum
		float n = 10.0 + 14.0 * uDetail; vec2 a = vec2(uRes.x / uRes.y, 1.0), g = floor(q * a * n), h = h22(g + floor(uTime * 2.0) + bk * 3.0) - 0.5; float mv = step(0.72 - 0.45 * uSnare - 0.3 * uKick, h21(g + floor(uTime * 3.0)));
		vec2 s = q + mv * h * vec2(0.10, 0.035) * (0.5 + 2.0 * uWarp) + vec2(0.0, 0.0022); col = texture2D(uPrev, s).rgb * (0.982 - 0.02 * uHat); float l = lum(col); col = mix(col, col.gbr, 0.02 + 0.5 * uSnare * mv);
		float u = abs(q.x * 2.0 - 1.0), sp = spec(floor(u * n * 1.6) / (n * 1.6)), row = floor(q.y * 5.0), ry = fract(q.y * 5.0) - 0.5, live = step(abs(row - mod(bk + beat, 5.0)), 0.5), sr = spec(fract(floor(u * n * 1.6) / (n * 1.6) + row * 0.17)), sh = step(abs(ry), 0.06 + 0.42 * sr * sr) * max(live, step(0.80 - 0.3 * uBass, h21(vec2(floor(u * n * 0.8), row + floor(uTime * 4.0))))); col = mix(col, pal(u * 0.5 + sr * 0.4 + row * 0.13 + uTime * 0.05 + 0.1 * bk) * (0.15 + 1.2 * sr), sh);
		vec2 c = p - (h22(vec2(beat, 2.0)) - 0.5) * vec2(1.3, 0.7); float bx = max(abs(c.x), abs(c.y)) - 0.10 - 0.08 * h11(beat); col = mix(col, pal(h11(beat) + 0.2) * 1.2, step(abs(bx), 0.012) * step(0.35, uKick));
	}
	else if (uVariant < 2.5) {  // signs of five by seven dots, never the same alphabet
		float n = 13.0 + 16.0 * (1.0 - uZoom); vec2 g = p * vec2(n * 1.25, n), c = floor(g), f = fract(g), d = floor(f * vec2(6.0, 8.0)); float col0 = h11(c.x * 1.7 + 3.0), sp = 1.5 + 6.0 * col0, head = fract(uTravel * 0.10 * sp + col0 * 7.0) * 1.6 - 0.3, y = 0.5 - p.y, da = head - y, tail = da > 0.0 ? exp(-da * (2.0 + 2.5 * col0)) : 0.0;
		float ch = floor(h21(c + floor(uTime * (1.0 + 5.0 * h21(c)))) * 64.0), on = step(0.46, h21(vec2(min(d.x, 4.0 - d.x) + ch * 3.0, d.y + ch * 7.0))) * step(d.x, 4.5) * step(d.y, 6.5), s = spec(fract(col0 * 3.0)); vec2 k = fract(f * vec2(6.0, 8.0)) - 0.5; on *= smoothstep(0.55, 0.30, length(k));
		col = pal(0.12 + col0 * 0.35 + uTime * 0.01) * on * (tail * (1.0 + 2.2 * s) + 0.035) + on * step(0.0, da) * exp(-da * 42.0) * (0.8 + uKick * 1.5) + pal(0.6) * on * step(0.86, h21(c + bk)) * uSnare * 1.6 + on * step(0.96, h21(c + uHatN)) * uHat * 2.0;
	}
	else {  // bars, snow, a picture that rolls
		float roll = fract(q.y + uTravel * 0.12 + 0.5 * step(0.8, uSnare)), u = q.x + 0.02 * sin(roll * 40.0 + uTime * 9.0) * uWarp + 0.12 * uKick * step(0.7, h11(floor(roll * 14.0) + beat)), b = floor(u * 8.0) / 8.0, s = spec(b), w = wave(fract(u)), sync = smoothstep(0.03, 0.0, abs(roll - 0.03));
		col = pal(b + 0.05 * bk) * (0.10 + 1.2 * s * s) * step(roll, 0.25 + 0.65 * s) + pal(1.0 - b) * 0.18 * step(0.82, roll); col += pal(0.3) * exp(-abs(roll - 0.5 - 0.35 * w) * 90.0) * (0.8 + uMid);
		float sn = h21(floor(gl_FragCoord.xy / 3.0) + floor(uTime * 40.0)); col = mix(col, vec3(sn) * (0.4 + 0.6 * pal(0.2)), clamp(0.06 + 0.5 * uBuild + 0.35 * uHat * step(0.6, h11(floor(roll * 9.0) + uHatN)), 0.0, 1.0)); col *= 1.0 - sync; col += sync * 0.05;
	}
	return col * (0.80 + 0.20 * sin(gl_FragCoord.y * PI * 0.5));
}
)GLSL";

/// (lot 12) IMAGE: the picture dropped on the panel (uPic, see kFragCommon). 1 the picture, alive: it has a depth, the
/// kick crosses it; 2 a kaleidoscope one falls into; 3 a city of blocks, their height its light and the sound; 4 cut in
/// strips by the spectrum. uPicC: its saturation, its hue turned, how much it takes the colours of the palette.
constexpr const char* kImage = R"GLSL(
uniform vec3 uPicC;
vec3 tone(vec3 c) {
	float l = lum(c); c = max(hueTurn(max(mix(vec3(l), c, uPicC.x), 0.0), uPicC.y), 0.0);
	return mix(c, pal(0.08 + l * 0.85) * (0.10 + 1.25 * l), uPicC.z);
}
float fit() { float s = uRes.x / uRes.y, a = uPicK.x, all = max(a / s, s / a); return uZoom < 0.4 ? mix(all, 1.0, uZoom * 2.5) : mix(1.0, 0.35, (uZoom - 0.4) / 0.6); }
vec2 slope(vec2 p) { float e = 0.010; return vec2(pic(p + vec2(e, 0.0)).a - pic(p - vec2(e, 0.0)).a, pic(p + vec2(0.0, e)).a - pic(p - vec2(0.0, e)).a); }

vec3 alive(vec2 p) {
	float z = fit(), r = length(p), w = r - uKickT * 1.5, front = exp(-w * w * 70.0) * uRun, w2 = w + 0.16, back = exp(-w2 * w2 * 90.0) * uRun;
	p *= z * (1.0 - 0.07 * uBass + 0.22 * uBuild * r);
	p -= p / max(r, 0.02) * (0.055 * front - 0.030 * back);
	p += 0.05 * uFlow * vec2(sin(uTime * 0.21), cos(uTime * 0.17));
	float cut = floor(p.y * 16.0), h = h21(vec2(cut, uSnareN)); p.x += (h21(vec2(cut + 9.0, uSnareN)) - 0.5) * 0.22 * uSnare * uSnare * step(0.62, h);  // the snare slips a few bands
	vec2 eye = vec2(sin(uTime * 0.5), cos(uTime * 0.41)) * (0.012 + 0.05 * uWarp), o = p;
	for (int i = 0; i < 3; i++) p = o + eye * (pic(p).a - 0.45);  // the light is the depth
	vec2 g = slope(p); p += vec2(-g.y, g.x) * uWarp * 0.10 * sin(uTime * 0.35 + r * 3.0) + g * 0.05 * uMid * uWarp;
	vec4 c = pic(p); vec3 col = tone(c.rgb); float l = lum(c.rgb), li = dot(g, vec2(-0.6, 0.8));
	col *= (0.60 + 0.40 * uBass + 0.20 * uLevel) * (1.0 + (0.6 + 1.4 * uDetail) * clamp(li * 1.6, -0.5, 0.9));
	col += col * 1.5 * front + pal(0.15 + r) * 0.10 * front;
	col += pal(0.55 + c.a) * smoothstep(0.08, 0.45, length(g)) * uSnare * 1.1;                                    // and lights its outlines
	col += (col + 0.25) * step(0.982, h21(floor(gl_FragCoord.xy / 3.0) + uHatN * 7.0)) * smoothstep(0.35, 0.8, l) * uHat * 3.0;
	return mix(col, vec3(lum(col)) * 1.2, 0.5 * uBuild) + col * 1.2 * uDrop;
}
vec3 falling(vec2 p) {
	float n = uSym < 1.5 ? 6.0 : uSym, r = length(p); vec3 col = vec3(0.0); float sum = 0.0;
	p = rot2(p, uTime * 0.10 + 0.25 * uWarp * sin(r * 5.0 - uTime));
	for (int i = 0; i < 4; i++) {  // four depths, each one grows, passes and starts again
		float k = float(i) * 0.25 + uTravel * 0.045, f = fract(k), id = floor(k) + float(i) * 7.0, s = exp2(2.2 - 3.2 * f) * mix(1.4, 0.6, uZoom);
		vec2 q = kal(rot2(p, id * 1.7), n) * s;
		for (int j = 0; j < 3; j++) { if (float(j) > uDetail * 3.0) break; q = abs(q) - vec2(0.21, 0.13) * (1.0 + 0.25 * uBass); q = rot2(q, 0.55 + 0.8 * uWarp + 0.10 * sin(uTime * 0.23 + id)); }
		vec4 c = pic(q * 0.75 + (h22(vec2(id, 3.0)) - 0.5) * 0.7);
		float a = smoothstep(0.0, 0.30, f) * smoothstep(1.0, 0.72, f) * (0.25 + 1.1 * c.a), w = r - uKickT * 1.6 + 0.05 * float(i); a *= a * a;  // one is in front
		vec3 k1 = tone(c.rgb); k1 *= 0.25 + 1.0 * lum(k1) + 0.35 * smoothstep(0.0, 0.05, abs(q.y)) - 0.35 * exp(-abs(q.x) * 30.0);
		col += k1 * a * (1.0 + 2.0 * exp(-w * w * 40.0) * uRun + uSnare * step(0.5, fract(id * 0.5 + 0.25))); sum += a;
	}
	col /= max(sum, 0.06); float edge = abs(sin(atan(p.y, p.x) * n * 0.5));
	col += pal(0.3 + r) * exp(-edge * 40.0 * r - r * 1.5) * uSnare * 0.8 + pal(0.1) * exp(-r * 9.0) * (0.25 * uBass + 1.4 * uKick);
	col += (col + 0.2) * step(0.985, h21(floor(gl_FragCoord.xy / 3.0) + uHatN * 5.0)) * uHat * 2.5;
	return col * (0.85 + 0.35 * uLevel + uDrop);
}
float gN, gZ;
float high(vec2 cell) {
	vec2 u = (cell + 0.5) / gN; float a = pic(u * gZ).a, r = length(u), w = r - uKickT * 1.3, s = spec(clamp(abs(u.x) / 0.95, 0.0, 1.0));
	return gN * (0.015 + a * (0.07 + 0.10 * uWarp + 0.30 * s * s + 0.06 * uBass) + 0.09 * exp(-w * w * 45.0) * uRun * (0.35 + a));
}
vec3 city(vec2 p) {
	gN = floor(26.0 + 54.0 * uDetail); gZ = min(1.0, fit() * 1.05);
	float a = uTime * 0.13, tilt = 0.62 + 0.10 * sin(uTime * 0.11); vec3 to = vec3(0.10 * sin(a * 1.3), 0.02, 0.06);
	vec3 ro = to + vec3(sin(a) * 0.34 * tilt, -(0.75 + 0.25 * cos(a * 0.7)) * tilt, 1.02 - 0.25 * uZoom - 0.08 * uKick + 0.1 * uBuild), f = normalize(to - ro), x = normalize(cross(f, vec3(0.0, 1.0, 0.0001))), y = cross(x, f);
	vec3 rd = normalize(f * 1.25 + x * p.x + y * p.y); ro *= gN;
	if (rd.z > -0.02) return pal(0.6) * 0.03;
	float topz = gN * 0.62, t = max(0.0, (ro.z - topz) / -rd.z); vec3 q = ro + rd * t; vec2 cell = floor(q.xy), st = sign(rd.xy), inv = 1.0 / (abs(rd.xy) + 1e-5), side = ((cell - q.xy) * st + 0.5 + 0.5 * st) * inv; vec2 n = vec2(0.0); float h = 0.0, hit = 0.0, tz = 0.0, u = 0.0;
	for (int i = 0; i < 90; i++) {
		h = high(cell); float zin = q.z + rd.z * u, out1 = min(side.x, side.y);
		if (zin <= h) { hit = 1.0; tz = u; break; }                              // a wall
		if (q.z + rd.z * out1 <= h) { hit = 2.0; tz = (h - q.z) / rd.z; break; }  // a roof
		u = out1; if (side.x < side.y) { side.x += inv.x; cell.x += st.x; n = vec2(1.0, 0.0); } else { side.y += inv.y; cell.y += st.y; n = vec2(0.0, 1.0); }
	}
	vec3 bg = pal(0.6 + p.y * 0.3) * (0.02 + 0.05 * uBass); if (hit < 0.5) return bg;
	vec3 e = q + rd * tz; vec4 c = pic((cell + 0.5) / gN * gZ); vec3 col = tone(c.rgb); vec2 k = abs(fract(e.xy) - 0.5); float edge = max(k.x, k.y);
	if (hit > 1.5) col *= (1.10 + 0.35 * smoothstep(0.36, 0.44, edge)) * smoothstep(0.50, 0.46, edge) + 0.05;
	else col *= (n.x > 0.5 ? 0.30 : 0.55) * (0.25 + 0.9 * clamp(e.z / max(h, 0.01), 0.0, 1.0)) + 0.9 * uSnare * step(0.55, h21(cell + uSnareN)) * smoothstep(0.55, 1.0, e.z / max(h, 0.01));
	col += (col + 0.1) * (2.2 * step(0.955, h21(cell + uHatN * 3.0)) * uHat + 1.3 * exp(-pow(length((cell + 0.5) / gN) - uKickT * 1.3, 2.0) * 60.0) * uRun) * step(1.5, hit);
	float far = length(e.xy / gN - to.xy); return mix(col * (0.85 + 0.5 * uBass + uDrop), bg, smoothstep(0.9, 1.9, far));
}
vec3 strips(vec2 p) {
	float half1 = 0.5 * uRes.x / uRes.y, n = floor(10.0 + 30.0 * uDetail), u = p.x / half1, sd = u < 0.0 ? -1.0 : 1.0, i = floor(abs(u) * n), f = fract(abs(u) * n), b = (i + 0.5) / n;
	b = mix(b, h11(i + floor(uSnareN) * 3.0), step(0.80, h11(i * 3.7 + uSnareN)) * step(0.03, uSnare));  // the snare gives some strips another band
	float s = spec(b), ago = hist(b, 0.10), way = mod(i, 2.0) * 2.0 - 1.0, go = (0.05 + 0.35 * uWarp) * s * s * way + 0.02 * way * sin(uTime * 0.7 + i);
	float row = floor((p.y + go) * 7.0 + 0.5 * way), slip = step(0.70, h21(vec2(i + 40.0 * sd, row + uKickN))) * uKick * 0.12;
	vec2 q = vec2(p.x + slip * way, p.y + go) * fit() * (1.0 - 0.22 * s); vec4 c = pic(q); vec3 col = tone(c.rgb);
	float open = 0.10 + 0.62 * s + 0.14 * uBass, lit = smoothstep(open + 0.02, open - 0.02, abs(p.y)), rim = exp(-abs(abs(p.y) - open) * 70.0) * (0.25 + 1.4 * s);
	float gap = smoothstep(0.0, 0.08, f) * smoothstep(1.0, 0.92, f);
	col = col * (mix(0.10, 0.75 + 1.1 * s, lit) + 0.8 * uSnare * step(0.7, h11(i + uSnareN * 5.0)) * lit) + pal(0.1 + b * 0.8) * rim * (0.35 + 0.8 * uLevel);
	col += pal(0.5 + b) * max(0.0, s - ago) * 1.2 * lit + (col + 0.15) * step(0.94, h21(vec2(i + 40.0 * sd, floor(p.y * 60.0)) + uHatN)) * uHat * lit * 1.6;
	return col * (0.12 + 0.88 * gap) * (1.0 + 0.8 * uDrop);
}
vec3 scene() {
	if (uVariant < 0.5) return alive(P());
	if (uVariant < 1.5) return falling(screen());
	if (uVariant < 2.5) return city(P());
	return strips(P());
}
)GLSL";

/// The body of every scene, in the order of luciole::Visual.
constexpr const char* kScenes[SC_COUNT] = {kMandel,  kJulia,   kTunnel,  kSoil,    kClearing, kSpectre, kPlasma, kUnder,
                                                 kBulbe,   kNight,   kGrotte,  kChampis, kEtoiles,  kNight,   kEncre,  kSousbois,
                                                 kKaleido, kChladni, kGrille,  kCorail,  kCellule,  kDunes,   kMoire,  kGlitch,
                                                 kImage};

}  // namespace glsl
}  // namespace luciole
