const LM = {"drives": ["SOFT", "HARD", "RECTIFY", "DIGITAL", "SHAPER", "FUZZ", "FOLD", "TUBE", "STACK"], "plis": ["TRIANGLE", "SINE", "HALF", "WRAP", "STAGES"], "sources": ["259", "FM 2OP", "FORMANT", "808", "SINE", "PPG", "SUPERSAW", "CZ", "SYNC", "NOISE", "ADDITIVE", "DRONES", "DPO", "BIA", "RING", "EXT", "CHAOS", "LYRA", "ONDE", "RESONA"], "cerveaux": ["STEPS", "UNCERT", "RAIN", "FIREFLY", "CELLS", "PARROT"], "noms": {"259": [null, null, null, null, null, null, null, null], "FM 2OP": ["Index+", "Ratio", "Index", "Sustain", "Decay", null, "", ""], "FORMANT": ["Formant", "", "", "Barrel", "", null, "", ""], "808": ["Drive", "", "Click", "", "Ring", null, "", ""], "SINE": ["2nd Harm", "", "Octave", "", "", null, "", ""], "PPG": ["Wave", "Table", "", "", "", null, "", ""], "SUPERSAW": ["Detune", "", "Sub", "", "", null, "", ""], "CZ": ["DCW", "Wave", "", "", "", null, "", ""], "SYNC": ["Sync", "", "Master", "", "", null, "", ""], "NOISE": ["Narrow", "", "Plain", "", "", null, "", ""], "ADDITIVE": ["Slope", "Morph", "Stretch", "Even", "", null, "", ""], "DRONES": ["Blow", "Reed", "Musette", "Drone", "", null, "", ""], "DPO": ["Fold", "B Ratio", "FM B>A", "Shape", "Angle", null, "", ""], "BIA": ["Harm", "Mode", "Fold", "Morph", "Decay", null, "", ""], "RING": ["Chaos", "Ratio", "Ring", "Shape", "Speed", null, "", ""], "EXT": ["Excite", "From", "Mallet", "Input", "", "Dry", "", ""], "CHAOS": ["Chaos", "Attract", "Lock", "Smooth", "", null, "", ""], "LYRA": ["Sharp", "Delay", "Mod", "Tail", "Loop", null, "Dist", "Hyper"], "ONDE": ["Position", "Table", "Fold", "Symmtry", "Detune", null, "", ""], "RESONA": ["Bright", "Model", "Breath", "Struct", "Damping", null, "", ""]}, "propres": {"259": ["Fold", "ModRat", "ModIndx", "Symmtry"], "FM 2OP": ["Ratio", "Index", "Decay", "Sustain"], "FORMANT": ["Formant", "Barrel", "", ""], "808": ["Ring", "Click", "Drive", ""], "SINE": ["2nd Harm", "Octave", "", ""], "PPG": ["Wave", "Table", "", ""], "SUPERSAW": ["Detune", "Sub", "", ""], "CZ": ["DCW", "Wave", "", ""], "SYNC": ["Sync", "Master", "", ""], "NOISE": ["Narrow", "Plain", "", ""], "ADDITIVE": ["Slope", "Morph", "Stretch", "Even"], "DRONES": ["Blow", "Reed", "Musette", "Drone"], "DPO": ["Fold", "FM B>A", "B Ratio", "Shape"], "BIA": ["Harm", "Morph", "Fold", "Mode"], "RING": ["Chaos", "Ratio", "Ring", "Speed"], "EXT": ["From", "Excite", "Mallet", "Input"], "CHAOS": ["Chaos", "Attract", "Lock", "Smooth"], "LYRA": ["Sharp", "Mod", "Loop", "Tail"], "ONDE": ["Position", "Table", "Fold", "Symmtry"], "RESONA": ["Bright", "Model", "Breath", "Struct"]}, "ext": ["AUTO", "IN", "FORET", "RACINE", "CANOPEE", "CHANT", "BRUME", "ORAGE", "RECOLTE", "VOX"], "modDest": ["FM", "TIMBRE", "AM", "FM+TIMB"], "modForme": ["SAW", "SQUARE", "TRI"], "porte": ["BLOP", "PLUCK", "OPEN"], "corps": ["WOOD", "METAL", "GLASS", "SKIN", "WATER", "STRING"], "sens": ["FWD", "BACK", "PING", "RANDOM"], "hauteur": ["STORED", "FLUCT", "DRIFT", "BITS"], "gouttes": ["BUBBLE", "PLOP", "GLUG", "RILL", "LEAF"], "portes": ["292", "GLOW", "BONGO", "VCA"], "corps2": ["PLONK", "BOWL", "HANDPAN", "BELL", "GONG", "KALIMBA", "CUP", "BAMBOO"], "modeles": ["ORIG", "LADDER", "303", "MS-20", "POLIVOKS", "SEM", "WASP", "JUPITER", "PROPHET", "POLYSIX", "ODYSSEY", "LOPASS G", "FORMANT", "HP 24", "BANDPASS", "BELGRAD", "CLEAN 12", "CLEAN 24", "HP 12", "BP 12", "NOTCH", "COMB+", "COMB-", "VOWEL", "MORPH", "SCREAM", "SYNTHI"], "programmes": ["SMHALL B", "VOCPLATE", "LGHALL B", "CHAMBER", "PERCPLAT", "SMHALL A", "ROOM A", "CD PLATE"], "pression": ["BUSY", "TIMBRE", "DECAY", "BODY", "DROP", "SPACE", "ECHO", "OFF"], "suit": ["OFF", "STRONG", "ALL"], "cote": ["BOTH", "LEFT", "RIGHT"], "styles": ["MINIMAL", "AMBIENT", "DUB", "TECHNO", "PSY", "FOREST", "GLITCH", "BELLS", "TEKNO", "HRDTECHN", "GOA", "FULL-ON", "DARKPSY", "HI-TECH", "PSYCHILL", "DOWNTMPO", "TRIBE", "HARDTEK", "HARDCORE", "MENTAL", "ACIDCORE", "FREE"], "cible": ["NOTES", "SOUND", "ALL"], "mut": ["ALL", "NOTES", "RHYTHM", "ACCENTS", "FILL", "SEED", "SOUND"], "departs": ["drop", "bubble", "blop", "bip", "bell", "pluck", "cricket", "glitch", "texture"], "lfoVitesse": ["4 BAR", "2 BAR", "1 BAR", "1/2", "1/4", "1/8", "1/16", "1/2T", "1/4T", "1/8T", "1/4D", "1/8D", "0.05Hz", "0.1Hz", "0.2Hz", "0.5Hz", "1Hz", "2Hz", "4Hz", "8Hz"], "lfoForme": ["SINE", "TRI", "RAMP", "SQUARE", "RANDOM", "SMOOTH"], "climats": ["Morning dew", "Cave", "Tin roof", "Night swamp", "Greenhouse", "Tropical", "Under canopy", "Bamboo", "Min dots", "Min wood", "Min glass"]};
{
const B = (l) => l.join("|"),
suite = (a, b, f = (i) => i) =>
Array.from({ length: b - a + 1 }, (_, i) => f(a + i)).join("|"),
plus = (i) => (i > 0 ? "+" : "") + i;
const TEINTES = [
"#6FC3F2",
"#5FD6C4",
"#63D39A",
"#8AD077",
"#B4D46A",
"#D8CB74",
"#8FA0F4",
"#C093EE",
]; // bleus d'aube, verts mouillés, une orchidée : kVoiceHue, adoucis
const cle = (v, k) => "rosee" + (v ? v + 1 : "") + "." + k,
G = (k) => S["rosee." + k],
P_ = (v, k) => S[cle(v, k)];
const NV = 8,
etat = Array.from({ length: NV }, () => ({
mu: 0,
so: 0,
son: "",
}));
const CERV = {
STEPS: ["SLen", "SRate", "SDir", "SGate", "STrans", "SSpread"],
UNCERT: ["UMutate", "UBits", "USrc", "URange", "UFluct", "URate"],
RAIN: ["RRate", "RGrav", "RBounce", "RLeaves", "RSplash", "RSpread"],
FIREFLY: ["FRate", "FCouple", "FDetune", "FCount", "FStartle"],
CELLS: ["USrc", "UBits", "URange", "UMutate", "URate"],
PARROT: ["USrc", "UBits", "STrans", "FCount", "SSpread", "URate"],
};
const MOTS_ = {
UNCERT: {
UMutate: "Mutate",
UBits: "Loop Length",
USrc: "Pitch From",
URate: "Rate",
STrans: "Transpose",
},
STEPS: { STrans: "Transpose", SSpread: "Spread" },
CELLS: { USrc: "Rule", UBits: "Cells", UMutate: "Flip", URate: "Rate" },
PARROT: {
USrc: "Listens To",
UBits: "Waits",
STrans: "Transpose",
FCount: "Says It",
SSpread: "Vary",
URate: "Rate",
},
FIREFLY: { FCount: "Flies" },
};
const CHOIX_SRC = {
UNCERT: LM.hauteur,
CELLS: ["R30", "R54", "R110", "R150"],
PARROT: ["LEFT", "RIGHT", "ALL", "HAND"],
};
const SRC8 = [
"Timbre",
"Ratio",
"Index",
"Symmetry",
"Order",
"Osc",
"ModDest",
"ModShape",
],
NOMS8 = [
"Timbre",
"Mod Ratio",
"Mod Index",
"Symmetry",
"Order",
"Osc Level",
"Mod Moves",
"Mod Shape",
];
const cerveau = (v) => LM.cerveaux[P_(v, "Brain").v],
source_ = () => LM.sources[V("Source")];
const tait = (v) => etat[v].mu || (etat.some((q) => q.so) && !etat[v].so);
const rowsR = [...LM.sources.map((s) => "OSCILLATOR  /  " + s), ...LM.corps2.map((s) => "STRUCK  /  " + s), ...[...LM.gouttes, "RISE"].map((s) => "WATER  /  " + s), "NOISE  /  BURST", "GRAINS  /  CLOUD"];
const macrosR = [1,2,3,4,5,6,7,8].map((i) => "AtM" + i);
const INS_ = (n, c) => INSERT(n, c, 1);
// what the machine says: ICI_ its climate, the word of its weather, the sounds its voices started from (state); VIF_ what moves in
// its lanes (live), read some twenty times a second and drawn in the groups "rv" alone
let ICI_ = { n: 1, cl: "", w: "", so: [], vo: [] }, VIF_ = { d: -1, v: [] };
const PASSE_ = Array.from({ length: NV }, () => []); // the last lines of a voice of CELLS, as they came
const sonDe = (v) => LM.departs[ICI_.so[v]] || "";
const h1 = (a, b = 0) => {
const q = Math.sin(a * 127.1 + b * 311.7) * 43758.5453;
return q - Math.floor(q);
};
const halo = (x, y, r, c, op) =>
C(x, y, r, c, `opacity="${f1(op * 100) / 100}" filter="url(#lu)"`);
const larme = (x, y, s, c, op = 1) =>
`<path d="M${f1(x)} ${f1(y - s * 1.6)}C${f1(x + s * 0.35)} ${f1(y - s * 0.7)} ${f1(x + s)} ${f1(y - s * 0.2)} ${f1(x + s)} ${f1(y + s * 0.25)}A${f1(s)} ${f1(s)} 0 0 1 ${f1(x - s)} ${f1(y + s * 0.25)}C${f1(x - s)} ${f1(y - s * 0.2)} ${f1(x - s * 0.35)} ${f1(y - s * 0.7)} ${f1(x)} ${f1(y - s * 1.6)}Z" fill="${c}" opacity="${f1(op * 100) / 100}"/>` +
C(
x - s * 0.35,
y + s * 0.05,
Math.max(0.7, s * 0.24),
"#FFFFFF",
`opacity="${f1(op * 70) / 100}"`,
);
const onde_ = (x, y, l, u, c) =>
u < 0 || u > 1
? ""
: `<ellipse cx="${f1(x)}" cy="${f1(y)}" rx="${f1(l * (0.25 + 0.75 * u))}" ry="${f1(l * 0.26 * (0.25 + 0.75 * u))}" fill="none" stroke="${c}" stroke-width="${f1(2.4 - 1.4 * u)}" opacity="${f1((1 - u) * 100) / 100}"/>`;
/// Voice `v` as it plays, from what the machine says of it: its bits, its leaves and its drops, its fireflies, its cells, its last strike.
function vie(v, X, Y, w, h, grand = 0) {
const c = TEINTES[v], d = VIF_.v[v] || {}, ce = LM.cerveaux[d.c] || cerveau(v), cx = X + w / 2, rh = h / 8, row = (r) => Y + h - (r + 0.5) * rh, clair = mel(c, "#FFFFFF", 0.55), l = Math.min(w * 0.38, 70), bit = (i) => ((d.b || 0) >> i) & 1;
let o = "", rangs = 1;
if (ce == "RAIN") {
o += L(`M${f1(X + 6)} ${f1(Y + h - 3)}H${f1(X + w - 6)}`, c, 1.6, 0.4);
for (let r = 0; r < 8; r++) if (((d.l || 0) >> r) & 1) { const y = row(r) + rh * 0.25;
o += `<path d="M${f1(cx - l)} ${f1(y + 5)}C${f1(cx - l * 0.4)} ${f1(y - 6)} ${f1(cx + l * 0.5)} ${f1(y - 5)} ${f1(cx + l)} ${f1(y + 3)}C${f1(cx + l * 0.4)} ${f1(y + 8)} ${f1(cx - l * 0.4)} ${f1(y + 9)} ${f1(cx - l)} ${f1(y + 5)}Z" fill="#5E9A63" opacity=".55"/>` + L(`M${f1(cx - l)} ${f1(y + 5)}Q${f1(cx)} ${f1(y)} ${f1(cx + l)} ${f1(y + 3)}`, "#A8D8A0", 1, 0.5); }
for (const y of d.y || []) { const q = row(lim(y / 100, -0.4, 7.4)); o += L(`M${f1(cx)} ${f1(Math.max(Y, q - rh * 1.4))}V${f1(q - 9)}`, c, 1.4, 0.35) + larme(cx, q - 4, grand ? 10 : 6.5, c); }
if (d.s) o += onde_(cx, row(d.s[0]) + rh * 0.25, l * 0.9, d.s[1] / 100, clair);
} else if (ce == "FIREFLY") {
const n = (d.f || []).length, co = P_(v, "FCouple").v;
for (let i = 0; i < 9; i++) { const x = X + 8 + ((w - 16) * i) / 8, q = 12 + 22 * h1(i, v); o += L(`M${f1(x)} ${f1(Y + h)}Q${f1(x + 3)} ${f1(Y + h - q * 0.6)} ${f1(x + 9 * (h1(i, v + 3) - 0.5))} ${f1(Y + h - q)}`, "#5E9A63", 2, 0.4); }
(d.f || []).forEach(([r, g], i) => { const lu = g / 100, x = cx + (i - (n - 1) / 2) * Math.min(w * 0.26, 90), y = row(r), z = grand ? 13 : 7; o += halo(x, y, z * (1.1 + 1.6 * lu), c, 0.25 + 0.15 * co + 0.6 * lu) + C(x, y, z * (0.45 + 0.55 * lu), lu > 0.4 ? "#FFFFFF" : c, `opacity="${f1((0.45 + 0.55 * lu) * 100) / 100}"`); });
} else if (ce == "UNCERT") {
const n = d.z || P_(v, "UBits").v + 2, r = Math.min(w, h) * (grand ? 0.4 : 0.37), cy = Y + h / 2; rangs = 0;
o += C(cx, cy, r, "none", `stroke="${c}" stroke-width="1.4" opacity=".3"`) + C(cx, cy, r * 0.62, "none", `stroke="${c}" stroke-width="1" opacity=".18"`);
for (let i = n - 1; i >= 0; i--) { const a = (i / n) * 2 * Math.PI, x = cx + r * Math.sin(a), y = cy - r * Math.cos(a), on = bit(i), R_ = Math.min(grand ? 17 : 9.5, (2.5 * r) / n); o += i ? C(x, y, on ? R_ : R_ * 0.36, on ? c : K.fil, on ? "" : 'opacity=".8"') : (on ? halo(x, y, R_ + 5, clair, 0.9) : "") + C(x, y, R_ + 1.5, on ? "#FFFFFF" : "none", on ? "" : 'stroke="#FFF" stroke-width="1.6"'); }
if (d.g) o += T(cx, cy + (grand ? 10 : 6), d.n, grand ? 30 : 17, INK, "middle", `opacity="${f1(35 + 0.65 * d.g) / 100}"`);
} else if (ce == "CELLS") {
const n = d.z || P_(v, "UBits").v + 2, nl = grand ? 12 : 8, pw = Math.min((w - 12) / n, 22), ph = h / nl, x0 = cx - (pw * n) / 2, H = PASSE_[v].slice(-nl); rangs = 0;
H.forEach((li, z) => { for (let i = 0; i < n; i++) { const b = (li >> i) & 1; o += R(x0 + (n - 1 - i) * pw + 1, Y + (nl - H.length + z) * ph + 1.5, pw - 2, ph - 3, 3, b ? (z == H.length - 1 ? clair : c) : K.fil, `opacity="${b ? f1(20 + (80 * (z + 1)) / H.length) / 100 : 0.16}"`); } });
} else if (ce == "PARROT") {
const q = ["LEFT", "RIGHT", "ALL", "HAND"][P_(v, "USrc").v];
for (let r = 0; r < 8; r++) { const on = bit(r); o += R(cx - l * 0.8, row(r) - rh * (on ? 0.3 : 0.08), l * 1.6, rh * (on ? 0.6 : 0.16), 3, on ? c : K.fil, on ? "" : 'opacity=".6"'); }
o += T(cx, Y + 12, "HEARS " + (q == "HAND" ? "YOUR HAND" : q == "ALL" ? "ALL VOICES" : "VOICE " + (mod(v + (q == "LEFT" ? -1 : 1), NV) + 1)), 11.5, DIM, "middle");
} else {
const P = SEQ.R[v], n = P_(v, "SLen").v + 1, pw = (w - 12) / n, pos = marche ? ouJoue(P) : -1, mx = Math.max(7, ...P.slice(0, n).map((z) => versDeg(z.s))), yd = (z) => Y + h - 10 - (lim(versDeg(z.s), 0, mx) / mx) * (h - 24); let av = null; rangs = 0;
for (let i = 0; i < n; i++) { const z = P[i], x = X + 6 + (i + 0.5) * pw; if (z.on) { if (av) o += L(`M${f1(av[0])} ${f1(av[1])}L${f1(x)} ${f1(yd(z))}`, c, 1.2, 0.35); av = [x, yd(z)]; } }
for (let i = 0; i < n; i++) { const z = P[i], x = X + 6 + (i + 0.5) * pw, r = lim(pw * 0.42, 2.4, 9) * (0.6 + 0.4 * (z.v / 127)), vif = i == pos; o += !z.on ? C(x, Y + h - 10, vif ? 3 : 1.7, vif ? "#FFF" : K.fil) : (vif ? halo(x, yd(z), r + 5, clair, 0.9) : "") + C(x, yd(z), r, vif ? "#FFFFFF" : z.p < 100 ? "none" : c, z.p < 100 && !vif ? `stroke="${c}" stroke-width="1.5"` : ""); }
}
if (rangs) { for (let r = 0; r < 8; r++) if (((d.h || 0) >> r) & 1) o += halo(cx, row(r), rh * 0.55, "#FFFFFF", 0.6); // its strikes, and the last one as it rings: near or far, left or right
if (d.g) o += `<ellipse cx="${f1(cx + (w * 0.36 * d.x) / 100)}" cy="${f1(row(d.r))}" rx="${f1(l * (0.2 + 0.7 * (1 - d.g / 100)) * (1 - d.a / 250))}" ry="${f1(l * 0.5 * (0.2 + 0.7 * (1 - d.g / 100)) * (1 - d.a / 250))}" fill="none" stroke="${clair}" stroke-width="1.6" opacity="${f1((25 + 0.65 * d.g) * (1 - d.a / 180)) / 100}"/>` + T(X + 4, Y + 11, d.n, 11.5, INK, "start", `opacity="${f1(35 + 0.65 * d.g) / 100}"`); }
return o + (ICI_.vo[v] ? T(X + w - 2, Y + 11, ICI_.vo[v] == 2 ? "V/OCT+" : "V/OCT", 11, c, "end") : "");
}
let vifs = []; // what moves between two steps: a group a voice, drawn again alone
let montant = true; // the day rises or falls: the machine says how high it is
const jourVif = (X, Y) => { if (VIF_.d < 0) return ""; const v = lim(VIF_.d / 200, 0, 1), a = Math.asin(2 * v - 1) / (2 * Math.PI), u = mod(montant ? a : 0.5 - a, 1); return halo(X(u), Y(u), 13, v >= 0.5 ? "#FFE9B0" : "#9FB6D8", 0.8) + C(X(u), Y(u), 8, v >= 0.5 ? "#FFF3D0" : "#C8D6EC"); };
const groupe = (f, plus = "") => { vifs.push(f); return `<g id="rv${vifs.length - 1}" pointer-events="none"${plus}>${f()}</g>`; };
const vivant = (v, X, Y, w, h, grand) => groupe(() => vie(v, X, Y, w, h, grand), tait(v) ? ' opacity="0.28"' : "");
if (typeof document != "undefined") listen("cadre", () => {
if (document.hidden || m != "rosee" || !vifs.length) return;
const r = String(sylve.act("live", "", 0)); if (r[0] != "1" || r.length < 9) return;
const la = VIF_.d; VIF_ = JSON.parse(r.slice(1)); if (VIF_.d != la) montant = VIF_.d > la;
VIF_.v.forEach((d, v) => { const L_ = PASSE_[v]; if (d.c != 4) L_.length = 0; else if (L_[L_.length - 1] !== d.b) { L_.push(d.b); if (L_.length > 12) L_.shift(); } });
vifs.forEach((f, i) => { const g = $("#rv" + i); if (g) g.innerHTML = f(); });
});
const ouvre = (v) => {
e().ed = v;
},
frappe = (v, s = 0) => {
essaie({ ...vide(), on: 1, s, v: 100 }, 4); // its octave is in the note of its line already (publishSteps)
};
const prendSon = (v, k) => demande("sound", v + 16 * k);
const NOMV = (v) => v + 1 + "  " + (sonDe(v) || etat[v].son).toUpperCase();
const ecrisIci = (P, v) => {
P_(v, "Brain").v = 0;
if (P) {
P.on = 1;
P.s = plume;
}
};
const attrape = (v) => demande("caught", v);
const VERBES_ = ["seed", "seeds", "double", "copy", "caught", "clear"];
const mVoix = (v) => (i) => demande(VERBES_[i], v);
const MENUV = [
"Another seed for this voice",
"Another seed for every voice",
"Double its steps",
"Copy it to the next voice",
"Its last bar into its steps",
"Clear its steps",
];
const PAS_ = [
"NOTE",
"VELOCITY",
"CHANCE",
"LENGTH",
"REPEATS",
"TIMBRE",
"ACCENT",
"SLIDE",
"TIE",
"CONDITION",
];
let adapte = () => {
delete VAL.TIMING;
delete VAL.ENVELOPE;
VAL.LENGTH = {
u: (n) => ((n.du || 1) - 1) / 15,
t: (n) => (n.du || 1) + ((n.du || 1) > 1 ? " steps" : " step"),
p: (n, u) => (n.du = 1 + Math.round(lim(u, 0, 1) * 15)),
};
VAL.REPEATS = {
u: (n) => (n.r - 1) / 3,
t: (n) => (n.r > 1 ? "x" + n.r : "once"),
p: (n, u) => (n.r = 1 + Math.round(lim(u, 0, 1) * 3)),
};
VAL.TIMBRE = {
u: (n) => ((n.ti || 0) + 64) / 127,
t: (n) => (n.ti ? signe(n.ti) : "sound's"),
p: (n, u) => (n.ti = Math.round(lim(u, 0, 1) * 127) - 64),
};
adapte = () => {};
};
function ciel(r) {
const { x, y, h } = r,
w = 190,
j = G("Day").v ? 0.72 : 0.45,
u = G("Weather").v,
cl = mel(mel("#0E1626", "#3A5C86", j), "#8FC2E6", 0.12);
let o =
`<defs><linearGradient id="ciel" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="${cl}"/><stop offset=".75" stop-color="${mel(cl, "#0B0F16", 0.72)}"/><stop offset="1" stop-color="#0C1118"/></linearGradient><clipPath id="cciel"><rect x="${x}" y="${y}" width="${w}" height="${h}" rx="12"/></clipPath></defs>` +
R(x, y, w, h, 12, "url(#ciel)");
let g =
C(
x + w - 38,
y + 64,
17,
"#EAF4FF",
`opacity="${f1((1 - u) * 60) / 100 + 0.12}"`,
) +
C(
x + w - 38,
y + 64,
27,
"none",
'stroke="#EAF4FF" stroke-width="1" opacity=".15"',
);
const n = Math.round(4 + 64 * u),
eau = y + h - 36 - (h - 190) * 0.6 * u;
for (let i = 0; i < n; i++) {
const X = x + 8 + (w - 16) * h1(i, 1),
Y = y + 84 + (eau - y - 92) * h1(i, 2),
l = 4 + 22 * u * (0.5 + 0.5 * h1(i, 3));
g +=
u < 0.15
? larme(X, Y, 2.6, "#BFE2F8", 0.8)
: L(
`M${f1(X)} ${f1(Y)}l${f1(-l * 0.16)} ${f1(l)}`,
"#BFE2F8",
1.5,
0.25 + 0.45 * h1(i, 4),
);
}
g +=
`<path d="M${x} ${f1(eau)}q${w / 4} -7 ${w / 2} 0t${w / 2} 0V${y + h}H${x}Z" fill="${K.acc}" opacity=".3"/>` +
L(`M${x} ${f1(eau)}q${w / 4} -7 ${w / 2} 0t${w / 2} 0`, K.hi, 2.4, 0.9);
o += `<g clip-path="url(#cciel)" pointer-events="none">${g}</g>`;
return (
o +
T(
x + 14,
y + 22,
"CLIMATE " + ICI_.n,
11.5,
"#C8DDF0",
"start",
'letter-spacing="1.4"',
) +
T(
x + 14,
y + 43,
ICI_.cl.toUpperCase(),
17,
INK,
"start",
'letter-spacing="1"',
) +
T(x + 14, y + 68, ICI_.w.toLowerCase(), 19, "#DCEBF7") +
T(
x + 14,
y + h - 14,
"ENERGY  " + Math.round(u * 100) + " %",
13,
"#DCEBF7",
) +
zone(
{
h: "The weather: drag up, from dew to storm. Every voice plays more.",
v0: () => G("Weather").v,
tire: (dy, dx, d) =>
(G("Weather").v = lim(d.v0 + dy / (h * 0.8), 0, 1)),
roule: (s) => (G("Weather").v = lim(G("Weather").v + s * 0.02, 0, 1)),
menu: () => ouvreMv("Weather", x + 90, y + h),
},
R(x, y, w, h, 12, "transparent"),
"n",
)
);
}
function voix(r) {
const { x, y, w, h } = r,
x0 = x + 198,
p = (w - 198) / NV;
vifs = [];
let o = ciel(r);
for (let v = 0; v < NV; v++) {
const X = x0 + v * p,
W_ = p - 6,
on = e().ed == v,
c = TEINTES[v],
q = etat[v],
ce = P_(v, "Brain"),
yd = y + 66,
hd = h - 66 - 38,
pan = P_(v, "Pan"),
ni = P_(v, "Level");
o +=
zone(
{
h: `Voice ${v + 1}: click to hear it and open its knobs below. Drag up or down for its level, sideways for left or right. Right click: copy, double, empty.`,
v0: () => {
ouvre(v);
return { n: ni.v, p: pan.v };
},
tire: (dy, dx, d) => {
const z = d.v0;
z.s = z.s || (Math.abs(dx) > Math.abs(dy) ? "p" : "n");
if (z.s == "p") pan.v = lim(z.p + dx / 300, 0, 1);
else ni.v = lim(z.n + dy / 150, 0, 1);
q.dit = z.s;
},
fin: (b) => {
q.dit = 0;
if (!b) frappe(v);
},
roule: (s, maj) =>
(ni.v = lim(ni.v + s * (maj ? 0.002 : 0.02), 0, 1)),
menu: () => {
ouvre(v);
menu = {
x: X + 10,
y: y + 60,
w: 220,
o: MENUV,
i: -1,
f: mVoix(v),
};
},
},
R(
X,
y,
W_,
h,
12,
on ? mel(K.c2, c, 0.2) : K.c2,
on ? `stroke="${c}" stroke-width="1.8"` : "",
),
"p",
) +
R(
X + 12,
y,
W_ - 24,
2.4,
1.2,
c,
`opacity="${tait(v) ? 0.3 : 1}" pointer-events="none"`,
);
o +=
C(
X + 17,
y + 20,
5.5,
tait(v) ? "none" : c,
`stroke="${c}" stroke-width="2" pointer-events="none"`,
) +
T(X + 30, y + 25, NOMV(v), 14, tait(v) ? FAINT : INK) +
bouton(
X + W_ - 54,
y + 9,
22,
21,
"M",
q.mu,
() => {
q.mu = !q.mu;
},
{ s: 11.5, h: "Mute voice " + (v + 1) },
) +
bouton(
X + W_ - 29,
y + 9,
22,
21,
"S",
q.so,
() => {
q.so = !q.so;
},
{ s: 11.5, h: "Hear voice " + (v + 1) + " alone" },
);
o += liste(
X + 8,
y + 36,
W_ - 16,
24,
LM.cerveaux[ce.v],
MENU(
X + 8,
y + 34,
W_ - 16,
LM.cerveaux,
(i) => {
ce.v = i;
ouvre(v);
vaA("SEQ", "BRAIN");
},
ce.v,
),
{
s: 12.5,
c,
h: "Its brain, what decides its notes: written steps, a loop of bits, rain, fireflies, cells, or a parrot that repeats another voice",
},
);
o += vivant(v, X + 8, yd, W_ - 16, hd, 0);
const yl = y + h - 24,
lx = X + 14,
lw = W_ - 28;
o += curseur(
lx,
yl,
lw,
ni.v,
(u) => {
ouvre(v);
ni.v = u;
},
tait(v) ? K.fil : c,
);
if (q.dit)
o += T(
X + W_ / 2,
yl - 12,
q.dit == "n"
? "LEVEL " + Math.round(ni.v * 100) + " %"
: Math.abs(pan.v - 0.5) < 0.01
? "CENTER"
: (pan.v < 0.5 ? "LEFT " : "RIGHT ") +
Math.round(Math.abs(pan.v - 0.5) * 200),
13,
INK,
"middle",
);
if (P_(v, "Freeze").v || G("FreezeAll").v)
o +=
R(
X + W_ / 2 - 34,
yd + 2,
68,
19,
5,
K.noir,
'opacity=".85" pointer-events="none"',
) + T(X + W_ / 2, yd + 16, "FROZEN", 12, "#BFE2F8", "middle");
}
return o;
}
function pasDe(r, vue) {
adapte();
const v = e().ed,
P = SEQ.R[v],
ce = cerveau(v),
c = TEINTES[v];
vifs = [];
const degr = `<defs><radialGradient id="rgv" cx=".36" cy=".28" r=".85"><stop offset="0" stop-color="${mel(c, "#FFFFFF", 0.6)}"/><stop offset=".58" stop-color="${c}"/><stop offset="1" stop-color="${mel(c, "#000000", 0.38)}"/></radialGradient></defs>`;
const grille = (q) =>
vue == "LINE"
? vueLigne(q, P, { de: 0 }).replaceAll("url(#disq)", "url(#rgv)")
: vueSteps(q, P, { de: 0, rangs: 2, liste_: PAS_, gr: "rgv" });
if (!PAS_.includes(param)) param = "NOTE";
if (!VAL[bar]) bar = "VELOCITY";
if (ce == "STEPS") return degr + grille(r);
const { x, y, w, h } = r,
hb = 34,
cel = (px, py) => {
const n_ = vue == "LINE" ? nVus() : 16, i = lim(Math.floor(((px - x - GO) * n_) / (w - GO)), 0, n_ - 1); // one row at their pitch, or two of sixteen
return vue != "LINE" && py > y + h / 2 ? i + 16 : i;
};
return (
degr +
`<g opacity=".09" pointer-events="none">${grille(r)}</g>` +
vivant(v, x + 250, y + 46, w - 500, h - 56, 1) +
zone(
{
h: "Click a step to write it: the voice then plays its steps, not its brain any more",
v0: () => 0,
fin: (b, d) => {
if (!b) {
const i_ = cel(d.x, d.y);
ecrisIci(P[i_], v);
retient(P[i_], i_);
P_(v, "SLen").v = Math.max(P_(v, "SLen").v, 7, i_); // long enough to play it
}
},
},
R(
x,
y,
w,
h,
12,
"transparent",
`stroke="${c}" stroke-width="1.2" stroke-opacity=".4"`,
),
"p",
) +
R(x + w / 2 - 330, y + 8, 660, hb, 10, K.bulle) +
T(
x + w / 2 - 316,
y + 30,
`VOICE ${v + 1} PLAYS ITS ${{ UNCERT: "LOOP OF BITS", RAIN: "RAIN", FIREFLY: "FIREFLIES", CELLS: "CELLS", PARROT: "PARROT" }[ce]}`,
15,
c,
"start",
'letter-spacing="1"',
) +
bouton(
x + w / 2 - 14,
y + 11,
206,
28,
"WRITE WHAT IT JUST PLAYED",
0,
() => attrape(v),
{
s: 12.5,
h: "Its last bar becomes steps, to change one by one",
},
) +
bouton(
x + w / 2 + 200,
y + 11,
122,
28,
"USE ITS STEPS",
0,
() => {
P_(v, "Brain").v = 0;
},
{ s: 12.5, h: "Leave this brain: the voice plays the written steps" },
)
);
}
for (const s in LM.propres) LM.propres[s] = LM.propres[s].map((t) => ({ ModRat: "Mod Ratio", ModIndx: "Mod Index", Symmtry: "Symmetry" })[t] || t); // les mots coupés du petit écran, en entier
NEUVES.rosee = {
nom: "ROSÉE",
teinte: "#8CC8E8",
n: NV,
son: LM.departs.slice(0, 8),
vues: ["VOICES", "STEPS", "LINE"],
oct: 4,
lo: -2,
hi: 19,
sansBend: 1,
xJeu: 868,
sansDefil: () => true,
enRangs: () => false,
huitSon: () => V("MainRow") >= rowsR.length ? macrosR : null,
huit: [
"Density",
"Octave",
"Timbre",
"Decay",
"Body~Body",
"Drop",
"Echo~To Its Echo",
"Space~To Its Reverb",
],
mv: { Timbre: [{ s: "LFO 1", a: 0.2 }] },
ditVues: {
VOICES: "The eight voices at once, what each one does",
STEPS: "The steps of the open voice, 32 at most",
LINE: "The same steps, at their pitch",
},
aide: {
SOURCE: "where the sound comes from: oscillator, struck body, drop of water",
FILTER: "the gate that opens at each hit, then the filter",
FX: "its echo, its reverb, the effects",
SEQ: "the brain of the voice, how the notes are written",
},
setup: { sons: [["THIS CLIMATE", null, BANQUE]] },
ong: {
SOURCE: {
SOUND: [
["SOURCE", "rowsR", ["MainRow~Source=" + B(rowsR)]],
["BLEND", null, ["Osc~Osc Level:.8", "Body~Struck:0", "Drop~Water:0", "Noise~Noise:0", "Grains~Grains:0", "AtLevel~Atelier:0"]],
[
"PITCH", null, [
`Source=${B(LM.sources)}`,
`Octave=${suite(-3, 3, plus)}`,
`Tune=${suite(-7, 7, plus)}`,
]],
],
OSCILLATOR: [
["OSCILLATOR","onde",[
`ModDest~Mod Moves=${B(LM.modDest)}`,
`ModShape~Mod Shape=${B(LM.modForme)}`,
"Timbre:.25",
"Ratio~Mod Ratio:.6",
"Index~Mod Index:.15",
"Symmetry:1",
"Order:.5",
],
],
[
"KEPT FOR THIS SOURCE ONLY",
null,
[
"Own1~Own 1:.5",
"Own2~Own 2:.5",
"Own3~Own 3:.5",
"Own4~Own 4:.5",
],
],
],
STRUCK: [
[
"A BODY THAT IS STRUCK",
"corps",
[
`BodyKind~Kind=${B(LM.corps2)}`,
`BType~Made Of=${B(LM.corps)}`,
`BTune~Body Tune=${suite(-24, 24, plus)}`,
"BDecay~Decay:.5",
"BTone~Tone:.5",
"BInharm~Inharmonic:.5",
],
],
[
"THE MALLET",
null,
["BPos~Where:.25", "BHard~Hardness:.5", "BNoise~Noise:0"],
],
],
"WATER + MORE": [
[
"WATER DROP",
"goutte",
[
`DropKind~What Falls=${B(LM.gouttes)}`,
"Rise:.3",
"DSize~Size:.5",
],
],
[
"NOISE",
null,
["NTone~Color:.6", "NDecay~Decay:.3"],
],
[
"GRAINS",
null,
["GRate~Rate:.4", "GSize~Size:.4"],
],
["ATELIER", null, macrosR.map((k,i) => k + "~Sound M" + (i+1) + ":0")],
],
},
FILTER: {
GATE: [
[
"LOW PASS GATE: EACH STRIKE OPENS IT",
"porte",
[
`GateKind~Gate=${B(LM.portes)}`,
`Lpg~Opens=${B(LM.porte)}`,
"Strike:.8",
"GateAmt~Amount:.5",
],
],
],
FILTER: [
[
"FILTER AFTER THE VOICE",
"filtreR",
[
`Model=${B(LM.modeles)}`,
"FType~Type=OFF|LP|BP|HP",
"Cutoff:.7",
"Reso~Resonance:.2",
],
],
[
"FILTER ENVELOPE",
null,
[
"ShFAmt~Amount:.5",
"ShFAtk~Attack:0",
"ShFDec~Decay:.4",
"ShFSus~Sustain:0",
"ShFRel~Release:.35",
],
],
],
},
AMP: {
ENVELOPE: [
[
"ENVELOPE",
"ahd",
[
"Voices=POLY|MONO|LEGATO",
"Tails~Rings On=0|1|2|3",
"Attack:0",
"Hold:.5",
"Decay:.4",
"Glide:0",
],
],
[
"OVER THE WHOLE VOICE",
null,
[
"ShAtk~Fade In:0",
"ShDec~Fall:.4",
"ShSus~Sustain:1",
"ShRel~Release:0",
],
],
[
"HOW HARD YOU HIT",
null,
["VelTo*~Also Moves=LEVEL|+TIMBRE|+DECAY", "Velo~To Volume:.7", "OpAccent*~Always At Full Force!0"],
],
["LEVEL", null, ["Level:.7", "Pan:.5", "Master*:.56"]],
],
PLACE: [
[
"WHERE EACH STRIKE LANDS",
"place",
["Width:0", "Scatter:0", "Distance:0"],
],
["NO TWO STRIKES ALIKE", null, ["Vary:0"]],
],
"DRIVE + FOLD": [
["DRIVE", null, [`ShDType~Type=${B(LM.drives)}`, "ShDPos~Place=PRE|POST", "ShDrv~Drive:0", "Drive~Into The Gate:.5"]],
["FOLD", null, [`ShFTyp~Type=${B(LM.plis)}`, "ShFPos~Place=PRE|POST", "Fold~Amount:0", "FSym~Symmetry:.5", "FoldEnv~Envelope:.5", "ShFVel~Velocity:0"]],
],
},
FX: {
...pagesEffetsVoix(4),
"FX MIX": [["VOICE CHAIN", "chainR", ["AtWet~Dry - Wet:0"]]],
INSERTS: [
["VOICE INSERT A", null, INS_(1, "")],
["VOICE INSERT B", null, INS_(2, "")],
],
"ITS ECHO": [
["THIS VOICE", null, ["Echo~To Echo:.2"]],
[
"ECHO OF ROSÉE",
"echoR",
[
"EchoSync*~On The Beat!1",
"EcPing*~Ping-Pong!0",
`Zone*=${suite(0, 7)}`,
"EcHold*~Hold!0",
"EchoRate*~Time:.5",
"EchoFbk*~Repeats:.4",
"EchoColor*~Color:.6",
"Halo*:.4",
"EchoRet*~Level:.7",
],
],
["LOW CUT", null, ["FxCut*~Before Both:.5"]],
],
"ITS REVERB": [
["THIS VOICE", null, ["Space~To Reverb:.3"]],
[
"REVERB OF ROSÉE",
"reverbe",
[
`Program*=${B(LM.programmes)}`,
"RvTime*~Decay:.6",
"RvPre*~Pre-delay:.2",
"RvTone*~Tone:.6",
"RvDiff*~Diffusion:.5",
"RvBass*~Bass Time:.4",
"EcToRv*~From The Echo:.3",
"RvRet*~Level:.7",
],
],
],
"WHOLE MACHINE": [
["INSERT 1", null, INS_(3, "*")],
["INSERT 2", null, INS_(4, "*")],
],
DUCK: [
[
"DUCK",
"duck",
[
"Duck*~Amount:0",
"DuckAtt*~Attack:.05",
"DuckHold*~Hold:0",
"DuckRel*~Release:.35",
"DuckCrv*~Curve:0",
],
],
],
SENDS: [ENVOIS(0, 0, 0, 0), RETOURS],
},
MOD: {
"DAY + NIGHT": [
[
"DAY AND NIGHT: THE SCENE DRIFTS",
"jour",
[
"Day*~Day And Night!0",
"DayLen*~Length Of A Day:.3",
"DayDepth*~How Much:.5",
],
],
],
LFO: [
[
"LFO OF THE LINKS",
"lfoR",
[
`LWave*~Shape=${B(LM.lfoForme)}`,
`LRate*~Rate=${B(LM.lfoVitesse)}`,
"LSync*~Sync!0",
],
],
[
"PRESSURE",
null,
[`PressTo*~Moves=${B(LM.pression)}`, "Press*~Amount:1"],
],
],
},
SEQ: {
BRAIN: [
[
"WHAT DECIDES THE NOTES",
"cerveau",
[
`Brain=${B(LM.cerveaux)}`,
`USrc~Pitch From=${B(LM.hauteur)}`,
`UBits~Loop Length=${suite(2, 16)}`,
`URange~Range=${suite(1, 14, (i) => i + (i > 1 ? " notes" : " note"))}`,
`SLen~Length=${suite(1, 32, (i) => i + (i > 1 ? " steps" : " step"))}`,
`SDir~Direction=${B(LM.sens)}`,
`STrans~Transpose=${suite(-7, 7, plus)}`,
"FCount~Flies=1|2|3",
"Density:.5",
"SRate~Rate:.5",
"SGate~Gate:.5",
"SSpread~Spread:0",
"UMutate~Mutate:.2",
"UFluct~Fluctuates:.3",
"URate~Rate:.5",
"RRate~Drops:.4",
"RGrav~Gravity:.5",
"RBounce~Bounce:.5",
"RLeaves~Leaves:.4",
"RSplash~Splash:.3",
"RSpread~Spread:.2",
"FRate~Rate:.4",
"FCouple~In Sync:.3",
"FDetune~Detune:.3",
"FStartle~Startle:.5",
],
],
[
"FREE TIME OR THE BEAT",
null,
["GridRate*~Rate In Notes!1", "Grid~On The Beat:0"],
],
],
PLAY: [
[
"THIS VOICE",
null,
["Written~As Written!1", "Freeze~Freeze Its Bar!0"],
],
[
"ENERGY",
null,
[
"RackNrg*~Session Energy=OFF|ENERGY",
"Weather*~Energy:.3",
"GridAll*~All On The Beat:0",
],
],
[
"WITH THE OTHER MACHINES",
null,
[
`Chords*~Follow Chords=${B(LM.suit)}`,
`LinkTo*~Also Plays Next=OFF|${suite(1, 8, (i) => "VOICE " + i)}|ALL`,
`LinkSide*~Which Side=${B(LM.cote)}`,
VITESSE,
],
],
],
CATCH: [
[
"CATCH WHAT JUST PLAYED",
null,
[
"CatchLen*~Takes=1 BAR|2 BARS|4 BARS",
"Catch*~Catch And Loop!0",
"Export*~WRITE IT IN THE STEPS^",
"Forget*~FORGET IT^",
],
],
["HOLD THE EIGHT VOICES", null, ["FreezeAll*~Freeze All!0"]],
],
GEN: [
[
"WHAT IT WRITES",
null,
[
`Style*=${B(LM.styles)}`,
`Target*=${B(LM.cible)}`,
`GVoices*~Voices=${suite(1, 8)}`,
"Keep~Keep This Voice!0",
"GDens*~Density:.5",
"GGrid*~On The Beat:.5",
"GSrc*~Other Sources:.5",
"GSpace*~Space:.5",
LIBRE,
],
],
[
"MUTATE",
null,
[`MutKind*~Changes=${B(LM.mut)}`, "Mutate*~Amount:.3"],
],
],
SCENES: [
[
"WHEN THE CLIMATE CHANGES",
null,
[
`Morph0*~Glide=JUMP|${suite(1, 16, (i) => i + (i > 1 ? " BARS" : " BAR"))}`,
"AutoStor*~Auto Store!1",
],
],
[
"AFTER THIS CLIMATE",
null,
[
"Next*~Next Climate=none|1|2|3|4|5|6|7|8",
`Times*~After=${suite(1, 64, (i) => i + (i > 1 ? " BARS" : " BAR"))}`,
],
],
],
},
},
voies: () => etat, nomme: (v, t) => { etat[v].son = t; }, ligne: () => SEQ.R[e().ed],
etat_: (o) => { ICI_ = o; },
lignes: () => SEQ.R,
cycle: () => 32,
prepare() {
SEQ.R = Array.from({ length: NV }, (_, v) => {
const P = ecrits([], 128), k = "rosee.pas" + v;
P.cle = k;
S[k] = { n: "Length", t: "x", o: [], d: 0, mv: [], get v() { return S[cle(v, "SLen")].v / (NP - 1); }, set v(u) { S[cle(v, "SLen")].v = lim(Math.round(u * (NP - 1)), 0, 31); } };
return P;
});
},
visibles(ks) {
// From, of EXT: its machines are on the twenty-fifths of the setting, SPORE between two of them (Params.hpp, extFromOf);
// a place the page has no word for (IN, a slot of the Push) is added while the machine is on it
const lieux = (a) => {
const pl = [], o = [];
LM.ext.forEach((q, i) => { if (q != "IN") { pl.push(i / 25); o.push(q); } });
pl.push(9.5 / 25);
o.push("SPORE");
const c = a.lien;
if (c) {
const la = sylve.value(c.n), u = (la - c.min) / (c.max - c.min), n = Math.abs(u - 9.5 / 25) < 0.01 ? 9.5 : Math.round(u * 25);
if (!pl.some((p) => Math.abs(p - n / 25) < 0.001)) { pl.push(n / 25); o.push(String(sylve.words(c.n, la))); }
}
a.o = o;
a.rang = { places: pl };
};
const s = source_(),
n8 = LM.noms[s],
pr = LM.propres[s],
ce = cerveau(e().ed),
tousC = new Set(Object.values(CERV).flat());
return ks.filter((k) => {
const a = S[id(k)],
i = SRC8.indexOf(k);
const row = V("MainRow");
if (k == "MainRow") {
a.o = [...rowsR];
if (a.lien) for (let j = rowsR.length; j <= a.lien.max; j++) a.o.push("ATELIER  /  " + sylve.words(a.lien.n, j));
return true;
}
if (k == "Source" || k == "DropKind" || k == "BodyKind") return false;
if (["Osc","Body","Drop","Noise","Grains","AtLevel"].includes(k)) return true;
if (/^AtM/.test(k)) return row >= rowsR.length || V("AtLevel") > 0;
if (i >= 0 || /^Own/.test(k)) { if (row >= 20 && !V("Osc")) return false; }
if (["BType","BTune","BDecay","BTone","BInharm","BPos","BHard","BNoise"].includes(k) && !V("Body") && (row < 20 || row >= 28)) return false;
if (["Rise","DSize"].includes(k)) return V("Drop") > 0 || (row >= 28 && row < 34);
if (["NTone","NDecay"].includes(k)) return V("Noise") > 0 || row == 34;
if (["GRate","GSize"].includes(k)) return V("Grains") > 0 || row == 35;
if (i >= 0) {
a.n = n8[i] == null ? NOMS8[i] : n8[i];
if (i > 5) {
const l = s == "LYRA";
if ((a.t == ":") != l) {
a.t = l ? ":" : "=";
reglageNeuf(a, l ? 0 : i == 7 ? 2 : 0);
}
}
return !!a.n;
}
const o = k.match(/^Own(\d)$/);
if (o) {
a.n = pr[o[1] - 1];
const l = a.n == "From";
if (l) lieux(a);
if (l && a.t == ":") {
a.t = "=";
reglageNeuf(a, 0);
} else if (!l && a.t == "=") {
a.t = ":";
a.rang = null;
reglageNeuf(a, 0.5);
}
return !!a.n;
}
if (k == "GateAmt") {
const g = LM.portes[V("GateKind")];
a.n = g == "GLOW" ? "Memory" : "Ring";
return g == "GLOW" || g == "BONGO";
}
if (k == "Glide") return V("Voices") > 0;
if (k == "BType") return LM.corps2[V("BodyKind")] == "PLONK";
if (k == "Hold") return LM.porte[V("Lpg")] == "OPEN" || V("Body") > 0 || V("Drop") > 0 || a.vu;
if (tousC.has(k)) {
if (!CERV[ce].includes(k)) return false;
const z = (MOTS_[ce] || {})[k];
if (z) a.n = z;
if (k == "USrc" && CHOIX_SRC[ce]) {
a.o = CHOIX_SRC[ce];
if (!a.lien && a.v >= a.o.length) a.v = 0;
}
return true;
}
return true;
});
},
forme(t) {
const s = source_(),
a = V("Timbre"),
b = V("Index"),
w = 2 * Math.PI * t,
si = Math.sin;
if (s == "259")
return (
si(w + 2.2 * b * si(w * (1 + 5 * V("Ratio"))) + 0) * (1 - a) +
a * si(4.5 * si(w + b * si(3 * w)))
);
if (["FM 2OP", "DPO", "LYRA", "RING"].includes(s))
return (
si(
w +
(1 + 5 * b + 2 * a) *
si(w * Math.max(1, Math.round(1 + 6 * V("Ratio")))),
) * 0.95
);
if (s == "808" || s == "SINE")
return si(w) * (1 - 0.3 * a) + 0.35 * a * si(2 * w);
if (s == "FORMANT")
return si(w) * 0.4 + 0.75 * Math.exp(-3 * t) * si(w * (2 + 7 * a));
if (s == "SUPERSAW")
return (
0.7 * (1 - 2 * t) +
0.3 * (1 - 2 * ((t * (1 + 0.04 + 0.2 * a) * 3) % 1))
);
if (s == "SYNC") return 1 - 2 * ((t * (1 + 4 * a)) % 1);
if (s == "CZ") return si(2 * Math.PI * Math.min(t / (1 - 0.88 * a), 1));
if (s == "NOISE" || s == "CHAOS")
return (
si(w) * (1 - a) + (h1(Math.floor(t * 40)) * 2 - 1) * (0.3 + 0.5 * a)
);
if (s == "PPG" || s == "ONDE")
return Math.round((si(w) + a * si(5 * w + 1)) * 5) / 6;
let z = 0;
for (let k = 1; k < 9; k++)
z += si(k * w) * Math.pow(k, -(2.4 - 1.8 * a));
return z * 0.62;
},
dessins: {
chainR(x,y,w,h) {
let out = "";
[5,6,7,8,9,0,1,2].forEach((n,j) => {
const f = V("InFam"+n), fx = f ? nomEffet(f,V("Ins"+n)) : "-", X = x+w*(j%4)/4, Y = y+(j<4 ? 0 : h/2);
const title = (j < 6 ? j+1 : j == 6 ? "A" : "B") + "  " + fx;
out += zone({clic: () => vaA("FX",j < 6 ? "FX "+(j+1) : "INSERTS"),h:"Open "+title},R(X+1,Y+1,w/4-2,h/2-2,4,f ? K.sel : "transparent")+T(X+w/8,Y+h/4+4,title,Math.min(12,w/40),f ? K.txt : DIM,"middle"));
});
return out;
},
rowsR(x,y,w,h) {
const a = S[id("MainRow")], row = V("MainRow"), starts = [0,20,28,34,35,36,a.o.length];
let o = "";
["OSCILLATOR","STRUCK","WATER","NOISE","GRAINS","ATELIER"].forEach((name,i) => {
const X = x + w*i/6, W = w/6, on = row >= starts[i] && row < starts[i+1], c = on ? K.acc : DIM;
const line = trace(64,(t) => X+6+(W-12)*t,(t) => y+h*.4-h*.23*Math.sin(6.28*t*(i == 2 ? 1+4*t : i+2))*(i == 1 ? Math.exp(-3*t) : i == 3 ? Math.sin(133*t) : i == 4 ? Math.pow(Math.sin(14*t),4) : 1));
const pick = (j) => {
const v = starts[i]+j;
if (a.lien && row == v && !pasOuvert()) { sylve.set(a.lien.n,v,1); sylve.end(); }
else ecrire(id("MainRow"),v);
};
o += zone({clic: () => {
if (starts[i] == starts[i+1]) return;
if (!on || starts[i]+1 == starts[i+1]) pick(0);
else menu = {x:X,y,w:220,o:a.o.slice(starts[i],starts[i+1]),i:on ? row-starts[i] : -1,f:pick};
},h:name == "ATELIER" ? "Send a sound from ATELIER" : (on ? "Choose a sound in " : "Play the first sound in ") + name}, R(X+1,y,W-2,h,5,on ? K.sel : K.noir) + L(line,c,1.8) + T(X+W/2,y+h-5,name,Math.min(11,W/7),c,"middle"));
});
return o;
},
corps(x, y, w, h) {
const k = V("BodyKind"),
ty = V("BType"),
inh = 0.6 + 0.8 * V("BInharm"),
to = V("BTone"),
Q = k
? [
[1, 2.1, 2.9, 4.2, 5.4, 6.8],
[1, 2, 3, 4.1, 5.2],
[1, 2, 2.4, 3, 4.5, 5.3, 6.6],
[1, 1.5, 2.2, 2.9, 3.6, 4.4, 5.2, 6],
[1, 5.4, 6.7],
[1, 2.6, 4.8, 7.1],
[1, 3.1, 6.3],
][k - 1]
: [
[1, 3.9, 6.3],
[1, 2.8, 5.4, 6.9],
[1, 2.3, 4.2, 6.5, 7.2],
[1, 1.6, 2.1, 2.7, 3.2],
[1, 1.9, 3.3],
[1, 2, 3, 4, 5, 6, 7],
][ty],
b = y + h - 5,
X = (f) => x + 14 + ((w - 28) * Math.log2(f)) / 3.1;
let o = L(`M${x + 6} ${b}H${x + w - 6}`, K.fil, 1.2, 0.6);
Q.forEach((f, i) => {
const a =
Math.pow(0.35 + 0.6 * to, i) *
(0.3 +
0.7 *
Math.abs(
Math.sin((i + 1) * Math.PI * (0.12 + 0.76 * V("BPos"))),
)),
xx = X(Math.pow(f, 0.7 + 0.45 * inh * 0.6)),
H = (h - 18) * (0.18 + 0.82 * a),
d = 4 + 30 * V("BDecay") * a;
o +=
`<path d="M${f1(xx - 2)} ${b}V${f1(b - H)}h4V${b}Z" fill="${i ? K.cerne : K.txt}"/>` +
`<path d="M${f1(xx + 2)} ${b}V${f1(b - H)}Q${f1(xx + 4 + d * 0.2)} ${f1(b - H * 0.2)} ${f1(xx + d)} ${b}Z" fill="${K.cerne}" opacity=".28"/>`;
});
return (
o +
T(x + w - 6, y + 13, V("Body") ? "" : "LEVEL IS 0", 11, DIM, "end")
);
},
goutte(x, y, w, h) {
const k = V("DropKind"),
n = [1, 4, 6, 9, 5][k],
ri = V("Rise"),
sz = V("DSize"),
mi = y + h - 10;
let o = L(`M${x + 6} ${mi}H${x + w - 6}`, K.fil, 1.2, 0.6);
for (let i = 0; i < n; i++) {
const x0 =
x +
14 +
(w - 60) *
(k == 1 ? (i ? 0.25 + i * 0.2 : 0) : i / Math.max(1, n)),
l = (k ? 18 + 60 * sz : (w - 90) * (0.3 + 0.65 * sz)) * (i ? 0.55 : 1),
f = i && k != 2 ? 0.35 + 0.5 * h1(i, k) : k == 2 ? i / n : 0;
o += L(
trace(
24,
(u) => x0 + l * u,
(u) =>
mi -
6 -
(h - 40) *
(f * 0.5 +
((0.12 + 0.75 * ri) * (Math.exp(2.4 * u) - 1)) / 10),
),
K.cerne,
4.4 - 2.6 * (i ? 0.4 : 0),
0.45 + 0.5 * V("Drop"),
);
}
return (
o +
larme(x + w - 26, y + 30, 6 + 8 * sz, K.cerne) +
T(x + 8, y + 14, LM.gouttes[k], 12, DIM)
);
},
porte(x, y, w, h) {
const t = V("Lpg"),
st = V("Strike"),
g = LM.portes[V("GateKind")],
b = y + h - 5;
let o = L(`M${x + 6} ${b}H${x + w - 6}`, K.fil, 1.2, 0.6);
[0, 0.5].forEach((z, j) => {
const x0 = x + 10 + z * (w - 14),
l = w * 0.46,
H = (h - 20) * (0.25 + 0.75 * st) * (g == "GLOW" && j ? 1 : 0.92),
fo = (u) => {
const a =
t == 2
? u < 0.45
? 1
: Math.exp(-(u - 0.45) * 7)
: Math.exp(-u * (t ? 3.6 : 6.4));
return (
a *
(g == "BONGO"
? 1 + 0.16 * Math.sin(u * 60) * Math.exp(-u * 2)
: 1)
);
},
Y = (u) => b - H * fo(u);
o +=
nappe(
trace(40, (u) => x0 + l * u, Y),
b,
x0,
) +
L(`M${f1(x0)} ${b}V${f1(Y(0))}`, K.txt, 2.4) +
L(
trace(40, (u) => x0 + l * u, Y),
K.cerne,
2.6,
);
});
return o;
},
filtreR(x, y, w, h, ep) {
const ty = V("FType"),
mo = V("Model");
if (!ty && !mo)
return (
L(`M${x} ${f1(y + h * 0.42)}H${x + w}`, K.cerne, ep, 0.6) +
T(
x + w / 2,
y + h * 0.42 - 12,
"OFF: PICK A TYPE OR A MODEL",
12,
DIM,
"middle",
)
);
const nom_ = LM.modeles[mo],
hp = ty == 3 || /^HP/.test(nom_),
bp = ty == 2 || /^BP|BAND|FORMANT|VOWEL/.test(nom_),
no = nom_ == "NOTCH",
co = /COMB/.test(nom_),
cu = V("Cutoff"),
re = V("Reso"),
Y = (u) => {
const d = u - cu,
pic = re * 0.42 * Math.exp(-d * d * 260);
if (co)
return (
y + h * (0.5 - (0.12 + 0.3 * re) * Math.sin(u * (20 + 60 * cu)))
);
if (no) return y + h * (0.3 + 0.62 * Math.exp(-d * d * 300));
const p = bp ? Math.abs(d) : hp ? Math.max(0, -d) : Math.max(0, d);
return y + h * lim(0.42 - pic + 2.9 * p, 0.04, 1);
},
X = (u) => x + w * u;
return zone(
{
h: "The filter: drag sideways for Cutoff, up for Resonance.",
v0: () => [cu, re],
tire: (dy, dx, q) => {
ecrire(id("Cutoff"), lim(q.v0[0] + dx / w, 0, 1));
ecrire(id("Reso"), lim(q.v0[1] + dy / h, 0, 1));
},
},
R(x, y, w, h, 0, "transparent") +
nappe(trace(140, X, Y), y + h, x) +
L(trace(140, X, Y), K.cerne, ep) +
C(X(cu), Y(cu), 8, K.noir, `stroke="${K.txt}" stroke-width="2.6"`),
"n",
);
},
place(x, y, w, h) {
const pan = V("Pan"),
la = V("Width"),
sc = V("Scatter"),
di = V("Distance"),
cx = x + w / 2,
b = y + h - 8;
let o = "";
for (const q of [0.3, 0.6, 0.95])
o += `<path d="M${f1(cx - (w / 2 - 14) * q)} ${b}A${f1((w / 2 - 14) * q)} ${f1((h - 20) * q)} 0 0 1 ${f1(cx + (w / 2 - 14) * q)} ${b}" fill="none" stroke="${K.fil}" stroke-width="1" opacity=".5"/>`;
o += C(cx, b, 5, INK) + T(cx + 10, b, "YOU", 10.5, DIM);
for (let i = 0; i < 14; i++) {
const a = lim(pan + (h1(i, 3) - 0.5) * sc * 1.1, 0.02, 0.98) - 0.5,
d = 0.32 + di * 0.62 * h1(i, 5),
X = cx + (w - 60) * a * (0.6 + 0.4 * d),
Y = b - 16 - (h - 42) * d * Math.cos(a * 2.2);
if (sc < 0.01 && di < 0.01 && i) break;
o += `<ellipse cx="${f1(X)}" cy="${f1(Y)}" rx="${f1(5 + la * 26)}" ry="5" fill="${K.cerne}" opacity="${f1((1 - d * 0.75) * 100) / 100}"/>`;
}
return o;
},
echoR(x, y, w, h) {
const f = V("EchoFbk"),
p = 14 + (w / 3.4) * (0.25 + V("EchoRate")) * (0.5 + V("Zone") / 7),
H = h - 14,
ha = V("Halo");
let o = L(`M${x + 6} ${y + h / 2}H${x + w - 6}`, K.fil, 1, 0.4);
for (
let q = 0, a = 1, i = 0;
q < w - 22 && a > 0.04;
q += p, a *= i ? f : 0.9, i++
) {
const pi = V("EcPing") ? (i % 2 ? 1 : -1) : 0,
l = 6 + ha * i * 4;
o += R(
x + 9 + q - l / 2 + 3,
pi
? pi > 0
? y + h / 2
: y + h / 2 - (H * a) / 2
: y + h / 2 - (H * a) / 2,
l,
pi ? (H * a) / 2 : H * a,
Math.min(3, l / 2),
i ? K.cerne : K.txt,
i ? `opacity="${f1((1 - ha * 0.5) * 100) / 100}"` : "",
);
}
return o;
},
reverbe(x, y, w, h) {
const r = V("RvTime"),
pr = V("RvPre") * 46,
b = y + h - 5,
Y = (u) =>
b -
(h - 18) *
V("RvRet") *
Math.exp(-u * (7 - 6 * r)) *
(0.82 + 0.18 * Math.sin(u * (60 + 90 * V("RvDiff"))));
return (
R(x + 6, y + 10, 5, h - 15, 2.5, K.txt) +
nappe(
trace(110, (u) => x + 14 + pr + (w - 22 - pr) * u, Y),
b,
x + 14 + pr,
) +
L(
trace(110, (u) => x + 14 + pr + (w - 22 - pr) * u, Y),
K.cerne,
2.2,
)
);
},
jour(x, y, w, h) {
const on = V("Day"),
d = V("DayDepth"),
b = y + h * 0.62,
X = (u) => x + 8 + (w - 16) * u,
Y = (u) =>
b - h * 0.46 * (0.25 + 0.75 * d) * Math.sin(u * 2 * Math.PI),
m_ = 2 ** (4.9 * V("DayLen"));
return (
L(`M${x + 6} ${f1(b)}H${x + w - 6}`, K.fil, 1.2, 0.6) +
`<g opacity="${on ? 1 : 0.4}">` +
nappe(trace(80, X, Y), b, X(0)) +
L(trace(80, X, Y), K.cerne, 2.6) +
groupe(() => jourVif(X, Y)) +
"</g>" +
T(X(0.25), y + h - 6, "DAY", 11, DIM, "middle") +
T(X(0.75), y + 14, "NIGHT", 11, DIM, "middle") +
T(x + w - 8, y + h - 6, (m_ < 10 ? f1(m_) : Math.round(m_)) + " min", 12, INK, "end")
);
},
lfoR(x, y, w, h, ep) {
const F = [
(p) => Math.sin(2 * Math.PI * p),
(p) => 1 - 4 * Math.abs(((p + 0.75) % 1) - 0.5),
(p) => 2 * p - 1,
(p) => (p < 0.5 ? 1 : -1),
(p, i) => 2 * h1(i + 1, 4) - 1,
(p, i) => {
const a = 2 * h1(i + 1, 4) - 1,
b = 2 * h1(i + 2, 4) - 1;
return a + (b - a) * (0.5 - 0.5 * Math.cos(Math.PI * p));
},
][V("LWave")],
n = 3;
return L(
trace(
260,
(u) => x + 6 + (w - 12) * u,
(u) => y + h / 2 - F((u * n) % 1, Math.floor(u * n)) * (h / 2 - 9),
),
K.cerne,
ep,
);
},
cerveau(x, y, w, h) {
return groupe(() => vie(e().ed, x, y, w, h, 0));
},
},
seq: (r, vue) => (vue == "VOICES" ? voix(r) : pasDe(r, vue)),
barre(r) {
const { x, y, w } = r,
v = e().ed,
c = TEINTES[v],
P = SEQ.R[v],
n = longDe(P),
ce = cerveau(v);
let o =
bouton(
x,
y,
72,
28,
muet[m] ? "SEQ OFF" : "SEQ ON",
!muet[m],
() => {
muet[m] = !muet[m];
},
{ s: 13, h: "The eight brains play, or are silent" },
) +
liste(
x + 78,
y,
90,
28,
TON.nom, () => sylve.key(),
{ s: 13, h: "The scale of every machine" },
),
X = x + 182;
M().vues.forEach((t) => {
o += bouton(
X,
y,
80,
28,
t,
e().vue == t,
() => {
e().vue = t;
bulle = null;
},
{ s: 13, h: M().ditVues[t] },
);
X += 84;
});
X += 16;
const t_ = "VOICE " + (v + 1);
o += T(X, y + 19, t_, 13.5, c);
X += 62;
o += liste(
X,
y,
104,
28,
ce,
MENU(
X,
y,
120,
LM.cerveaux,
(i) => (P_(v, "Brain").v = i),
P_(v, "Brain").v,
),
{ s: 13, c, h: "The brain of the open voice" },
);
X += 120;
const L_ =
ce == "STEPS"
? [
"LENGTH",
"SLen",
32,
"How many steps this voice plays: drag, wheel or click. Alt + click on a step: it ends here.",
]
: ce == "UNCERT" || ce == "CELLS"
? [
ce == "CELLS" ? "CELLS" : "LOOP",
"UBits",
15,
"The length of the loop",
]
: null;
if (L_) {
const a = P_(v, L_[1]),
t2 = a.o[a.v];
o += T(X, y + 19, L_[0], 13, INK);
X += L_[0].length * 8.4 + 8;
o +=
bouton(X, y, 28, 28, "−", 0, () => (a.v = Math.max(0, a.v - 1)), {
s: 17,
h: "One less",
}) +
zone(
{
h: L_[3],
v0: () => a.v,
tire: (dy, dx, d) =>
(a.v = lim(d.v0 + Math.round(dy / 6), 0, L_[2] - 1)),
fin: ((x1) => (b) => {
if (!b)
menu = {
x: x1,
y,
w: 110,
o: a.o,
i: a.v,
f: (z) => (a.v = z),
};
})(X + 32),
roule: (s) => (a.v = lim(a.v + s, 0, L_[2] - 1)),
},
R(X + 32, y, 96, 28, 8, K.noir) +
T(X + 43, y + 19, t2, 13.5, K.txt) +
T(X + 116, y + 19, "▾", 12, DIM, "middle"),
"n",
) +
bouton(
X + 132,
y,
28,
28,
"+",
0,
() => (a.v = Math.min(L_[2] - 1, a.v + 1)),
{ s: 17, h: "One more" },
);
X += 176;
}
if (ce == "STEPS") {
const a = P_(v, "SDir"), grid = P_(v, "Grid");
const notes = P.slice(0, n).filter((z) => z.on);
const same = notes.length && notes.every((z) => z.s == notes[0].s);
const count = notes.length + (same ? " ? " + nom(notes[0].s, octV()) : notes.length == 1 ? " note" : " notes");
o += T(x + w - 386, y + 19, count, 13, c, "end") +
bouton(x + w - 376, y, 132, 28, "CLEAR STEPS", 0, () => demande("clear", v), { s: 13, h: "Clear all steps of voice " + (v + 1) + " in one click. UNDO brings them back." });
if ((1 - grid.v) * (1 - G("GridAll").v) > 0.001)
o += bouton(X + 98, y, 100, 28, "FREE TIME", 1, () => { grid.v = 1; }, { s: 13, h: "Click to lock this voice to the song tempo" });
o += liste(
X,
y,
92,
28,
a.o[a.v],
MENU(X, y, 110, a.o, (i) => (a.v = i), a.v),
{ s: 13, h: "The direction the steps are read in" },
);
}
const f = x + w,
ca = G("Catch"),
fz = G("FreezeAll");
return (
o +
bouton(
f - 232,
y,
128,
28,
ca.v ? "CAUGHT" : "CATCH " + G("CatchLen").o[G("CatchLen").v],
ca.v,
() => (ca.v = ca.v ? 0 : 1),
{
s: 13,
h: "Take what was just played and loop it; click again: let go",
},
) +
bouton(
f - 98,
y,
98,
28,
"FREEZE ALL",
fz.v,
() => (fz.v = fz.v ? 0 : 1),
{
s: 13,
h: "The eight voices stay on their last bar, until the next click",
},
)
);
},
tete(r) {
const { x, y } = r,
l = 87;
let o = "";
for (let v = 0; v < NV; v++)
o += zone(
{
clic: () => {
ouvre(v);
frappe(v);
},
h: `Voice ${v + 1}: click to hear it and open its knobs`,
},
R(
x + v * l,
y,
l - 5,
32,
8,
v == e().ed ? K.sel : "url(#tch)",
v == e().ed ? `stroke="${TEINTES[v]}" stroke-width="1.6"` : "",
) +
C(
x + v * l + 12,
y + 16,
4.6,
TEINTES[v],
tait(v) ? 'opacity=".3"' : "",
) +
T(
x + v * l + 21,
y + 21,
NOMV(v).replace("  ", " "),
11.5,
v == e().ed ? INK : DIM,
),
);
const X = x + NV * l + 6;
return (
o +
bouton(
X,
y,
112,
32,
"ITS SOUND ▾",
0,
MENU(
X,
y,
130,
LM.departs.map((t) => t.toUpperCase()),
(i) => prendSon(e().ed, i),
ICI_.so[e().ed] ?? -1,
),
{
s: 13,
h: "A starting sound for this voice: drop, bubble, bell… Its brain and its steps stay",
},
)
);
},
gestes: {
motif: [
"VOICE ▾",
MENUV,
null,
"The open voice: another seed, copy, double, empty",
],
sons: [
"CLIMATES ▾",
[...LM.climats, "Keep this climate", "My climates"],
null,
"A whole climate: the eight voices, the weather, the echo and the reverb",
],
qui: [
"The pads and keys play it",
["The keys (MIDI)", "Nobody"],
"On the keyboard, each key strikes the open voice; on the Push, one column per voice",
],
},
touche(k) {
ouvre(k);
frappe(k);
return true;
},
joueNote(d) {
frappe(e().ed, deg(d));
if (ecritAuto)
ecritSuite((i) => {
ecrisIci(null, e().ed);
ecritN(SEQ.R[e().ed], i % 32, plume);
}, 1);
},
};
}
