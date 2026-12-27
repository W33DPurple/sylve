#pragma once
// LUCIOLE's shaders (GLSL 1.20, the OpenGL 2 context of Rack and of Sylve).
// Plain strings, no GL here: machines/luciole/Render.hpp compiles and draws
// them, tools/luciole_planche.cpp does it without Rack on the real driver.
//
// A scene (Scenes.hpp) is kCommon + kFragCommon + its body + kSceneMain: its
// body gives `vec3 scene()`, a light that may pass 1. Then, over it:
//   kTrail    the loop: the image before (moved, turned, faded) under the new
//             one, the picture's part in it, and the change of scene (the old
//             image leaves);
//   kDown/kUp the halo (five sizes);
//   kFinal    the relief, the halo, the colours pulled apart, the contrast,
//             the events of the pads, the grain: the image shown.
// The liquids (ENCRE) and the reaction (CORAIL) have passes of their own.

namespace luciole {
namespace glsl {

/// Vertex and fragment: what is heard, the time, the colours, a little noise.
constexpr const char* kCommon = R"GLSL(#version 120
uniform vec2 uRes; uniform float uTime, uTravel, uZoom, uWarp, uSym, uDetail, uVariant, uRot, uFlow, uSteps, uMaxIt;
uniform vec2 uShake;
uniform float uBass, uMid, uHigh, uLevel;
uniform float uKick, uRun, uSnare, uHat, uBuild, uDrop;  // the hits, falling (uRun: the kick, slower, for what it sends across the image), and the break
uniform float uKickT, uSnareT, uDropT, uKickN, uSnareN, uHatN;  // seconds since, and how many
uniform float uBeat, uBar;                              // phases 0..1
uniform float uNote, uNoteOn, uLink;                    // semitones over C4 of what is followed, its gate, its level
uniform float uMach[17];                                // the envelope of every machine
uniform vec3 uPA, uPB, uPC, uPD;
uniform sampler2D uPrev, uHist, uWave, uSim;
uniform float uHistRow;
uniform vec2 uCenter; uniform float uScale; uniform vec2 uC; uniform vec4 uMode;
const float PI = 3.14159265;
vec3 pal(float t) { return clamp(uPA + uPB * cos(6.2831853 * (uPC * t + uPD)), 0.0, 1.0); }
vec2 rot2(vec2 p, float a) { float c = cos(a), s = sin(a); return vec2(c * p.x - s * p.y, s * p.x + c * p.y); }
float h11(float p) { p = fract(p * 0.1031); p *= p + 33.33; p *= p + p; return fract(p); }
float h21(vec2 p) { vec3 q = fract(vec3(p.xyx) * 0.1031); q += dot(q, q.yzx + 33.33); return fract((q.x + q.y) * q.z); }
vec2 h22(vec2 p) { vec3 q = fract(vec3(p.xyx) * vec3(0.1031, 0.1030, 0.0973)); q += dot(q, q.yzx + 33.33); return fract((q.xx + q.yz) * q.zy); }
float h31(vec3 p) { p = fract(p * 0.1031); p += dot(p, p.zyx + 31.32); return fract((p.x + p.y) * p.z); }
float n2(vec2 p) {
	vec2 i = floor(p), f = p - i; f = f * f * (3.0 - 2.0 * f);
	return mix(mix(h21(i), h21(i + vec2(1.0, 0.0)), f.x), mix(h21(i + vec2(0.0, 1.0)), h21(i + vec2(1.0, 1.0)), f.x), f.y);
}
float n3(vec3 p) {
	vec3 i = floor(p), f = p - i; f = f * f * (3.0 - 2.0 * f);
	return mix(mix(mix(h31(i), h31(i + vec3(1, 0, 0)), f.x), mix(h31(i + vec3(0, 1, 0)), h31(i + vec3(1, 1, 0)), f.x), f.y),
	           mix(mix(h31(i + vec3(0, 0, 1)), h31(i + vec3(1, 0, 1)), f.x), mix(h31(i + vec3(0, 1, 1)), h31(i + vec3(1, 1, 1)), f.x), f.y), f.z);
}
float fbm(vec2 p) {
	float a = 0.5, s = 0.0;
	for (int i = 0; i < 4; i++) { s += a * n2(p); p = vec2(1.6 * p.x - 1.2 * p.y, 1.2 * p.x + 1.6 * p.y) + 3.7; a *= 0.5; }
	return s;
}
// The spectrum now (u: 0 low .. 1 high), and `age` ago (0..1: about three seconds).
float spec(float u) { return texture2D(uHist, vec2(clamp(u, 0.0, 1.0) * 0.96875 + 0.015625, uHistRow)).r; }
float hist(float u, float age) { return texture2D(uHist, vec2(clamp(u, 0.0, 1.0) * 0.96875 + 0.015625, uHistRow - clamp(age, 0.0, 1.0) * 0.96)).r; }
float wave(float u) { return texture2D(uWave, vec2(u, 0.5)).r; }
)GLSL";

/// Fragment only: where the pixel is.
constexpr const char* kFragCommon = R"GLSL(
vec2 screen() {
	vec2 p = (gl_FragCoord.xy - 0.5 * uRes) / uRes.y;
	return rot2(p * (1.0 - 0.05 * uKick) + uShake, uRot);
}
vec2 kal(vec2 p, float n) {
	if (n < 1.5) return p;
	float a = atan(p.y, p.x), r = length(p), seg = 6.2831853 / n;
	a = mod(a, seg); a = abs(a - 0.5 * seg);
	return r * vec2(cos(a), sin(a));
}
vec2 P() { return kal(screen(), uSym); }
float lum(vec3 c) { return dot(c, vec3(0.3, 0.59, 0.11)); }
float tri(float x) { return abs(fract(x) - 0.5) * 2.0; }
// (lot 12) The picture shown, and the one that leaves: p as screen() gives it; it covers the image and goes on past
// its edges as in a mirror. rgb its colours, a its light, blurred. uPicK: their shapes (w / h), how much of the new one.
uniform sampler2D uPic, uPicWas; uniform vec3 uPicK;
vec2 picAt(vec2 p, float a) { float s = uRes.x / uRes.y; p = a > s ? vec2(p.x / a, p.y) : vec2(p.x, p.y * a) / s; p = abs(1.0 - mod(p + 1.5, 2.0)); return vec2(p.x, 1.0 - p.y); }
vec4 pic(vec2 p) { vec4 c = texture2D(uPic, picAt(p, uPicK.x)); return uPicK.z < 1.0 ? mix(texture2D(uPicWas, picAt(p, uPicK.y)), c, uPicK.z) : c; }
vec3 hueTurn(vec3 c, float a) { float s = sin(a), k = cos(a); return c * k + (c.brg - c.gbr) * s * 0.57735 + dot(c, vec3(0.33333)) * (1.0 - k); }
)GLSL";
constexpr const char* kSceneMain = R"GLSL(
void main() { gl_FragColor = vec4(clamp(scene(), 0.0, 12.0), 1.0); }
)GLSL";

// --- the passes after the scene --------------------------------------------------------------
/// uImg the scene, uPrev the image before, uFrom the image of the scene that leaves.
/// (lot 12) THE LOOP, as on a video synthesizer. Each turn the image before is moved (uTrZoom, uTrTurn, uLpA.xy),
/// folded (uLpC.z), bent by its own light (uLpA.z), blurred or sharpened, its colours turned, then the scene
/// lies over it (uLpB.w: LoopMix). ECHO: "before" is the image of a fraction of a beat ago (uPrev and uOld, the
/// two kept around that moment). It neither burns nor dies: uMeter is its mean light, its gain follows it.
/// All at rest (uLpC.w = 0): the trails of before, to the bit.
constexpr const char* kTrail = R"GLSL(
uniform sampler2D uImg, uFrom, uOld, uMeter;
uniform float uFb, uTrZoom, uTrTurn, uMix, uHow, uKalPost;
uniform vec4 uLpA;   // slides x, y; bends; past the edges (LoopEdge)
uniform vec4 uLpB;   // the hue turns; the colours (a factor); blur < 0 < sharp; the scene over it (LoopMix)
uniform vec4 uLpC;   // keeps itself alive; the scene enters; folds; 1 = something of this moves
uniform vec3 uLpD;   // between uPrev and uOld; 1 = ECHO; the most it may climb in a turn
uniform vec3 uPicD;  // the picture: into the loop, bends the scene, colours it
vec3 from(vec2 q) { return texture2D(uFrom, q).rgb; }
vec3 past(vec2 d) {
	float in1 = 1.0;
	if (uLpA.w > 2.5) d = abs(1.0 - mod(d + 1.0, 2.0));
	else if (uLpA.w > 1.5) d = fract(d);
	else if (uLpA.w > 0.5) { vec2 e = smoothstep(vec2(0.0), 2.0 / uRes, d) * smoothstep(vec2(0.0), 2.0 / uRes, 1.0 - d); in1 = e.x * e.y; }
	vec3 c = texture2D(uPrev, d).rgb;
	if (uLpD.y > 0.5) c = mix(c, texture2D(uOld, d).rgb, uLpD.x);
	return c * in1;
}
vec2 folded(vec2 p, float n) { float s = 6.2831853 / n, a = atan(p.y, p.x); a = abs(mod(a + 0.5 * s, s) - 0.5 * s); return length(p) * vec2(cos(a), sin(a)); }
vec3 turn(vec2 d, vec2 asp) {
	vec2 c = (d - 0.5) * asp;
	if (uLpC.z > 1.5) c = folded(c, uLpC.z);
	d = (c - uLpA.xy) / asp + 0.5;
	if (uLpA.z != 0.0) {  // + its lights spread along their slopes; - they swirl around them
		vec2 e = 0.008 / asp;
		vec2 g = vec2(lum(past(d + vec2(e.x, 0.0))) - lum(past(d - vec2(e.x, 0.0))), lum(past(d + vec2(0.0, e.y))) - lum(past(d - vec2(0.0, e.y))));
		g /= length(g) + 0.06;
		d += (uLpA.z > 0.0 ? g : vec2(-g.y, g.x)) * abs(uLpA.z) / asp;
	}
	vec3 o = past(d);
	if (uLpB.z != 0.0) {
		vec2 e = 1.6 / uRes; vec3 b = 0.25 * (past(d + vec2(e.x, 0.0)) + past(d - vec2(e.x, 0.0)) + past(d + vec2(0.0, e.y)) + past(d - vec2(0.0, e.y)));
		if (uLpB.z < 0.0) o = mix(o, b, -uLpB.z);
		else {  // against a ring around it: lines and spots grow, not the grain of the pixels
			vec2 w = 0.0085 / asp, v = w * 0.7071;
			vec3 r = 0.125 * (past(d + vec2(w.x, 0.0)) + past(d - vec2(w.x, 0.0)) + past(d + vec2(0.0, w.y)) + past(d - vec2(0.0, w.y)) + past(d + v) + past(d - v) + past(d + vec2(v.x, -v.y)) + past(d - vec2(v.x, -v.y)));
			o = mix(o, b, min(1.0, uLpB.z)); float l = lum(o);
			o = max(mix(o + (o - r) * uLpB.z, o * (1.0 + (l - lum(r)) / max(l, 0.03) * uLpB.z), 0.85), 0.0);  // by the light: the hues stay
		}
	}
	vec2 m = max(texture2D(uMeter, vec2(0.5)).rg, 1e-4);  // its light, its colour
	float full = uLpB.y < 1.0 ? uLpB.y : uLpB.y + uLpC.x * (uLpD.z - 1.0) * max(0.0, 0.6 - m.g / m.r);  // alive: its colours too
	o = max(mix(vec3(lum(o)), o, full), 0.0);
	if (uLpB.x != 0.0) o = max(hueTurn(o, uLpB.x), 0.0);
	float y = lum(o), wide = smoothstep(0.20, 0.42, m.r);  // spread all over: what is under its mean goes down, shapes come back
	o *= max(0.0, 1.0 + wide * 0.8 * (uLpD.z - 1.0) * clamp((y - m.r) / max(y, 0.05), -2.0, 0.6));
	float k = 0.27 / m.r;
	return o * mix(uFb * min(1.0, k), clamp(pow(k, 0.7), 0.4, uLpD.z), uLpC.x);
}
void main() {
	vec2 q = gl_FragCoord.xy / uRes, asp = vec2(uRes.x / uRes.y, 1.0), s = q;
	if (uKalPost > 0.5) s = kal(screen(), uSym) / asp + 0.5;
	vec2 p0 = (q - 0.5) * asp; bool bent = uPicD.y > 0.0;
	if (bent) {  // seen through the picture as through cut glass
		float e = 0.012; vec2 g = vec2(pic(p0 + vec2(e, 0.0)).a - pic(p0 - vec2(e, 0.0)).a, pic(p0 + vec2(0.0, e)).a - pic(p0 - vec2(0.0, e)).a);
		s += g / (0.25 + length(g)) * uPicD.y * 0.30 / asp;
	}
	vec3 now = bent || (uKalPost > 0.5 && uSym > 1.5) ? texture2D(uImg, abs(1.0 - mod(s + 1.0, 2.0))).rgb : texture2D(uImg, q).rgb;
	if (uPicD.x > 0.0 || uPicD.z > 0.0) {
		vec3 f = pic(p0).rgb; float t = max(f.r, max(f.g, f.b));
		now = mix(now, lum(now) * (0.40 * f / max(t, 0.12) + 1.7 * f), uPicD.z);  // the scene lights the picture
		now = max(now, f * uPicD.x);
	}
	vec2 d = rot2((q - 0.5) * asp, uTrTurn) / asp * uTrZoom + 0.5;
	d += 0.0035 * uFlow * vec2(sin(q.y * 12.0 + uTime) + sin(q.y * 27.0 - uTime * 1.7) * 0.5, cos(q.x * 10.0 - uTime) + 0.5 * cos(q.x * 23.0 + uTime * 1.3));
	vec3 old, col;
	if (uLpC.w < 0.5) { old = texture2D(uPrev, d).rgb * uFb; col = max(now, old); }
	else {
		old = turn(d, asp);
		float in1 = max(uLpC.y, uLpC.x * smoothstep(0.05, 0.01, texture2D(uMeter, vec2(0.5)).r)); vec3 n = now * in1;  // kept alive and gone dark: the scene lights it again
		if (uLpB.w < 0.5) col = max(n, old);
		else if (uLpB.w < 1.5) col = n + old;
		else if (uLpB.w < 2.5) col = old + n * (1.0 - min(old, 1.0));
		else if (uLpB.w < 3.5) col = abs(n - old);
		else col = mix(old, now, smoothstep(0.12, 0.55, lum(now)) * in1 * in1 * in1);  // its lights cut out, the loop in the rest
		float m = max(col.r, max(col.g, col.b));  // a light that piles up bends before it turns white
		if (m > 0.9) col *= (0.9 + 0.8 * (1.0 - exp(-(m - 0.9) / 0.8))) / m;
	}
	if (uMix < 1.0) {  // the scene before leaves
		float m = uMix, n = fbm(q * asp * 5.0 + 3.0), edge = 0.0, k;
		vec2 c = (q - 0.5) * asp;
		vec3 was;
		if (uHow < 0.5) { k = smoothstep(0.0, 1.0, m); was = from(q); }                                          // FADE
		else if (uHow < 1.5) {                                                                                  // MELT: it runs down, eaten by the noise
			was = from(q + vec2(0.05 * (n - 0.5), 0.35 * n) * m);
			k = smoothstep(n * 0.9 - 0.08, n * 0.9 + 0.08, m); edge = k * (1.0 - k);
		}
		else if (uHow < 2.5) {                                                                                  // ZOOM: through it
			was = from((q - 0.5) * (1.0 - 0.75 * m * m) + 0.5);
			k = smoothstep(0.35, 1.0, m); now = texture2D(uImg, (q - 0.5) * mix(1.6, 1.0, sqrt(m)) + 0.5).rgb; col = max(now, old * m);
		}
		else if (uHow < 3.5) {                                                                                  // IRIS: a ring opens on the new one
			float r = length(c) / 1.05 + 0.10 * (n - 0.5);
			was = from(q); k = smoothstep(0.05, -0.05, r - m * 1.15); edge = k * (1.0 - k);
		}
		else {                                                                                                  // PIXEL: by blocks
			float b = mix(40.0, 14.0, sin(PI * m)); vec2 g = floor(q * asp * b);
			was = from((g + 0.5) / b / asp); k = step(h21(g), m * 1.02);
		}
		col = mix(was, col, k) + pal(0.2) * edge * 3.0;
	}
	gl_FragColor = vec4(clamp(col, 0.0, 12.0), 1.0);
}
)GLSL";

/// (lot 12) Two scenes at once: uA, uB; uMix from one to the other, through what uHow (AbHow) makes of both.
constexpr const char* kBlend = R"GLSL(
uniform sampler2D uA, uB; uniform float uMix, uHow;
void main() {
	vec2 q = gl_FragCoord.xy / uRes; vec3 a = texture2D(uA, q).rgb, b = texture2D(uB, q).rgb, r;
	if (uHow < 0.5) { gl_FragColor = vec4(mix(a, b, uMix), 1.0); return; }
	if (uHow < 1.5) r = max(a, b);
	else if (uHow < 2.5) r = a + b;
	else if (uHow < 3.5) r = a + b * (1.0 - min(a, 1.0));
	else if (uHow < 4.5) r = abs(a - b);
	else if (uHow < 5.5) r = a * smoothstep(0.02, 0.40, lum(b)) * 1.25;             // A through the lights of B
	else if (uHow < 6.5) r = mix(b, a, smoothstep(0.06, 0.40, lum(a)));             // B in the dark of A
	else if (uHow < 7.5) {                                                          // B through A, as through cut glass
		vec2 e = 5.0 / uRes; vec2 g = vec2(lum(texture2D(uA, q + vec2(e.x, 0.0)).rgb) - lum(texture2D(uA, q - vec2(e.x, 0.0)).rgb), lum(texture2D(uA, q + vec2(0.0, e.y)).rgb) - lum(texture2D(uA, q - vec2(0.0, e.y)).rgb));
		vec2 s = q + g / (0.35 + length(g)) * 0.09; r = texture2D(uB, abs(1.0 - mod(s + 1.0, 2.0))).rgb * (0.85 + 0.5 * min(lum(a), 1.0)) + a * 0.22;
	}
	else { float t = max(b.r, max(b.g, b.b)); r = lum(a) * (0.6 * b / max(t, 0.10) + 1.6 * b); }  // the light of A, the colours of B
	gl_FragColor = vec4(uMix < 0.5 ? mix(a, r, uMix * 2.0) : mix(r, b, uMix * 2.0 - 1.0), 1.0);
}
)GLSL";
/// (lot 12) The mean light and colour of the loop, one pixel: uImg the loop, uA the measure before.
constexpr const char* kMeter = R"GLSL(
uniform sampler2D uImg, uA; uniform float uDt;
void main() {
	vec2 s = vec2(0.0);
	for (int i = 0; i < 16; i++) for (int j = 0; j < 9; j++) {
		vec3 c = texture2D(uImg, (vec2(float(i), float(j)) + 0.5) / vec2(16.0, 9.0)).rgb;
		s += vec2(lum(c), max(c.r, max(c.g, c.b)) - min(c.r, min(c.g, c.b)));
	}
	gl_FragColor = vec4(mix(texture2D(uA, vec2(0.5)).rg, s / 144.0, uDt), 0.0, 1.0);
}
)GLSL";
constexpr const char* kDown = R"GLSL(
uniform sampler2D uImg; uniform vec2 uPx; uniform float uFirst;
void main() {
	vec2 q = gl_FragCoord.xy / uRes;
	vec3 c = texture2D(uImg, q).rgb * 4.0;
	c += texture2D(uImg, q + uPx).rgb + texture2D(uImg, q - uPx).rgb;
	c += texture2D(uImg, q + vec2(uPx.x, -uPx.y)).rgb + texture2D(uImg, q - vec2(uPx.x, -uPx.y)).rgb;
	c *= 0.125;
	if (uFirst > 0.5) { float l = max(lum(c), 0.001); c *= clamp((l - 0.45) / l, 0.0, 1.0) + 0.06; c = min(c, vec3(6.0)); }
	gl_FragColor = vec4(c, 1.0);
}
)GLSL";
constexpr const char* kUp = R"GLSL(
uniform sampler2D uImg; uniform vec2 uPx;
void main() {
	vec2 q = gl_FragCoord.xy / uRes, x = vec2(uPx.x, 0.0), y = vec2(0.0, uPx.y);
	vec3 c = texture2D(uImg, q).rgb * 4.0;
	c += 2.0 * (texture2D(uImg, q + x).rgb + texture2D(uImg, q - x).rgb + texture2D(uImg, q + y).rgb + texture2D(uImg, q - y).rgb);
	c += texture2D(uImg, q + x + y).rgb + texture2D(uImg, q - x - y).rgb + texture2D(uImg, q + x - y).rgb + texture2D(uImg, q - x + y).rgb;
	gl_FragColor = vec4(c * 0.0625, 1.0);
}
)GLSL";

constexpr const char* kFinal = R"GLSL(
uniform sampler2D uImg, uBloom;
uniform vec2 uPx;
uniform float uGlow, uRelief, uChroma, uGrain, uVignet, uBright, uContrast, uInvert, uFlash, uNoir, uSeed;
vec3 at(vec2 q) { return texture2D(uImg, q).rgb; }
void main() {
	vec2 q = gl_FragCoord.xy / uRes, asp = vec2(uRes.x / uRes.y, 1.0), c = (q - 0.5) * asp;
	float r = length(c), edge = r * min(1.0, 1.78 / asp.x);  // edge: the corner the same on a wide panel
	// The drop: a wave crosses the image. The break: it is drawn toward the centre.
	float w = r - uDropT * 1.1, w2 = w + 0.28, slow = exp(-uDropT * 1.3) * step(uDropT, 3.0), front = (exp(-w * w * 90.0) + 0.5 * exp(-w2 * w2 * 160.0)) * slow;
	q += (c / max(r, 0.001)) / asp * 0.09 * front;
	vec3 col;
	float ch = uChroma * (0.004 + 0.012 * uSnare + 0.030 * front + 0.010 * uDrop) * (0.3 + 2.0 * edge);
	if (ch > 0.0003) {
		vec2 o = c / asp * ch * 2.0 * min(1.0, 1.78 / asp.x);
		col = vec3(at(q + o).r, at(q).g, at(q - o).b);
	}
	else col = at(q);
	if (uBuild > 0.02) {  // rays toward the centre while it climbs
		vec3 s = vec3(0.0); vec2 st = (q - 0.5) * 0.06 * uBuild;
		for (int i = 1; i < 6; i++) s += at(q - st * float(i));
		col = mix(col, s * 0.2, 0.6 * uBuild);
	}
	if (uRelief > 0.01) {
		vec2 e = uPx * 1.5;
		float gx = lum(at(q + vec2(e.x, 0.0))) - lum(at(q - vec2(e.x, 0.0))), gy = lum(at(q + vec2(0.0, e.y))) - lum(at(q - vec2(0.0, e.y)));
		float l = dot(vec2(gx, gy), vec2(-0.6, 0.8));
		col *= 1.0 + uRelief * clamp(l * 2.5, -0.7, 1.4);
	}
	vec3 bl = texture2D(uBloom, q).rgb;
	col += bl * uGlow * (0.55 + 0.35 * uKick) + (bl * 1.6 + 0.10 * pal(0.15 + r)) * front;
	col = mix(col, col.brg * 1.25, 0.8 * smoothstep(0.10, -0.14, w) * slow);  // behind the wave the colours have turned, and come back
	col = pow(max(col, 0.0), vec3(1.5 - uContrast)) * (0.3 + 1.2 * uBright);
	col *= 1.0 - uVignet * smoothstep(0.35, 1.15, edge);
	// A soft shoulder: the lights turn to white slowly, the colours of the middle do not move.
	float m = max(col.r, max(col.g, col.b));
	if (m > 0.7) { float t = 0.7 + 0.3 * (1.0 - exp(-(m - 0.7) / 0.3)); vec3 k = col * (t / m); col = mix(k, vec3(t), 0.35 * clamp((m - 1.0) * 0.4, 0.0, 1.0)); }
	float g = h21(gl_FragCoord.xy + uSeed * 91.0) - 0.5;
	col += g * (uGrain * (0.10 + 0.10 * uHat) * (0.35 + lum(col)));
	col = mix(col, 1.0 - col, uInvert);
	col += (0.7 + 0.3 * pal(0.15)) * uFlash;
	col *= 1.0 - uNoir;
	gl_FragColor = vec4(clamp(col, 0.0, 1.0) + g / 200.0, 1.0);
}
)GLSL";

constexpr const char* kCopy = R"GLSL(
uniform sampler2D uImg;
void main() { gl_FragColor = vec4(texture2D(uImg, gl_FragCoord.xy / uRes).rgb, 1.0); }
)GLSL";

// --- the liquid of ENCRE (a grid of velocities and one of ink; J. Stam, "Stable Fluids", 1999;
//     the swirls given back: Fedkiw, Stam, Jensen 2001) -------------------------------------------
constexpr const char* kFluidCommon = R"GLSL(
uniform sampler2D uA, uB; uniform vec2 uPx; uniform float uDt, uDiss; uniform vec4 uSp[8], uSv[8]; uniform float uSpN;
#define UV (gl_FragCoord.xy / uRes)
)GLSL";
constexpr const char* kFluidMove = R"GLSL(
void main() {  // uA carried by the velocities uB (heights a second), then the splats
	vec2 q = UV, asp = vec2(uRes.y / uRes.x, 1.0);
	vec4 c = texture2D(uA, q - uDt * texture2D(uB, q).xy * asp) * uDiss;
	for (int i = 0; i < 8; i++) {
		if (float(i) >= uSpN) break;
		vec2 d = (q - uSp[i].xy) / asp; float g = exp(-dot(d, d) / (uSp[i].z * uSp[i].z));
		float n = 5.0 + mod(uKickN, 4.0), petal = 0.5 + 0.5 * cos(atan(d.y, d.x + 1e-6) * n + uKickN + length(d) * 20.0);
		if (uSp[i].w > 1.5) { float e = length(d) / uSp[i].z - 0.75; c += uSv[i] * (exp(-e * e * 9.0) * (0.15 + 1.5 * petal * petal) + 0.5 * g * g * g); }  // the kick's ink: a flower
		else if (uSp[i].w > 0.5) c.xy += normalize(d + 1e-5) * uSv[i].x * g * smoothstep(0.0, 0.3, 1.0 - g) * (0.7 + 2.6 * petal);  // a push outward
		else if (uSp[i].w < -0.5) c.xy += vec2(-d.y, d.x) / uSp[i].z * uSv[i].x * g;                               // a swirl
		else c += uSv[i] * g;
	}
	gl_FragColor = clamp(c, -8.0, 8.0);
}
)GLSL";
constexpr const char* kFluidCurl = R"GLSL(
void main() {
	vec2 q = UV;
	float l = texture2D(uA, q - vec2(uPx.x, 0.0)).y, r = texture2D(uA, q + vec2(uPx.x, 0.0)).y, b = texture2D(uA, q - vec2(0.0, uPx.y)).x, t = texture2D(uA, q + vec2(0.0, uPx.y)).x;
	gl_FragColor = vec4(0.5 * (r - l - t + b), 0.0, 0.0, 1.0);
}
)GLSL";
constexpr const char* kFluidForce = R"GLSL(
uniform float uCurl, uLift;
void main() {  // uA velocities, uB their curl; uLift: the smoke rises
	vec2 q = UV;
	float l = abs(texture2D(uB, q - vec2(uPx.x, 0.0)).x), r = abs(texture2D(uB, q + vec2(uPx.x, 0.0)).x), b = abs(texture2D(uB, q - vec2(0.0, uPx.y)).x), t = abs(texture2D(uB, q + vec2(0.0, uPx.y)).x);
	vec2 f = vec2(t - b, l - r); f = f / (length(f) + 1e-4) * texture2D(uB, q).x * uCurl;
	vec2 v = texture2D(uA, q).xy + f * uDt; v.y += uLift * uDt * lum(texture2D(uSim, q).rgb);
	vec2 e = smoothstep(vec2(0.0), vec2(0.03), q) * smoothstep(vec2(0.0), vec2(0.03), 1.0 - q);
	gl_FragColor = vec4(v * min(e.x, e.y), 0.0, 1.0);
}
)GLSL";
constexpr const char* kFluidDiv = R"GLSL(
void main() {
	vec2 q = UV;
	float l = texture2D(uA, q - vec2(uPx.x, 0.0)).x, r = texture2D(uA, q + vec2(uPx.x, 0.0)).x, b = texture2D(uA, q - vec2(0.0, uPx.y)).y, t = texture2D(uA, q + vec2(0.0, uPx.y)).y;
	gl_FragColor = vec4(0.5 * (r - l + t - b), 0.0, 0.0, 1.0);
}
)GLSL";
constexpr const char* kFluidPress = R"GLSL(
void main() {  // one step of Jacobi: uA the pressure, uB the divergence
	vec2 q = UV;
	float s = texture2D(uA, q - vec2(uPx.x, 0.0)).x + texture2D(uA, q + vec2(uPx.x, 0.0)).x + texture2D(uA, q - vec2(0.0, uPx.y)).x + texture2D(uA, q + vec2(0.0, uPx.y)).x;
	gl_FragColor = vec4((s - texture2D(uB, q).x) * 0.25, 0.0, 0.0, 1.0);
}
)GLSL";
constexpr const char* kFluidGrad = R"GLSL(
void main() {  // uA the velocities, uB the pressure: no divergence left
	vec2 q = UV;
	float l = texture2D(uB, q - vec2(uPx.x, 0.0)).x, r = texture2D(uB, q + vec2(uPx.x, 0.0)).x, b = texture2D(uB, q - vec2(0.0, uPx.y)).x, t = texture2D(uB, q + vec2(0.0, uPx.y)).x;
	gl_FragColor = vec4(texture2D(uA, q).xy - 0.5 * vec2(r - l, t - b), 0.0, 1.0);
}
)GLSL";

// --- the reaction of CORAIL (Gray and Scott, 1983; the values of J. Pearson, 1993, and R. Munafo's maps) ------
constexpr const char* kReact = R"GLSL(
uniform float uSeedAll;
void main() {
	vec2 q = UV, asp = vec2(uRes.x / uRes.y, 1.0), x = vec2(uPx.x, 0.0), y = vec2(0.0, uPx.y);
	vec2 c = texture2D(uA, q).xy;
	vec2 s = 0.2 * (texture2D(uA, q + x).xy + texture2D(uA, q - x).xy + texture2D(uA, q + y).xy + texture2D(uA, q - y).xy)
	       + 0.05 * (texture2D(uA, q + x + y).xy + texture2D(uA, q - x - y).xy + texture2D(uA, q + x - y).xy + texture2D(uA, q - x + y).xy) - c;
	float f = uMode.x + uMode.z * (n2(q * asp * 3.0 + uTime * 0.05) - 0.5), k = uMode.y, a = c.x * c.y * c.y;
	c += vec2(0.21 * s.x - a + f * (1.0 - c.x), 0.105 * s.y + a - (f + k) * c.y);
	for (int i = 0; i < 8; i++) {
		if (float(i) >= uSpN) break;
		vec2 d = (q - uSp[i].xy) * asp; float g = smoothstep(uSp[i].z, uSp[i].z * 0.6, length(d) + 0.02 * n2(q * 60.0));
		c = mix(c, uSp[i].w > 0.5 ? vec2(1.0, 0.0) : vec2(0.45, 0.35), g);
	}
	if (uSeedAll > 0.5) c = mix(vec2(1.0, 0.0), vec2(0.45, 0.35), step(0.62, n2(q * asp * 14.0 + uTime * 9.0)) * step(0.5, n2(q * asp * 4.0 + uTime)));
	gl_FragColor = vec4(clamp(c, 0.0, 1.0), 0.0, 1.0);
}
)GLSL";

// --- the points and the lines -----------------------------------------------------------------
/// x, y in the image (-1..1), z the size in pixels.
constexpr const char* kSpriteVert = R"GLSL(#version 120
void main() { gl_Position = vec4(gl_Vertex.xy, 0.0, 1.0); gl_PointSize = gl_Vertex.z; gl_FrontColor = gl_Color; }
)GLSL";
constexpr const char* kSpriteFrag = R"GLSL(#version 120
void main() {
	float r = length(gl_PointCoord - vec2(0.5)) * 2.0;
	float a = (exp(-r * r * 18.0) * 1.6 + 0.35 * exp(-r * r * 3.5)) * smoothstep(1.0, 0.6, r);
	gl_FragColor = vec4(gl_Color.rgb * a * gl_Color.a, 1.0);
}
)GLSL";
/// x, y in the image, z across the line (-1..1).
constexpr const char* kBeamVert = R"GLSL(#version 120
varying float vT;
void main() { gl_Position = vec4(gl_Vertex.xy, 0.0, 1.0); vT = gl_Vertex.z; gl_FrontColor = gl_Color; }
)GLSL";
constexpr const char* kBeamFrag = R"GLSL(#version 120
varying float vT;
void main() { float a = exp(-vT * vT * 14.0) + 0.22 * exp(-vT * vT * 3.0); gl_FragColor = vec4(gl_Color.rgb * a * gl_Color.a * smoothstep(1.0, 0.7, abs(vT)), 1.0); }
)GLSL";
constexpr const char* kCloudFrag = R"GLSL(#version 120
void main() { float r = length(gl_PointCoord - vec2(0.5)) * 2.0; gl_FragColor = vec4(gl_Color.rgb * smoothstep(1.0, 0.2, r), 1.0); }
)GLSL";
/// The clouds: every vertex is four random numbers; the figure is computed on the card.
constexpr const char* kCloudCommon = R"GLSL(
uniform float uPxSize, uGain, uAspect;
void put(vec2 p, float size, vec3 c) {
	p = rot2(p * (1.0 + 0.05 * uKick), -uRot) - uShake;
	gl_Position = vec4(p.x * 2.0 / uAspect, p.y * 2.0, 0.0, 1.0);
	gl_PointSize = max(1.0, size * uPxSize); gl_FrontColor = vec4(c * uGain, 1.0);
}
)GLSL";
/// ATTRACT. 1 P. de Jong, 2 C. Pickover ("Clifford"), 3 E. Lorenz, 4 C. Pickover's in three dimensions.
constexpr const char* kAttractVert = R"GLSL(
void main() {
	vec4 s = gl_Vertex; float t = uTime * 0.11, v = 0.0; vec2 p; vec3 q = s.xyz * 2.0 - 1.0;
	float wa = (0.25 + uWarp) * 0.55;
	if (uVariant < 1.5) {
		vec4 k = uVariant < 0.5 ? vec4(1.4, -2.3, 2.4, -2.1) : vec4(-1.4, 1.6, 1.0, 0.7);
		k += (uVariant < 0.5 ? 1.0 : 0.45) * wa * vec4(sin(t), cos(t * 0.83), sin(t * 0.61 + 1.0), cos(t * 0.47)) + 0.10 * uMid * vec4(1.0, -1.0, 0.7, -0.7) + 0.06 * uKick * vec4(0.0, 1.0, -1.0, 0.0);
		vec2 z = q.xy, o = z;
		for (int i = 0; i < 14; i++) {
			o = z;
			z = uVariant < 0.5 ? vec2(sin(k.x * z.y) - cos(k.y * z.x), sin(k.z * z.x) - cos(k.w * z.y))
			                   : vec2(sin(k.x * z.y) + k.z * cos(k.x * z.x), sin(k.y * z.x) + k.w * cos(k.y * z.y)) * 0.95;
		}
		v = length(z - o) * 0.28; p = z * 0.24;
	}
	else {
		vec3 z = q, d = vec3(0.0);
		if (uVariant < 2.5) {  // forty flights, each point somewhere on one: lines, not dust
			float who = floor(s.x * 40.0), n = 25.0 + 124.0 * s.w, h = 0.013, rho = 28.0 + 8.0 * uMid + 6.0 * uKick, sd = h11(who) < 0.5 ? -1.0 : 1.0;
			z = vec3(sd * 8.5, sd * 8.5, 27.0) + (vec3(h11(who + 3.0), h11(who + 5.0), h11(who + 7.0)) - 0.5) * vec3(9.0, 9.0, 14.0) + sin(vec3(1.0, 1.3, 0.7) * t + who);
			for (int i = 0; i < 150; i++) {
				if (float(i) > n) break;
				d = vec3(10.0 * (z.y - z.x), z.x * (rho - z.z) - z.y, z.x * z.y - 2.6667 * z.z);
				z += d * h * min(1.0, n - float(i));
			}
			z = (z - vec3(0.0, 0.0, 26.0)) / 25.0; v = length(d) / 300.0 + s.w * 0.3;
		}
		else {
			vec4 k = vec4(2.24, 0.43, -0.65, -2.43) + wa * 0.5 * vec4(sin(t), cos(t * 0.8), sin(t * 0.6), cos(t * 0.5)) + 0.08 * uMid;
			vec3 o = z;
			for (int i = 0; i < 16; i++) { o = z; z = vec3(sin(k.x * z.y) - z.z * cos(k.y * z.x), z.z * sin(k.z * z.x) - cos(k.w * z.y), sin(z.x)); }
			v = length(z - o) * 0.25; z *= 0.52;
		}
		z.xy = rot2(z.xy, uTime * 0.25); z.yz = rot2(z.yz, 1.45 + 0.3 * sin(uTime * 0.13));
		float per = 1.0 / (1.6 + z.z); p = z.xy * per * 1.25; v += 0.15 * z.z;
	}
	p *= 0.65 + 0.75 * uZoom;
	float hot = step(0.988, fract(s.w * 31.7 + uHatN * 0.137)) * uHat;
	vec3 c = pal(v + uTime * 0.02) * (0.75 + 1.8 * exp(-pow(v * 3.0 - uKickT * 5.0, 2.0) * 6.0) * uRun) + 0.03;
	c = mix(c, pal(v + 0.5) * 1.6, uSnare * step(0.7, s.z));
	if (hot > 0.0) c += pal(0.15) * 5.0 * hot;
	put(p, 1.1 + 2.0 * hot, c * (uVariant < 2.5 ? 4.0 : 5.5));
}
)GLSL";
/// FOUGERE. The figures of the chaos game (M. Barnsley): each vertex draws its own branch.
constexpr const char* kFernVert = R"GLSL(
void main() {
	vec4 s = gl_Vertex; float m = uMid * (0.5 + uWarp), wind = 0.035 * sin(uTime * 0.9) * (0.5 + uWarp) + 0.05 * uBass * sin(uTime * 1.7), last = 0.0, gen = 0.0;
	vec2 z = vec2(0.0), n; float b = 0.04 + 0.03 * m + wind;
	float inst = uVariant < 0.5 ? floor(s.w * 7.0) : 0.0;
	b += uVariant < 0.5 ? 0.030 * (h11(inst + 3.0) - 0.5) + 0.01 * sin(uTime * 0.6 + inst) : 0.0;
	if (uVariant < 0.5) { z.y = 1.6 / (0.15 + b * b / 0.15); z.x = b * z.y / 0.15; }
	else if (uVariant < 1.5) z = vec2(0.0, 1.0);
	float a = 0.6 + 0.25 * m + wind * 2.0;
	for (int i = 0; i < 26; i++) {
		float r = h31(vec3(s.xy * 971.0, float(i) * 7.31 + s.z * 53.0));
		if (uVariant < 0.5) {
			if (r < 0.015) { n = vec2(0.0, 0.16 * z.y); last = 0.0; gen = 0.0; }
			else if (r < 0.80) { n = vec2(0.85 * z.x + b * z.y, -b * z.x + 0.85 * z.y + 1.6); gen += 1.0; }
			else if (r < 0.90) { n = vec2(0.2 * z.x - 0.26 * z.y, 0.23 * z.x + 0.22 * z.y + 1.6); last = 1.0; gen = 0.0; }
			else { n = vec2(-0.15 * z.x + 0.28 * z.y, 0.26 * z.x + 0.24 * z.y + 0.44); last = 2.0; gen = 0.0; }
		}
		else if (uVariant < 1.5) {
			vec2 c = r < 0.3333 ? vec2(0.0, 1.0) : (r < 0.6667 ? vec2(-1.0, -0.85) : vec2(1.0, -0.85));
			n = rot2(mix(z, c, 0.5 + 0.05 * m), wind * 1.2); last = c.x;
		}
		else if (uVariant < 2.5) {
			if (r < 0.06) { n = vec2(0.0, 0.5 * z.y); last = 0.0; }
			else if (r < 0.46) { n = 0.62 * rot2(z, a) + vec2(0.0, 0.42); last = 1.0; }
			else if (r < 0.86) { n = 0.62 * rot2(z, -a + wind) + vec2(0.0, 0.42); last = 2.0; }
			else { n = vec2(0.03 * z.x, 0.42 * z.y); last = 3.0; }
		}
		else {
			float g = 0.785 + 0.25 * m + wind;
			n = 0.7071 * rot2(z, g); last = r;
			if (r > 0.5) n = vec2(1.0 - n.x, -n.y);
		}
		z = n;
	}
	vec2 p; float depth = 0.0, light, hue;
	if (uVariant < 0.5) {  // a grove: seven ferns, the far ones smaller and darker
		depth = inst / 7.0; float sd = inst < 0.5 ? 0.0 : (mod(inst, 2.0) * 2.0 - 1.0);
		p = vec2(z.x * (mod(inst, 2.0) < 0.5 ? 1.0 : -1.0), z.y) * 0.094 * (1.0 - 0.55 * depth);
		p = rot2(p, -sd * (0.18 + 0.25 * h11(inst))) + vec2(sd * (0.18 + 0.62 * depth) + 0.1 * h11(inst + 9.0), -0.5 + 0.10 * depth);
		hue = 0.05 + 0.05 * last + z.y * 0.02 + depth * 0.12; light = (0.35 + 0.075 * z.y) * (1.0 - 0.75 * depth);
	}
	else if (uVariant < 1.5) { p = z * 0.46; hue = 0.1 * last + z.y * 0.15; light = 0.7; }
	else if (uVariant < 2.5) { p = vec2(z.x, z.y - 0.62) * 0.62; hue = 0.05 * last + z.y * 0.25; light = 0.45 + 0.5 * z.y; }
	else { p = (z - vec2(0.42, -0.08)) * 0.62; hue = last * 0.25 + z.x * 0.2; light = 0.75; }
	p *= 0.75 + 0.6 * uZoom;
	if (uVariant < 0.5) p.y -= 0.1 * (uZoom - 0.4);
	float sweep = exp(-pow((p.y + 0.55) - uKickT * 2.2, 2.0) * 30.0) * uRun;           // the kick: a light climbs the stems
	float dew = step(0.9965, fract(s.w * 77.7 + floor(uHatN) * 0.31)) * uHat;              // the hats: drops of dew
	vec3 c = pal(hue + uTime * 0.015) * light * (0.75 + 2.4 * sweep) + pal(hue + 0.45) * uSnare * 0.8 * step(0.5, fract(last * 0.5 + 0.25)) * light;
	c *= uVariant < 0.5 ? 15.0 : uVariant < 1.5 ? 5.0 : uVariant < 2.5 ? 5.0 : 7.0;
	c += (pal(0.2) + 0.4) * 12.0 * dew;
	put(p, (uVariant < 0.5 ? 1.5 - 0.5 * depth : 1.2) + 3.0 * dew, c);
}
)GLSL";

}  // namespace glsl
}  // namespace luciole
