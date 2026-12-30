const NP = 128, ROULE = LI.roulements, ONDES = "SINE|TRI|SAW|SQUARE|S&H";
const MACH = {
foret: { nom: "FORÊT", vues: ["TRACKS", "STEPS"], mv: { Cutoff: [] } },
racine: { nom: "RACINE", son: ["MANGROVE", "ACID"], vues: ["STEPS", "LINE", "DUO"], gestes: { motif: LIGNES_TOUTES }, mv: { Cutoff: [{ s: "LFO 1", a: 0.22 }] } },
canopee: { nom: "CANOPÉE", son: ["JUNO-106", "PROPHET-5"], vues: ["CHORDS", "LINE", "MELODY", "DUO"], mv: { PWM: [{ s: "LFO 1", a: 0.3 }] } },
};
let SEULE = null, m = "racine";
for (const q in NEUVES) { MACH[q] = NEUVES[q]; MACH[q].mv = MACH[q].mv || {}; ONGLETS[q] = JSON.parse(JSON.stringify(NEUVES[q].ong)); /* une copie : des blocs viennent d'une autre machine */ HUIT[q] = NEUVES[q].huit; TH[q] = NEUVES[q].th || teintes(NEUVES[q].teinte); }
for (const q in ONGLETS) avecSetup(q, ONGLETS[q]);
const comme = (q) => m == q || MACH[m].comme == q, pisteA = (t) => (comme("foret") ? m : "foret") + (t ? t + 1 : "") + ".";
const E = {}; for (const k in MACH) E[k] = { vue: MACH[k].vues[0], ong: Object.keys(ONGLETS[k])[0], pages: {}, ed: 0, de: 0, suit: true };
const M = () => MACH[m], e = () => E[m], id = (k) => (k == "Len" ? cleLong(ligneOuverte()) : m + (e().ed && !M().commun.has(k) ? e().ed + 1 : "") + "." + k);
const S = {};
for (const q in MACH) {
const Q = MACH[q], n = q == "foret" ? 8 : Q.n || 2; Q.ong = ONGLETS[q]; Q.ou = {}; Q.commun = new Set();
const pose1 = (x, o, p) => { const z = x.match(/^([^~:=!^*>]+)(\*?)(?:~([^:=!^>]+))?([:=!^>])(.*)$/); if (!z) throw new Error("cannot be read: " + x); const [, k, com, nom_, t, d] = z;
if (S[q + "." + k]) throw new Error("twice " + q + "." + k); const v = t == ":" || t == "!" ? +d : 0;
S[q + "." + k] = { n: nom_ || k, t, o: d.split("|"), d: v, v, initializable: (q == "steps" || q == "sentier") && (Q.ecrits || []).includes(k), mv: Q.mv[k] || [] }; Q.ou[k] = [o, p]; if (com) Q.commun.add(k); else for (let i = 2; i <= n; i++) S[q + i + "." + k] = { ...S[q + "." + k], mv: [] }; return k; };
for (const o in Q.ong) for (const p in Q.ong[o]) if (typeof Q.ong[o][p] != "string") Q.ong[o][p] = Q.ong[o][p].map((b) => [b[0], b[1], b[2].map((x) => pose1(x, o, p))]);
}
PISTES.forEach((p, t) => { const a = "foret" + (t ? t + 1 : "") + "."; for (let i = 1; i <= 10; i++) S[a + "X" + i].n = p[3][i - 1] || ""; const h = [0.85, 0.7, 0.6, 0.55, 0.5, 0.6, 0.45, 0.4][t]; S[a + "TLevel"].v = S[a + "TLevel"].d = h; S[a + "Decay"].v = [0.55, 0.45, 0.4, 0.12, 0.6, 0.4, 0.7, 0.5][t]; S[a + "TPan"].v = [0.5, 0.5, 0.5, 0.58, 0.42, 0.35, 0.62, 0.7][t]; S[a + "X2"].v = [0.55, 0.45, 0.4, 0.15, 0.6, 0.4, 0.7, 0.5][t]; p[5] = { mu: 0, so: 0 }; });
for (const [k, v] of Object.entries({ "racine2.Filter": 0, "racine.Filter": 2, "racine2.Cutoff": 0.58, "racine2.Reso": 0.72, "racine2.SubLvl": 0.1, "racine2.Decay": 0.3, "racine2.FDecay": 0.25, "racine2.Formant": 0.15, "canopee2.Engine": 1, "canopee2.PWM": 0.6, "canopee2.Cutoff": 0.66, "canopee2.Attack": 0.04, "canopee2.Release": 0.3, "canopee2.Sustain": 0.4, "canopee2.Echo": 0.35, "foret.Glue": 0.3, ...Object.assign({}, ...Object.values(NEUVES).map((q) => q.depart || {}), ...Object.keys(SETUP).map((q) => (MACH[q] && SETUP[q].depart) || {})) })) { if (!S[k]) throw new Error("départ inconnu : " + k); S[k].v = S[k].d = typeof v == "string" ? S[k].o.indexOf(v) : v; if (S[k].v < 0) throw new Error("départ absent de la liste : " + k + " " + v); }
const ligneOuverte = () => { if (M().ligne) return M().ligne(); const v = e().vue, b = v == "DUO" && e().ed; return comme("foret") ? SEQ.T[e().ed] : comme("racine") ? (b ? SEQ.B : SEQ.A) : b || v == "MELODY" ? SEQ.M : ACC; };
const nomA = (q) => (comme(q) ? m : q), cleLong = (P) => P.cle || (P == SEQ.A ? nomA("racine") + ".Len" : P == SEQ.B ? nomA("racine") + "2.Len" : P == ACC ? nomA("canopee") + ".Len" : P == SEQ.M ? nomA("canopee") + "2.Len" : ((t) => pisteA(t) + "TLen")(SEQ.T.indexOf(P)));
let longDe = (P) => 1 + Math.round(S[cleLong(P)].v * (NP - 1)), poseLong = (P, n) => { S[cleLong(P)].v = (lim(n, 1, NP) - 1) / (NP - 1); };
const usuelle = () => { const l = SEQ.T.map(longDe), n = (x) => l.filter((q) => q == x).length; return [...l].sort((a, b) => n(b) - n(a) || b - a)[0]; };
const LG = { get foret() { return usuelle(); }, set foret(n) { SEQ.T.forEach((P) => poseLong(P, n)); } };
for (const q in MACH) if (q != "foret") Object.defineProperty(LG, q, { get: () => longDe(ligneOuverte()), set: (n) => poseLong(ligneOuverte(), n) });
let ouJoue = (P) => (joue < 0 ? -1 : joue % longDe(P));
const cycle = () => (M().cycle ? M().cycle() : comme("foret") && e().vue == "TRACKS" ? Math.max(...SEQ.T.map(longDe)) : e().vue == "DUO" ? Math.max(...(comme("racine") ? [SEQ.A, SEQ.B] : [ACC, SEQ.M]).map(longDe)) : longDe(ligneOuverte()));
const barres = (n) => { const b = n >> 4, r = n & 15; return r % 4 ? "" : " = " + (r ? (b ? b + " " : "") + ["", "1/4", "1/2", "3/4"][r / 4] : b) + (n > 16 ? " bars" : " bar"); };
const vide = () => ({ on: 0, s: 0, v: 96, p: 100, g: 0.6, r: 1, a: 0, sl: 0, t: 0, mi: 0, c: 0, e: 0 });
const ecrits = (l, n = 32) => { const P = Array.from({ length: NP }, vide); for (const [i, s, v = 96, o = {}] of l) for (let k = i; k < NP; k += n) P[k] = { ...vide(), on: s == null ? 0 : 1, s: s ?? 0, v, ...o }; return P; };
const D = JSON.parse($("#d").textContent), RYT = [
"X...X...X...X...X...X...X...X.x.", "....X.......X.......X.......X..x", "............x...............x.x.", "x.xxx.xxx.xxx.xxx.xxx.xxx.xxx.xx",
"..X...X...X...X...X...X...X...X.", "...x..x....x......x..x...x.x....", "X.x.X.x.X.x.X.x.X.x.X.x.X.x.X.x.", "..............x.................",
];
const SEQ = {
A: ecrits(D.map((n, i) => (n ? (n.t ? [i, null, 0, { t: 1 }] : [i, n.s, n.v, { p: n.p, g: n.g, r: n.rep, a: n.ac, sl: n.sl }]) : null)).filter(Boolean)),
B: ecrits([[2, 12, 90], [6, 15, 76], [7, 12, 110, { a: 1 }], [10, 7, 84, { sl: 1 }], [11, 10, 84], [14, 12, 100], [18, 12, 88], [22, 19, 70, { p: 50 }], [23, 15, 104, { a: 1, sl: 1 }], [24, 12, 96], [27, 10, 80], [30, 7, 100]]),
M: ecrits([[2, 7, 92], [4, 8, 80], [6, 7, 100], [7, null, 0, { t: 1 }], [10, 3, 88], [12, 5, 84], [14, 7, 104, { a: 1 }], [18, 12, 96], [20, 10, 84], [22, 8, 88], [23, null, 0, { t: 1 }], [26, 7, 100], [28, 5, 76, { p: 60 }], [30, 3, 90]]),
T: RYT.map((r, t) => ecrits([...r].map((c, i) => (c == "." ? null : [i, 0, c == "X" ? 112 : 58 + ((i * 7 + t * 5) % 22), t == 3 && i == 30 ? { r: 3 } : t == 5 && i == 11 ? { p: 60 } : {}])).filter(Boolean))),
};
const ACC = Array(NP).fill(null), neufAcc = (z) => { const a = { ...vide(), d: 0, g: 2, inv: 0, sp: 0, l: 4, ...z }; delete a.s; a.n = z.n || accord(a.d, a.g, a.inv, a.sp); return a; };
[[0, 0, 2, 8], [8, 5, 1, 6], [14, 6, 0, 2], [16, 3, 2, 8], [24, 4, 1, 6], [30, 2, 0, 2], [32, 0, 2, 8], [40, 5, 2, 8], [48, 3, 1, 8], [56, 6, 0, 4], [60, 4, 1, 4]].forEach(([i, d, g, l]) => (ACC[i] = neufAcc({ d, g, l, v: [104, 84, 72][i % 3] })));
for (let i = 0; i < 64; i++) if (ACC[i]) ACC[i + 64] = neufAcc({ d: ACC[i].d, g: ACC[i].g, l: ACC[i].l, v: ACC[i].v });
SEQ.A[6].k = { "racine.Cutoff": 0.78 };
const SRC = { "LFO 1": "#FFD27A", "LFO 2": "#FFB0C8", ENVELOPE: "#9BE28A", VELOCITY: "#F4F0E4", NOTE: "#9CC7FF", RANDOM: "#D7A6FF", PRESSURE: "#FF9F7A", KICK: "#FF7A7A" }, seveCol = (n) => ["#8AE0D0", "#E0C78A", "#C08AE0", "#8AB4E0"][(n - 1) % 4];
let srcCol = (s) => SRC[s] || seveCol(+s.split(" ")[1]);
for (const q in NEUVES) if (NEUVES[q].prepare) { m = q; NEUVES[q].prepare(); m = "racine"; }
for (const [k, v] of Object.entries({ "racine.SuWho": "CHANT", "foret.Rate": "NORMAL", "racine.Rate": "NORMAL", "canopee.Rate": "NORMAL", "foret.EchoTime": "1/8D", "racine.EchoTime": "1/8", "canopee.EchoTime": "3/16", "racine.ArpRate": "1/16", "canopee.ArpRate": "1/16", "canopee.Step": "1/16", "racine.Roll": "1/16", "racine.XRat": "x1", "racine2.XRat": "x1", "racine.Family": "MANGROVE", "racine2.Family": "ACID", "racine.Voices": "LEGATO" })) { const i = S[k].o.indexOf(v); if (i < 0) throw new Error("départ inconnu " + k + " " + v); S[k].v = S[k].d = i; }
let bulle = null, menu = null, param = "NOTE", paramA = "CHORD", paramF = "VELOCITY", bar = "VELOCITY", choisi = null, joue = -1, passe = [], tiroir = "MIXER", prise = null, muet = {}, plume = 0, octJ = 0, ecritAuto = false, outil = "CHORD";
const pinceau = { d: 0, g: 2, inv: 0, sp: 0, l: 4 };
const W = 1684, HM = 940;
const MOTS = { ALWAYS: "always", FILL: "in fills", "!FILL": "not in fills", FIRST: "1st time", "!FIRST": "not the 1st", PRE: "if last played", "!PRE": "if last did not", LAST: "last time" }, CONDS = LI.condRacine.map((c) => MOTS[c] || c.replace(":", " of ")), signe = (q) => (q > 0 ? "+" : "") + q;
const VAL = {
VELOCITY: { u: (n) => n.v / 127, t: (n) => n.v, p: (n, u) => (n.v = Math.round(lim(u * 127, 1, 127))) },
CHANCE: { u: (n) => n.p / 100, t: (n) => n.p + " %", p: (n, u) => (n.p = Math.round(lim(u, 0, 1) * 100)) },
LENGTH: { u: (n) => n.g, t: (n) => Math.round(n.g * 100) + " %", p: (n, u) => (n.g = lim(u, 0.05, 1)) },
REPEATS: { u: (n) => (n.r - 1) / (comme("racine") || comme("canopee") ? 3 : 7), t: (n) => (n.r > 1 ? "x" + n.r : "once"), p: (n, u) => { const L_ = comme("racine") || comme("canopee") ? [1, 2, 3, 4] : [1, 2, 3, 4, 6, 8]; /* what the machine takes */ n.r = L_[Math.round(lim(u, 0, 1) * (L_.length - 1))]; } },
TIMING: { u: (n) => (n.mi + 12) / 24, t: (n) => (n.mi ? signe(n.mi) : "on time"), p: (n, u) => (n.mi = Math.round(lim(u, 0, 1) * 24) - 12) },
CONDITION: { u: (n) => n.c / (CONDS.length - 1), t: (n) => CONDS[n.c], p: (n, u) => (n.c = Math.round(lim(u, 0, 1) * (CONDS.length - 1))) },
ENVELOPE: { u: (n) => (n.e + 100) / 200, t: (n) => (n.e ? signe(n.e) : "sound's"), p: (n, u) => (n.e = Math.round(lim(u, 0, 1) * 20 - 10) * 10) },
};
const VALA = {
TYPE: { t: (a) => GENRE[a.g], u: (a) => a.g / 3 }, INVERT: { t: (a) => ["root", "1st", "2nd", "3rd"][a.inv], u: (a) => a.inv / 3 }, SPREAD: { t: (a) => (a.sp ? "wide" : "close"), u: (a) => a.sp }, ...VAL,
LENGTH: { t: (a) => a.l + (a.l > 1 ? " steps" : " step"), u: (a) => Math.min(1, a.l / 16) },
};
const BASC = { ACCENT: "a", SLIDE: "sl", TIE: "t" };
const MODN = ["NOTE", "VELOCITY", "CHANCE", "LENGTH", "REPEATS", "ACCENT", "SLIDE", "TIE", "TIMING", "CONDITION", "ENVELOPE"], MODA = ["CHORD", "TYPE", "INVERT", "SPREAD", "VELOCITY", "CHANCE", "LENGTH", "REPEATS", "ACCENT", "SLIDE", "TIMING", "CONDITION"], MODF = ["VELOCITY", "CHANCE", "REPEATS", "TIMING", "CONDITION"];
const pasOuvert = () => { if (bulle && bulle.q == "pas") return bulle.n; const q = reglePas && lePasVu(); return q ? q.n : null; }; // la fenêtre du pas, ou le pas choisi quand KNOBS SET THIS STEP ONLY est allumé
const octV = () => M().oct ?? (comme("racine") ? 1 : 4);
const pasJoue = () => { const P = ligneOuverte(), i = ouJoue(P); return P == ACC ? ACC.find((a, q) => a && i >= q && i < q + a.l) : P[i]; };
let vu = (k) => { const l = joue >= 0 ? pasJoue() : null; return l && l.k && k in l.k ? l.k[k] : S[k].v; };
let dernier = null; // le dernier réglage tourné
let ecrire = (k, v) => { dernier = k; const n = settingStep(k, pasOuvert()); if (n) (n.k = n.k || {})[k] = v; else { S[k].v = v; if (/^foret\d?\.(Pul|Rot|AccP|AccR|E2P|E2R)$/.test(k)) euclide(); } };
const compte = (k) => Math.round(V(k) * 16);
const cercle = (n, r) => Array.from({ length: 16 }, (_, i) => n > 0 && mod((i - r) * n, 16) < n);
function euclide() { const n = compte("Pul"), P = SEQ.T[e().ed], fin = longDe(P), a = cercle(n, compte("Rot")), b = cercle(compte("AccP"), compte("AccR")), c = cercle(compte("E2P"), compte("E2R")), j = S[id("E2M")].v; if (!n) return; for (let i = 0; i < fin; i++) { const x = a[i % 16], y = c[i % 16], on = [x, x || y, x && y, x != y, x && !y][j]; P[i] = { ...vide(), on: on ? 1 : 0, v: b[i % 16] ? 118 : 88 }; } }
const hasard = (a, b) => a + Math.floor(Math.random() * (b - a + 1)), chance = (p) => Math.random() < p;
function genere(quoi) {
if (M().genere) return M().genere(quoi);
const mu = quoi == "MUTATE", LL = comme("racine") ? longDe(SEQ.A) : longDe(ACC), LT = SEQ.T.map(longDe), LM = longDe(SEQ.M);
if (comme("racine")) SEQ.A = SEQ.A.map((n, i) => (i >= LL || (mu && chance(0.7)) ? n : { ...vide(), on: i % 4 == 0 || chance((S[m + ".Density"] || S["racine.Density"]).v) ? 1 : 0, s: deg([0, 0, 0, 2, 4, 7, 7, 6][hasard(0, 7)]), v: i % 4 ? hasard(58, 104) : hasard(100, 122), a: chance(0.2) ? 1 : 0, sl: chance(0.2) ? 1 : 0 }));
else if (comme("foret")) SEQ.T = SEQ.T.map((P, t) => P.map((n, i) => (i >= LT[t] || (mu && chance(0.8)) ? n : { ...vide(), on: chance([i % 4 ? 0.05 : 1, i % 8 == 4 ? 1 : 0.05, i % 16 == 12 ? 0.8 : 0.03, 0.75, i % 4 == 2 ? 0.95 : 0.03, 0.28, i % 2 ? 0.05 : 0.7, 0.04][t]) ? 1 : 0, v: i % 4 ? hasard(48, 92) : hasard(96, 122), p: chance(0.1) ? hasard(4, 8) * 10 : 100 })));
else {
if (!mu || chance(0.6)) { let i = 0; if (!mu) ACC.fill(null); const p = [[0, 5, 3, 4, 0, 5, 3, 6], [0, 2, 6, 5, 0, 2, 3, 4], [0, 3, 5, 6, 0, 3, 4, 4]][hasard(0, 2)]; if (!mu) for (const d of p) { if (i < LL) ACC[i] = neufAcc({ d, g: hasard(1, 2), l: 8, v: hasard(80, 108) }); i += 8; } else ACC.forEach((a) => { if (a && chance(0.4)) { a.g = hasard(0, 3); a.inv = hasard(0, 2); a.n = accord(a.d, a.g, a.inv, a.sp); } }); }
SEQ.M = SEQ.M.map((n, j) => (j >= LM || (mu && chance(0.7)) ? n : chance(0.42) ? { ...vide(), on: 1, s: deg(hasard(0, 9)), v: hasard(66, 110) } : vide()));
}
}
let demi = (k) => /Tune|Transp/.test(k),
texte = (k, v) =>
(M().valeur && M().valeur(k.split(".")[1], v)) ||
(/\.T?Len$/.test(k)
? 1 + Math.round(v * (NP - 1)) + " steps"
: S[k].t == "="
? S[k].o[v]
: S[k].t == "!"
? v
? "on"
: "off"
: /\.(Pul|Rot|AccP|AccR|E2P|E2R)$/.test(k)
? String(Math.round(v * 16))
: demi(k)
? ((q) => (q > 0 ? "+" : "") + q)(Math.round((v - 0.5) * 24))
: Math.round(v * 100) + " %");
/// A switch or a list takes a new value. One of SETUP that is a line of the machine's menu has no cell: it is that line that is clicked (pont.js, ecrire).
const poseV = (k, v) => { const a = S[k]; if (a.lien || !connuEtat(k)) a.v = v; else ecrire(k, v); };
const ouvreMenu = (k, x, y, w) => () => {
if (midiLa()) return midiClic(k); // MIDI allumé : le clic l'apprend
if (S[k].shelf) return S[k].shelf(x, y);
menu = { x, y, w, o: S[k].o, i: S[k].v, f: (i) => poseV(k, i) };
};
// The condition belongs to the setting, for lists and switches as well as knobs.
// BRUME and FRICHE share these layers. PS-3100 feeds FINAL only, with
// no external peak CV or VCAs. Keep the saved cells at their original indices.
const HORS_COUCHE = {
  Spread: [],
  Position: ["SMR"],
  PS3100: ["E12f","E23b","E23c","E23e","E23f","E42a","E42b","E42c","E42d","E42e","E42f","E42g"],
  Plonk: ["E32a","E32b","E32c","E32d","E32e","E32f"],
  Grains: ["E22e","E23b"],
  fed: ["Grains","3Sisters","Tape","Resona","Lyra","Synthi"],
  listens: ["SMR","Mimeo","Spectral"]
};
// Slot numbers and raw page values are also read by tests/son/reglages.py.
const LAYER_WITH = {
"Easel": [
["E11d",{"E11c":0.8},"Raise Shape to hear the selected waveform."],
["E11e E11h",{"E11f":0.8,"E11g":1},"Select AM or FM and raise Mod Index."],
["E11f",{"E11g":1},"Select AM or FM. Bal Ext leaves the oscillator dry."],
["E11g",{"E11f":0.75},"Raise Mod Index."]
],
"Solina": [
["E11a E11b",{"E11g":0.9},"Raise Bass Volume and play the lowest keys."],
["E11g",{"E11a":1},"Enable Cello or Contra and play the lowest keys."],
["Position",{"E11k":1},"Turn on Ensemble to change the chorus rate."]
],
"Taurus": [
["E11g",{"E11c":1},"Switch Glide on and play notes of different pitches."],
["E12a",{"E11a":0},"Choose Variable to set the range."],
["E12d",{"E11a":0,"E12e":0.5},"Choose Variable and blend in oscillator B."],
["E12e",{"E11a":0},"Choose Variable to mix both oscillators."],
["E21a E21b",{"E11a":0,"E21b":0.8},"Choose Variable and raise Sustain for the attack."],
["E22b",{"E11a":0},"Choose Variable to set Emphasis."],
["E22c E22d E22e",{"E11a":0,"E22c":0.8},"Choose Variable and raise Contour for the filter envelope."]
],
"FM": [
["E11a E11b E11d E11e E11f",{"E11c":0.85,"E11e":0.75},"Raise Index and hold the note past the swell."]
],
"PPG": [
["E11e",{"E11f":0.8},"Raise Osc 2 to hear detuning."]
],
"SMR": [
["E11f",{"E11e":0},"Select MaxQ to change the number of passes."],
["E11b",{"E11g":1},"Change pitch or enable CV Slew and vary note levels."]
],
"Mimeo": [
["E11a E11b E11c E11e E11f E11g",{"E11d":0.9},"Feed Mimeo a playing layer, then raise Mix."],
["E11h",{"E11d":0.9,"E11a":0,"E11b":0.3},"Feed at least one full loop before holding a note."]
],
"Binaural": [
["E11c E11d",{"E11b":0.85},"Raise Pulse and start playback."],
["E11i",{"Octave":0},"Play below 100 Hz or above 800 Hz."]
],
"Baschet": [
["E11f",{"E11e":0.9},"Raise Whisker."]
],
"Scanned": [
["E11f",{},"Start playback and hold the note for several beats."]
],
"DroneCmd": [
["E11b E11c",{"E11d":0.72},"Turn Mix toward oscillator 2."],
["E11e E11f",{"E11g":0.75},"Start playback and raise Depth."],
["E11h",{"E11i":0.75},"Raise Pulse Depth."]
]
};
const INSERT_PARENTS = {
"224": [["1234678",5,8000,"Raise Amount."]],
"670": [["23",1,8400,"Raise Input and lower Threshold."],["34",2,9500,"Lower Threshold and use a stereo source."]],
"1176": [["345",1,9200,"Raise Input until the compressor responds."]],
"2254": [["5",6,1,"Enable the limiter and play loud peaks."]],
"EQ": [["28",1,8500,"Boost or cut Low."],["45",3,8500,"Boost or cut Mid."],["7",6,8500,"Boost or cut High."]],
"API 550B": [["2",1,1,"Boost or cut this band."],["4",3,1,"Boost or cut this band."],["6",5,1,"Boost or cut this band."],["8",7,1,"Boost or cut this band."]],
"FILTER": [["57",6,8000,"Raise Depth."]],
"FILTER+": [["6",7,8000,"Raise Depth."]],
"MORPH": [["6",7,8000,"Raise Depth."]],
"VOWEL": [["4",5,8000,"Raise Depth."]],
"COMB": [["4",5,8000,"Raise Depth."]],
"RING MOD": [["6",7,8000,"Raise Depth."]],
"GATE": [["1245",3,8000,"Raise Depth."]],
"PUMP": [["1345",2,8000,"Raise Depth."]],
"TREMOLO": [["1245678",3,8000,"Raise Depth."],["2",1,0,"Set Rate to Free and raise Depth."]],
"FLANGER": [["457",2,8000,"Raise Depth."],["5",4,0,"Set Rate to Free and raise Depth."]],
"PLATE": [["1234678",5,8000,"Raise Amount."]],
"GATED": [["1234568",7,8000,"Raise Amount and lower the threshold."],["123468",5,500,"Raise Amount and lower the threshold."]],
"RAINMAKR": [["1234567",8,8000,"Raise Amount."]],
"ROOM 250": [["1234678",5,8000,"Raise Amount."]],
"NONLIN": [["1234678",5,8000,"Raise Amount."]],
"BLACKHL": [["1234678",5,8000,"Raise Amount."]],
"SPACE ST": [["1234678",5,8000,"Raise Amount."]],
"ERBE": [["1234678",5,8000,"Raise Amount."]],
"SHIMMER": [["1234678",5,8000,"Raise Amount."],["3",2,7000,"Raise Amount and Shimmer."]],
"EP-3": [["12567",3,8000,"Raise Echo."],["1",7,0,"Set Sync to Free and raise Echo."]],
"ECHOREC": [["123457",6,8000,"Raise Amount."],["1",7,0,"Set Sync to Free and raise Amount."]],
"EXCITER": [["134",2,7500,"Raise Amount."]],
"PHASER": [["237",4,7500,"Raise Depth."],["2",3,0,"Set Sync to Free and raise Depth."]],
"GRISTLE": [["1478",2,8000,"Raise Depth."],["1",7,0,"Set Sync to Free and raise Depth."]],
"VARICLK": [["1234567",8,7500,"Raise Level."],["56",4,7000,"Raise Level and Sweep."],["5",6,0,"Choose Sine and raise Level and Sweep."]],
"SPECDLY": [["12345",6,8000,"Raise Level."]],
"HOSE": [["123456",7,8000,"Raise Level."]],
"MEMDRIFT": [["1234568",7,8000,"Raise Level and let the delay fill."]],
"WEARLOOP": [["1234568",7,8000,"Raise Level and let the loop fill."]],
"PULTEC": [["1",2,8200,"Boost or attenuate the low band."],["46",5,8500,"Raise High Boost."],["8",7,8500,"Raise High Attenuation."]],
"HARDGATE": [["13456",2,9000,"Raise Range and set Threshold near the signal."],["23456",1,7700,"Raise Range and set Threshold near the signal."]],
"GTR GATE": [["12",3,9200,"Raise Range and set Threshold near the signal."],["23",1,7700,"Raise Range and set Threshold near the signal."]],
"LA-2A": [["34",1,9500,"Raise Peak Reduction."]],
"DIM 320": [["2",1,3,"Use different left and right signals."]],
"EASEL SP": [["234",1,8800,"Raise Reverb."]],
"DE-ESS": [["12",3,9300,"Raise Range and lower Threshold."],["13",2,0,"Lower Threshold and play a bright sound."]],
"DYN EQ": [["1235",4,9300,"Move Range off centre and lower Threshold."],["1245",3,500,"Lower Threshold and move Range off centre."]]
};
// Normalized parent values for the same listening conditions on the sound bench.
const PLAY_WITH = {
"ecorce": [
["LoCut HiCut",{"CutIn":1},"Enable Cut."],
["G1 G2 G3 G4",{"EqIn":1},"Enable EQ."],
["F1 LoShape",{"EqIn":1,"G1":0.8},"Enable EQ and boost or cut band 1."],
["F2",{"EqIn":1,"G2":0.8},"Enable EQ and boost or cut band 2."],
["F3",{"EqIn":1,"G3":0.8},"Enable EQ and boost or cut band 3."],
["F4 HiShape",{"EqIn":1,"G4":0.8},"Enable EQ and boost or cut band 4."],
["EqMs",{"EqIn":1,"G2":0.8},"Enable EQ and change a band gain."],
["PqType PqFreq PqGain PqQ PqPart PqDyn",{"EqIn":1,"PqType":0.17,"PqGain":0.8},"Enable EQ, select a band type and change its gain."],
["PqThr",{"EqIn":1,"PqType":0.17,"PqDyn":0.9},"Enable EQ and raise the band's dynamic range."],
["DynFreq DynThr",{"DynDepth":0.8,"DynThr":0.15},"Raise dynamic depth and exceed the threshold."],
["BusThr Ratio Attack Release",{"GlueIn":1,"GlueMode":1,"GlueMix":1,"BusThr":0.1,"Ratio":1},"Enable VCA Glue, raise Mix and lower the threshold."],
["PeakRed Emphasis",{"GlueIn":1,"GlueMode":0,"GlueMix":1,"PeakRed":0.8},"Choose LA-2A Glue and raise Mix and Amount."],
["GlueMode GlueGain GlueMix",{"GlueIn":1,"GlueMix":1,"PeakRed":0.8},"Enable Glue and turn up Mix."],
["ScHp",{"GlueIn":1,"GlueMix":1,"PeakRed":0.85},"Enable Glue and drive the compressor."],
["MbLoX MbHiX MbDepth MbTime MbStyle MbLow MbHigh",{"MbIn":1,"MbDepth":0.9,"MbLow":0.85},"Enable Multi and raise Depth."],
["LimLevel Recover",{"LimIn":1,"Push":0.8},"Enable the limiter and drive it into reduction."],
["CeilType Ceiling",{"Safety":1,"Output":0.9},"Enable Safety and raise the output level."],
["Clip CeilRel",{"Safety":1,"CeilType":0.2,"Output":0.9},"Enable Safety, choose True Peak and raise Output."],
["CeilLink",{"Safety":1,"CeilType":0.4,"Output":0.9,"Balance":0.7},"Enable Safety, choose Clean or higher and use uneven stereo levels."],
["NAir",{"Energy":0.85,"EqIn":1},"Enable EQ and raise Energy."],
["NGlue",{"Energy":0.85,"GlueIn":1,"GlueMix":1},"Enable Glue and raise Energy."],
["NPush",{"Energy":0.85},"Raise Energy."],
["NWidth",{"Energy":0.85,"Balance":0.75},"Raise Energy on a stereo signal."]
],
"rosee": [
["BodyKind BType BTune BDecay BTone BInharm BPos BHard BNoise",{"Body":0.8,"BodyKind":0},"Raise Body and strike a new note."],
["DropKind Rise DSize",{"Drop":0.8},"Raise Drop and strike a new note."],
["NTone NDecay",{"Noise":0.8},"Raise Noise and strike a new note."],
["GRate GSize",{"Grains":0.8},"Raise Grains and strike a new note."],
["ShDPos",{"ShDrv":0.75,"Drive":0.75,"Cutoff":0.4,"Model":0.2},"Raise Drive and close the filter partway."],
["ShDType",{"ShDrv":0.75,"Drive":0.75,"Cutoff":0.4,"Model":0.2},"Raise Drive to compare types."],
["ShFTyp FSym",{"Fold":0.8,"Cutoff":0.4,"Model":0.2},"Raise Fold and play a fresh note."],
["ShFPos",{"Fold":0.8,"Cutoff":0.4,"Model":0.2},"Raise Fold and close the filter partway."],
["ShFAtk ShFDec ShFSus ShFRel",{"ShFAmt":0.85,"Cutoff":0.4,"Model":0.2,"ShFSus":0.35,"ShRel":0.8},"Raise filter envelope depth and lower cutoff. Hold and release a note."],
["ShDec",{"ShSus":0.25},"Lower Sustain or Hold to hear the decay."],
["ShFVel",{"Fold":0.55},"Raise Fold and vary hit velocity."]
],
"atelier": [
["WarpAmt",{"Warp":0.25,"OLevel":0.8},"Select a warp and raise the oscillator level."],
["SpecAmt",{"Spectr":0.25,"OLevel":0.8},"Select a spectral effect and raise the oscillator level."],
["Warp",{"OLevel":0.85,"WarpAmt":0.73},"Raise Warp Amount on this oscillator."],
["Spectr",{"OLevel":0.85,"SpecAmt":0.77},"Raise Spectral Amount on this oscillator."],
["FoldT Symm",{"OLevel":0.85,"Fold":0.75},"Raise Fold on this oscillator."],
["MixFoldT MixSymm",{"MixFold":0.7},"Raise the mix fold amount."],
["MixFoldP",{"MixFold":0.7,"Filter":0.07,"Cutoff":0.4},"Raise mix fold and enable a filter."],
["Cutoff Reso KeyTrk Env Drive",{"Filter":0.07,"Cutoff":0.45,"Route":0},"Enable filter 1 and route audio through it."],
["DrvType",{"Filter":0.07,"Cutoff":0.45,"Route":0,"Drive":0.8},"Enable filter 1 and raise its drive."],
["FMorph",{"Filter":0.3448275862068966,"Cutoff":0.45,"Route":0},"Select Morph on filter 1."],
["Cutoff2 Reso2 KeyTrk2 Env2 Drive2",{"Filter2":0.07,"Cutoff2":0.45,"Route":0},"Enable filter 2 and route audio through it."],
["DrvType2",{"Filter2":0.07,"Cutoff2":0.45,"Route":0,"Drive2":0.8},"Enable filter 2 and raise its drive."],
["FMorph2",{"Filter2":0.3448275862068966,"Cutoff2":0.45,"Route":0},"Select Morph on filter 2."],
["FSpread",{"Filter2":0.07,"Cutoff2":0.44,"Route":0},"Enable filter 2 and lower its cutoff."],
["FAtt FDecay FSus FRel FCurve",{"Filter":0.07,"Env":0.84,"Cutoff":0.33,"FSus":0.43,"Release":0.7},"Enable a filter and move Env off centre."],
["FMix",{"Filter2":0.1,"Route":0.5,"Filter":0.07,"Cutoff":0.3},"Use Parallel or Split with different filters."],
["TableB",{"Morph":0.8,"OLevel":0.8},"Raise Morph to hear table B."],
["Morph",{"TableB":0.23,"Table":0,"OLevel":0.85},"Choose different tables A and B."],
["GlideMd",{"Glide":0.5},"Raise Glide and compare separate and overlapping notes."],
["ArpMode ArpRate ArpPat ArpOct ArpGate",{"Arp":1,"ArpRate":0.8,"ArpMode":0,"ArpOct":0.4},"Enable Arp and hold a chord."],
["Latch",{"Arp":1,"ArpRate":0.7},"Enable Arp, play a chord and release it."]
],
"lisiere": [
["WarpAmt1",{"Warp1":0.25,"Level1":0.8},"Select a warp and raise the oscillator level."],
["SpecAmt1",{"Spectr1":0.25,"Level1":0.8},"Select a spectral effect and raise the oscillator level."],
["WarpAmt2",{"Warp2":0.25,"Level2":0.8},"Select a warp and raise the oscillator level."],
["SpecAmt2",{"Spectr2":0.25,"Level2":0.8},"Select a spectral effect and raise the oscillator level."],
["WarpAmt3",{"Warp3":0.25,"Level3":0.8},"Select a warp and raise the oscillator level."],
["SpecAmt3",{"Spectr3":0.25,"Level3":0.8},"Select a spectral effect and raise the oscillator level."],
["Warp1",{"Level1":0.85,"WarpAmt1":0.73},"Raise Warp Amount on this oscillator."],
["Spectr1",{"Level1":0.85,"SpecAmt1":0.77},"Raise Spectral Amount on this oscillator."],
["FoldT1 Symm1",{"Level1":0.85,"Fold1":0.75},"Raise Fold on this oscillator."],
["Warp2",{"Level2":0.85,"WarpAmt2":0.73},"Raise Warp Amount on this oscillator."],
["Spectr2",{"Level2":0.85,"SpecAmt2":0.77},"Raise Spectral Amount on this oscillator."],
["FoldT2 Symm2",{"Level2":0.85,"Fold2":0.75},"Raise Fold on this oscillator."],
["Warp3",{"Level3":0.85,"WarpAmt3":0.73},"Raise Warp Amount on this oscillator."],
["Spectr3",{"Level3":0.85,"SpecAmt3":0.77},"Raise Spectral Amount on this oscillator."],
["FoldT3 Symm3",{"Level3":0.85,"Fold3":0.75},"Raise Fold on this oscillator."],
["MixFoldT Symm",{"Fold":0.7},"Raise the mix fold amount."],
["MixFoldP",{"Fold":0.7,"Filter":0.07,"Cutoff":0.4},"Raise mix fold and enable a filter."],
["Cutoff Reso KeyTrk Env Drive",{"Filter":0.07,"Cutoff":0.45,"Route":0},"Enable filter 1 and route audio through it."],
["DrvType",{"Filter":0.07,"Cutoff":0.45,"Route":0,"Drive":0.8},"Enable filter 1 and raise its drive."],
["FMorph",{"Filter":0.3448275862068966,"Cutoff":0.45,"Route":0},"Select Morph on filter 1."],
["Cutoff2 Reso2 KeyTrk2 Env2 Drive2",{"Filter2":0.07,"Cutoff2":0.45,"Route":0},"Enable filter 2 and route audio through it."],
["DrvType2",{"Filter2":0.07,"Cutoff2":0.45,"Route":0,"Drive2":0.8},"Enable filter 2 and raise its drive."],
["FMorph2",{"Filter2":0.3448275862068966,"Cutoff2":0.45,"Route":0},"Select Morph on filter 2."],
["FSpread",{"Filter2":0.07,"Cutoff2":0.44,"Route":0},"Enable filter 2 and lower its cutoff."],
["FAtt FDecay FSus FRel FCurve",{"Filter":0.07,"Env":0.84,"Cutoff":0.33,"FSus":0.43,"Release":0.7},"Enable a filter and move Env off centre."],
["FMix",{"Filter2":0.1,"Route":0.5,"Filter":0.07,"Cutoff":0.3},"Use Parallel or Split with different filters."],
["ArpMode ArpRate ArpPat ArpOct ArpGate",{"Arp":1,"ArpRate":0.8,"ArpMode":0,"ArpOct":0.4},"Enable Arp and hold a chord."],
["Latch",{"Arp":1,"ArpRate":0.7},"Enable Arp, play a chord and release it."]
],
"source": [
["SpBend",{"SpChip":0.5},"Select Spell or Mouth."],
["VoVowel",{"VoMod":0.09090909090909091},"Select Vowels as the modulator."],
["VoSpeed VoPhrase",{"VoMod":0},"Select the built-in speech modulator."],
["VoWave VoSub VoHuman",{"VoCarrier":0},"Choose the internal carrier."],
["HaFormant",{"HaMethod":0},"Choose the Voice method."],
["HaWindow",{"HaMethod":1},"Choose Tape or feed an external voice."],
["HaInGain",{"HaFrom":0.2},"Feed a playing machine or live input."],
["HaSpeed HaPhrase",{"HaFrom":0},"Select the built-in speech source."],
["ChFollow",{},"Play a sung vowel from Chant."],
["ChVibRate",{"ChVibrato":0.85},"Raise Vibrato and hold a note."],
["ChSpread",{"ChVoices":0.8},"Use two or more singers."],
["Split",{"Combine":0.5},"Select Split and play notes across the split point."],
["VelSplit",{"Combine":0.75},"Select VelSplit and vary pad velocity."],
["Balance",{"Combine":0},"Enable both layers in Ensemble mode."],
["DrvType",{"Drive":0.85},"Raise Drive."],
["DrvPos",{"Drive":0.85,"Model":0.2,"Cut2":0.35},"Raise Drive and enable the layer filter."],
["FoldT Symm",{"Fold":0.8},"Raise Fold."],
["FoldPl",{"Fold":0.8,"Model":0.2,"Cut2":0.4},"Raise Fold and enable the layer filter."],
["Cut2 Res2 Env2 F2Env",{"Model":0.2,"Cut2":0.4},"Choose a layer filter model."],
["Key2",{"Model":0.2,"Cut2":0.4},"Enable the layer filter and play away from middle C."],
["F2Att F2Dec F2Sus F2Rel",{"Model":0.2,"Cut2":0.35,"F2Env":0.85,"F2Sus":0.4},"Enable the layer filter and raise its envelope amount."],
["ArpMode ArpRate ArpPat ArpOct ArpGate",{"Arp":1,"ArpRate":0.8,"ArpMode":0,"ArpOct":0.4},"Enable Arp and hold a chord."],
["Latch",{"Arp":1,"ArpRate":0.7},"Enable Arp, play a chord and release it."]
],
"foret": [
["STune SDecay",{"SLevel":0.85,"SPick":0.3},"Load a sample layer and raise its level."],
["MTune MDecay MBright",{"MLevel":0.85,"MBody":0.5},"Select a modal body and raise its level."],
["Cutoff Reso Env VelF",{"Filter":0.08,"Cutoff":0.42},"Switch on the track filter."],
["KeyTrk",{"Filter":0.08,"Cutoff":0.42,"X1":0.75},"Enable the filter and change Tune."],
["FAtt FDecay",{"Filter":0.08,"Cutoff":0.35,"Env":0.8},"Enable the filter and move Env off centre."],
["HoldSync Decay",{"Hold":0.08},"Shorten Hold to hear the decay."],
["DrvPos DType",{"Drive":0.78,"Filter":0.08,"Cutoff":0.42},"Raise Drive and enable the filter."],
["Duck DuckAtt DuckHold DuckRel DuckCrv",{"Duck":0.85},"Raise Duck and play a different trigger track."],
["DuckFrom ScTrk ScRel",{"Duck":0.85,"Echo":0.8,"FxDuck":0.8},"Raise Duck or FX Duck and play the trigger track."],
["FxDuck",{"Echo":0.85,"EchoRet":0.9,"Reverb":0.75},"Raise a send and play the trigger track."],
["Echo",{"EchoRet":0.85},"Raise the echo return."],
["Reverb",{"RvRet":0.85},"Raise the reverb return."],
["FoldT Symm",{"Fold":0.7},"Raise Fold."],
["FoldPl",{"Filter":0.08,"Cutoff":0.4,"Fold":0.7},"Raise Fold and enable the filter."],
["GAttT GHoldT GRelT GRange",{"GThr":0.74,"GRange":0,"GHoldT":0.05},"Raise the gate threshold and lower Range."],
["GAuto Thresh GRatio GAtt GKnee GHP",{"GMix":1,"Thresh":0.15,"GRatio":0.8},"Raise Mix and Ratio, then lower Threshold."],
["GRel",{"GMix":1,"Thresh":0.15,"GRatio":0.8,"GAuto":0},"Turn Auto off and compress with Mix up."],
["Makeup",{"GMix":1},"Raise the compressor mix."],
["GMix",{"Thresh":0.15,"GRatio":0.8,"Makeup":0.8},"Lower Threshold or raise Makeup."]
],
"canopee": [
["Split",{"Combine":0.5},"Select Split and play notes across the split point."],
["VelSplit",{"Combine":0.75},"Select VelSplit and vary pad velocity."],
["Balance",{"Combine":0},"Enable both layers in Ensemble mode."],
["DrvType",{"Drive":0.85},"Raise Drive."],
["DrvPos",{"Drive":0.85,"Model":0.2,"Cut2":0.35},"Raise Drive and enable the layer filter."],
["FoldT Symm",{"Fold":0.8},"Raise Fold."],
["FoldPl",{"Fold":0.8,"Model":0.2,"Cut2":0.4},"Raise Fold and enable the layer filter."],
["Cut2 Res2 Env2 F2Env",{"Model":0.2,"Cut2":0.4},"Choose a layer filter model."],
["Key2",{"Model":0.2,"Cut2":0.4},"Enable the layer filter and play away from middle C."],
["F2Att F2Dec F2Sus F2Rel",{"Model":0.2,"Cut2":0.35,"F2Env":0.85,"F2Sus":0.4},"Enable the layer filter and raise its envelope amount."],
["PWM PWMMode",{"Pulse":1,"PWM":0.75},"Enable Pulse and raise PWM."],
["JRate JDelay",{"JPitch":0.7},"Raise LFO pitch depth and hold a note."],
["EnvPol",{"Env":0.8},"Raise filter envelope depth."],
["ArpMode ArpRate ArpPat ArpOct ArpGate",{"Arp":1,"ArpRate":0.8,"ArpMode":0,"ArpOct":0.4},"Enable Arp and hold a chord."],
["Latch",{"Arp":1,"ArpRate":0.7},"Enable Arp, play a chord and release it."]
],
"pollen": [
["Split",{"Combine":0.5},"Select Split and play notes across the split point."],
["VelSplit",{"Combine":0.75},"Select VelSplit and vary pad velocity."],
["Balance",{"Combine":0},"Enable both layers in Ensemble mode."],
["DrvType",{"Drive":0.85},"Raise Drive."],
["DrvPos",{"Drive":0.85,"Model":0.2,"Cut2":0.35},"Raise Drive and enable the layer filter."],
["FoldT Symm",{"Fold":0.8},"Raise Fold."],
["FoldPl",{"Fold":0.8,"Model":0.2,"Cut2":0.4},"Raise Fold and enable the layer filter."],
["Cut2 Res2 Env2 F2Env",{"Model":0.2,"Cut2":0.4},"Choose a layer filter model."],
["Key2",{"Model":0.2,"Cut2":0.4},"Enable the layer filter and play away from middle C."],
["F2Att F2Dec F2Sus F2Rel",{"Model":0.2,"Cut2":0.35,"F2Env":0.85,"F2Sus":0.4},"Enable the layer filter and raise its envelope amount."],
["ArpMode ArpRate ArpPat ArpOct ArpGate",{"Arp":1,"ArpRate":0.8,"ArpMode":0,"ArpOct":0.4},"Enable Arp and hold a chord."],
["Latch",{"Arp":1,"ArpRate":0.7},"Enable Arp, play a chord and release it."]
],
"racine": [
["SubShape Sub2 SubOct SubDrive Click SubP",{"SubLvl":0.85},"Raise Sub level and play a fresh note."],
["SubKey",{"SubLvl":0.85},"Raise Sub and play notes away from the rack root."],
["SubWave",{"SubLvl":0.85,"SubShape":0},"Raise Sub and choose the sine shape."],
["SubPT",{"SubLvl":0.85,"SubP":0.7},"Raise Sub level and its pitch envelope."],
["SubA",{"SubLvl":0.85,"SubD":0.7},"Raise Sub level and its own Decay."],
["SubD",{"SubLvl":0.85},"Raise Sub. At zero, the main envelope takes over."],
["SubGlide",{"SubLvl":0.85},"Raise Sub and play overlapping notes."],
["DrvPos",{"BodyLvl":0.8,"Drive":0.8,"DrvType":0.35},"Raise Body and Drive. Use a non-Soft type with the voice's own filter."],
["DrvType",{"BodyLvl":0.8,"Drive":0.8},"Raise Body and Drive."],
["FoldT FoldPl Symm",{"BodyLvl":0.8,"Fold":0.75,"Cutoff":0.4},"Raise Body and Fold. Use the filter to compare positions."],
["LWave LSync LRate LFast LInv LFade Retrig",{"LDest":0.25,"LDepth":0.7},"Raise LFO Depth and choose Pitch to hear the modulation."],
["LPhase LOne",{"LDest":0.25,"LDepth":0.7,"Retrig":1,"LRate":0.7},"Turn on Retrig and raise LFO Depth."],
["LDest",{"LDepth":0.8},"Raise LFO Depth."],
["LDest2 LDepth2",{"LDest2":0.2222222222222222,"LDepth2":0.9},"Choose a second target and move its depth away from zero."],
["DuckFrom DuckAtt DuckHold DuckRel DuckCrv",{"Duck":0.85,"DuckFrom":0.06},"Raise Duck and select a playing trigger source."],
["Thresh GRatio GAtt GRel GHP Makeup",{"Glue":0.7,"GMix":0.85,"Thresh":0.3},"Raise Glue Mix and lower the threshold."],
["FAtt FDecay FSus",{"BodyLvl":0.8,"Env":0.8,"Cutoff":0.25},"Raise Body and filter envelope depth. Lower Cutoff."],
["Filter Cutoff Reso KeyTrk Env",{"BodyLvl":0.8,"Cutoff":0.45,"FltOwn":1},"Raise Body and use the filter list. Play several pitches."],
["ArpMode ArpRate ArpPat ArpOct ArpGate",{"Arp":1,"ArpRate":0.8,"ArpMode":0,"ArpOct":0.4},"Enable Arp and hold a chord."],
["Latch",{"Arp":1,"ArpRate":0.7},"Enable Arp, play a chord and release it."],
["PTime",{"PEnv":0.86},"Move Pitch Env off centre and play a fresh note."],
["FMFrom FMAmt FMRat FMNorm FMTone",{"FMFrom":1,"FMAmt":0.85},"Choose a playing FM source and raise Amount."],
["Glide",{"Voices":0.5},"Select Legato and overlap the notes."],
["VelAcc",{"Accent":0.9},"Raise Accent and vary velocity below the accent threshold."]
],
"spore": [
["SubShape Sub2 SubOct SubDrive Click SubP",{"SubLvl":0.85},"Raise Sub level and play a fresh note."],
["SubKey",{"SubLvl":0.85},"Raise Sub and play notes away from the rack root."],
["SubWave",{"SubLvl":0.85,"SubShape":0},"Raise Sub and choose the sine shape."],
["SubPT",{"SubLvl":0.85,"SubP":0.7},"Raise Sub level and its pitch envelope."],
["SubA",{"SubLvl":0.85,"SubD":0.7},"Raise Sub level and its own Decay."],
["SubD",{"SubLvl":0.85},"Raise Sub. At zero, the main envelope takes over."],
["SubGlide",{"SubLvl":0.85},"Raise Sub and play overlapping notes."],
["DrvPos",{"BodyLvl":0.8,"Drive":0.8,"DrvType":0.35},"Raise Body and Drive. Use a non-Soft type with the voice's own filter."],
["DrvType",{"BodyLvl":0.8,"Drive":0.8},"Raise Body and Drive."],
["FoldT FoldPl Symm",{"BodyLvl":0.8,"Fold":0.75,"Cutoff":0.4},"Raise Body and Fold. Use the filter to compare positions."],
["LWave LSync LRate LFast LInv LFade Retrig",{"LDest":0.25,"LDepth":0.7},"Raise LFO Depth and choose Pitch to hear the modulation."],
["LPhase LOne",{"LDest":0.25,"LDepth":0.7,"Retrig":1,"LRate":0.7},"Turn on Retrig and raise LFO Depth."],
["LDest",{"LDepth":0.8},"Raise LFO Depth."],
["LDest2 LDepth2",{"LDest2":0.2222222222222222,"LDepth2":0.9},"Choose a second target and move its depth away from zero."],
["DuckFrom DuckAtt DuckHold DuckRel DuckCrv",{"Duck":0.85,"DuckFrom":0.06},"Raise Duck and select a playing trigger source."],
["Thresh GRatio GAtt GRel GHP Makeup",{"Glue":0.7,"GMix":0.85,"Thresh":0.3},"Raise Glue Mix and lower the threshold."],
["FAtt FDecay FSus",{"BodyLvl":0.8,"Env":0.8,"Cutoff":0.25},"Raise Body and filter envelope depth. Lower Cutoff."],
["Filter Cutoff Reso KeyTrk Env",{"BodyLvl":0.8,"Cutoff":0.45,"FltOwn":1},"Raise Body and use the filter list. Play several pitches."],
["ArpMode ArpRate ArpPat ArpOct ArpGate",{"Arp":1,"ArpRate":0.8,"ArpMode":0,"ArpOct":0.4},"Enable Arp and hold a chord."],
["Latch",{"Arp":1,"ArpRate":0.7},"Enable Arp, play a chord and release it."],
["PTime",{"PEnv":0.86},"Move Pitch Env off centre and play a fresh note."],
["FMFrom FMAmt FMRat FMNorm FMTone",{"FMFrom":1,"FMAmt":0.85},"Choose a playing FM source and raise Amount."],
["Glide",{"Voices":0.5},"Select Legato and overlap the notes."],
["VelAcc",{"Accent":0.9},"Raise Accent and vary velocity below the accent threshold."]
],
"brume": [
["ShDPos",{"ShDrv":0.75,"Tone":0.4,"Model":0.2},"Raise Drive and close the filter partway."],
["ShDType",{"ShDrv":0.75,"Tone":0.4,"Model":0.2},"Raise Drive to compare types."],
["ShFTyp ShSym",{"ShFold":0.8,"Tone":0.4,"Model":0.2},"Raise Fold and play a fresh note."],
["ShFPos",{"ShFold":0.8,"Tone":0.4,"Model":0.2},"Raise Fold and close the filter partway."],
["ShFAtk ShFDec ShFSus ShFRel",{"ShFAmt":0.85,"FEnv":0.85,"Tone":0.4,"Model":0.2,"ShFSus":0.35,"Release":0.7},"Raise filter envelope depth and lower cutoff. Hold and release a note."],
["ShDec",{"ShSus":0.25},"Lower Sustain or Hold to hear the decay."],
["Reso",{"Tone":0.4},"Lower Tone and raise resonance past 30% on the built-in filter."]
],
"friche": [
["ShDPos",{"ShDrv":0.75,"Tone":0.4,"Model":0.2},"Raise Drive and close the filter partway."],
["ShDType",{"ShDrv":0.75,"Tone":0.4,"Model":0.2},"Raise Drive to compare types."],
["ShFTyp ShSym",{"ShFold":0.8,"Tone":0.4,"Model":0.2},"Raise Fold and play a fresh note."],
["ShFPos",{"ShFold":0.8,"Tone":0.4,"Model":0.2},"Raise Fold and close the filter partway."],
["ShFAtk ShFDec ShFSus ShFRel",{"ShFAmt":0.85,"FEnv":0.85,"Tone":0.4,"Model":0.2,"ShFSus":0.35,"Release":0.7},"Raise filter envelope depth and lower cutoff. Hold and release a note."],
["ShDec",{"ShSus":0.25},"Lower Sustain or Hold to hear the decay."],
["Reso",{"Tone":0.4},"Lower Tone and raise resonance past 30% on the built-in filter."]
],
"recolte": [
["ShDPos",{"ShDrv":0.75,"Filter":0.4,"Model":0.2},"Raise Drive and close the filter partway."],
["ShDType",{"ShDrv":0.75,"Filter":0.4,"Model":0.2},"Raise Drive to compare types."],
["ShFTyp ShSym",{"ShFold":0.8,"Filter":0.4,"Model":0.2},"Raise Fold and play a fresh note."],
["ShFPos",{"ShFold":0.8,"Filter":0.4,"Model":0.2},"Raise Fold and close the filter partway."],
["ShFAtk ShFDec ShFSus",{"ShFAmt":0.85,"FEnv":0.85,"Filter":0.4,"Model":0.2,"ShFSus":0.35},"Raise filter envelope depth and lower cutoff. Hold and release a note."],
["ShDec",{"ShHold":0},"Lower Sustain or Hold to hear the decay."]
],
"graine": [
["ShDPos",{"Drive":0.75,"Cutoff":0.4},"Raise Drive and close the filter partway."],
["DrvType",{"Drive":0.75,"Cutoff":0.4},"Raise Drive to compare types."],
["ShFTyp ShSym",{"ShFold":0.8,"Cutoff":0.4},"Raise Fold and play a fresh note."],
["ShFPos",{"ShFold":0.8,"Cutoff":0.4},"Raise Fold and close the filter partway."],
["ShFAtk ShFSus ShFRel",{"FEnv":0.85,"Cutoff":0.4,"ShFSus":0.35,"Release":0.7},"Raise filter envelope depth and lower cutoff. Hold and release a note."]
],
"liane": [
["ShDPos",{"Drive":0.75,"Cutoff":0.4,"Model":0.2},"Raise Drive and close the filter partway."],
["DType",{"Drive":0.75,"Cutoff":0.4,"Model":0.2},"Raise Drive to compare types."],
["ShFTyp ShSym",{"ShFold":0.8,"Cutoff":0.4,"Model":0.2},"Raise Fold and play a fresh note."],
["ShFPos",{"ShFold":0.8,"Cutoff":0.4,"Model":0.2},"Raise Fold and close the filter partway."],
["ShFSus ShFRel",{"Env":0.85,"Cutoff":0.4,"Model":0.2,"ShFSus":0.35,"ShRel":0.8},"Raise filter envelope depth and lower cutoff. Hold and release a note."],
["BrLevel BrChord BrBrill BrDet BrCho BrAtt BrSwell",{"Brass":1,"BrLevel":0.8,"BrSwell":0.25},"Turn on Brass, start playback and vary pad pressure."]
],
"epine": [
["FxA FxB",{"PadFx":0.1,"FxMix":0.85},"Select a pad effect and raise Mix."],
["FxMix",{"PadFx":0.1},"Select a pad effect."],
["PadFx",{"FxMix":0.85},"Raise the pad effect mix."],
["BDelay BPitch BLength BTone BSweep BDrive",{"BFamily":0.04,"BMix":0.84,"Filter":0.2},"Choose a B family and raise B Mix."],
["BMix",{"BFamily":0.04},"Choose a B family."],
["Gap Climb Accel",{"Burst":0.67,"Gap":0.3},"Set Burst to at least three hits."],
["Tone Reso Env GTone VelTone",{"Filter":0.2,"Tone":0.42},"Choose a filter model and play at different velocities."],
["ShFAmt",{"Filter":0.2,"Tone":0.32},"Choose a filter model and lower Tone."],
["ShFAtk ShFDec ShFSus",{"ShFAmt":0.85,"Filter":0.2,"Tone":0.35,"ShFSus":0.27,"Length":0.85},"Choose a filter model and move filter Env Amount off centre."],
["ShDType ShDPos",{"ShDrv":0.75,"Filter":0.2,"Tone":0.35},"Raise Drive and enable a filter."],
["ShFTyp ShFPos ShSym",{"ShFold":0.7,"Filter":0.2,"Tone":0.35},"Raise Fold and enable a filter."],
["ShDec",{"ShHold":0,"Length":0.89},"Shorten Hold and extend the pad length."],
["Wave1 To1 Rate1 Climb1 Start1",{"Move1":0.88,"To1":0,"Length":0.82},"Raise Move and choose Pitch to hear the modulation."],
["Wave2 To2 Rate2 Climb2 Start2",{"Move2":0.88,"To2":0,"Length":0.82},"Raise Move and choose Pitch to hear the modulation."]
]
};
const VOICE_WITH = {
"SAW": [["Formant",{"Barrel":0.75},"Raise Osc 2."],["N1",{"Barrel":0.75,"Formant":0.76},"Raise Osc 2 and Detune."]],
"SQUARE": [["N1",{"Formant":0.78},"Raise Width."]],
"TRI": [["N1",{"Barrel":0.8},"Raise Sine."],["Formant",{"Barrel":0.2},"Lower Sine to hear the triangle."]],
"SYNC": [["N1",{"Formant":0.75},"Raise Sync."]],
"BASIC": [["N1",{"Barrel":0.8},"Raise Osc 2."]],
"SUPERSAW": [["Formant",{"N1":0.86},"Raise SS Mix."]],
"REESE": [["Formant",{"Barrel":0.85},"Raise Mix to bring out the detuned voices."]],
"ACID": [["N3 N4 N5",{"N2":1,"Env":0.9,"Cutoff":0.35},"Enable Slow and raise filter Env."],["N6",{"Accent":1},"Raise Accent and play an accented note."]],
"TB-303": [["N4 N5",{"N3":1,"Env":0.9,"Cutoff":0.35},"Enable Slow and raise filter Env."],["N6",{"Accent":1},"Raise Accent and play an accented note."]],
"DEVIL": [["N2 N3",{"Accent":1},"Raise Accent and play an accented note."],["N5",{"Reso":0.72},"Use the voice filter and raise Resonance."],["N6",{"Cutoff":0.46,"Reso":0.58},"Use the voice filter and lower Cutoff."]]
};
function hearWith(k) {
const a = k.split(".")[1];
if (m == "orage") {
if (a == "Tune") return "Hold Comb and play notes in the rack scale.";
if (a == "Bend") return "Choose a siren in Rev Cym, then hold the pad.";
if (a == "Send") return "Use a send bus. Effects Only is ignored on the master.";
if (a == "Ceiling") return "Drive peaks into the limiter without Ecorce after Orage.";
if (/^Lex/.test(a)) return "Hold Reverb, Shimmer, Wash or Room.";
if (/^Lv[1-6]$/.test(a)) return "Hold an effect from this family.";
if (a == "Order") return "Hold effects from two different families.";
if (a == "Bypass") return "Hold an effect to compare it with the dry signal.";
if (a == "Duck" || a == "DuckRel") return "Feed the sidechain and turn up Duck.";
}
if (/^InPos\d$/.test(a)) return m == "liane" ? "Raise a bus send and insert Mix. Place moves both slots." : "Raise insert Mix and enable the built-in effects. Place moves both slots.";
if (/^In(Fam|s)\d$/.test(a)) return "Choose an effect and raise its Mix.";
if (/^InMix\d$/.test(a)) return "Choose an insert effect first.";
if (m == "graine" && /^(SlRev|SlEcho|SRev|SEcho|R[vt][AB])$/.test(a)) return "Raise both slot and master sends, lower the pad FX mix and open the bus return.";
if (/^(SRev|SEcho|SGra|SShi|R[vt][ABCD])$/.test(a)) return comme("racine") ? "Raise Body and open the send and return on an active Core bus." : "Choose a Core effect and raise its send and return.";
if (m == "pushcore" && /^(Send|Ret|Shut|Pre)[ABCD]$/.test(a)) return "Choose a bus effect and raise the channel send and return.";
for (const row of PLAY_WITH[m] || []) if (row[0].split(" ").includes(a)) return row[2];
if (/^In\dP\d$/.test(a)) {
const f = S[id("InFam" + a[2])], b = S[id("Ins" + a[2])], fx = f && b && f.v ? nomEffet(f.v, b.v) : "";
const parents = INSERT_PARENTS[fx] || [];
for (let i = parents.length - 1; i >= 0; i--) if (parents[i][0].includes(a[4])) return "Turn up Mix. " + parents[i][3];
if (fx == "WIDTH" && a[4] == "3") return "Raise Haas and the insert mix.";
if (fx == "WIDTH" && a[4] == "1") return "Use a stereo input and raise Mix.";
if (fx == "WIDTH" && a[4] == "4") return "Use stereo sound or raise Decor and Mix.";
if (fx == "RE-201" && a[4] == "5") return "Choose mode 5 or higher and raise Mix.";
if (fx == "MEMORY" && a[4] == "6") return "Raise Depth and Mix.";
if (fx == "GRAINS" && a[4] == "2") return "Set Sync to Free and raise Mix.";
if (fx == "SYNC DLY" && (a[4] == "3" || a[4] == "4")) return "Raise Mix, Echo and Feedback.";
if (fx == "SYNC DLY" && a[4] != "8") return "Raise Echo and Mix.";
if (fx == "DUB" && a[4] != "8") return "Raise Amount and the insert mix.";
return "Choose an insert and turn up its mix.";
}
if (m == "pollen") {
if (a == "GDens") return "Choose Grains and set Sync to Free.";
if (a == "DriftRt") return "Raise Drift.";
if (/^(Window|Factor|Smear)$/.test(a)) return "Choose Stretch mode.";
if (/^(Spray|Jitter|GOct|GRev|Spread|Shape|Sync|Size)$/.test(a)) return "Choose Grains mode.";
}
if (m == "source" && a == "SpWord") return "Choose One mode and play a new note.";
if (m == "graine" && a == "ETrack") return "Transpose a pitched sample in Elastic mode.";
if (m == "graine" && a == "CTrack") return "Transpose and lower the cutoff, or use the filter envelope on SP1200.";
if (m == "orage") {
if (a == "C3" && e().ed >= 40 && e().ed <= 42) return "Set Old to one or more bars and cut the band.";
if (a == "C3" && e().ed == 13) return "Choose Scrub and hold Reverse.";
if ((a == "C1" || a == "C4") && e().ed == 45) return "Hold Mono on a stereo signal.";
}
if (m == "liane" && /^(Model|Cutoff|Reso|Env)$/.test(a)) return "This filter shapes Own Voice. For an external target, use that machine's filter.";
if (m == "liane" && /^(FAtt|FDecay|ShFSus|ShFRel)$/.test(a)) return "Raise the filter envelope amount.";
if (/^Duck(Att|Hold|Rel|Crv|From)$/.test(a)) return "Turn up Duck and play the key signal.";
if (comme("racine")) {
const family = S[id("Family")], f = family.o[family.v];
for (const row of VOICE_WITH[f] || []) if (row[0].split(" ").includes(a)) return row[2];
if (f == "THEREMIN" && (a == "N4" || a == "N5")) return "Hold a note and move the pitch strip.";
if (f == "THEREMIN" && a == "N6") return "Vary pad pressure while holding a note.";
if ((f == "SYRINX" && a == "Formant") || (/^(SYRINX|OSCAR)$/.test(f) && /^N[123]$/.test(a)) || (f == "SID" && /^N[46]$/.test(a)) || (f == "MOTHER32" && /^N[16]$/.test(a)) || (/^(SUB 37|MBRUTE)$/.test(f) && /^N[12]$/.test(a)) || (/^(TRAVELER|XPANDER)$/.test(f) && a == "N1") || (f == "CS-30" && /^N[1-5]$/.test(a)) || (f == "BENJOLIN" && /^N[23]$/.test(a))) return "Use the voice's own filter.";
if (/^(FMNorm|FMRat|FMTone)$/.test(a)) return "Choose a playing FM source and raise Amount.";
if (a == "XRat") return "Choose an X-Mod type and raise Amount.";
if (a == "FFM") return "Choose a 303 or Ladder filter that takes FM.";
if (/^L(Wave|Rate|Sync|Phase|Fade|Inv|One|Fast)$/.test(a)) return "Choose an LFO target and raise Depth.";
if (/^Echo(Time|Fbk)$/.test(a)) return "Raise Body and the echo send.";
}
if (comme("canopee") || m == "foret") {
if (comme("canopee")) {
const eng = S[id("Engine")], name = eng ? String(eng.o[eng.v]).toUpperCase() : "";
if (a == "Reso" && /PIANO/.test(name)) return "Raise Pedal for sympathetic resonance.";
if (/JUNO/.test(name) && /^(Attack|Decay|Sustain|Release)$/.test(a)) return "Set VCA to ENV or raise filter Env.";
if (a == "Release" && /MALLET/.test(name)) return "Choose Vibes or Celesta and lower Pedal.";
if (a == "LRate" && /MALLET/.test(name)) return "Turn Sync off and raise tremolo depth.";
if (a == "Release" && /PIANO/.test(name)) return "Lower Pedal and release a low note.";
if (a == "Decay" && /WIND/.test(name)) return "Keep Breath below maximum.";
if (a == "Decay" && /ORGAN/.test(name)) return "Enable Percussion or lower Sustain.";
if (a == "Decay") return "Lower Sustain and hold the note.";
if (a == "LRate" && /TINE|WURL/.test(name)) return "Raise tremolo depth or use pressure.";
if (a == "LRate" && /ORGAN/.test(name)) return "Enable vibrato or chorus.";
if (a == "LRate" && /VECTOR/.test(name)) return "Choose a Motion and raise its depth.";
if (a == "LRate" && /ADDITIVE/.test(name)) return "Raise Sweep.";
if (a == "LRate" && /TERRAIN/.test(name)) return "Hold a note to hear the orbit rotate.";
if (a == "LRate" && /DIGITAL/.test(name)) return "Raise Vibrato or Motion.";
if (a == "LRate" && /SCANNED|TX81Z|POLY SEM|WIND/.test(name)) return "Raise Vibrato and hold the note.";
if (a == "LRate") return "Raise modulation depth and hold through the delay.";
if (/^(Cutoff|Reso|Env)$/.test(a) && /ONDE/.test(name)) return "Enable filter 1.";
}
if (comme("canopee") && (a == "Cutoff" || a == "Reso")) return "For voices without this control, enable the layer filter.";
if (a == "ChoMode") return "Turn up Chorus.";
if (a == "EcHi" || a == "EcLo") return "Raise the echo send and feedback.";
if (/^(EchoTime|EchoFbk|EcPing|EchoTone|EchoRet)$/.test(a)) return "Raise the echo send.";
if (/^Rv(Time|Pre|Damp|Size|Tone|Ret)$/.test(a)) return "Raise the reverb send.";
}
if (m == "brume" || m == "friche") {
const engine = S[id("Engine")], name = engine.o[engine.v];
if (a == "Engine" && /^(Grains|Tape|Mimeo)$/.test(name)) return "Feed this engine from a playing layer or an audio input.";
if (a == "Swell") return "The next note rises over this time. Release it and play it again.";
if (a == "Release") return "Time to fade when you next let go.";
if (a == "Engine" && name == "Binaural") return "Wear headphones so each ear hears a different pitch.";
for (const row of LAYER_WITH[name] || []) if (row[0].split(" ").includes(a)) return row[2];
if (name == "Plonk") {
if (a == "E11h") return "Move Pitch Envelope away from zero.";
if (a == "E21c") return "Move Mallet To Noise toward Mallet and strike again.";
if (/^E21[adef]$|^E22/.test(a)) return "Move Mallet To Noise toward Noise and strike again.";
if (/^E31[ab]$/.test(a)) return "Move X away from zero and raise X Depth.";
if (/^E31[cd]$/.test(a)) return "Move Y away from zero and raise Y Depth.";
}
if (name == "Grains") {
if (a == "E11d") return "Turn On The Beat off to use Intensity.";
if (a == "E22d") return "Enable Follow and Follow Loop, then adjust Hold.";
if (a == "E22b" || a == "E22c") return "Enable Follow. Bidirectional speed needs Follow Loop.";
}
if (name == "PS-3100") {
if (a == "E21c") return "Choose the PWM wave.";
if (a == "E31i") return "Turn on AM.";
if (a == "E31g" || a == "E31h" || a == "E31d") return "Turn on FM and raise one of its amounts.";
if (a == "E11f" || a == "E11g") return "Turn on filter modulation.";
if (/^E32|^E22f$/.test(a)) return "Raise FM By Envelope, turn on FM and set Key Trigger.";
if (/^E33/.test(a)) return "Select sample and hold as Mod VCA source and raise AM.";
if (/^E41/.test(a)) return "Leave Partials tuning and play this note.";
if (/^E12[bcd]/.test(a)) return "Turn up Resonators.";
}
if (name == "Mangrove" && a == "E11j") return "Raise Air CV, lower Gate Sustain and play a new note.";
if (name == "Mangrove" && (a == "E11i" || a == "E11k")) return "Raise Air CV and play a new note.";
if (name == "Lyra" && a == "Spread") return "Raise the delay mix and set different delay times.";
if (name == "3Sisters" && a == "Source") return "Choose Source as Input or raise XFM.";
if (a == "Feed") return name == "3Sisters" ? "Colours the noise or sets the source level." : "Play the source feeding this layer.";
if (a == "XFM") return "Play the source layer or the neighbouring layer.";
if (a == "BassMono") return "Use stereo sound with different lows on each side.";
if (a == "EchoTime") return "Set On The Beat to Off and raise Space and Echo.";
if (/^(EchoFbk|EcWidth|EcSync)$/.test(a)) return "Raise Space and the echo return.";
if (a == "Echo" || a == "RvRet" || a == "RvCut") return "Raise Space on a playing layer.";
if (/^(Program|RvTime|RvPre|RvTone|RvDiff|Shimmer)$/.test(a)) return "Raise Space and the reverb return.";
}
if (m == "rosee") {
if (/^(Own[1-4]|Timbre|Ratio|Index|Symmetry|Order|ModDest|ModShape)$/.test(a)) {
const src = S[id("Source")], voice = src.o[src.v];
if (voice == "EXT") return "Feed the chosen input and raise Body for Excite or Mallet.";
if (voice == "LYRA") return "Raise Osc and strike again. The loudest FX setting wins across Lyra voices.";
if (voice == "259" && /^(Ratio|Own2|ModDest|ModShape)$/.test(a)) return "Raise Osc and Mod Index, then strike again.";
return "Raise Osc and play a fresh note without step locks.";
}
if (a == "EcToRv") return "Raise the echo send and reverb return.";
if (/^(Echo|EcPing|EcHold|Zone|Halo)/.test(a) && a != "Echo") return "Raise the echo send and return.";
if (/^(Rv|Program)/.test(a)) return "Raise Space and the reverb return.";
}
if (m == "epine") {
if (a == "EchoTime" || a == "EchoFbk") return "Raise Space on the pad and Echo.";
if (/^(Room|Size|RDecay|Damp|Width|Echo)$/.test(a)) return "Raise Space on the pad.";
}
if (m == "ecorce" && /^(WidLow|WidHigh|Width|MonoBass|WidLoX|WidHiX)$/.test(a)) return /X$/.test(a) ? "Use stereo sound and change the band width first." : "Use a stereo signal with different left and right sides.";
if (m == "atelier" || m == "lisiere") {
if (a == "FMix") return "Choose Parallel or Split routing.";
if (/^Blend\d?$/.test(a)) return "Use at least three unison voices.";
if (/^(Detune|Spread|UniMode)\d?$/.test(a)) return "Use more than one unison voice.";
if (a == "Width") return "Spread the unison voices or pan the oscillators apart.";
if (a == "NColor" || a == "NType") return "Turn up Noise.";
if (a == "SubWave" || a == "SubOct") return "Turn up Sub.";
}
if (m == "pushcore") {
if (a == "Width") return "Use a stereo channel with different left and right sides.";
if (a == "Ratio") return "Raise Comp to hear the compressor.";
if (/^(Thresh|CAttack|CRel|Knee|ScHp|Makeup|CMix)$/.test(a)) return "Raise Comp, choose a numeric Ratio and turn up Mix.";
if (/^(Source|Depth|DAttack|DHold|DRel|DCurve|DBand|DShape)$/.test(a)) return "Choose a playing sidechain source and raise Depth.";
if (/^G(Attack|Hold|Rel|Range)$/.test(a)) return "Raise the gate threshold above Off and lower Range.";
if (/^M(Thresh|Ratio|Attack|Rel|ScHp)$/.test(a)) return "Turn up master Glue.";
if (a == "CeilRel") return "Lower the ceiling until peaks reach it.";
if (/^[ABCD][1-7]$/.test(a)) {
const z = S["pushcore." + a[0] + "Type"], fx = z && z.o && z.o[z.v];
if (fx == "SPACE EC" && a[1] == "7") return "Choose mode 5 or higher and raise the bus send.";
if (fx == "MEM MAN" && a[1] == "5") return "Raise Depth and the bus send.";
if (fx == "FREEZE" && a[1] == "2") return "Release Hold and raise the bus send.";
if ((fx == "SPACE EC" && a[1] == "3") || (/^(DM-2|MEM MAN|GRAINS)$/.test(fx) && a[1] == "2")) return "Set Sync to Free and raise the bus send.";
if (fx == "ECHO" && (a[1] == "3" || a[1] == "4")) return "Raise the send, return and feedback.";
return "Raise the send and return for this bus.";
}
}
return "";
}
// One gesture, including the end marker, for the linked settings of a block.
function initMenu(x, y, rows) {
  if (!rows.length) return;
  bulle = null;
  menu = { x, y, w: 240, i: -1, o: rows.map((z) => z[0]), pales: rows.map((z) => z[2] ? "Already at its start" : ""), f: (i) => rows[i][1]() };
}
function initTrack(pt, p, whole) {
  const rows = [];
  if (p && lignesPage().some((l) => l[1] == p && l[0][0] != "P")) {
    const active = (u) => u && u.qi && (u.on || p == ACC);
    rows.push(["Initialize steps only", () => {
      p.forEach((u, j) => { if (active(u)) videLe({ P: p, n: u, i: j }); });
    }, !p.some(active)]);
  }
  rows.push(["Initialize sound only", () => sylve.again(1)]);
  if (whole) rows.push(["Initialize machine", () => sylve.again(0)]);
  initMenu(pt.x, pt.y, rows);
}
// Length and setup still edit the sound with a step open (see pont.js).
function settingStep(k, n) {
  if (!n || /(Len|\.(Su|Op)[A-Z]\w*)$/.test(k)) return null;
  if (m == "steps" && /\.Pen[VPG]$/.test(k)) return null;
  return n.qi && M().clesPas && !Object.values(M().clesPas).includes(coupe(k)[2]) ? null : n;
}
// A single machine cell can hold several controls (drive, strum, routes).
// Rebuild just the requested fields from the raw default, in one write.
function resetFields(keys, c) {
  let value = sylve.value(c.n);
  for (const k of keys) {
    const key = coupe(k);
    if (!key) return null;
    const a = S[k], r = rangDe(m, key[2], a, c);
    if (!r || (!r.part && r.bit === undefined)) return null;
    const n = a.t == ":" ? 0 : a.t == "=" ? a.o.length : 2;
    const start = rangVers(r, c.def, c, n);
    if (start != rangVers(r, value, c, n)) value = rangDonne(r, start, c, n, value);
  }
  return value;
}
function initGroup(blocks, title) {
  const cells = [];
  for (const b of blocks) for (const q of b[2]) {
    const k = id(q), a = S[k], c = a && a.lien;
    if (!a || a.t == "^" || a.t == ">" || !(c ? c.max > c.min : a.initializable)) continue;
    cells.push({ a, b, q, k, c });
  }
  if (!cells.length) return {};
  return { menu: (pt) => {
    const seen = {}, changed = [], step = pasOuvert();
    for (const z of cells) {
      if (!visibles(z.b[2]).includes(z.q)) continue;
      const n = settingStep(z.k, step), c = z.c;
      if (n ? !hasOverride(z.k, n, c) : Math.abs(z.a.v - z.a.d) < 0.000001) continue;
      if (c && seen[c.n]) { seen[c.n].keys.push(z.k); continue; }
      const item = { keys: [z.k], n, c };
      if (c) seen[c.n] = item;
      changed.push(item);
    }
    initMenu(pt.x, pt.y, [["Initialize " + title, () => {
      sylve.end();
      // Remove overrides before leaving the step to reset global controls.
      for (const z of changed) if (z.n || !z.c) resetValue(z.keys, z.n, z.c, 0);
      changed.filter((z) => z.c && !z.n).forEach((z, i) => resetValue(z.keys, null, z.c, i));
      sylve.end();
    }, !changed.length]]);
  }, h: title + " / right click: Initialize" };
}
function hasOverride(k, n, c) {
  return c ? sylve.marks(c.n) & 1 : n.k && k in n.k;
}
function resetValue(keys, n, c, i) {
  if (keys.includes(tourne.k)) tourne.k = "";
  if (n && c) sylve.unlock(c.n);
  else if (n) { if (n.k) delete n.k[keys[0]]; }
  else if (c) {
    if (ouvertQ) { sylve.lock("", -1); ouvertQ = ""; }
    const value = resetFields(keys, c);
    if (value == null) sylve.initialize(c.n, i ? 0 : 1);
    else sylve.set(c.n, value, i ? 0 : 1);
  }
  else S[keys[0]].v = S[keys[0]].d;
}
function resetSetting(k) {
  resetValue([k], settingStep(k, pasOuvert()), S[k].lien, 0);
  if (S[k].lien) sylve.end();
}
// Secondary handles (meters, curves and faders) share the same two gestures.
function initHandle(reset) {
  return { double: reset, menu: (pt) => initMenu(pt.x, pt.y, [["Initialize", reset]]) };
}
function initDial(k) {
  return initHandle(() => resetSetting(k));
}
function initAxes(keys) {
  const valid = keys.filter((k) => k && S[k]);
  if (!valid.length) return {};
  return { menu: (pt) => initMenu(pt.x, pt.y, valid.map((k) =>
    ["Initialize " + S[k].n, () => resetSetting(k)])) };
}
function initSetting(k, more) {
  const a = S[k];
  if (!a || (!a.lien && !a.initializable)) return more;
  return (pt) => {
    const rows = more ? [["What moves it", more]] : [];
    if (a.lien) rows.push(["Setting menu...", () => midiClic(k)]);
    const n = settingStep(k, pasOuvert());
    rows.push([n ? "Initialize (follow knob)" : "Initialize (" + texte(k, a.d) + ")", () => resetSetting(k), n ? !hasOverride(k, n, a.lien) : Math.abs(a.v - a.d) < 0.000001]);
    initMenu(pt.x, pt.y, rows);
  };
}
function regl(q, x, y, r, w, s = 14, autre = null) {
const k = id(q),
a = S[k],
condition = hearWith(k),
mort = sansEffet(k),
n = pasOuvert(),
prop = n && n.k && k in n.k,
jo = !prop && joue >= 0 && vu(k) !== a.v ? vu(k) : prop ? n.k[k] : null,
v = a.v,
relie_ = a.t == ":" && liensLa() && liable(k), leLien = relie_ ? lienBouton(k, source) : null, // LINKS is open on a source: the knob sets how much it moves it
aide = relie_ ? `${a.n}: drag up or down, that is how much ${source} moves it. Click: ${leLien ? "take it off" : "link it"}. Wheel: the knob itself.` : `${a.n}: drag up or down. ${mort ? "This sound does not use it now: nothing to hear." : "Double click: its start value."}`;
const titre = T(
x,
y - r - (r > 28 ? 13 : 9),
autre || a.n,
s,
prop ? K.txt : mort ? FAINT : INK,
"middle",
);
if (a.t != ":") {
const h = 30,
ww = Math.min(w, 128),
on = a.t == "!" && v;
return (
titre +
zone(
{
menu: initSetting(k), h: (condition ? a.n + ". " + condition : a.n) + (a.lien || a.initializable ? ". Right click: Initialize" : ""),
clic:
a.t == "!"
? () => {
if (midiLa()) return midiClic(k);
poseV(k, a.v ? 0 : 1);
}
: ouvreMenu(k, x - ww / 2, y - h / 2, ww),
},
R(x - ww / 2, y - h / 2, ww, h, 8, on ? "url(#tchOn)" : K.noir) +
T(
x - (a.t == "=" && ww > 74 ? 6 : 0),
y + 5,
(midiLa() && ditMidi(k)) || texte(k, v),
Math.min(s, texte(k, v).length > 8 ? 12 : 14),
on ? K.enc : K.txt,
"middle",
) +
(a.t == "=" && ww > 74
? T(x + ww / 2 - 10, y + 5, "▾", 11, DIM, "middle")
: ""),
)
);
}
let anneau = "";
a.mv.forEach((o, i) => {
const c = -135 + 270 * v,
d = 270 * o.a,
rr = r + 5 + i * 4;
anneau += L(
arc(
x,
y,
rr,
lim(c - Math.abs(d), -135, 135),
lim(c + Math.abs(d), -135, 135),
),
srcCol(o.s),
2.6,
o.off || (bulle && bulle.q == "liens" && o.s != source) ? 0.18 : 0.9,
);
});
return (
titre +
zone(
{
setting: k, h: (condition && !relie_ ? a.n + ". " + condition : aide) + (a.lien || a.initializable ? " Right click: Initialize" : ""),
tire: (dy, dx, d) => (relie_ ? tireLien(k, source, centre0(0.5 + lim(d.v0 + dy / 190, -1, 1) / 2)) : ecrire(k, lim(d.v0 + dy / (/\.T?Len$/.test(k) ? 4 * (NP - 1) : 190), 0, 1))),
roule: /\.T?Len$/.test(k) ? (u) => ecrire(k, lim(a.v + u / (NP - 1), 0, 1)) : (u, fin) => { // a notch: a hundredth, with Shift a thousandth, one position when it has some
const c = a.lien, crans = c && c.pas ? c.max - c.min : 0, t = performance.now(), de = tourne.k == k && t - tourne.t < 250 ? tourne.v : prop ? n.k[k] : a.v;
tourne = { k, t, v: lim(de + (crans > 0 ? u / crans : fin ? u / 1000 : u / 100), 0, 1) };
ecrire(k, tourne.v);
},
doux: 1, // Shift held: eight times slower
v0: () => (relie_ ? (leLien ? leLien.a : 0) : prop ? n.k[k] : a.v),
fin: (b) => { if (relie_) { const q = b && lienBouton(k, source); if (!b) lie(k); else if (q && Math.abs(q.a) < 0.015) oteLien(k, q); } else if (!b && midiLa()) midiClic(k); else if (!b && bulle && bulle.q == "mv" && !sansSource()) { bulle.k = regVu = q; rangL = 0; } },
menu: initSetting(k, () => ouvreMv(q, x, y - r)),
double: () => { if (!relie_) resetSetting(k); },
},
C(x, y, r + 7, "transparent") +
(relie_ && !leLien ? C(x, y, r + 5, "none", `stroke="${srcCol(source)}" stroke-width="1.6" stroke-opacity=".75" stroke-dasharray="3 5"`) : bulle && bulle.q == "mv" && id(bulle.k) == k ? C(x, y, r + 8, "none", `stroke="${K.txt}" stroke-width="1.8"`) : "") +
(mort ? `<g opacity=".35">` + tronc(x, y, r, v, jo) + "</g>" : tronc(x, y, r, v, jo)) +
anneau +
(midiLa() ? anneauMidi(k, x, y, r) : "") +
(a.mv.length
? `<g class="vif" data-k="${k}" data-c="${f1(x)},${f1(y)},${r}"></g>`
: ""),
"n",
) +
(saisie && saisie.k == k
? cadreS(x, y + r + (r > 28 ? 22 : 17), Math.min(w, 84))
: leLien
? T(x, y + r + (r > 28 ? 22 : 17), signe(Math.round(leLien.a * 100)) + " %", s, srcCol(source), "middle")
: midiLa()
? T(x, y + r + (r > 28 ? 22 : 17), ditMidi(k) || texte(k, jo ?? v), s, ditMidi(k) ? K.txt : DIM, "middle")
: zone(
{ clic: () => tape(k), menu: initSetting(k), h: a.n + ": click the number to type a value. Enter takes it, Escape leaves it." },
R(x - Math.min(w, 84) / 2, y + r + 8, Math.min(w, 84), r > 28 ? 19 : 14, 4, "transparent") +
T(x, y + r + (r > 28 ? 22 : 17), texte(k, jo ?? v), s, jo != null ? K.txt : DIM, "middle"),
"t",
))
);
}
const V = (q) => {
const k = id(q);
return k in S ? vu(k) : 0;
};
const ressort = (c, r) => (f) => {
const u = f / c,
q = 0.55 + 9 * r * r,
g = 1 / Math.sqrt((1 - u * u) ** 2 + (u / q) ** 2);
return 20 * Math.log10(g);
};
function dessin(t, x, y, w, h, e_ = 2.8) {
const ici_ = (M().dessins || {})[t] || DESSINS[t]; if (ici_) return ici_(x, y, w, h, e_);
const mi = y + h / 2;
let o = "";
if (t == "onde") {
if (comme("racine") && !formeR()) return T(x + w / 2, mi + 1, voixR(), 17, K.txt, "middle", 'letter-spacing="1.2"') + T(x + w / 2, mi + 19, "its own engine", 12, DIM, "middle");
let d = "";
for (let i = 0; i <= 150; i++)
d +=
(i ? "L" : "M") +
f1(x + (w * i) / 150) +
" " +
f1(mi - h * 0.36 * lim(forme((i / 50) % 1), -1.15, 1.15));
return L(d, K.cerne, e_);
}
if (t == "sub") {
let a = "",
b = "";
const s = V("SubLvl"),
c = V("BodyLvl");
for (let i = 0; i <= 120; i++) {
const p = i / 120,
u = x + w * p;
a +=
(i ? "L" : "M") +
f1(u) +
" " +
f1(mi - h * 0.4 * s * Math.sin(4 * Math.PI * p));
b +=
(i ? "L" : "M") +
f1(u) +
" " +
f1(mi - h * 0.2 * c * Math.sin(28 * Math.PI * p) * (1 - 0.4 * p));
}
return L(b, K.fil, 1.6, 0.8) + L(a, K.cerne, e_ + 1);
}
if (t == "filtre") {
const cu = V("Cutoff"),
re = V("Reso"),
g = ressort(30 * 2 ** (cu * 9), re),
Y = (db) => lim(y + h * 0.42 - (db * h) / 74, y + 5, y + h + 40);
let d = "", xf = x; for (let i = 0; i <= 120; i++) { const yy = Y(g(30 * 2 ** (i / 120 * 9))); xf = x + w * i / 120; d += (i ? "L" : "M") + f1(xf) + " " + f1(Math.min(yy, y + h)); if (yy >= y + h) break; }
const px = x + w * cu,
py = Y(g(30 * 2 ** (cu * 9)));
return zone(
{
h: "The filter: drag sideways for Cutoff, up for Resonance.",
tire: (dy, dx, q) => {
ecrire(id("Cutoff"), lim(q.v0[0] + dx / w, 0, 1));
ecrire(id("Reso"), lim(q.v0[1] + dy / h, 0, 1));
},
v0: () => [V("Cutoff"), V("Reso")],
},
R(x, y, w, h, 0, "transparent") +
`<path d="${d}V${y + h}H${x}Z" fill="url(#nap)" pointer-events="none"/>` +
L(d, K.cerne, e_) +
C(px, py, 8, K.noir, `stroke="${K.txt}" stroke-width="2.6"`) +
boutonFiltre(x, y, w),
"n",
);
}
if (t == "env") {
const A = V("Attack"),
D_ = V("Decay"),
Su = V("Sustain"),
Re = V("Release"),
b = y + h - 5,
ha = h - 18,
xa = x + 8 + A * w * 0.22,
xd = xa + 12 + D_ * w * 0.3,
xs = x + w * 0.72,
xr = xs + 10 + Re * (w * 0.28 - 18),
ys = b - ha * Su,
yt = b - ha;
const d = `M${f1(x + 6)} ${b}L${f1(xa)} ${f1(yt)}C${f1(xa + (xd - xa) * 0.3)} ${f1(ys - (ys - yt) * 0.1)} ${f1(xa + (xd - xa) * 0.6)} ${f1(ys)} ${f1(xd)} ${f1(ys)}H${f1(xs)}C${f1(xs + (xr - xs) * 0.3)} ${f1(b - (b - ys) * 0.15)} ${f1(xs + (xr - xs) * 0.7)} ${b} ${f1(xr)} ${b}`;
const pt = (px, py, h_, f, v0) =>
zone(
{ h: h_, tire: f, v0 },
C(px, py, 15, "transparent") +
C(px, py, 7, K.noir, `stroke="${K.txt}" stroke-width="2.4"`),
"n",
);
return (
`<path d="${d}V${b}H${x + 6}Z" fill="url(#nap)" pointer-events="none"/>` +
L(d, K.cerne, e_) +
boutonEnv(x, y, w) +
pt(
xa,
yt,
"Attack: drag sideways.",
(dy, dx, q) => ecrire(id("Attack"), lim(q.v0 + dx / (w * 0.22), 0, 1)),
() => V("Attack"),
) +
pt(
xd,
ys,
"Drag sideways: Decay. Up: Sustain.",
(dy, dx, q) => {
ecrire(id("Decay"), lim(q.v0[0] + dx / (w * 0.3), 0, 1));
ecrire(id("Sustain"), lim(q.v0[1] + dy / ha, 0, 1));
},
() => [V("Decay"), V("Sustain")],
) +
pt(
xr,
b,
"Release: drag sideways.",
(dy, dx, q) => ecrire(id("Release"), lim(q.v0 + dx / (w * 0.28), 0, 1)),
() => V("Release"),
)
);
}
if (t == "fenv") {
const b = y + h - 5, ha = h - 16, xa = x + 8 + V("FAtt") * w * 0.25, xd = xa + 10 + V("FDecay") * w * 0.4, ys = b - ha * V("FSus"), d = `M${f1(x + 6)} ${b}L${f1(xa)} ${f1(b - ha)}C${f1(xa + (xd - xa) * 0.3)} ${f1(ys - (ys - b + ha) * 0.1)} ${f1(xa + (xd - xa) * 0.6)} ${f1(ys)} ${f1(xd)} ${f1(ys)}H${f1(x + w - 8)}`;
return zone({ h: "Sideways: Decay. Up: Sustain", v0: () => [V("FDecay"), V("FSus")], tire: (dy, dx, q) => { ecrire(id("FDecay"), lim(q.v0[0] + dx / (w * 0.4), 0, 1)); ecrire(id("FSus"), lim(q.v0[1] + dy / ha, 0, 1)); } }, R(x, y, w, h, 0, "transparent") + `<path d="${d}V${b}H${x + 6}Z" fill="url(#nap)" pointer-events="none"/>` + L(d, K.cerne, e_) + C(xd, ys, 7, K.noir, `stroke="${K.txt}" stroke-width="2.4"`), "n") + boutonEnv(x, y, w);
}
if (t == "duck") {
const b = y + 8, p = V("Duck") * (h - 20), c = w / 2; let d = `M${x + 6} ${b}`;
for (const i of [0, 1]) { const X = x + 6 + i * (c - 4), a = 3 + V("DuckAtt") * 24, l = V("DuckHold") * 30, r = 14 + V("DuckRel") * (c - 70); d += `H${f1(X + 10)}L${f1(X + 10 + a)} ${f1(b + p)}H${f1(X + 10 + a + l)}C${f1(X + 10 + a + l + r * 0.3)} ${f1(b + p * 0.2)} ${f1(X + 10 + a + l + r * 0.6)} ${b} ${f1(X + 10 + a + l + r)} ${b}`; }
return L(d + `H${x + w - 6}`, K.cerne, e_);
}
if (t == "glue") {
const s_ = 0.35 + 0.6 * V("Thresh"), q = 1 - 0.85 * V("GRatio"), X = (u) => x + 8 + u * (w - 16), Y = (u) => y + h - 6 - u * (h - 14);
return L(`M${f1(X(0))} ${f1(Y(0))}L${f1(X(1))} ${f1(Y(1))}`, K.fil, 1.4, 0.5) + L(`M${f1(X(0))} ${f1(Y(0))}L${f1(X(s_))} ${f1(Y(s_))}L${f1(X(1))} ${f1(Y(s_ + (1 - s_) * q))}`, K.cerne, e_);
}
if (t == "deux") {
const c = V("Combine"), mo = V("Morph"), sp = V("Split"), vs = V("VelSplit"), ba = V("Balance"), g1 = Math.min(1, 2 - 2 * ba), g2 = Math.min(1, 2 * ba), hh = (h - 14) / 2, noms = nomsSons();
const une = (X, Y, w_, h_, i, op) => R(X, Y, Math.max(2, w_), Math.max(2, h_), 7, i ? mel(K.bas, K.cerne, 0.55) : K.cerne, `opacity="${f1(op * 100) / 100}" pointer-events="none"`) + (w_ > 74 && h_ > 15 ? T(X + 9, Y + h_ / 2 + 5, noms[i], 12.5, i ? INK : K.enc) : "");
if (c == 0) return une(x, y + 6, w, hh, 0, 0.9) + une(x, y + 12 + hh, w, hh, 1, 0.16);
if (c == 1) return une(x, y + 6, w, hh, 0, 0.15 + 0.75 * g1) + une(x, y + 12 + hh, w, hh, 1, 0.15 + 0.75 * g2);
if (c == 2) return une(x, y + 6, w * sp - 3, h - 8, 0, 0.9) + une(x + w * sp + 3, y + 6, w * (1 - sp) - 3, h - 8, 1, 0.9);
if (c == 3) return une(x, y + 6, w, (h - 8) * (1 - vs) - 3, 1, 0.9) + une(x, y + 9 + (h - 8) * (1 - vs), w, (h - 8) * vs - 3, 0, 0.9);
return une(x, y + 6, w, hh, 0, 0.1 + 0.8 * (1 - mo)) + une(x, y + 12 + hh, w, hh, 1, 0.1 + 0.8 * mo) + L(`M${f1(x + w * mo)} ${y}V${y + h}`, K.txt, 2.4);
}
if (t == "fx") {
const f = 0.25 + 0.7 * (id("EchoFbk") in S ? V("EchoFbk") : 0.5),
p = 26 + 60 * (id("EchoTime") in S ? V("EchoTime") : 0.4),
ec = V("Echo"),
rv = V("Reverb");
let i = 0,
d = `M${x + 18} ${y + h - 6}`;
for (let u = 0; u <= 60; u++)
d += `L${f1(x + 18 + ((w - 26) * u) / 60)} ${f1(y + h - 6 - (h - 20) * 0.8 * rv * Math.exp((-u / 60) * 3.2) * (0.86 + 0.14 * Math.sin(u * 2.7)))}`;
o += `<path d="${d}V${y + h - 6}Z" fill="url(#nap)" pointer-events="none"/>`;
for (
let q = x + 18, a = 1;
q < x + w - 8 && a > 0.04;
q += p, a = i++ ? a * f : ec
)
o += R(
q - 3,
y + h - 6 - (h - 22) * a,
6,
(h - 22) * a,
3,
i ? K.cerne : K.txt,
);
return o;
}
return o;
}
let dansPage = null; // la fenêtre d'un pas, dessinée à sa place dans la bande du bas (SEQ > THIS STEP) : ni cadre ni titre
const initPasBouton = (x, y) => {
if (!bulle || bulle.q != "pas") return "";
const f = initPas(bulle.n);
return bouton(x, y, 96, 26, "INITIALIZE", 0, () => { if (f) f(); }, { s: 13, dim: !f, h: f ? "This step keeps its note, all the rest goes back to its start" : "This step is already as it was at first" });
};
const cadreB = (x, y, w, h, titre, dedans, px) =>
dansPage ? ((dansPage.titre = titre), dedans) :
`<g filter="url(#om)">` +
zone(
{},
R(x, y, w, h, 14, K.bulle, `stroke="${K.acc}" stroke-width="1.8"`),
"",
) +
"</g>" +
T(x + 18, y + 29, titre, 17, INK) +
initPasBouton(x + w - 146, y + 10) +
zone(
{
clic: () => {
bulle = null;
},
h: "Close (Escape)",
},
C(x + w - 24, y + 23, 13, K.noir) +
T(x + w - 24, y + 29, "×", 18, INK, "middle"),
) +
dedans;
const ouvreMv = (q, x, y) => {
bulle = { q: "mv", k: q, x, y };
regVu = q; rangL = 0; const l = S[id(q)] ? liesA(id(q)) : []; if (l.length && !l.some((o) => o.s == source)) source = l[0].s;
};
function curseur(x, y, w, u, f, c, bi, reset) {
const z = bi ? 0.5 : 0;
return zone(
{
tire: (dy, dx, d, p) => f(lim((p.x - x) / w, 0, 1)),
v0: () => 0,
menu: reset ? (pt) => initMenu(pt.x, pt.y, [["Initialize", reset]]) : null,
h: reset ? "Drag sideways. Right click: Initialize" : "Drag sideways.",
},
R(x - 4, y - 10, w + 8, 28, 4, "transparent") +
R(x, y, w, 8, 4, K.fil, 'opacity=".45"') +
R(x + w * Math.min(z, u), y, w * Math.abs(u - z), 8, 4, c) +
C(x + w * u, y + 4, 9, INK, `stroke="${K.enc}" stroke-width="2"`),
"n",
);
}
// ce qui bouge un réglage : demandé à la machine (pont.js), relu d'elle. "LINK" : un pas ou une piste le bouge, pas un lien
let poseLien = (k, s) => { S[k].mv.push({ s, a: 0.25, n: 0 }); }, oteLien = (k, q) => { const l = S[k].mv; l.splice(l.indexOf(q), 1); }, doseLien = (k, q, a) => { q.a = a; }, parNote = (k, q) => { q.n = q.n ? 0 : 1; }, coupeLien = (k, q) => { q.off = q.off ? 0 : 1; };
let tireLien = (k, s, a) => { let q = liesA(k).find((o) => o.s == s); if (!q) S[k].mv.push((q = { s, a, n: 0 })); doseLien(k, q, a); }; // from the knob itself: the link is made by the first move
let seveLa = () => true, noteDe = () => true, liable = () => true, autresSources = () => [], traceDe = () => [], courbeDe = () => null, dessineCourbe = () => {}, reglesDe = () => [], poseRegle = () => {}, ouvreSeve = () => {}, sansSource = () => false, pasSeve = () => null, posePas = () => {}, desSeve = () => {};
const liesA = (k) => S[k].mv.filter((q) => q.s != "LINK"), centre0 = (u) => (Math.abs(u * 2 - 1) < 0.04 ? 0 : f1((u * 2 - 1) * 100) / 100);
const sourcesPlus = (x, y, prend, on) => { const l = autresSources(); return bouton(x, y, on ? 14 + on.length * 7.4 : 76, 30, on || "MORE ▾", !!on, () => { menu = { x, y, w: 250, o: l, i: l.indexOf(on), f: (i) => prend(l[i]) }; }, { s: 13, h: "The macros, the other machines, the light, the followers: every other source" }); };
const DITS = { VELOCITY: "How hard the key is hit", NOTE: "Low notes to the left, high notes to the right", RANDOM: "Another value for each note", PRESSURE: "The finger that presses the key or the pad", KICK: "A dip each time the kick plays" };
let source = "LFO 1";
const liensDe = (q) => Object.keys(S).filter((k) => S[k].mv && S[k].mv.length && k.replace(/\d*\..*/, "") == m).flatMap((k) => liesA(k).map((o) => ({ k, o }))).filter((z) => !q || z.o.s == q).filter((z, i, l) => z.o.c == null || l.findIndex((o) => o.o.c == z.o.c && o.o.i == z.o.i && o.o.n == z.o.n) == i); // two places of the page on one setting of the machine: one link
const ouvreLiens = (q) => {
if (M().lesLiens) return M().lesLiens();
if (bulle && bulle.q == "liens" && !q) { bulle = null; return; }
replie = 0;
bulle = { q: "liens", panel: q ? 0 : 1 };
if (q) source = q;
else if (!sansSource() && (!(source in SRC) || source == "KICK")) source = "LFO 1";
};
const lienBouton = (k, s) => liesA(k).find((o) => o.s == s && (!(bulle && bulle.panel) || !!o.n == !!bulle.note));
const lie = (k) => { const q = lienBouton(k, source); q ? oteLien(k, q) : poseLien(k, source); };
const blocDe = (k) => (M().ou[k.split(".")[1]] || ["SEQ"])[0];
function fenPas() {
if (M().carte) return M().carte(bulle.n, bulle.i); // la carte d'un pas, propre à la machine
const n = bulle.n, bend = comme("racine") && !M().sansBend, j = deuxInserts_() ? slotPas_ : 0, extra = n[j ? "ins2" : "ins"] ? 68 : 10, w = 620, h = (bend ? 236 : 194) + extra, q_ = plan().seq, g_ = (bulle.l || 0) + 10, x = lim(bulle.x + g_ + w < W - 12 ? bulle.x + g_ : bulle.x - g_ - w, 12, W - w - 12), y = lim(bulle.y, 56, Math.max(56, Math.min(basVu() - 8, q_.y + q_.h) - h)), ks = cellesPas_(n); let o = "", X = x + 18;
const choix = (xx, yy, l, t, liste_, i, f, h_) => liste(xx, yy, l, 32, t, () => { menu = { x: xx, y: yy, w: l, o: liste_, i, f }; }, { s: t.length * 7.4 > l - 26 ? 12 : 14, h: h_ });
if (!ks.length) o += T(x + 18, y + 62, "Turn a knob here. The step keeps the difference as you move the main knob.", 14, DIM);
ks.slice(0, 6).forEach((k) => { const t = nomPuce_(n, k) + " " + texte(k, n.k[k]), l = 34 + t.length * 6.9; if (X + l > x + w - 16) return; o += zone({ clic: () => { delete n.k[k]; }, h: "Click: this knob goes back to what the other steps have" }, R(X, y + 44, l, 28, 14, K.noir, `stroke="${K.txt}" stroke-width="1.2"`) + T(X + 12, y + 63, t, 13, K.txt) + T(X + l - 13, y + 63, "×", 15, INK, "middle")); X += l + 6; });
const yi = y + 84;
o += (deuxInserts_() ? slotChoix_(x + 14, yi + 4) : T(x + 18, yi + 21, "INSERT", 13, K.txt)) + insertPas(n, j, x + 94, yi, w - 198);
if (gardePas_(n) || n.be) o += bouton(x + w - 92, yi, 74, 30, "CLEAR", 0, () => { retirePas_(n); n.be = n.gl = n.ro = 0; }, { s: 13, h: "This step plays like the others" });
const yr = y + 142 + extra; o += (aRoule_() ? T(x + 18, yr + 21, "ROLL", 13, K.txt) + choix(x + 72, yr, 118, ROULE[n.ro || 0], ROULE.slice(0, comme("foret") ? 9 : 8), n.ro || 0, (i) => (n.ro = i), "The shape of the repeats in this step") : "") + bouton(x + 334, yr, 268, 32, "KNOBS SLIDE TO THE NEXT STEP", n.gl, () => { n.gl = n.gl ? 0 : 1; }, { s: 13, h: "The knobs of this step slide to those of the next step" });
if (bend) { const yb = y + 186 + extra, F = ["none", ...LI.bendForme]; o += T(x + 18, yb + 21, "BEND", 13, K.txt) + choix(x + 72, yb, 118, F[n.be || 0], F, n.be || 0, (i) => { n.be = i; n.bv = n.bv ?? 0.75; }, "The note bends during this step"); if (n.be) o += curseur(x + 204, yb + 12, 150, n.bv ?? 0.75, (u) => (n.bv = Math.round(u * 24) / 24), K.acc, 1) + T(x + 366, yb + 21, signe(Math.round((n.bv ?? 0.75) * 24 - 12)) + " semitones", 13, INK) + (n.be > 1 ? choix(x + 484, yb, 118, "in " + LI.bendTemps[n.bt ?? 4], LI.bendTemps, n.bt ?? 4, (i) => (n.bt = i), "How fast") : ""); }
return cadreB(x, y, w, h, `Step ${bulle.i + 1}   ${M().ditPas ? M().ditPas(n, bulle.i) : n.n ? nomAccord(n.n) : comme("foret") ? PISTES[e().ed][0] : n.on ? nom(n.s, octV()) : ""}`, o);
}
function lien(P, i, X, Y, ep, meme) {
const n = P[i];
if (!n.on) return "";
let k = i,
o = "";
while (k + 1 < NP && P[k + 1].t && !P[k + 1].on && meme(k, k + 1)) k++;
const c = mel(K.bas, K.haut, lim((n.v - 50) / 77, 0, 1)),
y = Y(i),
q = P[k + 1];
if (n.sl && q && q.on && meme(k, k + 1)) {
if (k > i) o += L(`M${f1(X(i))} ${f1(y)}H${f1(X(k))}`, c, ep);
const a = X(k),
b = X(k + 1),
y2 = Y(k + 1),
d = (b - a) * 0.55;
o +=
L(
`M${f1(a)} ${f1(y)}C${f1(a + d)} ${f1(y)} ${f1(b - d)} ${f1(y2)} ${f1(b)} ${f1(y2)}`,
c,
ep,
) +
L(
`M${f1(a)} ${f1(y - ep * 0.22)}C${f1(a + d)} ${f1(y - ep * 0.22)} ${f1(b - d)} ${f1(y2 - ep * 0.22)} ${f1(b)} ${f1(y2 - ep * 0.22)}`,
K.d[0],
1.5,
0.5,
);
} else if (k > i)
o +=
L(`M${f1(X(i))} ${f1(y)}H${f1(X(k) + ep)}`, c, ep) +
L(
`M${f1(X(i))} ${f1(y - ep * 0.22)}H${f1(X(k) + ep)}`,
K.d[0],
1.5,
0.45,
);
return o;
}
function disque(n, x, y, r, s, vif, rate, tx, gr = "disq") {
let o = "";
if (n.a || vif)
o += C(
x,
y,
r + 3,
K.hi,
`filter="url(#lu)" opacity="${vif ? 0.95 : 0.4}" pointer-events="none"`,
);
const creux = n.p < 100 || rate;
o +=
C(x, y, r + 2.4, K.enc) +
C(
x,
y,
r,
creux ? K.sel : `url(#${gr})`,
creux ? `stroke="${K.bas}" stroke-width="1.5"` : "",
);
for (const q of [0.82, 0.62])
o += C(
x,
y,
r * q,
"none",
'stroke="#FFF1DC" stroke-width="1" opacity=".18"',
);
return (
o +
T(x, y + s * 0.36, tx, s, creux ? INK : K.enc, "middle") +
((n.k && Object.keys(n.k).length) || n.ins
? C(
x + r * 0.8,
y - r * 0.8,
5,
K.txt,
`stroke="${K.enc}" stroke-width="2"`,
)
: "")
);
}
const voixR = () => String(S[id("Family")].o[S[id("Family")].v]); // the family of the sound shown (RACINE, SPORE)
/// A cycle of the families whose wave is a known one, moved by their two settings; the others are not drawn.
function formeR() {
const f = V("Formant"), b = V("Barrel"), dent = (t) => 1 - 2 * t, carre = (t, l) => (t < l ? 1 : -1), sinus = (t) => Math.sin(2 * Math.PI * t), tri = (t) => 1 - 4 * Math.abs(((t + 0.75) % 1) - 0.5), F_ = voixR();
if (F_ == "ACID" || F_ == "TB-303" || F_ == "DEVIL") return (t) => 0.9 * ((1 - f) * dent(t) + f * carre(t, 0.5));
if (F_ == "SAW" || F_ == "REESE" || F_ == "SUPERSAW") return (t) => 0.9 * dent(t);
if (F_ == "SQUARE") return (t) => 0.9 * carre(t, 0.5 - 0.45 * f);
if (F_ == "TRI") return (t) => { const z = tri(t) * (1 + 2 * f); return 0.9 * Math.asin(Math.sin((z * Math.PI) / 2)) * (2 / Math.PI); };
if (F_ == "SINE") return (t) => 0.8 * sinus(t) + 0.35 * f * sinus(2 * t);
if (F_ == "SUB 808") return (t) => 0.9 * sinus(t);
if (F_ == "BASIC") { const O_ = [sinus, tri, dent, (t) => carre(t, 0.5), (t) => carre(t, 0.25), (t) => carre(t, 0.1), (t) => 1.3 * Math.max(0, sinus(t)) - 0.4, (t) => 0.5 * (sinus(t) + 0.7 * sinus(2 * t) + 0.5 * sinus(4 * t))], q = Math.min(6, Math.floor(f * 7)), u = f * 7 - q; return (t) => 0.9 * ((1 - u) * O_[q](t) + u * O_[q + 1](t)); }
if (F_ == "SH-101") return (t) => 0.8 * ((1 - f) * dent(t) + Math.min(1, 2 * f) * carre(t, 0.5 - 0.8 * Math.max(0, f - 0.5)));
if (F_ == "MANGROVE") return (t) => sinus(t) * (1 - 0.5 * b) + 0.75 * Math.exp(-3.2 * t) * Math.sin(2 * Math.PI * (1 + 6 * f) * t) * (0.4 + 0.6 * b);
return null;
}
/// A voice that came with envelopes, or a filter, of its own (RACINE, SPORE: a 303, a TAURUS, a Moog...): `k` EnvOwn or FltOwn. 0: it has
/// none, 1: its own plays, 2: the whole stages, or the filter of the list. Turning what it did not read passes to 2 by itself.
const propre_ = (k) => { const a = S[id(k)]; return !a || !comme("racine") || sansEffet(id(k)) ? 0 : a.v ? 2 : 1; };
const boutonEnv = (x, y, w) => { const p = propre_("EnvOwn"); return !p ? "" : bouton(x + w - 142, y + 5, 134, 24, p == 2 ? "ENVELOPE: FULL" : "ENVELOPE: ITS OWN", p == 2, () => ecrire(id("EnvOwn"), p == 2 ? 0 : 1), { s: 11.5, h: p == 2 ? "Full: Attack, Decay, Sustain and Release shape the sound, one set for its filter and one for its volume. Click: back to the envelope it was built with" : "The envelope this sound was built with. Click for the whole stages, or just turn any of them" }); };
const boutonFiltre = (x, y, w) => { const p = propre_("FltOwn"); return !p ? "" : bouton(x + w - 142, y + 5, 134, 24, "ITS OWN FILTER", p == 1, () => ecrire(id("FltOwn"), p == 1 ? 1 : 0), { s: 11.5, h: p == 1 ? "This sound goes through the filter it was built with. Choose any in the list, or click" : "It goes through the filter of the list. Click: back to its own" }); };
function forme(t) { // un cycle, t de 0 à 1
if (M().forme) return M().forme(t); if (comme("racine")) return formeR()(t);
const pw = 0.5 + 0.42 * V("PWM"); return 0.85 * V("Saw") * (1 - 2 * t) + 0.6 * V("Pulse") * (t < pw ? 1 : -1) + 0.3 * V("SubO") * (t < 0.5 ? 1 : -1);
}
const nappe = (d, b, x) => `<path d="${d}V${f1(b)}H${f1(x)}Z" fill="url(#nap)" pointer-events="none"/>`, trace = (n, X, Y) => { let d = ""; for (let i = 0; i <= n; i++) d += (i ? "L" : "M") + f1(X(i / n)) + " " + f1(Y(i / n)); return d; };
const DESSINS = {
fx(x, y, w, h) { const k = id("EchoTime") in S ? S[id("EchoTime")] : S[m + ".EchoTime"], t_ = k.o[k.v], z = t_.match(/^(\d+)\/(\d+)([DT])?$/), pas = z ? (z[1] / z[2]) * 16 * (z[3] == "D" ? 1.5 : z[3] == "T" ? 2 / 3 : 1) : 2, f = V("EchoFbk"), dose = comme("foret") ? 0.8 : Math.max(0.25, V("Echo")), p = (w - 30) / 32, H = h - 12; let o = ""; for (let i = 0; i <= 32; i += 4) o += L(`M${f1(x + 12 + i * p)} ${y + 2}V${y + h - 4}`, K.fil, 1, i % 16 ? 0.22 : 0.5); for (let q = 0, a = 1, i = 0; q <= 32 && a > 0.03; q += pas, a = i++ ? a * f : dose) o += R(x + 9 + q * p, y + 4 + H * (1 - a), 6, H * a, 3, i ? K.cerne : K.txt); return o; },
coup(x, y, w, h, ep) { const mi = y + h / 2, de = 0.06 + 0.9 * V("Decay") * (0.4 + 0.6 * V("X2")), f = 14 + 30 * V("X1"), a = V("PEnv") - 0.5, fv = famVoix(e().ed), br = fv in BRUIT_ ? BRUIT_[fv] : [0.02, 0.5, 0.75, 0.95, 0.95, 0.05, 0.9, 0.15][e().ed] || 0; if (fv == "EMPTY") return L(`M${x} ${f1(mi)}H${f1(x + w)}`, K.fil, 1.4, 0.6) + T(x + w / 2, mi - 12, "This track has no sound: choose a family and a sound above", 13.5, K.txt, "middle"); const Y = (u) => { const en = Math.exp(-u / (de * 0.42)), s = Math.sin(2 * Math.PI * f * (u - a * 0.09 * (1 - Math.exp(-u * 9)))), z = Math.sin(u * 7919) * Math.cos(u * 3571); return mi - (h * 0.44) * en * (s * (1 - br) + z * br); }; return L(`M${x} ${f1(mi)}H${f1(x + w)}`, K.fil, 1, 0.35) + L(trace(420, (u) => x + u * w, Y), K.cerne, 1.9); },
ahd(x, y, w, h, ep) { const F_ = comme("foret"), on = !F_ || V("Hold") < 0.995, bt = !F_ ? "" : bouton(x + w - 116, y + 6, 108, 24, on ? "ENVELOPE ON" : "ENVELOPE OFF", on, () => enveloppe(!on), { s: 12, h: on ? "Off: the sound ends by itself, as its own Decay in SOURCE says" : "On: Attack, Hold and Decay shape the sound, and only them: the Decay of SOURCE goes to its longest" });
if (!on) return L(`M${f1(x + 6)} ${f1(y + h * 0.66)}H${f1(x + w - 6)}`, K.fil, 2, 0.8) + T(x + 14, y + h * 0.66 - 14, "The sound ends by itself:", 13.5, INK) + T(x + 14, y + h * 0.66 + 22, "its Decay is the one of SOURCE", 13.5, DIM) + bt;
const b = y + h - 5, ha = h - 16, xa = x + 8 + V("Attack") * w * 0.25, xh = xa + 8 + V("Hold") * w * 0.3, xd = xh + 10 + V("Decay") * w * 0.36, d = `M${f1(x + 6)} ${f1(b)}L${f1(xa)} ${f1(b - ha)}H${f1(xh)}C${f1(xh + (xd - xh) * 0.25)} ${f1(b - ha * 0.3)} ${f1(xh + (xd - xh) * 0.6)} ${f1(b)} ${f1(xd)} ${f1(b)}`, pt = (px, py, q, k, l) => zone({ h: k + ": drag sideways.", v0: () => V(k), tire: (dy, dx, z) => ecrire(id(k), lim(z.v0 + dx / (w * l), 0, 1)) }, C(px, py, 15, "transparent") + C(px, py, 7, K.noir, `stroke="${K.txt}" stroke-width="2.4"`), "ew"); return nappe(d, b, x + 6) + L(d, K.cerne, ep) + pt(xa, b - ha, 0, "Attack", 0.25) + pt(xh, b - ha, 0, "Hold", 0.3) + pt(xd, b, 0, "Decay", 0.36) + bt; },
sature(x, y, w, h, ep) { const g = 1 + 9 * V("Drive"), t = V(id("DType") in S ? "DType" : "DrvType"), f = (q) => { const z = q * g; return t == 1 ? lim(z, -1, 1) : t == 2 ? Math.sin(z * 1.3) : t == 3 ? Math.tanh(z + 0.25) - 0.22 : Math.tanh(z); }; return L(`M${x} ${f1(y + h / 2)}H${f1(x + w)}`, K.fil, 1, 0.35) + L(trace(180, (u) => x + u * w, (u) => y + h / 2 - h * 0.4 * f(Math.sin(u * 4 * Math.PI) * 0.8)), K.cerne, ep); },
euclide(x, y, w, h) { // deux anneaux : les coups, et ceux du second Euclid dedans
const J_ = ouJoue(ligneOuverte());
const r = Math.min(h / 2 - 9, 74), cx = x + Math.min(w / 2, r + 60), cy = y + h / 2, a = cercle(compte("Pul"), compte("Rot")), b = cercle(compte("AccP"), compte("AccR")), c = cercle(compte("E2P"), compte("E2R")); let o = C(cx, cy, r, "none", `stroke="${K.fil}" stroke-width="1.4" opacity=".6"`) + C(cx, cy, r * 0.62, "none", `stroke="${K.fil}" stroke-width="1.4" opacity=".35"`);
for (let i = 0; i < 16; i++) { const g = (i / 16) * 2 * Math.PI, X = Math.sin(g), Y = -Math.cos(g), vif = J_ >= 0 && J_ % 16 == i; o += C(cx + r * X, cy + r * Y, a[i] ? (b[i] ? 7.5 : 5.6) : 2.6, vif ? "#FFF" : a[i] ? PISTES[e().ed][4] : K.fil) + C(cx + r * 0.62 * X, cy + r * 0.62 * Y, c[i] ? 4.4 : 1.8, c[i] ? K.txt : K.fil); }
o += T(cx, cy + 6, compte("Pul") || "–", Math.min(26, r * 0.42), INK, "middle"); const x1 = cx + r + 34, larg = x + w - 14 - x1; if (larg > 260) { const pq = larg / 16, hq = Math.min(30, h * 0.36); for (let i = 0; i < 16; i++) { const X = x1 + i * pq + (i >> 2) * 0, vif = J_ >= 0 && J_ % 16 == i; o += R(X, cy - hq - 3, pq - 4, hq, 6, a[i] ? PISTES[e().ed][4] : K.c1, vif ? 'stroke="#FFF" stroke-width="2"' : i % 4 ? "" : `stroke="${K.fil}" stroke-width="1"`) + (a[i] && b[i] ? R(X + 4, cy - hq + 1, pq - 12, 4, 2, "#FFF1DC") : "") + R(X, cy + 3, pq - 4, hq * 0.6, 5, c[i] ? K.txt : K.c1, V("E2M") ? "" : 'opacity=".5"'); } }
return zone({ h: "Drag up: more hits. Sideways: turn them.", v0: () => [V("Pul"), V("Rot")], tire: (dy, dx, q) => { const p = [lim(q.v0[0] + dy / 160, 0, 1), lim(q.v0[1] + dx / 220, 0, 1)]; ecrire(id("Rot"), p[1]); ecrire(id("Pul"), p[0]); } }, R(x, y, w, h, 0, "transparent") + o, "n"); },
melange(x, y, w, h, ep) { // RACINE : le son A, le son B, et où l'on est entre les deux
const u = V("AB"), q = V("Layer"), g = q == 1 ? [1, 1] : [1 - u, u], X = x + 60 + u * (w - 120), Y = y + h * 0.72, ed = e().ed; let o = ""; for (const i of [0, 1]) { e().ed = i; if (comme("racine") && !formeR()) continue; let d = ""; for (let k = 0; k <= 90; k++) d += (k ? "L" : "M") + f1(x + 12 + (i ? w / 2 : 0) + ((w / 2 - 24) * k) / 90) + " " + f1(y + h * 0.32 - h * 0.24 * lim(forme((k / 45) % 1), -1.1, 1.1) * (0.25 + 0.75 * g[i])); o += L(d, i ? mel(K.cerne, "#FFFFFF", 0.35) : K.cerne, ep, 0.25 + 0.75 * g[i]); } e().ed = ed;
return zone({ h: "Drag sideways: from sound A to sound B", v0: () => V("AB"), tire: (dy, dx, z) => ecrire(id("AB"), lim(z.v0 + dx / (w - 120), 0, 1)) }, R(x, y, w, h, 0, "transparent") + o + T(x + 34, Y + 5, "A  " + nomsSons()[0], 12.5, INK, "start") + T(x + w - 34, Y + 5, nomsSons()[1] + "  B", 12.5, INK, "end") + L(`M${f1(x + 60)} ${f1(y + h - 9)}H${f1(x + w - 60)}`, K.fil, 4, 0.5) + C(X, y + h - 9, 7, K.noir, `stroke="${K.txt}" stroke-width="2.6"`), "ew"); },
arp(x, y, w, h) { const N = 16, n = [[0, 1, 2, 3], [3, 2, 1, 0], [0, 1, 2, 3, 2, 1], [2, 0, 3, 1, 0, 2, 1, 3], [1, 0, 3, 2], [0]][V("ArpMode")], oc = V("ArpOct") + 1, tot = 4 * oc - 1, p = (w - 16) / N; let o = ""; for (let i = 0; i < N; i++) { const z = n[i % n.length] + 4 * (Math.floor(i / n.length) % oc), pile = V("ArpMode") == 5 ? [0, 1, 2, 3] : [z]; for (const q of pile) o += R(x + 8 + i * p, y + h - 10 - (q / tot) * (h - 20) - 3, Math.max(4, p * V("ArpGate")), 6, 3, joue >= 0 && joue % 16 == i ? "#FFF" : K.cerne, V("Arp") ? "" : 'opacity=".35"'); } return o; },
lfo(x, y, w, h, ep) { const z = S[id("LWave")], nom_ = z ? z.o[z.v].replace("&amp;", "&") : "TRI", n = 1 + Math.round(V("LRate") * 7), a = 0.25 + 0.75 * (S[id("LDepth")] ? V("LDepth") : 0.6), F = { SINE: (p) => Math.sin(2 * Math.PI * p), TRI: (p) => 1 - 4 * Math.abs(((p + 0.75) % 1) - 0.5), SAW: (p) => 1 - 2 * p, RAMP: (p) => 2 * p - 1, SQUARE: (p) => (p < 0.5 ? 1 : -1), "S&H": (p) => Math.sin(Math.floor(p * 4 + 1) * 12.9), SMOOTH: (p) => Math.sin(2 * Math.PI * p) * 0.6 + Math.sin(4 * Math.PI * p + 1) * 0.35 }[nom_]; return L(trace(260, (u) => x + 6 + (w - 12) * u, (u) => y + h / 2 - F((u * n) % 1) * a * (h / 2 - 8)), K.cerne, ep); },
};
// --- LINKS, inside a machine: one window over the sequence, two ways in. bulle.q "liens": a source, all that it moves; "mv": a setting,
// all that moves it. Left: the movement and its settings. Middle: the links. Right: the settings of the machine, by page or by a word.
let plume_ = null; // la courbe qu'on dessine à la souris
let replie = 0, cherche = "", rangG = 0, rangL = 0, regVu = "", vifL = null;
const SEVE_ = { ordre: [0, 1, 10, 6, 5, 14, 3, 9, 7, 11, 12, 2, 4, 8, 13, 15], noms: ["LFO", "FREE", "ENVELOPE", "RANDOM", "FOLLOWER", "STEPS", "CURVE", "TURING", "MIX", "WOGGLE", "LINKED", "DÉJÀ VU", "MUSE", "DELAY", "GRID", "SLOPE"], // SÈVE's own words (seve.js): the types, then the four settings of each
regs: [["Rate", "Shape", "Start", "Pace"], ["Rate", "Shape", "Start", "Pace"], ["Decay", "Attack", "Starts On", "Notes Of"], ["Rate", "Spread", "", "Pace"], ["Release", "Gain", "", "Listens To"], ["Step", "Glide", "Length", "Pace"], ["Length", "Plays", "Grid", "Once: On"], ["Rate", "Change", "Length", "Stairs"], ["Curve A", "Mixed By", "Curve B", ""], ["Rate", "Nervous", "Nearby", "Gives"], ["First Lasts", "Shape", "Closer", "Plays"], ["Rate", "New, Loop", "To Edges", "Loop"], ["Step", "Air", "Loop", "Gives"], ["Step", "Late By", "Copy Of", ""], ["Columns", "Rows", "Glide", "Path"], ["Rise", "Fall", "Follows", "Gives"]], fin: ["Amplitude", "Offset", "Smoothing"] };
const numSeve = (s) => (/^SÈVE \d+$/.test(s) ? +s.split(" ")[1] : 0), liensLa = () => !!bulle && bulle.q == "liens" && (!bulle.panel || (bulle.panel == 1 && !bulle.unavailable)) && !sansSource();
const court = (t, n) => { const u = String(t).split("&amp;").join("&").split("&lt;").join("<"); return (u.length > n ? u.slice(0, Math.max(1, n - 1)) + "." : u).split("&").join("&amp;"); };
const elDe = (k) => (+k.split(".")[0].slice(m.length) || 1) - 1, nomElt = (i) => { if (comme("foret")) return PISTES[i][0]; const t = nomsSons()[i] || ""; return !t ? String(i + 1) : t.slice(-2) == " " + (i + 1) || M().son.length < 2 ? t : (comme("racine") ? "AB"[i] : i + 1) + " " + t; };
const nomReg = (k) => { const q = k.split(".")[1], n = S[k].n || q, b = /^(Amount|Level|Mix|Rate|Depth|Tune|Decay|Attack|Release|Time|Tone|Size|Type|Width|Color)$/.test(n) && !/^X\d/.test(q) ? blocCourt(q) : ""; return b && b.toUpperCase().indexOf(n.toUpperCase()) < 0 ? b + " " + n : n; };
const lieuDe = (k) => { const q = k.split(".")[1], n = comme("foret") ? 8 : (M().son || []).length; return (M().ou[q] || ["SEQ"])[0] + (n > 1 && !M().commun.has(q) ? ", " + nomElt(elDe(k)) : ""); };
const versSource = (s) => { source = s; rangL = 0; bulle = { q: "liens" }; }, versReg = (k) => { const q = k.split(".")[1]; if (!M().commun.has(q) && elDe(k) != e().ed) { e().ed = elDe(k); suitElement(); } regVu = q; rangL = 0; bulle = { q: "mv", k: q, x: 0, y: 0 }; };
// the settings of the element shown that a source can move: their tab, their page. Asked again twice a second
const LB_ = { t: -1e9, cle: "", l: [] };
function liables() {
const t = performance.now(), cle = m + "/" + e().ed; if (LB_.cle == cle && t - LB_.t < 500) return LB_.l; const l = [], vus = {};
for (const o in M().ong) for (const p in M().ong[o]) if (typeof M().ong[o][p] != "string") for (const b of M().ong[o][p]) for (const q of visibles(b[2])) { const k = id(q), a = S[k]; if (!a || vus[k] || !a.n || !(a.t == ":" || a.t == "=" || a.t == "!") || !liable(k)) continue; vus[k] = 1; l.push({ q, k, o, p, n: nomReg(k) }); }
LB_.t = t; LB_.cle = cle; LB_.l = l; return l;
}
const montreReg = (z) => { vaA(z.o, z.p); regVu = z.q; }; // its page opens below: its knob is seen
/// The settings of the source shown: a name, its words or how far it is (0 to 1), what it says, how to set it.
function reglagesSource() {
const n = numSeve(source), G = reglesDe(source), l = [], un = (g, i, nom_) => l.push({ n: nom_, mots: g[4].length ? g[4] : null, i: Math.round(g[3] - g[1]), u: lim((g[3] - g[1]) / (g[2] - g[1] || 1), 0, 1), dit: g[5], bi: g[1] < 0, met: (v) => poseRegle(source, i, g[4].length ? g[1] + v : g[1] + v * (g[2] - g[1])) });
if (n) { const t = G[0] ? Math.round(G[0][3]) : 0; G.forEach((g, i) => { if (!i || (t == 6 && i == 4 && G[2] && !G[2][3])) return; const nom_ = i < 5 ? (SEVE_.regs[t] || [])[i - 1] : i < 8 ? SEVE_.fin[i - 5] : t == 6 ? "Time" : ""; if (nom_) un(g, i, nom_); }); return l; }
if (/^SLOW LFO [1-8]$/.test(source) && (m == "brume" || m == "friche")) {
const layer = +source.slice(-1) - 1;
for (const q of ["MShape", "MSync", "MRate", "MDepth", "MOffset"]) {
const k = cleA(q, layer), a = S[k];
if (a) l.push({ n: a.n, mots: a.t == ":" ? null : a.o, i: a.v, u: a.v, dit: texte(k, a.v), met: (v) => ecrire(k, v) });
}
return l;
}
const B = source == "LFO 1" && M().ong.MOD && M().ong.MOD.LFO; // the LFO of the machine: the knobs of its page MOD, LFO
if (Array.isArray(B)) for (const b of B) for (const q of visibles(b[2])) { const k = id(q), a = S[k]; if (a && (a.t == ":" || a.t == "=" || a.t == "!") && l.length < 8) l.push({ n: a.n, mots: a.t == ":" ? null : a.t == "!" ? ["off", "on"] : a.o, i: a.v, u: a.v, dit: texte(k, a.v), met: (v) => ecrire(k, v) }); }
if (!l.length) G.forEach((g, i) => un(g, i, g[0])); return l.slice(0, 8);
}
const petitReglage = (x, y, w, g, c) => { const lt = Math.floor((w - 6) / 7), d = String(g.dit == null ? "" : g.dit); return T(x + 2, y + 11, court(g.n, g.mots ? lt : Math.max(6, lt - d.length)), 12.5, K.txt) + (g.mots ? liste(x, y + 16, w, 26, court(g.mots[g.i] == null ? "" : g.mots[g.i], Math.floor((w - 28) / 7)), MENU(x, y + 16, Math.max(120, w), g.mots, g.met, g.i), { s: 12.5, h: g.n + ", of " + source }) : T(x + w - 2, y + 11, d, 12.5, INK, "end") + curseur(x + 9, y + 25, w - 18, g.u, g.met, c, g.bi)); };
/// What the source gives, drawn over the window ten times a second and more, without the rest of the page (pont.js, lisLiens).
function vifLien() {
const v = traceDe(), z = vifL; if (!z || !v.length) return ""; const Y = (u) => z.y + z.h / 2 - lim(u, -1, 1) * (z.h / 2 - 10), u = v[v.length - 1]; let o = "";
if (!z.fixe && v.length > 1) { let d = ""; const p = (z.w - 26) / 199; for (let i = 0; i < v.length; i++) d += (i ? "L" : "M") + f1(z.x + z.w - 16 - (v.length - 1 - i) * p) + " " + f1(Y(v[i])); o = L(d, z.c, 2.6); }
return o + C(z.x + z.w - 16, Y(u), 6, "#FFF6E4") + T(z.x + z.w - 12, z.y + 18, signe(Math.round(u * 100)) + " %", 13, INK, "end");
}
function mouvement(x, y, w, h, c) { // the movement of the source; a curve and the steps of SÈVE are drawn with the mouse
const n = numSeve(source), P = n ? pasSeve(n) : null, cb = n && !P ? plume_ || courbeDe(n) : null, yv = (v) => y + h / 2 - lim(v, -1, 1) * (h / 2 - 10); let fond = R(x, y, w, h, 11, K.noir) + L(`M${x + 10} ${f1(yv(0))}H${x + w - 10}`, K.fil, 1, 0.5); vifL = { x, y, w, h, c, fixe: !!(P || cb) };
if (P) { const p = (w - 20) / P.n; for (let k = 0; k < P.n; k++) { const v = P.v[k] || 0; fond += R(x + 10 + k * p + 0.6, Math.min(yv(0), yv(v)), Math.max(1, p - 1.6), Math.max(2.5, Math.abs(yv(v) - yv(0))), 2, c, 'opacity=".75"'); } }
else if (cb && cb.length > 1) fond += L(trace(cb.length - 1, (u) => x + 10 + (w - 20) * u, (u) => yv(cb[Math.round(u * (cb.length - 1))])), c, 2.6);
const dit_ = !n ? DITS[source] || "What it gives now" : P ? "Draw its steps here" : cb ? "Draw it here with the mouse" : "Draw here: it becomes your curve", vif = `<g id="lienvif" pointer-events="none">${vifLien()}</g>` + T(x + 12, y + 18, court(source, Math.floor((w - 74) / 7.2)), 13, c) + T(x + 12, y + h - 9, court(dit_, Math.floor((w - 24) / 6.9)), 12.5, DIM);
if (!n) return fond + vif;
const val = (p) => lim((y + h / 2 - p.y) / (h / 2 - 10), -1, 1), part_ = (p) => lim((p.x - x - 10) / (w - 20), 0, 1);
if (P) { const met = (p, d) => { const k = Math.min(P.n - 1, Math.floor(part_(p) * P.n)), v = Math.abs(val(p)) < 0.04 ? 0 : val(p), k0 = d ? d.k : k, v0 = d ? d.v : v; for (let j = Math.min(k, k0); j <= Math.max(k, k0); j++) { P.v[j] = k == k0 ? v : v0 + ((v - v0) * (j - k0)) / (k - k0); posePas(n, j, P.v[j]); } return { k, v }; }; return zone({ h: "Draw the steps in one stroke. They are shared by every machine.", v0: (p) => ({ d: met(p) }), tire: (dy, dx, z, p) => { z.v0.d = met(p, z.v0.d); } }, fond, "cross") + vif; }
const va = (p) => { const i = Math.round(part_(p) * 63), v = val(p), d = plume_.la == null ? i : plume_.la, q = Math.abs(i - d); for (let j = 0; j <= q; j++) plume_[d + (i > d ? j : -j)] = q ? plume_.v + ((v - plume_.v) * j) / q : v; plume_.la = i; plume_.v = v; };
return zone({ h: "Draw the curve with the mouse. It is shared by every machine.", v0: (p) => { plume_ = Array.from({ length: 64 }, (_, i) => (cb && cb.length > 1 ? cb[Math.round((i / 63) * (cb.length - 1))] : 0)); plume_.la = null; va(p); return 0; }, tire: (dy, dx, z, p) => { if (plume_) va(p); }, fin: () => { if (plume_) dessineCourbe(n, plume_); plume_ = null; } }, fond, "cross") + vif;
}
const titreC = (x, y, t) => T(x, y + 18, t, 13, K.acc, "start", 'letter-spacing="1.2"'), tourne_ = (x, y, w, de, n, tot, f) => (tot > n ? bouton(x, y, w, 26, `${de + 1}-${Math.min(tot, de + n)} / ${tot} ›`, 0, () => f(de + n < tot ? de + n : 0), { s: 12.5, h: "The next ones" }) : "");
function colLiens(x, y, w, h, l, par, a) { // the links: how much, the other way round, off, note by note, away
const n = Math.max(1, Math.floor((h - 26) / 40)), de = rangL < l.length ? rangL : 0, qui = par ? nomReg(a) : source; let o = titreC(x, y, par ? "WHAT MOVES IT" : "WHAT IT MOVES") + tourne_(x + w - 104, y, 104, de, n, l.length, (v) => { rangL = v; });
if (!l.length) {
const p = Math.min(40, (h - 30) / 3), c = srcCol(source), E_ = par ? [["Click a source above", `it moves ${qui} at once`], ["Drag its amount here", "how far it goes, up or down"], ["Click its name", "to see all that it moves"]] : [["Choose a source above", `now ${source}`], ["Click a setting", "on the right, or a knob below"], ["Drag the knob", `how much ${source} moves it`]];
E_.forEach(([t, d], i) => { const Y = y + 30 + i * p + p / 2 - 4; o += C(x + 14, Y, 12, c) + T(x + 14, Y + 5, i + 1, 14, K.enc, "middle") + T(x + 36, Y + 5, t, 15, INK) + T(x + 216, Y + 5, court(d, 40), 13.5, DIM); }); return o;
}
l.slice(de, de + n).forEach(({ k, o: q }, i) => { const Y = y + 30 + i * 40, c = srcCol(q.s), nom_ = par ? q.s : nomReg(k), lieu = par ? (numSeve(q.s) ? "shared by all" : autresSources().includes(q.s) ? "from elsewhere" : "of " + M().nom) : lieuDe(k);
o += R(x, Y, w, 36, 9, K.noir) + `<g opacity="${q.off ? 0.45 : 1}">` + zone({ clic: () => (par ? versSource(q.s) : versReg(k)), menu: (pt) => initMenu(pt.x, pt.y, [["Initialize", () => oteLien(k, q)]]), h: par ? `${nom_}: all that it moves, its curve, its settings` : `${nom_}: all that moves it` }, R(x, Y, 156, 36, 9, "transparent") + R(x + 5, Y + 7, 3.5, 22, 1.7, c) + T(x + 16, Y + 16, court(nom_, 19), 13.5, INK) + T(x + 16, Y + 30, court(lieu, 21), 12, DIM)) + curseur(x + 170, Y + 14, 128, 0.5 + q.a / 2, (u) => doseLien(k, q, centre0(u)), c, 1, () => oteLien(k, q)) + "</g>" + T(x + 360, Y + 23, signe(Math.round(q.a * 100)) + " %", 13.5, q.off ? DIM : INK, "end")
+ bouton(x + 366, Y + 5, 28, 26, "±", 0, () => doseLien(k, q, -q.a), { s: 15, h: `The other way round: ${q.s} moves ${par ? qui : nom_} by ${signe(Math.round(-q.a * 100))} %` }) + bouton(x + 397, Y + 5, 36, 26, q.off ? "OFF" : "ON", !q.off, () => coupeLien(k, q), { s: 12, h: q.off ? "Click: it moves it again, as before" : "Click: it stops, and the link is kept" }) + (noteDe(q.s) ? bouton(x + 436, Y + 5, 42, 26, "NOTE", q.n, () => parNote(k, q), { s: 12, h: "Per note: each note has its own movement" }) : "") + zone({ clic: () => oteLien(k, q), menu: (pt) => initMenu(pt.x, pt.y, [["Initialize", () => oteLien(k, q)]]), h: "Take this link away. Right click: Initialize" }, C(x + w - 11, Y + 18, 11, "transparent") + T(x + w - 11, Y + 24, "×", 17, INK, "middle")); });
return o;
}
function colOu(x, y, w, h, par, a) { // where it goes: the settings of the machine, one page at a time or by a word
const A = liables(), O_ = Object.keys(M().ong).filter((o) => A.some((z) => z.o == o)), ong = O_.includes(e().ong) ? e().ong : O_[0], mot = cherche.toLowerCase(), l = A.filter((z) => (mot ? (z.n + " " + z.o + " " + z.p).toLowerCase().includes(mot) : z.o == ong)), nr = Math.max(1, Math.floor((h - 56) / 26)), n = nr * 4, de = rangG < l.length ? rangG : 0, pw = (w + 4) / 4, tape_ = saisie && saisie.cherche; let o = titreC(x, y, par ? "THE SETTING" : "WHERE IT GOES");
const nb = comme("foret") ? 8 : (M().son || []).length; if (nb > 1) { const E_ = Array.from({ length: nb }, (_, i) => nomElt(i)); o += liste(x + 128, y, 170, 26, court(E_[e().ed] || "", 19), MENU(x + 128, y, 170, E_, (i) => { e().ed = i; rangG = 0; suitElement(); }, e().ed), { s: 13, h: "Whose settings: the sound, the track or the slot chosen in the machine" }); }
o += zone({ clic: () => { saisie = { cherche: 1, t: cherche }; }, saisie: 1, h: "Type a word: every setting of the machine that has it" }, R(x + w - 226, y, 226, 26, 8, K.noir, tape_ ? `stroke="${K.txt}" stroke-width="1.6"` : "") + T(x + w - 214, y + 18, cherche || tape_ ? cherche + (tape_ ? "|" : "") : "Find a setting", 13, cherche || tape_ ? K.txt : DIM)) + (cherche ? zone({ clic: () => { cherche = ""; saisie = null; rangG = 0; }, h: "Back to the pages" }, C(x + w - 14, y + 13, 11, "transparent") + T(x + w - 14, y + 19, "×", 16, INK, "middle")) : "");
const lt = l.length > n ? w - 108 : w, po = (lt + 4) / Math.max(1, O_.length), y1 = y + 30; O_.forEach((t, i) => { o += bouton(x + i * po, y1, po - 4, 24, court(t, Math.floor(po / 8)), !mot && t == ong, () => { cherche = ""; rangG = 0; vaA(t); }, { s: 12.5, h: "The settings of " + t + " that can be moved. The same page opens below." }); }); o += tourne_(x + w - 104, y1 - 1, 104, de, n, l.length, (v) => { rangG = v; });
if (!l.length) o += T(x + 2, y + 76, mot ? "No setting of this machine has this word" : "Nothing here can be moved", 13.5, DIM);
l.slice(de, de + n).forEach((z, i) => { const X = x + (i % 4) * pw, Y = y + 57 + Math.floor(i / 4) * 26, q = liesA(z.k), mien = q.find((t) => t.s == source), on = par ? z.k == a : !!mien, c = srcCol(par && q[0] ? q[0].s : source), li = z.n + (mien && !par ? " " + signe(Math.round(mien.a * 100)) : "");
o += zone({ clic: () => { if (par) { montreReg(z); rangL = 0; bulle = { q: "mv", k: z.q, x: 0, y: 0 }; } else { if (!mien) montreReg(z); lie(z.k); } }, h: par ? `${z.n}, ${lieuDe(z.k)}: what moves it` : mien ? `Click: ${source} no longer moves ${M().nom} ${z.n}` : `Click: ${source} moves ${M().nom} ${z.n}` }, R(X, Y, pw - 4, 23, 7, on && !par ? c : on ? K.sel : K.noir, on && par ? `stroke="${K.txt}" stroke-width="1.6"` : !on && q.length ? `stroke="${srcCol(q[0].s)}" stroke-width="1.3" stroke-opacity=".8"` : "") + T(X + (pw - 4) / 2, Y + 16, court(li, Math.floor((pw - 12) / 6.9)), 12.5, on && !par ? "#14100B" : INK, "middle")); });
return o;
}
function tabsLiens(x, y) {
let X = x + 12, o = "";
const ouvre = (panel) => { replie = 0; bulle = { q: "liens", panel }; };
for (const [t, lg, n, f] of [
["ALL LINKS", 108, 1, () => ouvre(1)],
["CURVES", 92, 0, () => ouvreSeve(numSeve(source) || 1)],
["NOTES", 84, 2, () => ouvre(2)],
["SOUND", 84, 3, () => ouvre(3)],
["XL AND MACROS", 148, 0, () => { bulle = null; sylve.linksTab(3); }],
["UNDO", 76, 0, () => sylve.linksUndo()]]) {
o += bouton(X, y + 8, lg, 30, t, n && bulle.panel == n, f, { s: 17, h: "LINKS " + t });
X += lg + 6;
}
return o;
}
function fenLiens(r) {
const { x, y, w } = r, par = bulle.q == "mv", k = par ? id(bulle.k) : "", a = par ? S[k] : null; if (par && !a) return ""; vifL = null;
const tabs = tabsLiens(x, y), panel = bulle.panel, vide = sansSource();
if (vide && !panel) return cadreB(x, y, w, 88, "", tabs + T(x + 18, y + 62, M().ditLiens || "Nothing moves by itself in " + M().nom + ": the sources and the curves of SÈVE move the machines that make a sound.", 15, INK));
const ok = !par || liable(k), tous = liensDe(), l = par ? (ok ? liesA(k).map((o) => ({ k, o })) : []) : tous.filter((z) => z.o.s == source), noms_ = l.map((z) => (par ? z.o.s : nomReg(z.k))).filter((t, i, L_) => L_.indexOf(t) == i), suite = noms_.slice(0, 6).join(", ") + (noms_.length > 6 ? " and " + (noms_.length - 6) + " more" : ""), xt = x + w - 330;
const titre = court(!par ? source + (l.length ? " moves " + suite : " moves nothing yet") : !ok ? `Nothing can move ${a.n}: it is a choice of the whole machine` : l.length ? nomReg(k) + " is moved by " + suite : "Nothing moves " + nomReg(k) + " yet", 138), un = () => { const q = regVu && S[id(regVu)] ? id(regVu) : ""; return l.length ? l[0].k : q || (liables()[0] || {}).k; };
let o = tabs + bouton(xt, y + 9, 108, 28, "BY SOURCE", !par && !panel, () => { replie = 0; bulle = { q: "liens" }; }, { s: 16, h: "One source: its movement, and all that it moves" }) + bouton(xt + 112, y + 9, 108, 28, "BY SETTING", par, () => { const q = un(); if (!par && q) { replie = 0; versReg(q); } }, { s: 16, h: "One setting: all that moves it. A right click on a knob leads here too" }) + bouton(xt + 224, y + 9, 56, 28, replie ? "OPEN" : "FOLD", 0, () => { replie = replie ? 0 : 1; }, { s: 16, h: replie ? "The whole window again" : "Only this line: the sequence comes back under it, the knobs stay ready to link" });
const dit = panel ? M().nom + (panel == 1 ? bulle.unavailable ? " · Choose a source for its knobs" : " · " + source + (bulle.note ? " · per note" : "") : panel == 2 ? " · Who plays whose notes" : " · Sends and sound") : titre;
o += T(x + 656, y + 29, court(dit, 66), 15, INK);
if (replie || panel) return cadreB(x, y, w, 46, "", o);
const h = r.h, yc = y + 46, yb = y + 84, hb = h - 96, met = (s) => { const q = l.find((z) => z.o.s == s); source = s; if (q) oteLien(k, q.o); else poseLien(k, s); }, prend = (s) => { if (!par) { source = s; rangL = 0; } else if (ok) met(s); }; let X = x + 18;
const puce = (s, lg, t) => { const c = srcCol(s), nb = tous.filter((z) => z.o.s == s).length, sur = par ? l.some((z) => z.o.s == s) : source == s; o += zone({ clic: () => prend(s), h: !par ? `${s}: ` + (nb ? `it moves ${nb} setting${nb > 1 ? "s" : ""} here` : "it moves nothing here yet") : sur ? `Click: ${s} no longer moves ${nomReg(k)}` : `Click: ${s} moves ${nomReg(k)}` }, R(X, yc, lg, 30, 8, sur ? c : K.noir, !sur && nb && !par ? `stroke="${c}" stroke-width="1.6"` : "") + T(X + lg / 2, yc + 20, t, 13, sur ? "#14100B" : nb && !par ? c : INK, "middle")); X += lg + 5; };
for (const s in SRC) puce(s, 14 + s.length * 7.4, s); const autre = !par && autresSources().includes(source) ? source : ""; o += sourcesPlus(X, yc, prend, autre); X += (autre ? 14 + autre.length * 7.4 : 76) + 16;
o += T(X, yc + 20, "SÈVE", 13, K.txt); X += 42; if (seveLa()) for (let i = 1; i <= 16; i++) puce("SÈVE " + i, 28, i); else o += T(X, yc + 20, "it joins the session by itself with the first machine", 13, DIM);
const x1 = x + 18, w1 = 540, x2 = x1 + w1 + 22, w2 = 500, x3 = x2 + w2 + 22, w3 = x + w - 18 - x3, c = srcCol(source), n = numSeve(source), G = reglagesSource(), rg = lim(Math.floor((hb + 4) / 48), 1, 4), nc = Math.min(3, Math.ceil(G.length / rg)), wr = 112, wg = nc ? w1 - nc * (wr + 8) - 4 : w1; let yg = yb;
if (n && seveLa()) { const t = reglesDe(source)[0], v = t ? Math.round(t[3]) : 0, O_ = SEVE_.ordre; const etroit = wg < 260, lt = wg - (etroit ? 58 : 118); o += liste(x1, yb, lt, 26, SEVE_.noms[v] || "", MENU(x1, yb, 150, O_.map((i) => SEVE_.noms[i]), (i) => poseRegle(source, 0, O_[i]), O_.indexOf(v)), { s: 13, h: "What this curve is: a wave, steps, chance, a curve to draw..." }) + bouton(x1 + lt + 4, yb, 54, 26, "DICE", 0, () => desSeve(n), { s: 12.5, h: "The same kind, with new dice" }) + (etroit ? "" : bouton(x1 + lt + 62, yb, 56, 26, "SÈVE ›", 0, () => ouvreSeve(n), { s: 12.5, h: `The sixteen curves in large, on curve ${n}` })); yg += 32; }
o += mouvement(x1, yg, wg, yb + hb - yg, c); G.slice(0, rg * nc).forEach((g, i) => { o += petitReglage(x1 + wg + 12 + Math.floor(i / rg) * (wr + 8), yb + (i % rg) * 48, wr, g, c); });
for (const X_ of [x2 - 11, x3 - 11]) o += L(`M${X_} ${yb}V${yb + hb}`, K.fil, 1, 0.4);
return cadreB(x, y, w, h, "", o + (ok ? colLiens(x2, yb, w2, hb, l, par, k) : titreC(x2, yb, "WHAT MOVES IT") + T(x2, yb + 48, "This one is set by hand only.", 15, INK) + T(x2, yb + 72, "Choose another setting on the right.", 13.5, DIM)) + colOu(x3, yb, w3, hb, par, k));
}
const effetsDe = (f) => (f ? LI.familles[FAMS[f - 1]] : ["none"]), nomEffet = (a, b) => effetsDe(a)[b] || effetsDe(a)[0], reglDe = (a, b) => (a ? LI.params[FAMS[a - 1] + "/" + nomEffet(a, b)] : []);
const tenus = {}; // les gestes gardés tant qu'on appuie : "Id~Nom^"
const FORME = { "racine.Table": ["NEURO"] }; // ce que seuls certains sons ont
let motsNatifs = () => {}, sansEffet = () => false; // pont.js: the places of a list of the sound's own; a setting this sound does not read now
/// The envelope of a track of FORET, on or off (HOLD at its end: off). On, it alone ends the sound: the voice's own decay goes to its longest;
/// off, this voice has back the decay it had (another voice: its own first one). One gesture, one Undo.
/// The decay of the voice itself, -1 = it has none.
const decaySien = () => { for (const motif of [/^(decay|length)$/i, /decay|length/i]) for (let k = 1; k <= 10; k++) { const j = id("X" + k); if (S[j] && S[j].lien && motif.test(S[j].n)) return j; } return -1; };
const avantEnv = {};
function enveloppe(on) {
const t = e().ed, h = S[id("Hold")], a = S[id("Attack")], v = laVoix(t), cle = t + "/" + (v ? v.v : ""), dv = decaySien(), d = dv < 0 ? 0.5 : S[dv].v, su = avantEnv[cle];
if (on) { avantEnv[cle] = { d }; if (su) a.v = su.a, h.v = su.h; else { h.v = 0.06; S[id("Decay")].v = 0.25 + 0.5 * d; } if (dv >= 0) S[dv].v = 1; }
else { avantEnv[cle] = { a: a.v, h: h.v }; h.v = 1; a.v = 0; if (dv >= 0) S[dv].v = su && "d" in su ? su.d : S[dv].d; }
coup(t, { v: 100 });
}
const GROSSE = (v) => / BD$|KICK| K$/.test(v);
let laVoix = () => null; // the sound of a track of FORET, the machine's (pont.js)
const nomVoix = (t) => { const v = laVoix(t); return v ? v.nom : PISTES[t][2]; }, famVoix = (t) => { const v = laVoix(t); return v ? v.fam : ""; };
/// The names of FORET's tracks, as the machine calls them now: one with no sound is a number.
const TITRES = [], nommePistes = () => PISTES.forEach((p, t) => { const f = famVoix(t); p[0] = f == "EMPTY" ? "TRACK " + (t + 1) : TITRES[t] || f || p[0]; });
const BRUIT_ = { KICK: 0.02, SNARE: 0.5, CLAP: 0.75, CH: 0.95, OH: 0.95, CYMBAL: 0.9, TOM: 0.05, CONGA: 0.05, RIM: 0.3, CLAVE: 0.05, COWBELL: 0.1, WOOD: 0.08, SHAKER: 0.95, TAMB: 0.9, METAL: 0.3, HANDDRUM: 0.12, TONAL: 0.02, BASS: 0.02, "SYNTH/FX": 0.2 };
function visibles(ks) { // les réglages que ce son a vraiment, sous leur vrai nom
if (/^(Su|Op)[A-Z]/.test(ks[0])) { suitListes(); return ks; }
if (M().visibles) ks = M().visibles(ks);
const LJ = M().li || LI, fam = comme("racine") ? S[id("Family")].o[S[id("Family")].v] : "";
return ks.filter((k) => {
const a = S[id(k)], pour = FORME[nomA("racine") == m ? "racine." + k : k]; if (pour && !pour.includes(fam)) return false;
if (k == "Times" && ks.includes("Next") && !S[id("Next")].v) return false;
if (a.lien === null && !/^Own/.test(k) && (LIENS[m] || {})[k]) return false; // un réglage d'un autre moteur : la machine ne l'a pas en ce moment
if (comme("racine") && /^(FMFrom|FMRat|FMNorm|FMAmt|FMTone|XMod|XRat|XAmt|Table)$/.test(k) && sansEffet(id(k))) return false;
if (m == "canopee" && k == "LRate" && S[id("JRate")] && S[id("JRate")].lien) return false; // Juno has Rate beside Delay and Pitch
if ((m == "source" || m == "pollen") && k == "Detune" && a.lien && ks.includes("Tune")) {
  const nativeTune = S[id("Tune")].lien;
  if (nativeTune && sylve.words(a.lien.n, -4) != "1") return false;
  a.n = nativeTune ? "Tune A+B" : "Tune";
}
// The layer filter can take over a missing cutoff or resonance. Ask the current sound.
if (comme("canopee") && a.lien && /^(Detune|Cutoff|Reso|Env|Attack|Decay|Sustain|Release|LRate)$/.test(k) && sylve.words(a.lien.n, 0) == "--") return false;
// PRE and POST are adjacent on these voices. A and B share one position.
if ((m == "rosee" || m == "brume" || m == "friche") && /^InPos[12]$/.test(k)) return false;
if (m == "foret" && k == "SPick" && a.lien) {
  const c = a.lien, file = parCle[(e().ed + 1) + "_file/" + e().ed];
  if (file) a.o[0] = +sylve.words(file.n, -4) ? "OWN" : "OWN (empty)";
  while (a.o.length > 1 && a.o[a.o.length - 1] == "--") a.o.pop();
  while (a.o.length <= c.max) { const w = sylve.words(c.n, a.o.length); if (!w || w == "--") break; a.o.push(w); }
}
if (m == "foret" && (/^X\d+$/.test(k) || k == "SampleSync")) return propreForet(k, a);
if (m == "foret" && k == "KClick" && !V("SPick") && V("SLevel") > 0) return false; // keep the active OWN layer
if (comme("foret") && /^K(Len|Click)$/.test(k)) return famVoix(e().ed) ? famVoix(e().ed) == "KICK" : GROSSE(PISTES[e().ed][2]);
if (/^(EnvOwn|FltOwn)$/.test(k)) return false; // buttons of the two drawings (boutonEnv, boutonFiltre)
if (comme("racine") && (k == "Formant" || k == "Barrel")) a.n = LJ.tons[fam][k == "Barrel" ? 1 : 0];
if (comme("racine") && /^N\d$/.test(k)) { const f = LJ.natifs[fam][k[1] - 1]; if (a.f != fam) { a.f = fam; if (f) { a.n = f[0]; a.t = f[1] ? "=" : ":"; a.o = f[1] || []; motsNatifs(a); reglageNeuf(a, f[2]); } } return !!f; }
const p = k.match(/^In(?:s|Pos|Mix)?(\d)(?:P(\d))?$/); if (!p || !S[id("InFam" + p[1])]) return !!a.n;
const f = S[id("InFam" + p[1])], e_ = S[id("Ins" + p[1])]; e_.o = effetsDe(f.v); if (!e_.lien && e_.v >= e_.o.length) e_.v = 0; if (!f.v) return false; if (!p[2]) return true; a.n = reglDe(f.v, e_.v)[p[2] - 1] || ""; return !!a.n;
});
}
const trie = (ks) => { const v = visibles(ks); return [v.filter((k) => S[id(k)].t != ":"), v.filter((k) => S[id(k)].t == ":")]; };
const lListe = (k) => { const a = S[id(k)]; return lim(Math.max(a.n.length * 6.7 + 8, a.t == "!" ? 74 : a.t == "^" ? 60 : a.t == ">" ? a.n.length * 7.1 + 22 : Math.max(...a.o.map((q) => String(q).length)) * 7.2 + 32), 84, /^(Su|Op)[A-Z]/.test(k) ? 186 : 132) + 9; }, lEnc = (k) => Math.max(60, S[id(k)].n.length * 6.5 + 12);
function forme_(b, deux) { // ses colonnes : les listes sur deux rangs, les encodeurs sur un (ou deux si la place manque)
const [li, en] = trie(b[2]), rl = li.length > 1 && (en.length || b[1] || li.length > 4 || /^(Su|Op)[A-Z]/.test(li[0])) ? 2 : 1, cl = [], ce = [], nb = Math.ceil(en.length / (deux ? 2 : 1));
for (let i = 0; i < li.length; i += rl) { const c = li.slice(i, i + rl); cl.push([c, Math.max(...c.map(lListe))]); }
for (let i = 0; i < nb; i++) { const c = [en[i], ...(deux && en[i + nb] ? [en[i + nb]] : [])]; ce.push([c, Math.max(...c.map(lEnc))]); }
const so = (L_) => L_.reduce((a, c) => a + c[1], 0), des = b[1] == "macro" ? 860 : b[1] ? 128 : 0; return { b, deux, rl, cl, ce, des, ne: en.length, con: 26 + des + so(cl) + so(ce), min: Math.max(26 + des + so(cl) + so(ce), b[0].length * 9.6 + 30) };
}
function carte(x, y, w, h, f) {
const [titre, des] = f.b, yy = y + 27, H = h - 30, reste = w - (/^(Su|Op)[A-Z]/.test(f.b[2][0]) ? f.con : f.min), nb = f.ce.length, nl = f.cl.length, el = nl ? Math.min(34, (reste * (nb || des ? 0.25 : 1)) / nl) : 0, ek = nb ? Math.min(des ? 34 : 90, (reste - el * nl) / nb) : 0, wd = des ? f.des + reste - el * nl - ek * nb : 0; let o = zone(initGroup([f.b], titre), R(x, y, w, h, 11, "url(#tir)") + T(x + 13, y + 19, titre, 13, K.acc, "start", 'letter-spacing="1.4"')), X = x + 13;
if (des) { o += R(X, yy, wd - 10, H - 5, 8, K.noir) + dessin(des, X + 6, yy + 4, wd - 22, H - 13, 2.6); X += wd; }
const pl = Math.min(62, H / f.rl), y0 = yy + (H - pl * f.rl) / 2;
for (const [ks, l0] of f.cl) { const ll = Math.min(l0 + el, 190) - 9; ks.forEach((k, j) => { const a = S[id(k)], on = a.t == "!" && a.v, Y = y0 + j * pl + pl / 2 - 6, t = a.t == "^" ? "" : texte(id(k), a.v) ?? ""; if (a.t == "^") { const kk = id(k); o += zone({ h: a.n + ": while you hold it", v0: () => { if (M().reste && M().reste(k)) return 0; tenus[kk] = 1; if (M().geste) M().geste(k); return 0; }, fin: () => { tenus[kk] = 0; } }, R(X, Y - 11, ll, 38, 8, tenus[kk] ? "url(#tchOn)" : "url(#tch)") + T(X + ll / 2, Y + 13, a.n, a.n.length * 7 > ll - 8 ? 11 : 13, tenus[kk] ? K.enc : INK, "middle")); return; } if (a.t == ">") { const kk = id(k), xx = X, dit = REPONSE[kk] && REPONSE[kk].t, tt = dit || a.n; o += zone({ clic: () => (a.pale ? repond(kk, a.pale) : agit(kk, xx, Y - 11, ll)), h: (AIDE_SU[k] || a.n) + (a.pale ? ". " + a.pale : "") }, R(X, Y - 11, ll, 38, 8, dit ? K.sel : "url(#tch)", dit ? `stroke="${K.acc}" stroke-width="1.4"` : "") + T(X + ll / 2, Y + 13, tt, lim((ll - 12) / (tt.length * 0.53), 9.5, 13), dit ? K.txt : a.pale ? FAINT : INK, "middle")); return; } const appr = midiLa() && ditMidi(id(k)); o += T(X + 2, Y - 5, a.n, a.n.length * 6.6 > ll ? 11 : 12.5, sansEffet(id(k)) ? FAINT : INK) + (a.t == "!" ? bouton(X, Y, ll, 27, appr || (on ? "ON" : "OFF"), on, () => { if (midiLa()) return midiClic(id(k)); poseV(id(k), a.v ? 0 : 1); }, { s: 13, menu: initSetting(id(k)), h: (hearWith(id(k)) || AIDE_SU[k] || a.n) + (a.lien || a.initializable ? ". Right click: Initialize" : "") }) : liste(X, Y, ll, 27, appr || t, ouvreMenu(id(k), X, Y, ll), { s: t.length * 7.4 > ll - 28 ? (t.length * 6 > ll - 26 ? 10.5 : 12) : 13.5, menu: initSetting(id(k)), h: (hearWith(id(k)) || AIDE_SU[k] || a.n) + (a.lien || a.initializable ? ". Right click: Initialize" : "") })); }); X += l0 + el; }
if (!nb && !des && nl) return o; const n = f.deux ? 2 : 1, pz = H / n;
if (!des && nb) X += Math.max(0, (x + w - 13 - X - f.ce.reduce((a, c) => a + c[1] + ek, 0)) / 2);
const r = nb ? lim(Math.min((Math.min(...f.ce.map((c) => c[1])) + ek) * 0.36, (pz - 41) / 2), 12, tiroir ? 25 : 30) : 0;
for (const [ks, l0] of f.ce) { const p = l0 + ek; ks.forEach((k, j) => { const c = S[id(k)].n.length; o += regl(k, X + p / 2, yy + pz * (j + 0.5) - 1, r, p - 4, c * 7.3 > p - 4 || n == 2 ? 11.5 : 13.5); }); X += p; }
return o;
}
function range(B_, x, y, w, h) {
const G = 8, F = B_.map((b) => forme_(b, false)), dispo = w - G * (F.length - 1), total = () => F.reduce((a, f) => a + f.min, 0);
while (total() > dispo) { let g = -1; F.forEach((f, i) => { if (!f.deux && f.ne > 3 && (g < 0 || f.ne > F[g].ne)) g = i; }); if (g < 0) break; F[g] = forme_(F[g].b, true); }
const t = total(), plafond = F.map((f) => (f.des ? Math.max(f.min * 1.7, 640) : f.min * 1.55)), poids = F.map((f) => f.min * (f.des ? 2 : 1)), sp = poids.reduce((a, b) => a + b, 0); let o = "", X = x;
F.forEach((f, i) => { const l = t > dispo ? (f.min * dispo) / t : Math.min(plafond[i], f.min + ((dispo - t) * poids[i]) / sp); o += carte(X, y, l, h, f); X += l + G; }); return o;
}
const REPONSE = {}, repond = (k, t) => { const z = (REPONSE[k] = { t }); setTimeout(() => { if (REPONSE[k] == z) { delete REPONSE[k]; dessine(); } }, 1600); };
const SON_ = /^(SOURCE|FILTER|AMP|MOD|FX)$/, duSon = (c) => M().ou[c] && SON_.test(M().ou[c][0]) && !M().commun.has(c) && !/^((In|Ins|InPos|InMix)\d|Own)/.test(c), clesSon = () => Object.keys(M().ou).filter(duSon), cleA = (c, i) => m + (i ? i + 1 : "") + "." + c;
const SONS = {}, mesSons = () => (SONS[m] = SONS[m] || ["USER 01  Night walk", "USER 02  Wet wood"]);
const HUIT0 = JSON.parse(JSON.stringify(HUIT)); let gardeHuit = () => {}; // the session keeps what the hand put in the band (pont.js)
const LES_MACROS = [[["racine.Cutoff", 0.6], ["foret.Drive", 0.35], ["canopee.Cutoff", -0.4]], [["foret.Reverb", 0.7], ["canopee.Reverb", 0.5]], [], [], [], [], [], []], MACROS0 = JSON.stringify(LES_MACROS);
const nomReglage = (k) => { const q = k.match(/^[a-z]+/)[0], n = k.match(/^[a-z]+(\d*)/)[1]; return MACH[q].nom + (n ? " " + n : "") + ", " + S[k].n; }, leMacro = () => LES_MACROS[S["pushcore.SuMac"].v];
DESSINS.macro = (x, y, w, h) => {
const l = leMacro().filter((z) => S[z[0]]), pw = w / 4, ph = h / 2; let o = "";
for (let i = 0; i < 8; i++) {
const X = x + (i % 4) * pw, Y = y + Math.floor(i / 4) * ph, z = l[i], L_ = pw - 58, c = X + 10 + L_ / 2, yb = Y + ph - 15; o += R(X + 2, Y + 2, pw - 5, ph - 5, 7, K.c1);
if (!z) { o += T(X + pw / 2, Y + ph / 2 + 4, i == l.length ? "turn a knob, then ADD" : "–", 12, FAINT, "middle"); continue; }
o += T(X + 10, Y + 18, nomReglage(z[0]), 12.5, INK) + R(X + 10, yb - 3, L_, 6, 3, K.noir) + R(f1(Math.min(c, c + (z[1] * L_) / 2)), yb - 3, f1(Math.abs((z[1] * L_) / 2)), 6, 3, K.acc) + T(X + pw - 10, yb + 4, (z[1] > 0 ? "+" : "") + Math.round(z[1] * 100) + "%", 12, INK, "end");
o += zone({ tire: (dy, dx, d) => { z[1] = lim(d.v0 + (dx * 2) / L_, -1, 1); }, v0: () => z[1], h: "How far this macro moves " + nomReglage(z[0]) + ": drag right for up, left for down" }, R(X + 4, yb - 11, pw - 10, 22, 5, "transparent"));
o += bouton(X + pw - 27, Y + 5, 20, 18, "×", 0, () => { const m_ = leMacro(); m_.splice(m_.indexOf(z), 1); }, { s: 12, h: "This macro lets go of " + nomReglage(z[0]) });
}
return o;
};
const FAIT = {
SuMacL() { const l = leMacro(), k = dernier; if (!k || !S[k] || S[k].t != ":" || /^(pushcore|session)\./.test(k)) return "Turn a knob first"; if (l.some((z) => z[0] == k)) return "Already in it"; if (l.length > 7) return "Full: eight knobs"; l.push([k, 0.5]); return "Added"; },
SuMacE() { leMacro().length = 0; return "Empty"; },
SuKeep() { const l = mesSons(), n = "USER " + String(l.length + 1).padStart(2, "0"); l.push(n); return "Kept: " + n; },
SuMine(x, y, w, k) { const l = mesSons(); menu = { x, y, w: Math.max(w, 180), o: [...l, "Rename the last one loaded...", "Delete the last one loaded"], i: l.ici ?? -1, f: (i) => { if (i < l.length) { l.ici = i; repond(k, "Loaded: " + l[i].slice(0, 7)); } else if (i > l.length && l.ici != null) { l.splice(l.ici, 1); l.ici = null; repond(k, "Deleted"); } } }; return null; },
SuInit() { for (const c of clesSon()) S[id(c)].v = S[id(c)].d; return "Back to its start"; },
SuCopy() { const a = e().ed; for (const c of clesSon()) S[cleA(c, a ? 0 : 1)].v = S[cleA(c, a)].v; return "Copied"; },
SuSwap() { for (const c of clesSon()) { const a = S[cleA(c, 0)], b = S[cleA(c, 1)]; [a.v, b.v] = [b.v, a.v]; } return "Exchanged"; },
SuEight() { HUIT[m] = [...HUIT0[m]]; gardeHuit(); return "As they were"; },
SuHush() { if (marche) lecture(); return "Silent"; },
SuFact() { for (const k in S) if (k.replace(/\d*\..*/, "") == m && !/\.(T?Len|Su\w+)$/.test(k)) S[k].v = S[k].d; return "Factory settings"; },
SuLoad() { const l = S[m + ".SuKit"] || S[m + ".SuBank"] || S[m + ".SuPhr"] || S[m + ".SuPre"]; return "Loaded: " + l.o[l.v]; },
SuAdd() { const l = S[m + ".SuGuest"]; return l.o[l.v] + " is added"; },
};
function agit(k, x, y, w) { const c = k.split(".")[1], f = (M().fait || {})[c] || FAIT[c], r = f ? f(x, y, w, k) : S[k].o[0]; if (r) repond(k, r); }
const suitListes = () => { const f = S[m + ".SuFam"], q = S[m + ".SuKit"]; if (f && q) { q.o = LI.kits[f.o[f.v]]; if (!q.lien && q.v >= q.o.length) q.v = 0; } };
const AUTO_VOIE = { foret: 1, racine: 2, canopee: 3, chant: 4, rosee: 5, brume: 6, orage: 7, recolte: 8 }, voieDe = (q) => { const c = S[q + ".SuChan"]; return c && c.v ? c.v : AUTO_VOIE[q] || 9; };
const voisins = (v) => ["foret", "racine", "canopee", "chant"].filter((q) => q != m && AUTO_VOIE[q] == v).map((q) => [(MACH[q] || { nom: { chant: "CHANT" }[q] }).nom, { foret: "#E89A3C", racine: "#D0704A", canopee: "#4FCBA0", chant: "#E57AA5" }[q]]);
DESSINS.voie = (x, y, w, h) => {
const c = S[m + ".SuChan"], v = voieDe(m), p = w / 16, av = voisins(v), hb = h - 26; let o = "";
for (let i = 1; i <= 16; i++) { const la = i == v, ls = [...(la ? [[M().nom, K.acc]] : []), ...voisins(i)], X = x + (i - 1) * p; o += zone({ clic: () => { c.v = la && c.v ? 0 : i; }, h: la ? "Its channel. One more click: the channel it started on (AUTO)" : "Put " + M().nom + " on channel " + i + (ls.length ? ", with " + ls.map((z) => z[0]).join(" and ") + ": one fader for both" : "") }, R(X + 1.5, y, p - 3, hb, 6, la ? K.sel : K.c1, la ? `stroke="${K.acc}" stroke-width="1.6"` : "") + T(X + p / 2, y + 17, i, 13, la ? K.txt : ls.length ? INK : FAINT, "middle") + ls.map((z, j) => R(X + 7, y + hb - 9 - j * 10, p - 14, 6, 3, z[1])).join("")); }
return o + T(x + 2, y + h - 5, (c.v ? "" : "AUTO: ") + "channel " + v + (av.length ? ", shared with " + av.map((z) => z[0]).join(" and ") + ": one fader for both" : ", alone on it"), 13, av.length ? K.txt : DIM);
};
let saisie = null;
const cadreS = (x, y, w) => { const t = saisie.t; return R(x - w / 2, y - 15, w, 21, 5, K.noir, `stroke="${K.txt}" stroke-width="1.6"`) + (saisie.neuf ? R(x - w / 2 + 5, y - 11, w - 10, 13, 3, K.sel) : "") + T(x, y, t + (saisie.neuf ? "" : "|"), 13, K.txt, "middle"); };
const nette = (t) => String(t).toLowerCase().replace(/\s/g, "").replace("−", "-").replace(",", "."), enBase = (t) => { const z = nette(t), n = parseFloat(z); return isNaN(n) ? null : n * (/khz/.test(z) || /\d(s|sec)$/.test(z) ? 1000 : 1); };
function valeurTapee(k, t) { // la place de l'encodeur dont l'écriture est la plus proche de ce qui est tapé
const q = nette(t), N = 2000, unite_ = /[a-z]/.test(q), nb = unite_ ? enBase(q) : parseFloat(q); let a = -1, b = -1, ec = Infinity;
for (let i = 0; i <= N; i++) { const s = texte(k, i / N), z = unite_ ? enBase(s) : parseFloat(nette(s)), d = nette(s) == q ? -1 : nb == null || isNaN(nb) || z == null || isNaN(z) ? Infinity : Math.abs(z - nb); if (d < ec) { ec = d; a = b = i; } else if (d == ec && d < Infinity && b == i - 1) b = i; }
if (a < 0) return null; if (a == 0) return 0; return b == N ? 1 : (a + b) / 2 / N;
}
const tape = (k) => { saisie = { k, t: texte(k, S[k].v).replace(/ %$/, ""), neuf: 1 }; }, finSaisie = (prend) => { const s = saisie; saisie = null; if (prend && s && !s.cherche && !s.neuf && s.t != "") { const v = valeurTapee(s.k, s.t); if (v != null) ecrire(s.k, v); } };
addEventListener("keydown", (ev) => {
if (!saisie) return; ev.stopImmediatePropagation(); ev.preventDefault();
if (saisie.cherche) { if (ev.key == "Enter" || ev.key == "Tab") saisie = null; else if (ev.key == "Escape") { saisie = null; cherche = ""; } else if (ev.key == "Backspace") cherche = cherche.slice(0, -1); else if (ev.key.length == 1 && !ev.ctrlKey) cherche = (cherche + ev.key).slice(0, 18); rangG = 0; return dessine(); } // LINKS, "Find a setting"
if (ev.key == "Enter" || ev.key == "Tab") finSaisie(true); else if (ev.key == "Escape") finSaisie(false);
else if (ev.key == "Backspace") { saisie.t = saisie.neuf ? "" : saisie.t.slice(0, -1); saisie.neuf = 0; } else if (ev.key.length == 1 && !ev.ctrlKey) { saisie.t = ((saisie.neuf ? "" : saisie.t) + ev.key).slice(0, 9); saisie.neuf = 0; }
dessine();
}, true);
const midi = { attend: null, appris: {}, v: {} }, midiLa = () => !!(bulle && bulle.q == "midi"), ouvreMidi = () => { bulle = midiLa() ? null : { q: "midi" }; midi.attend = null; };
let midiClic = (k) => { if (midi.appris[k]) delete midi.appris[k]; else midi.attend = midi.attend == k ? null : k; };
const bougeCC = (c, u) => { midi.v[c] = u; if (midi.attend) { for (const k in midi.appris) if (midi.appris[k] == c) delete midi.appris[k]; midi.appris[midi.attend] = c; midi.attend = null; } else for (const k in midi.appris) if (midi.appris[k] == c && S[k]) S[k].v = S[k].t == ":" ? u : S[k].t == "!" ? (u > 0.5 ? 1 : 0) : Math.round(u * (S[k].o.length - 1)); };
const ditMidi = (k) => (midi.appris[k] ? "CC " + midi.appris[k] : midi.attend == k ? "move one" : null);
const anneauMidi = (k, x, y, r) => (midi.attend == k || midi.appris[k] ? C(x, y, r + 3, "none", `stroke="${K.txt}" stroke-width="2.4" ${midi.attend == k ? 'stroke-dasharray="5 5"' : ""} pointer-events="none"`) : "");
function fenMidi(r) {
const { x, y, w } = r, h = 186, CC = [21, 22, 23, 24, 25, 26, 27, 28], ks = Object.keys(midi.appris).filter((k) => k.replace(/\d*\..*/, "") == m); let o = T(x + 88, y + 29, midi.attend ? "Now move a knob or a fader of your controller: it takes " + S[midi.attend].n + "." : "Click a knob or a list below, then move one on your controller. Click it again: forgotten.", 14.5, midi.attend ? K.txt : INK);
o += R(x + 18, y + 46, 560, h - 60, 11, K.noir) + T(x + 32, y + 66, "YOUR CONTROLLER", 12.5, K.acc, "start", 'letter-spacing="1.4"');
CC.forEach((c, i) => { const X = x + 58 + i * 68, Y = y + 104, u = midi.v[c] ?? 0.5; o += zone({ h: "A demo controller: move it like the real one", v0: () => u, tire: (dy, dx, q) => bougeCC(c, lim(q.v0 + dy / 190, 0, 1)), fin: (b) => { if (!b) bougeCC(c, u); } }, tronc(X, Y, 21, u, null), "n") + T(X, Y + 42, "CC " + c, 12.5, ks.some((k) => midi.appris[k] == c) ? K.txt : DIM, "middle"); });
const xl = x + 600, lw = 228; o += T(xl, y + 66, ks.length ? "WHAT IT PLAYS" : "It plays nothing on this machine yet", 12.5, ks.length ? K.acc : DIM, "start", ks.length ? 'letter-spacing="1.4"' : "");
ks.slice(0, 12).forEach((k, i) => { const X = xl + (i % 4) * (lw + 8), Y = y + 78 + Math.floor(i / 4) * 32; o += R(X, Y, lw, 28, 8, K.noir) + T(X + 12, Y + 19, "CC " + midi.appris[k], 13, K.txt) + T(X + 62, Y + 19, S[k].n, 13, INK) + zone({ clic: () => delete midi.appris[k], h: "Forget it" }, C(X + lw - 16, Y + 14, 10, "transparent") + T(X + lw - 16, Y + 19, "×", 15, INK, "middle")); });
return cadreB(x, y, w, h, "MIDI", o);
}
let lePas = null, sonde = 0, reglePas = false, pasCopie = null;
const ouEst = (n, i) => { if (!n) return null; if (M().ouEst) { const f = M().ouEst(n, i); if (f) return f; } if (ACC[i] === n) return () => ACC; for (const c of Object.keys(SEQ)) { const P = SEQ[c]; if (!Array.isArray(P)) continue; if (Array.isArray(P[0])) { const t = P.findIndex((q) => q[i] === n); if (t >= 0) return () => SEQ[c][t]; } else if (P[i] === n) return () => SEQ[c]; } const l = M().lignes ? M().lignes().findIndex((q) => q[i] === n) : -1; return l >= 0 ? () => M().lignes()[l] : null; };
const retient = (n, i) => { const P = ouEst(n, i); lePas = { m, n, i, P, ed: e().ed }; };
const lePasVu = () => { if (!lePas || lePas.m != m) return null; const P = lePas.P ? lePas.P() : null; return P == ACC && P ? { n: ACC[lePas.i], i: lePas.i, P } : { n: P ? P[lePas.i] : lePas.n, i: lePas.i, P }; };
/// A zone is a step when it has `pas`, or `lp`: its `menu` is ouvrePas.
const choisitPas = (g, p) => { const f = g && (g.pas || (g.lp ? g.menu : null)); if (!f) return; const av = [bulle, menu, choisi]; sonde = 1; f(p); sonde = 0; [bulle, menu, choisi] = av; };
const surPagePas = () => /^(THIS STEP|CHORD)$/.test(pageDe() || ""), pasMontre = () => { if (bulle && bulle.q == "pas") return bulle.n; const q = (reglePas || surPagePas()) && lePasVu(); return q ? q.n : null; };
const passeDe = (n) => Object.keys(n.k || {}).filter((k) => k != m + "._" || (!n.ins && !n.ins2));
// what a step of the machine has: two effects of its own (FORÊT), or only how much of the one effect of the machine; a shape of its repeats
const deuxInserts_ = () => comme("foret"), aRoule_ = () => comme("foret") || comme("racine"), unEffet_ = (x, y) => T(x, y, deuxInserts_() ? "Shared on this track - Mix per step" : "One effect for all steps - Mix per step", 12, DIM);
const videLe = (q) => { if (q.P == ACC) { ACC[q.i] = null; choisi = null; } else if (M().videPas) M().videPas(q.n, q.i); else { for (const k of Object.keys(q.n)) delete q.n[k]; Object.assign(q.n, vide()); } };
const colle = (q) => { const c = JSON.parse(JSON.stringify(pasCopie.n)); if (c.k) c.k = Object.fromEntries(Object.entries(c.k).map(([k, v]) => [M().commun.has(k.split(".")[1]) ? k : id(k.split(".")[1]), v])); if (q.P == ACC) { coupeEn(q.i); c.l = lim(c.l, 1, apres(q.i) - q.i); ACC[q.i] = c; choisi = q.i; } else { videLe(q); Object.assign(q.n, c); } };
const lie_ = (q) => { if (q.P == ACC) { const j = ACC.findLastIndex((a, k) => a && k < q.i); if (j >= 0) { if (ACC[q.i]) ACC[q.i] = null; ACC[j].l = q.i - j + 1; choisi = j; lePas.i = j; lePas.n = ACC[j]; } return; } let j = q.i - 1; while (j >= 0 && !q.P[j].on) j--; if (j < 0) return; for (let k = j + 1; k <= q.i; k++) Object.assign(q.P[k], { on: 0, t: 1 }); };
const sansTie = () => comme("foret") || ["epine", "graine", "recolte", "liane", "steps"].includes(m);
const curseursPas = (n, x, y, w, h, L_, noms = {}) => blocV(x, y, w, h, "WHAT THIS STEP KEEPS", L_.map((k, i) => { const v = VAL[k], p = (w - 26) / L_.length, X = x + 13 + i * p, Y = y + 30 + (h - 36) / 2 - 12; return T(X + 4, Y, noms[k] || k, 13, K.txt) + T(X + p - 28, Y, v.t(n), 13.5, INK, "end") + curseur(X + 8, Y + 14, p - 40, v.u(n), (u) => v.p(n, u), K.acc); }).join(""));
const blocV = (x, y, w, h, t, d = "") => R(x, y, w, h, 11, "url(#tir)") + T(x + 13, y + 19, t, 13, K.acc, "start", 'letter-spacing="1.4"') + d;
const vaPas = (d) => { const q = lePasVu(); if (!q || !q.P) return; const L_ = lonP(q.P), i = mod(q.i + d, L_); lePas.i = i; lePas.n = q.P[i]; if (q.P == ACC) choisi = ACC[i] ? i : null; montrePas(i); };
// two cells of a page can be one setting of the machine (the sounds A and B share the insert): one chip, with the name the effect gives it
const uneFois_ = (l) => { const vus = new Set(); return l.filter((k) => { const c = S[k] && S[k].lien ? S[k].lien.n : k; return !vus.has(c) && vus.add(c); }); }, cellesPas_ = (n) => uneFois_(Object.keys(n.k || {}));
const nomPuce_ = (n, k) => { const q = /\.In([123])P(\d)$/.exec(k), s = q && q[1] == "2" ? "2" : "", p = q && n["ins" + s] ? (principauxPas_[nomEffet(n["ins" + s], n["ef" + s] || 0)] || []).find((z) => z[0] == +q[2]) : null; return p ? p[1] : S[k].n; };
const pucesPas = (n, x, y, w) => { const ks = uneFois_(passeDe(n)); let o = "", X = x; if (!ks.length) return T(x + 2, y + 19, reglePas ? "Turn any knob: this step only." : n.ins || n.ins2 ? "Double-click a setting to follow the effect." : "No knob is set on this step alone.", 13.5, DIM); ks.forEach((k, j) => { if (!S[k]) return; const t = nomPuce_(n, k) + " " + texte(k, n.k[k]), l = 30 + t.length * 6.5; if (X + l > x + w - 30) { if (X > 0) o += T(X + 4, y + 19, "+" + (ks.length - j), 13, DIM); X = -1e6; return; } if (X < 0) return; o += zone({ clic: () => { delete n.k[k]; }, h: "Click: this knob goes back to what the other steps have" }, R(X, y, l, 28, 14, K.noir, `stroke="${K.txt}" stroke-width="1.2"`) + T(X + 10, y + 19, t, 12.5, K.txt) + T(X + l - 12, y + 19, "×", 15, INK, "middle")); X += l + 5; }); return o; };
const boutonRegle = (x, y, w, h) => bouton(x, y, w, h, reglePas ? "KNOBS SET THIS STEP ONLY" : "KNOBS SET EVERY STEP", reglePas, () => { reglePas = !reglePas; }, { s: 12.5, h: "Set the sound of this step. Continuous knobs keep an offset. Choices stay fixed." });
const boutonGlisse = (n, x, y, w, h) => bouton(x, y, w, h, "SLIDE TO NEXT STEP", n.gl, () => { n.gl = n.gl ? 0 : 1; }, { s: 12.5, h: "The knobs of this step slide to those of the next step" });
// Insert.hpp, kInsertSpecs.main in encoder order. Slot (one-based), short label, stepped. Checked by insert_pas.mjs.
const principauxPas_ = {
"224": [[1,"PROGRAM",1],[2,"DECAY",0],[3,"TONE",0],[5,"AMOUNT",0],[4,"PRE-DLY",0]],
"670": [[2,"THRESH",0],[1,"INPUT",0],[3,"TIME",1],[4,"MODE",1],[5,"OUTPUT",0]],
"808": [[1,"DRIVE",0],[2,"TONE",0],[3,"LEVEL",0]],
"1176": [[1,"INPUT",0],[5,"RATIO",1],[3,"ATTACK",0],[4,"RELEASE",0],[2,"OUTPUT",0]],
"2254": [[1,"THRESH",1],[2,"RATIO",1],[4,"MAKEUP",1],[5,"LIMIT",1],[3,"RECOVER",1]],
"VIBE": [[1,"SPEED",0],[2,"INTENS",0],[3,"MODE",1],[4,"VOLUME",0]],
"MEMORY": [[1,"DELAY",0],[2,"FEEDBACK",0],[3,"BLEND",0],[4,"DEPTH",0],[5,"LEVEL",0]],
"DIM 320": [[1,"MODE",1],[2,"INPUT",1]],
"PHASE 90": [[1,"SPEED",0],[2,"LOGO",1]],
"DELAY 2": [[1,"RATE",0],[2,"INTENS",0],[3,"ECHO",0]],
"RAT": [[1,"DIST",0],[2,"FILTER",0],[3,"VOLUME",0]],
"LP 101": [[1,"CUTOFF",0],[2,"RESO",0],[3,"ENV AMT",0],[4,"DRIVE",0],[5,"MIX",0]],
"RE-201": [[1,"MODE",1],[2,"RATE",0],[3,"INTENS",0],[4,"ECHO",0],[5,"REVERB",0]],
"FILTER": [[1,"CUTOFF",0],[2,"RESO",0],[3,"MODEL",1],[4,"ENV",0],[6,"DEPTH",0]],
"DJ FILT": [[1,"FILTER",0],[2,"RESO",0],[3,"SLOPE",1]],
"AUTO WAH": [[1,"SENS",0],[2,"FREQ",0],[3,"RANGE",0],[4,"RESO",0],[5,"MODE",1]],
"VOWEL": [[1,"VOWEL",0],[2,"SHIFT",0],[3,"RESO",0],[5,"DEPTH",0],[4,"RATE",1]],
"COMB": [[1,"FREQ",0],[2,"FEEDBACK",0],[3,"DAMP",0],[5,"DEPTH",0],[4,"RATE",1]],
"GATE": [[1,"PATTERN",1],[2,"RATE",1],[3,"DEPTH",0],[4,"LENGTH",0],[5,"SMOOTH",0]],
"PUMP": [[1,"RATE",1],[2,"DEPTH",0],[3,"RELEASE",0],[4,"CURVE",0],[5,"OFFSET",0]],
"REPEAT": [[1,"GRID",1],[2,"INTERVAL",1],[4,"GATE",0],[5,"CHANCE",0],[6,"DECAY",0]],
"CRUSH": [[1,"BITS",0],[2,"DOWNSMP",0],[3,"DRIVE",0],[4,"TONE",0],[5,"MODEL",1]],
"FOLD": [[1,"FOLD",0],[2,"SYMMETRY",0],[3,"SHAPE",1],[4,"TONE",0],[5,"LEVEL",0]],
"RING MOD": [[1,"FREQ",0],[2,"FINE",0],[3,"WAVE",1],[4,"MODE",1],[7,"DEPTH",0]],
"SHIFTER": [[1,"SHIFT",0],[2,"RANGE",1],[3,"FEEDBACK",0],[4,"SPREAD",0]],
"VINYL": [[1,"AGE",0],[2,"WOW",0],[3,"FLUTTER",0],[4,"TAPESTOP",1],[5,"TIME",0]],
"JUNO CH": [[1,"MODE",1],[2,"SPEED",0],[3,"WIDTH",0]],
"ENSEMBLE": [[1,"SPEED",0],[2,"TREMOLO",0],[3,"WIDTH",0]],
"EASEL SP": [[1,"REVERB",0],[2,"DWELL",0],[3,"TONE",0],[4,"SIZE",1]],
"COMP": [[1,"THRESH",0],[2,"RATIO",1],[3,"ATTACK",0],[4,"RELEASE",0],[7,"MAKEUP",0]],
"EQ": [[1,"LOW",0],[3,"MID",0],[6,"HIGH",0],[4,"MID FREQ",0],[5,"Q",0]],
"LIMIT": [[1,"DRIVE",0],[2,"CEILING",0],[3,"RELEASE",0]],
"BOUNCE": [[1,"RATE",1],[2,"DAMP",0],[3,"PITCH",0],[4,"TONE",0],[5,"SPREAD",0]],
"REVERSE": [[1,"LENGTH",1],[2,"FADE",0],[3,"MODE",1],[4,"TONE",0],[5,"FEEDBACK",0]],
"GROWL": [[1,"VOWEL",0],[2,"RATE",1],[3,"DEPTH",0],[4,"DRIVE",0],[5,"TONE",0]],
"VOCODER": [[1,"MOD",1],[2,"CARRIER",1],[3,"BANDS",1],[4,"FORMANT",0],[5,"SIBIL",0]],
"LESLIE": [[1,"SPEED",1],[2,"DRIVE",0],[3,"DISTANCE",0],[4,"BALANCE",0],[5,"INERTIA",0]],
"CONV REV": [[1,"SPACE",1],[2,"SIZE",0],[3,"DAMP",0],[4,"PRE-DLY",0],[7,"VARIANT",1]],
"MB DRIVE": [[7,"MID DRV",0],[8,"HI DRV",0],[6,"LO DRV",0],[4,"MID TYPE",1],[5,"HI TYPE",1]],
"SPECTRAL": [[1,"FREEZE",1],[2,"BLUR",0],[3,"SHIFT",0],[4,"THIN",0],[5,"FADE",0]],
"KEY RES": [[1,"NOTES",1],[3,"DECAY",0],[4,"DAMP",0],[2,"OCTAVE",1],[5,"SPREAD",0]],
"GRAINS": [[1,"SIZE",0],[2,"DENSITY",0],[3,"PITCH",1],[4,"SPRAY",0],[5,"HOLD",1]],
"TREMOLO": [[1,"RATE",1],[3,"DEPTH",0],[4,"SHAPE",1],[5,"MODE",1],[2,"SPEED",0]],
"FLANGER": [[1,"MANUAL",0],[2,"DEPTH",0],[3,"FEEDBACK",0],[4,"RATE",1],[6,"MODE",1]],
"PITCH": [[1,"MODE",1],[2,"SHIFT",1],[4,"INTERVAL",1],[5,"FORMANT",0],[6,"SPEED",0]],
"TRANSNT": [[1,"ATTACK",0],[2,"SUSTAIN",0],[3,"SPEED",0],[4,"OUTPUT",0],[5,"CLIP",1]],
"MULTIBND": [[1,"DEPTH",0],[2,"TIME",0],[6,"LOW",0],[7,"MID",0],[8,"HIGH",0]],
"WIDTH": [[1,"WIDTH",0],[2,"HAAS",0],[4,"MONO <",1],[5,"DECOR",0],[3,"SIDE",1]],
"TAPE": [[1,"DRIVE",0],[2,"TONE",0],[3,"BUMP",0],[4,"WOW",0],[6,"HISS",0]],
"AMP": [[1,"MODEL",1],[2,"GAIN",0],[4,"MID",0],[5,"TREBLE",0],[7,"CAB",1]],
"SYNC DLY": [[1,"TIME",1],[2,"FEEDBACK",0],[8,"ECHO",0],[6,"PINGPONG",0],[4,"HIGH CUT",0]],
"GRAINDLY": [[1,"TIME",1],[4,"PITCH",1],[7,"FEEDBACK",0],[2,"SIZE",0],[6,"REVERSE",0]],
"FUZZ": [[1,"MODEL",1],[2,"FUZZ",0],[3,"TONE",0],[4,"BIAS",0],[5,"LEVEL",0]],
"HARDGATE": [[1,"THRESH",0],[2,"RANGE",0],[4,"HOLD",0],[5,"RELEASE",0],[3,"ATTACK",0]],
"SHUFFLE": [[1,"GRID",1],[2,"CHANCE",0],[3,"REVERSE",0],[4,"PITCH",0],[5,"MEMORY",1]],
"CLIP": [[1,"TYPE",1],[2,"DRIVE",0],[3,"TONE",0],[4,"LEVEL",0],[5,"TIGHT",0]],
"SMILE": [[1,"FREQ",0],[2,"Q",0],[3,"RADIATE",0],[4,"OUT",1],[5,"SPREAD",0]],
"MURF": [[1,"PATTERN",1],[2,"RATE",1],[3,"ENV",0],[4,"RES",0],[5,"SHIFT",0]],
"RADIO": [[1,"FREQ",0],[2,"NOISE",0],[3,"GRIT",0],[4,"BAND",0]],
"BODE": [[1,"SHIFT",0],[2,"RANGE",1],[3,"SIDE",0],[4,"FEEDBACK",0],[5,"DELAY",0]],
"GLITCH": [[1,"RATE",1],[2,"BEND",0],[3,"BREAK",0],[4,"CORRUPT",0]],
"PLATE": [[1,"PLATE",1],[2,"DECAY",0],[3,"TONE",0],[5,"AMOUNT",0],[4,"PRE-DLY",0]],
"GATED": [[1,"TYPE",1],[2,"SIZE",0],[3,"HOLD",0],[4,"RELEASE",0],[7,"AMOUNT",0]],
"RAINMAKR": [[1,"TYPE",1],[2,"SYNC",1],[3,"FEEDBACK",0],[8,"AMOUNT",0],[4,"TONE",0]],
"GRAMPIAN": [[1,"DRIVE",0],[2,"REVERB",0],[3,"TONE",0],[4,"SIZE",1],[5,"DRY",1]],
"ECHOREC": [[1,"TIME",0],[2,"HEADS",1],[3,"SWELL",0],[6,"AMOUNT",0],[7,"SYNC",1]],
"API 550B": [[1,"LOW",1],[3,"LO-MID",1],[5,"HI-MID",1],[7,"HIGH",1],[2,"LO FREQ",1]],
"LA-2A": [[1,"PEAK RED",0],[2,"GAIN",0],[3,"MODE",1],[4,"EMPHASIS",0]],
"SCREAM": [[1,"CUTOFF",0],[2,"RESO",0],[3,"DRIVE",0],[4,"MODE",1],[5,"ENV",0]],
"LARSEN": [[1,"FEED",0],[2,"PITCH",0],[3,"MODE",1],[4,"TONE",0],[5,"DRIVE",0]],
"PHASER": [[4,"DEPTH",0],[2,"RATE",0],[3,"SYNC",1],[6,"COLOR",0],[5,"MANUAL",0]],
"PULTEC": [[2,"LO BOOST",0],[3,"LO ATTEN",0],[5,"HI BOOST",0],[7,"HI ATTEN",0],[1,"LO FREQ",1]],
"SHIMMER": [[1,"DECAY",0],[2,"SHIMMER",0],[3,"INTERVAL",1],[5,"AMOUNT",0],[4,"TONE",0]],
"EP-3": [[1,"DELAY",0],[2,"REPEATS",0],[3,"ECHO",0],[4,"PREAMP",0],[7,"SYNC",1]],
"DUB": [[1,"TIME",1],[2,"FEEDBACK",0],[3,"FILTER",0],[4,"RESO",0],[8,"AMOUNT",0]],
"ADT": [[1,"DELAY",0],[2,"WOBBLE",0],[3,"SPEED",0],[4,"SPREAD",0],[6,"BLEND",0]],
"SHERMAN": [[1,"FREQ",0],[3,"RESO",0],[4,"DRIVE",0],[5,"ENV",0],[6,"TYPE",1]],
"BISCUIT": [[1,"BITS",1],[2,"MODE",1],[3,"RATE",0],[5,"CUTOFF",0],[6,"RESO",0]],
"PANHARM": [[1,"VOICES",1],[2,"SLICE",0],[3,"GLIDE",0],[4,"FREEZE",1],[5,"OCTAVE",1]],
"GTR AMP": [[2,"GAIN",0],[3,"BASS",0],[4,"MID",0],[5,"TREBLE",0],[6,"VOLUME",0]],
"GTR CAB": [[1,"CAB",1],[2,"MIC",1],[3,"AXIS",0],[4,"ROOM",0],[5,"LEVEL",0]],
"GTR GATE": [[1,"THRESH",0],[2,"RELEASE",0],[3,"RANGE",0]],
"DE-ESS": [[1,"FREQ",0],[2,"THRESH",0],[3,"RANGE",0],[4,"LISTEN",1]],
"FILTER+": [[1,"CUTOFF",0],[2,"RESO",0],[3,"MODEL",1],[4,"MODE",1],[5,"ENV",0]],
"MORPH": [[1,"CUTOFF",0],[3,"MORPH",0],[2,"RESO",0],[4,"SLOPE",1],[5,"ENV",0]],
"SPLIT": [[1,"ATTACK",0],[2,"BODY",0],[6,"PUNCH",0],[5,"TONE",0],[7,"LISTEN",1]],
"DYN EQ": [[1,"FREQ",0],[3,"THRESH",0],[4,"RANGE",0],[2,"Q",0],[5,"SPEED",0]],
"EXCITER": [[1,"FREQ",0],[2,"AMOUNT",0],[3,"DRIVE",0],[4,"CHAR",0]],
"REV DLY": [[1,"TIME",1],[2,"FEEDBACK",0],[3,"TONE",0],[4,"BLEND",0]],
"ERBE": [[1,"SIZE",0],[2,"DECAY",0],[3,"ABSORB",0],[4,"DEPTH",0],[5,"AMOUNT",0]],
"SPACE ST": [[1,"PROGRAM",1],[2,"DECAY",0],[3,"ECHO",0],[4,"MOTION",0],[5,"AMOUNT",0]],
"XONE": [[1,"FREQ",0],[2,"RESO",0],[3,"TYPE",1],[4,"LFO",0],[5,"RATE",1]],
"MIST": [[1,"DENSITY",0],[2,"SIZE",0],[3,"PITCH",0],[5,"SHAPE",0],[8,"FREEZE",1]],
"BLACKHL": [[1,"GRAVITY",0],[2,"SIZE",0],[3,"FEEDBK",0],[4,"MOTION",0],[5,"AMOUNT",0]],
"MICROLP": [[1,"EFFECT",1],[2,"ACTIVITY",0],[3,"REPEATS",0],[4,"TIME",1],[8,"HOLD",1]],
"GENLOSS": [[1,"MODEL",1],[2,"WOW",0],[4,"SATURATE",0],[5,"FAILURE",0],[8,"STOP",1]],
"ECHOPHN": [[1,"TIME",1],[2,"PITCH",0],[3,"FEEDBK",0],[4,"HEADS",0],[6,"FREEZE",1]],
"STRETCH": [[1,"SPEED",0],[2,"EVERY",1],[3,"PITCH",0],[5,"ALGO",1],[8,"FREEZE",1]],
"WEARLOOP": [[2,"KEEP",0],[3,"WEAR",0],[4,"TRICK",1],[5,"AMOUNT",0],[8,"HOLD",1]],
"MEMDRIFT": [[1,"TIME",0],[2,"MEMORY",0],[3,"DRIFT",0],[4,"CROSS",0],[8,"HOLD",1]],
"TARECHO": [[1,"TIME",0],[2,"DECAY",0],[4,"GROWL",0],[5,"GRIT",0],[6,"FILTER",0]],
"DUOSHIFT": [[1,"PITCH L",0],[2,"PITCH R",0],[3,"TIME",1],[5,"FEEDBK",0],[6,"CROSS",0]],
"BIASTUBE": [[1,"DRIVE",0],[2,"BIAS",0],[3,"TYPE",1],[4,"CHOKE",0],[6,"TONE",0]],
"NONLIN": [[1,"TIME",0],[2,"SHAPE",0],[3,"DENSITY",0],[4,"TONE",0],[5,"AMOUNT",0]],
"ROOM 250": [[1,"DECAY",0],[3,"HI DCY",0],[4,"MOTION",0],[2,"LOW DCY",0],[5,"AMOUNT",0]],
"GRISTLE": [[1,"SPEED",0],[2,"DEPTH",0],[3,"BIAS",0],[4,"WAVE",1],[5,"MODE",1]],
"RES EQ": [[3,"218 HZ",0],[4,"411 HZ",0],[5,"777 HZ",0],[6,"1.5 KHZ",0],[8,"FEED",0]],
"CODEC": [[1,"LOSS",0],[2,"SPEED",0],[3,"MODE",1],[5,"DROPS",0],[7,"SPACE",0]],
"PLL": [[1,"UP",1],[2,"DOWN",1],[3,"GLIDE",0],[4,"CHIRP",0],[5,"FUZZ",0]],
"CHAINSAW": [[1,"GAIN",0],[2,"LOW",0],[3,"HIGH",0],[5,"GNASH",0],[4,"TIGHT",0]],
"UNSTABLE": [[4,"STAB",0],[3,"DRIVE",0],[2,"COMP",0],[1,"GATE",0],[5,"LEVEL",0]],
"VARICLK": [[1,"TIME",1],[2,"REPEATS",0],[3,"CLOCK",1],[4,"SWEEP",0],[8,"LEVEL",0]],
"HOSE": [[1,"LENGTH",0],[2,"SECOND",0],[3,"ECHOES",0],[5,"BORE",0],[7,"LEVEL",0]],
"HAMMER": [[1,"INPUT",0],[2,"ATTACK",0],[3,"RELEASE",0],[4,"RATIO",1],[7,"OUTPUT",0]],
"SUBWOOF": [[1,"SUB LO",0],[2,"SUB HI",0],[3,"DRIVE",0],[4,"BOOST",0],[5,"KEEP",0]],
"DISPERSE": [[1,"FREQ",0],[2,"AMOUNT",0],[3,"PINCH",0],[4,"MOVE",0],[6,"FEED",0]],
"SPECDLY": [[1,"TIME",1],[2,"SHAPE",1],[3,"SPREAD",0],[4,"REPEATS",0],[6,"LEVEL",0]],
"FLYBY": [[1,"EVERY",1],[2,"SPEED",0],[3,"NEAR",0],[4,"GROUND",0],[6,"SWELL",0]],
"TIMEBEND": [[1,"CURVE",1],[2,"LENGTH",1],[3,"DEPTH",0],[4,"EVERY",1],[5,"CHANCE",0]],
"FORMANT": [[1,"SHIFT",0],[2,"WIDTH",0],[3,"WHISPER",0],[4,"MOVE",0],[5,"AMOUNT",0]],
"FLIP DYN": [[1,"FUNC",0],[2,"CROSS",0],[3,"ATTACK",0],[4,"RELEASE",0],[5,"LIFT",0]],
"LAST BAR": [[1,"LENGTH",1],[2,"WAIT",1],[3,"KEEP",0],[4,"YIELD",0],[7,"HOLD",1]],
"TENSION": [[1,"TENSION",0],[2,"RATE",1],[3,"THIN",0],[4,"ROOM",0],[5,"KEEP",0]],
"REEL": [[1,"SPEED",0],[2,"SNAP",1],[3,"WEIGHT",0],[4,"WANDER",0],[6,"NOTE",1]],
"SWEEPSYN": [[2,"BLEND",0],[4,"START",0],[5,"STOP",0],[6,"RATE",0],[7,"RESO",0]],
"TRI ECHO": [[1,"TIME",1],[2,"CHORD",1],[3,"WALK",1],[4,"REPEATS",0],[8,"LEVEL",0]],
"DIVE": [[1,"TO",1],[2,"PEDAL",0],[3,"RIDE",1],[5,"EVERY",1],[4,"BACK",1]],
"BIT SEQ": [[1,"LINE",1],[2,"STEP",1],[4,"CLOCK",0],[5,"RANGE",0],[8,"SING",0]],
"3D": [[1,"TURN",0],[2,"HEIGHT",0],[3,"FAR",0],[4,"RATE",1],[5,"PATH",1]],
"CLEANUP": [[1,"HISS",0],[4,"ROOM",0],[6,"CLICKS",0],[5,"HUM",1],[7,"LISTEN",1]],
};
let slotPas_ = 0, modelesPas_ = () => 0;
// insertNormSteps: the last positions on the panel can be outside an older lock's range.
function dernierChoixPas_(n, fx, slot, max) {
if (m == "rosee") return max;
if (fx == "MICROLP" && slot == 1) return Math.min(max, 10);
if (fx == "FILTER+" && slot == 3) {
const count = comme("racine") ? 17 : modelesPas_(n);
if (count > 1) return Math.min(max, count - 1);
}
return max;
}
const motsInsert_ = [["q1", "q2", "q3", "q4", "q5"], ["u1", "u2", "u3", "u4", "u5"]], motsPas_ = (j) => motsInsert_[j];
const pleinPas_ = (n) => n.lk >= (m == "epine" ? 6 : 8);
const sansReglages_ = (n, j) => { for (const k of motsPas_(j)) if (n[k]) n[k] = 0; };
const sansInserts_ = (n) => { for (const j of deuxInserts_() ? [0, 1] : [0]) { sansReglages_(n, j); const a = j ? "ins2" : "ins"; if (n[a]) n[a] = 0; } };
const retirePas_ = (n) => { if (M().sansK) n.k = {}; else delete n.k; sansInserts_(n); };
const gardePas_ = (n) => n.ins || n.ins2 || passeDe(n).length;
const cellulePas_ = (j, slot, n) => {
const key = "In" + (m == "rosee" ? 3 : j + 1) + "P" + slot;
if (n && n.qi && m == "foret") { const track = +n.qi[1]; return m + (track ? track + 1 : "") + "." + key; }
return id(key);
};
function reglagesPas_(n, j, fx, x, y, w) {
const params = principauxPas_[fx] || [], nb = deuxInserts_() ? params.filter((p) => !p[2]).length : params.length;
let o = "", i = 0;
for (let place = 0; place < params.length; place++) {
const [slot, nom_, positions] = params[place];
if (positions && deuxInserts_()) continue;
const mot = motsPas_(j)[place], k = cellulePas_(j, slot, n), a = S[k];
const p = w / nb, X = x + p * i++, mid = X + p / 2, l = p - 28, tenu = !!n[mot], libre = tenu || !pleinPas_(n);
const u = tenu ? (n[mot] - 1) / 1000 : a ? a.v : 0, c = tenu ? INK : DIM;
const pose = (v) => { if (n[mot] || !pleinPas_(n)) n[mot] = 1 + Math.round(1000 * lim(v, 0, 1)); };
const retour = () => { menu = null; n[mot] = 0; }, dit = (v) => a ? texte(k, v) : "";
const g = { ...initHandle(retour), h: libre ? "This step only. Double-click to follow the effect." : "No free lock. Release a setting first." };
let d = R(X + 2, y, p - 4, 56, 6, "transparent") + T(mid, y + 12, nom_, 11.5, tenu ? K.txt : DIM, "middle");
if (positions) {
const last = a && a.lien ? Math.max(1, Math.round(a.lien.max - a.lien.min)) : 1, max = dernierChoixPas_(n, fx, slot, last), choix = Math.round(u * (tenu ? max : last));
g.clic = () => { if (libre) menu = { x: X + p + 4 < W - 456 ? X + p + 4 : X - 460, y: y + 16, w: 152, o: Array.from({ length: max + 1 }, (_, b) => dit(b / last)), i: choix, f: (b) => pose(b / max) }; };
d += R(X + 4, y + 20, p - 8, 32, 6, K.noir) + T(mid, y + 34, dit(choix / last), 11.5, c, "middle") + T(mid, y + 48, "\u25be", 11, c, "middle");
} else {
const left = X + 14;
g.v0 = () => 0;
g.tire = (dy, dx, v, pt) => pose((pt.x - left) / l);
d += R(left, y + 24, l, 6, 3, K.fil) + R(left, y + 24, l * u, 6, 3, tenu ? K.acc : DIM) + C(left + l * u, y + 27, 7, c) + T(mid, y + 51, dit(u), 12, c, "middle");
}
o += zone(g, d, positions ? "b" : "n");
}
return o;
}
function insertPas(n, j, x, y, w, h = 30, chord = false) {
const s = j ? "2" : "", a = "ins" + s, b = "ef" + s, c = "mix" + s, l = Math.min(125, w * 0.245);
const ch = (X, t, o, i, f, h_) => liste(X, y, l, h, t, () => { menu = { x: X, y, w: l, o, i, f }; }, { s: l < 104 ? 11 : 12, h: h_ });
const nom_ = n[a] ? nomEffet(n[a], n[b] || 0) : "", aide = deuxInserts_() ? "Changes this effect on the whole track" : "Changes this effect on the whole machine";
let o = ch(x, n[a] ? FAMS[n[a] - 1] : "none", ["none", ...FAMS], n[a] || 0, (i) => {
if (i == (n[a] || 0) || (!n[a] && pleinPas_(n))) return;
sansReglages_(n, j); n[a] = i; n[b] = 0;
}, aide) + (chord ? T(x + 135, y - 8, "Shared FX - Mix per step", 11.5, DIM) : unEffet_(x, y + h + 16));
if (pleinPas_(n)) o += T(x + w, chord ? y - 8 : y + h + 16, "LOCKS FULL", 12, K.acc, "end");
if (n[a]) {
o += ch(x + l + 6, nom_, effetsDe(n[a]), n[b] || 0, (i) => { if (i != (n[b] || 0)) { sansReglages_(n, j); n[b] = i; } }, aide);
o += T(x + 2 * l + 16, y + h / 2 + 5, "MIX", 12, DIM) + curseur(x + 2 * l + 56, y + h / 2 - 4, w - 2 * l - 112, n[c] ?? 1, (u) => (n[c] = u), K.acc) + T(x + w, y + h / 2 + 5, Math.round((n[c] ?? 1) * 100) + " %", 12, INK, "end");
o += reglagesPas_(n, j, nom_, x, y + h + (chord ? 5 : 22), w);
} else o += T(x + l + 14, y + h / 2 + 5, "as the other steps", 13, DIM);
return o;
}
const slotChoix_ = (x, y) => [0, 1].map((j) => bouton(x + j * 38, y, 34, 22, j + 1, slotPas_ == j, () => { slotPas_ = j; }, { s: 12, h: "Insert " + (j + 1) })).join("");
const boutonsPas = (q, x, y, w, h, cols) => { const n = q.n, B_ = [["COPY", "Copy this step, with its settings", () => { pasCopie = { n: JSON.parse(JSON.stringify(n)), acc: q.P == ACC }; }, !n], ["PASTE", "Paste the copied step here", () => pasCopie && pasCopie.acc == (q.P == ACC) && colle(q), !pasCopie || pasCopie.acc != (q.P == ACC)], ["CLEAR", "Empty this step: its note, its settings, its effects", () => { if (q.P && q.P != ACC && n.on && !sansTie()) effaceNote(q.P, q.i); videLe(q); }, !n], ...(M().sansFin ? [] : [["LAST STEP HERE", "The sequence stops at this step, then starts again", () => q.P && finDe(q.P, q.i)]]), ...(sansTie() ? [] : [["TIE UP TO HERE", "The note before lasts until this step", () => q.P && lie_(q)]]), ...(M().sansVerrou ? [] : [["REMOVE ITS LOCKS", "No knob is set for this step alone any more", () => { if (n) retirePas_(n); }, !n || !gardePas_(n)]])], rg = Math.ceil(B_.length / cols), pw = (w + 5) / cols, ph = (h + 5) / rg; return B_.map(([t, h_, f, dim], i) => bouton(x + (i % cols) * pw, y + Math.floor(i / cols) * ph, pw - 5, Math.min(ph - 5, 40), t, 0, dim ? null : f, { s: t.length * 7 > pw - 12 ? 11 : 12.5, dim, h: h_ })).join(""); };
const FENETRE_ = { atelier: [640, 86, 92], lisiere: [640, 86, 92], epine: [660, 86, 138], graine: [660, 86, 138], recolte: [660, 50, 136], chant: [560, 88, 92] };
function dedansFenetre(n, i, x, y) { const av = bulle, k = n.k, [, haut] = FENETRE_[m]; dansPage = {}; bulle = { q: "pas", n, i, x: x - 10, y: y - haut, l: 0 }; delete n.k; const o = fenPas(); bulle = av; if (k) n.k = k; const t = dansPage.titre || ""; dansPage = null; return [o.replace(/<text[^>]*>Turn (any|LEVEL)[^<]*<\/text>/, ""), t.replace(/^Step \d+\s*(·\s*)?/, "")]; }
const lonP = (P) => (M().lonPas ? M().lonPas(P) : longDe(P)), finDe = (P, i) => (M().finPas ? M().finPas(P, i) : poseLong(P, i + 1));
function pagePas(x, y, w, h) {
const q = lePasVu(); if (!q || !q.n || q.P == ACC) return blocV(x, y, w, h, "THIS STEP") + T(x + w / 2, y + h / 2 + 6, "Click a step in the sequence: all that belongs to that step alone is set here.", 15, DIM, "middle");
const n = q.n, F = FENETRE_[m], D_ = F && dedansFenetre(n, q.i, 0, 0), glisse = !F, hr = Math.min(34, (h - 42) / 2), y1 = y + 30, y2 = y1 + (h - 36) / 2, yc = (Y) => Y + ((h - 36) / 2 - hr) / 2, G = 8; let X = x;
const nomP = M().ditPas ? M().ditPas(n, q.i) : F ? D_[1] || "empty" : comme("foret") ? PISTES[e().ed][0] : n.on ? nom(n.s, octV()) : n.t ? "tie" : "empty", w1 = F ? 344 : 356, w4 = F ? 1374 - 344 - 16 - F[0] - 26 : 344, reste = w - w1 - w4 - 2 * G;
let o = blocV(X, y, w1, h, "STEP " + (q.i + 1), T(X + 86, y + 19, nomP, 14, INK) + bouton(X + w1 - 72, y + 5, 30, 24, "‹", 0, () => vaPas(-1), { s: 16, h: "The step before" }) + bouton(X + w1 - 38, y + 5, 30, 24, "›", 0, () => vaPas(1), { s: 16, h: "The step after" }) + (M().sansVerrou ? "" : pucesPas(n, X + 13, yc(y1) + 2, w1 - 26) + boutonRegle(X + 13, yc(y2), glisse ? 174 : w1 - 26, hr) + (glisse ? boutonGlisse(n, X + 192, yc(y2), 151, hr) : ""))); X += w1 + G;
if (M().pasPlus) o += M().pasPlus(n, q.i, X, y, reste, h);
else if (F) o += blocV(X, y, reste, h, "WHAT THIS STEP KEEPS") + dedansFenetre(n, q.i, X + (m == "epine" ? 0 : (reste - F[0]) / 2), y + 26 + Math.max(0, (h - 30 - F[2]) / 2))[0];
else { const bend = comme("racine") && !M().sansBend, wr = bend ? 244 : 150, wi = reste - wr - G, RL = ROULE.slice(0, comme("foret") ? 9 : 8), ch = (xx, yy, l, t, L_, i, f, h_) => liste(xx, yy, l, hr, t, () => { menu = { x: xx, y: yy, w: l, o: L_, i, f }; }, { s: 13, h: h_ });
o += blocV(X, y, wi, h, "EFFECT ON THIS STEP", (deuxInserts_() ? slotChoix_(X + wi - 87, y + 3) : "") + insertPas(n, deuxInserts_() ? slotPas_ : 0, X + 13, y + 32, wi - 26, hr)); X += wi + G;
if (!aRoule_()) o += blocV(X, y, wr, h, "REPEATS", T(X + 13, y1 + (h - 36) / 2, n.r > 1 ? "x" + n.r + " in this step" : "played once", 13, DIM));
else if (!bend) o += blocV(X, y, wr, h, "ROLL", ch(X + 13, yc(y1), wr - 26, ROULE[n.ro || 0], RL, n.ro || 0, (i) => (n.ro = i), "The shape of the repeats in this step") + T(X + 13, yc(y2) + hr / 2 + 5, n.r > 1 ? "x" + n.r + " in this step" : "played once", 13, DIM));
else { const B_ = ["none", ...LI.bendForme]; o += blocV(X, y, wr, h, "ROLL AND BEND", ch(X + 13, yc(y1), 108, ROULE[n.ro || 0], RL, n.ro || 0, (i) => (n.ro = i), "The shape of the repeats in this step") + ch(X + 13, yc(y2), 108, B_[n.be || 0], B_, n.be || 0, (i) => { n.be = i; n.bv = n.bv ?? 0.75; }, "The note bends during this step") + (n.be > 1 ? ch(X + 129, yc(y1), 108, "in " + LI.bendTemps[n.bt ?? 4], LI.bendTemps, n.bt ?? 4, (i) => (n.bt = i), "How fast") : "") + (n.be ? T(X + 183, yc(y2) + 9, signe(Math.round((n.bv ?? 0.75) * 24 - 12)) + " semitones", 12.5, INK, "middle") + curseur(X + 137, yc(y2) + 21, 92, n.bv ?? 0.75, (u) => (n.bv = Math.round(u * 24) / 24), K.acc, 1) : T(X + 129, yc(y2) + hr / 2 + 5, "no bend", 13, DIM))); } X += wr; }
X = x + w - w4; return o + blocV(X, y, w4, h, "WHAT TO DO WITH IT", boutonsPas(q, X + 13, y1 + 4, w4 - 26, h - 44, sansTie() || w4 < 330 ? 2 : 3));
}
function pasAccord(x, y, w, h) {
const a = choisi != null ? ACC[choisi] : null; if (!a) return blocV(x, y, w, h, "THIS STEP ONLY") + T(x + w / 2, y + h / 2, "Choose a chord in the sequence:", 13.5, DIM, "middle") + T(x + w / 2, y + h / 2 + 20, "its own effect and locks are here.", 13.5, DIM, "middle");
const q = { n: a, i: choisi, P: ACC }, hr = Math.min(28, (h - 98) / 3), X = x + 13, l = w - 26; let o = blocV(x, y, w, h, "THIS STEP ONLY"), Y = y + 27;
o += insertPas(a, 0, X, Y, l, hr, true);
const chips = passeDe(a).length && !reglePas;
if (chips) o += pucesPas(a, X + 184, y + h - 2 * hr - 12, l - 266).replace(/height="28"/g, 'height="22"');
o += bouton(X, y + h - 2 * hr - 9, chips ? 177 : l - 81, hr, reglePas ? "KNOBS: THIS STEP ONLY" : "KNOBS: EVERY STEP", reglePas, () => { reglePas = !reglePas; }, { s: 12, h: "Set the sound of this step. Continuous knobs keep an offset. Choices stay fixed." }) + bouton(X + l - 76, y + h - 2 * hr - 9, 76, hr, "SLIDE", a.gl, () => { a.gl = a.gl ? 0 : 1; }, { s: 12, h: "The knobs of this step slide to those of the next one" });
return o + boutonsAcc(q, X, y + h - hr - 5, l, hr);
}
const boutonsAcc = (q, x, y, w, h) => { const n = q.n, colleOk = pasCopie && pasCopie.acc, B_ = [["COPY", 48, () => { pasCopie = { n: JSON.parse(JSON.stringify(n)), acc: true }; }, 0, "Copy this step"], ["PASTE", 50, () => colle(q), !colleOk, "Paste the copied chord here"], ["CLEAR", 50, () => videLe(q), 0, "Empty this step"], ["LAST HERE", 72, () => poseLong(ACC, q.i + 1), 0, "The sequence stops at this step"], ["TIE HERE", 64, () => lie_(q), 0, "The chord before lasts until this step"], ["NO LOCK", 60, () => retirePas_(n), !gardePas_(n), "No knob is set for this step alone any more"]], tot = B_.reduce((a, b) => a + b[1], 0), k = (w - 5 * 4) / tot; let X = x, o = ""; for (const [t, l, f, dim, h_] of B_) { o += bouton(X, y, l * k, h, t, 0, dim ? null : f, { s: 11.5, dim, h: h_ }); X += l * k + 4; } return o; };
const rappelPas = (x, y) => { const q = reglePas && lePasVu(); return q && q.n ? zone({ clic: () => { reglePas = false; }, h: "The knobs change this step only: click and they change the whole sound again" }, R(x, y, 66, 20, 10, K.txt) + T(x + 33, y + 14.5, "STEP " + (q.i + 1) + " ×", 11.5, K.enc, "middle")) : ""; };
let SCENE_ = {}, laScene = () => (SCENE_[m] = SCENE_[m] || { ici: 0, veut: null, la: null, pleine: {}, suite: {}, copie: null }), sceneIci = () => (M().scene ? M().scene() - 1 : laScene().ici), nomScene = (z) => "ABCD"[z >> 3] + ((z % 8) + 1);
let pleineS = (z) => { const s = laScene(); if (M().scene32) return !!M().pleine(z + 1); return z in s.pleine ? s.pleine[z] : z < 8 && M().pleine ? !!M().pleine(z + 1) : z < 4; };
let vaS = (z, vite) => { const s = laScene(); s.la = z; if (!vite && joue >= 0 && joue % 16) { s.veut = z; return; } s.veut = null; if (M().vaScene && (z < 8 || M().scene32)) M().vaScene(z + 1); if (!M().scene || z < 8) s.ici = z; };
let suitS = (z) => (M().scene32 ? M().suitScene(z) : laScene().suite[z]);
let suitScene = () => { const s = laScene(); if (s.veut != null && (joue < 0 || joue % 16 == 0)) vaS(s.veut, true); };
let menuScene = (x, y, z) => { const s = laScene(), n = nomScene(z), pr = nomScene((z + 1) % 32); s.la = z; menu = { x, y, w: 200, i: suitS(z) ? 5 : -1, o: [`Go to ${n} now`, `Store what plays in ${n}`, `Copy ${n}`, s.copie == null ? "Paste (nothing copied)" : `Paste ${nomScene(s.copie)} on ${n}`, `Clear ${n}`, `Chain ${n} to ${pr}`, ...(M().plusScene ? M().plusScene(z).map((l) => l[0]) : [])], f: (i) => { if (i > 5) return M().plusScene(z)[i - 6][1](); if (M().scene32 && i && i != 2) { if (i != 3 || s.copie != null) M().rangeScene(z, ["", "garde", "", "colle", "vide", "suite"][i], s.copie); return; } if (i == 0) vaS(z, true); if (i == 1) s.pleine[z] = true; if (i == 2) s.copie = z; if (i == 3 && s.copie != null) s.pleine[z] = pleineS(s.copie); if (i == 4) { s.pleine[z] = false; delete s.suite[z]; } if (i == 5) s.suite[z] ? delete s.suite[z] : (s.suite[z] = 1); } }; };
const JOUES = [], GARDE_ = ["foret", "racine", "spore", "canopee", "pollen", "source", "chant", "rosee"], HASARD_ = [...GARDE_, "epine"];
let gardeJoue = () => { if (!JOUES.length) return; const P = ligneOuverte(), L_ = longDe(P); JOUES.slice(-L_).forEach((s, i) => (P == ACC ? 0 : ecritN(P, i, s))); };
let ecritHasard = () => { for (const P of [...(comme("canopee") ? [ACC] : []), ...lignesDe()]) P.forEach((n, i) => { if (!n || (n.p >= 100 && !n.c)) return; if (n.p < 100 && passe[i % passe.length || 0]) { if (P == ACC) { ACC[i] = null; return; } n.on = 0; } n.p = 100; n.c = 0; }); };
const AIDE_SU = {
SuRec: "Record the master to a WAV file, until you click again", SuRecF: "24-bit is right for almost everything; 32-bit cannot clip", SuStems: "Also one WAV for each machine, and one for each shared effect", SuRecDir: "Open the folder where the recordings are", SuSetQ: "When a set you launch takes over: at once, or on the beat or the bar", SuSetDir: "Open the folder where your sets are", SuConc: "The music only stops if Play is held half a second, or with Shift: no accident on stage",
SuMac: "Which of the eight macros you are setting up", SuMacL: "Turn a knob on any machine, come back, click: this macro now moves it too", SuMacN: "Give this macro a name of your own", SuMacE: "This macro moves nothing any more",
SuPuAuto: "Sylve looks for the Push by itself", SuPuIn: "The MIDI port the Push plays on", SuPuOut: "The MIDI port that lights its pads and its screen", SuPuPoly: "Each pad sends its own pressure. Not tested on every Push 1", SuPuUser: "When Live takes the Push, Sylve takes it back", SuTwin: "A synth played by CHANT or CHORDS keeps its own button on the Push", SuSyO: "The MIDI port that receives the clock. Turn it on in TEMPO, CLOCK", SuSyI: "The MIDI port the clock comes from. Turn it on in TEMPO, CLOCK",
SuXlAuto: "Sylve looks for the Launch Control by itself", SuXlMod: "Leave ASK IT, unless the lights are wrong", SuXlUnit: "If you have two of them", SuXlIn: "The MIDI port of its knobs and faders", SuXlOut: "The MIDI port of its lights", SuXlTwo: "A tap on Device keeps the second page of knobs open", SuXlClr: "Every knob given to something with LEARN goes back to its first job",
SuKeep: "Keep this sound under a name, for every session", SuMine: "The sounds you kept: load one, rename it, delete it", SuInit: "The sound goes back to its start", SuLayer: "One more file on this slot, four at most: each hit plays one of them", SuOut: "The slot is empty again; UNDO brings it back", SuSlCopy: "The settings of this slot, without its file", SuSlPaste: "This slot takes the settings of the slot you copied, and keeps its file", SuBare: "The file as it is: its filter and its effects at rest", SuDupL: "The whole loop, its sound and its settings, in the first empty place", SuCopy: "This sound is copied onto the other one", SuSwap: "The two sounds trade places",
SuFam: "The 107 factory kits, by family", SuKit: "The kit to load", SuTakes: "Load its patterns too, or keep yours", SuLoad: "Load what is chosen on the left", SuKeepV: "Keep the sound of this track only", SuFile: "Take a file from the disk", SuFind: "Look for a sound by a word, hear it, take it", SuTune: "The sample is tuned to the key of the song", SuBare: "Take away the sample and the body: the voice alone", SuScan: "Read the folder again after you put files in it",
OpLatch: "The notes go on after you let go of the keys", OpRoll: "What you hold is played again and again", OpRollRt: "How fast what you hold comes back", OpAccent: "Every note you play is at full force, however soft you press", SuSolo: "Only this sound of the two is heard", SuMute: "This sound of the two is silent; the other one goes on",
OpBar: "An M or an S waits for the start of the bar (Shift: at once); the scenes keep them", OpTail: "A muted track lets its last hit ring out", OpGhost: "The muted kick still ducks the other machines", OpVtone: "Playing harder also opens the tone, where nothing was set", OpStrip: "The strip of the Push takes hold of the energy when your finger passes over its value", OpGuard: "The voice loads when you let go of the knob, not at each step", OpLevels: "Each voice at the level of its family", OpClip: "The bus saturates later, and more cleanly",
SuBank: "The factory sounds", SuTable: "A factory wavetable for NEURO", SuCycle: "How many samples one cycle takes in the file", SuSlot: "Eight places for your tables", SuWav: "Take a WAV file", SuVide: "Empty this place", SuSave: "The whole machine in one file", SuOpen: "Load a file you kept", SuPhrase: "Eight phrases of your own for SPEAK, VOCODER and HARMONIZER", SuWords: "Write the words of this phrase",
SuScale: "The notes of every machine at once: twelve equal semitones, or another scale", SuScl: "A tuning from a .scl file", SuScls: "Read the folder of tunings again", SuKeys: "Which MIDI keyboard plays the open machine", SuKeyHow: "The note you play, or the nearest one in the scale", SuWho: "Which machine plays its notes: the same list as at the top",
SuChan: "Its channel on the mixer. AUTO: the channel it started on. Two machines on the same one: one fader for both", SuDuck: "Every machine goes down when this one plays", SuArm: "The next take keeps this machine on its own track", SuAlone: "The take records this machine only",
SuFreeze: "It plays back the recording of its loop, the processor is almost free", SuOff: "It no longer plays or computes, but keeps everything", SuHush: "Cut the stuck notes, the echoes and the reverbs", SuPush: "The tab and the page follow what is open on the Push", SuEight: "The eight knobs of the band go back to the ones it started with", SuHelp: "What this machine does, with examples to try", SuGuest: "The small machine to add", SuAdd: "It comes in next to this one and plugs into it", SuDup: "A second machine like this one, with its scenes", SuFact: "All its factory settings; UNDO goes back", SuGone: "It leaves the song; UNDO brings it back",
SuDir: "Opens the folder where your WAV files are kept", SuRend: "Opens the folder of the sounds ATELIER made", SuSample: "Turns a sound file into a wavetable", SuRack: "Listens to what plays next and makes a wavetable from it", SuTableA: "A wavetable that comes with Sylve",
SuLive: "The grains read what plays now, not a file", SuPhr: "A tune that comes with Sylve; it goes into the open phrase", SuPre: "Ready-made settings for the whole machine", SuCopyP: "Copies this phrase, for CHANT or another machine", SuPasteP: "Puts the copied phrase here", SuMidi: "Writes this phrase to a MIDI file for another program",
SuQuant: "The quantizer follows the mood, not the chord that plays", SuRef: "A finished record, to compare your sound with", SuInitO: "Every effect, scene and transition is emptied; UNDO brings them back",
SuChop: "Cuts the file of this pad into hits, one on each pad of its row", SuChop2: "Cuts it over this row and the rows above it", SuDice: "New random settings for this pad only", SuDirG: "The folder where GRAINE looks for its files", SuDirK: "Every WAV of a folder, spread over the keys", SuInstr: "An instrument file (SFZ, DecentSampler) or one WAV", SuFindI: "Search an instrument by a word, hear it, take it",
SuExp: "Writes this sound to a WAV file", SuExpK: "Writes one WAV file for each slice", SuSlice: "One slice starts at each attack of the sound", SuAt: "Your ATELIER sounds, to put on this track", SuEdit: "Opens the sound of this track in ATELIER",
SuPic: "Adds one picture (PNG or JPG)", SuPics: "Every picture of a folder, one after the other", SuNone: "Your pictures leave the image; the files stay on the disk",
SuStay: "On: a click keeps a gesture until the next click. Off: it lasts while you hold it", SuObs: "Sends the image to OBS, without a window", SuObsA: "In OBS: Browser source, paste this address", SuObsB: "Black is see-through: the image goes over the rest of the picture",
SuPadC: "Copies this pad, its sound and its settings", SuPadP: "Puts the copied pad here", SuSend: "The slice you hear becomes a sound of FORÊT",
SuLockV: "The last knob you turned keeps its value on this step of the voyage only", SuFreeV: "This step plays its atmosphere as it was kept", SuNextV: "The next step takes this atmosphere and its knobs",
SuGoBar: "The song jumps to this section on the next bar", SuGoNow: "The song jumps to this section at once", SuAfter: "The same section once more, right after this one", SuLong: "This section lasts twice as long", SuSplit: "Two sections, each half as long", SuCutS: "This section leaves the song", SuNewS: "A new section after this one",
SuMovT: "How long the movement lasts before it starts again",
SuCue: "The marker to change", SuCueP: "Puts this marker where the deck is", SuCueX: "This marker goes away", SuCueN: "Gives this marker a name",
SuVideP: "This track has no sound and no hits left; UNDO brings them back", SuFOff: "The deck is empty; the file stays in your list",
SuFHear: "Plays the file in the headphones only", SuFStar: "Your mark for this file, to find it again", SuFKey: "The key of the piece, when the one found is wrong", SuFList: "Puts the file in one of your lists", SuFStem: "Splits it into voice, drums, bass and the rest", SuFMidi: "Writes its notes to a MIDI file", SuFAgain: "Finds its tempo, its key and its picture again", SuFTwo: "When the tempo found is half the real one", SuFHalf: "When the tempo found is twice the real one", SuFShow: "Opens the folder where the file is",
SuWavS: "Writes this loop to a WAV file", SuBreak: "FORÊT gets the whole loop, cut in eight", SuCut: "Each slice goes to its own track in FORÊT", SuOne: "Only the slice you chose goes to FORÊT", SuPitch: "A slice from a file changes speed, not pitch", SuOpenS: "Opens the folder where the slices are written", SuClean: "Deletes the oldest slice files and keeps the 64 newest",
};
const GO = 120; // la colonne de gauche
const bascule = (P, i, k) => { const n = P[i];
if (m == "chant" && k == "t" && n.on) {
const next = P[i + 1];
if (!next || i + 1 >= longDe(P)) return;
if (next.on) n.sl = n.sl ? 0 : 1;
else if (next.t) { const end = finLiee(P, i, longDe(P)); for (let j = i + 1; j < end; j++) P[j].t = 0; }
else next.t = 1;
return;
}
if (k == "t") { n.t = n.t ? 0 : 1; if (n.t) n.on = 0; } else if (n.on) n[k] = n[k] ? 0 : 1; };
const VELO = 5;
const rouleNote = (n, s, maj, oct) => { if (!n.on) return; const v = lim(n.s + (maj ? 12 * s : 0), -24, 36); n.s = plume = maj ? v : deg(versDeg(n.s) + s); essaie(n, oct); };
const rouleCoup = (n, s, maj, t) => { if (!n.on) return; n.v = lim(n.v + s * (maj ? 1 : VELO), 1, 127); coup(t, n); };
const ecritN = (P, i, s) => Object.assign(P[i], !P[i].on && M().neuf ? M().neuf() : {}, { on: 1, t: 0, s });
const menuCond = (n, x, y) => { menu = { x, y, w: 120, o: CONDS, i: n.c, f: (i) => (n.c = i) }; };
const ouvrePas = (n, i, x, y, l) => { retient(n, i); if (sonde) return; bulle = { q: "pas", n, i, x, y, l }; };
// The step of the window back to its note alone: null when it is so already.
function initPas(n) {
if (!n || (!n.on && !n.n) || !n.qi) return null;
const clean = vide();
clean.on = n.on;
for (const k of ["s", "n", "x", "d", "inv", "sp", M().notePas]) if (k && k in n) clean[k] = n[k];
if (Array.isArray(n.n)) { clean.ga = clean.g; clean.g = n.g; delete clean.s; }
if (M().notePas) { clean.k = {}; delete clean.s; }
const changed = Object.keys(n).some((k) => k != "qi" && (k == "k" ? n.k && Object.keys(n.k).length : !pareil(n[k], clean[k])));
return changed ? () => {
  for (const k of Object.keys(n)) delete n[k];
  Object.assign(n, clean);
} : null;
}
const colonnes = (x, y, pw, h, de, n, LL, J_) => { let o = ""; for (let i = de; i < de + n; i++) { const X = x + (i - de) * pw, g = 1.4; o += R(X + g, y, pw - 2 * g, h, 7, i == J_ ? K.sel : i % 4 ? K.c2 : mel(K.c1, K.sel, 0.4), (i >= LL ? 'opacity=".35" ' : "") + 'pointer-events="none"') + (i % 16 ? "" : R(X + g, y, pw - 2 * g, 3, 1.5, K.acc, 'pointer-events="none"')); } return o; };
const enRangs = () => M().enRangs ? M().enRangs() : !["LINE", "TRACKS"].includes(e().vue) && !(comme("racine") && e().vue == "DUO");
const nVus = () => (enRangs() ? (tiroir ? 32 : 64) / (e().vue == "DUO" ? 2 : 1) : 32), unite = () => (enRangs() ? 16 : 4);
const debut = () => lim(Math.floor(e().de / unite()) * unite(), 0, NP - nVus());
const montrePas = (i) => { if (i >= debut() && i < debut() + nVus()) e().suit = true; else if (e().suit) e().de = Math.floor(i / nVus()) * nVus(); }; // l'affichage suit la lecture ; on l'a fait défiler ailleurs : il reste là, et reprend quand elle y arrive
const defile = (n) => { const d = debut(); e().de = lim(d + n * (enRangs() ? 16 : 8), 0, NP - nVus()); if (debut() != d) { e().suit = false; if (bulle && bulle.q == "pas") bulle = null; menu = null; } };
const creuxFin = (n, X, Y, ra) => (n && n.on !== 0 ? C(X, Y, ra, "none", `stroke="${K.bas}" stroke-width="1.6" opacity=".4" pointer-events="none"`) : "");
const nums = (x0, y, pw, de, n, LL, J_) => { let o = ""; for (let i = de; i < de + n; i++) { const fort = i % 16 == 0, t = i % 4 == 0; o += T(x0 + (i - de + 0.5) * pw, y, i + 1, fort ? 13.5 : t ? 12.5 : 11, i == J_ ? "#FFF" : i >= LL ? FAINT : fort ? K.txt : t ? INK : DIM, "middle"); } return o; };
function modes(x, y, h, liste_, cur, met, w = 108) {
const max = Math.floor((h + 4) / 25.5), n = liste_.length <= max ? liste_.length : max - 1, p = Math.min(32.9, (h + 4) / Math.min(liste_.length, max)); let o = "";
if (max < 3) return liste(x, y, w, Math.min(28, h), cur, () => { menu = { x, y, w: 130, o: liste_, i: liste_.indexOf(cur), f: (i) => met(liste_[i]) }; }, { s: 13, h: "What dragging a step changes" });
for (let j = 0; j < n; j++) { const t = liste_[j]; o += bouton(x, y + j * p, w, p - 4, t, cur == t, () => met(t), { s: 12.5, h: BASC[t] || t == "SPREAD" ? "Then click a step" : "Then drag a step up or down" }); }
if (n < liste_.length) { const reste = liste_.slice(n), on = reste.includes(cur); o += bouton(x, y + n * p, w, p - 4, (on ? cur : "MORE") + " ▾", on, () => { menu = { x, y: y + n * p, w: 130, o: reste, i: reste.indexOf(cur), f: (i) => met(reste[i]) }; }, { s: 12.5, h: "The others: " + reste.join(", ").toLowerCase() }); }
return o;
}
// A drag keeps its first axis and its original span, even after hitting a neighbour.
function finLiee(P, i, fin) {
let j = i + 1;
while (j < fin && !P[j].on && P[j].t) j++;
return j;
}
function effaceNote(P, i) {
const fin = finLiee(P, i, Math.min(P.length, longDe(P)));
P[i].on = 0;
for (let j = i + 1; j < fin; j++) P[j].t = 0;
}
// Return true while waiting or editing length. The caller handles vertical movement.
function tireDuree(P, i, z, dy, dx, pw, rang = 0) {
if (P != ACC && sansTie() && m != "graine") return false;
if (!z.sens) {
if (Math.max(Math.abs(dx), Math.abs(dy)) <= 4) return true;
z.sens = Math.abs(dx) > Math.abs(dy) ? "l" : "v";
}
if (z.sens == "v") return false;
const fin = Math.min(P.length, longDe(P)), n = P[i];
if (!n || i >= fin) return true;
const pas = Math.round(dx / pw) + (rang ? 16 * Math.round(-dy / rang) : 0);
if (P == ACC || m == "graine") {
if (z.duree == null) z.duree = P == ACC ? n.l : n.g;
let stop = P == ACC ? apres(i) : i + 1;
if (P != ACC) while (stop < fin && !P[stop].on) stop++;
const l = lim(Math.max(1, z.duree) + pas, 1, stop - i);
if (P == ACC) n.l = pinceau.l = l;
else n.g = pas == 0 ? z.duree : l;
return true;
}
const avant = finLiee(P, i, fin);
if (z.duree == null) z.duree = avant - i;
const cible = lim(i + z.duree + pas, i + 1, fin);
for (let j = avant; j < cible && !P[j].on; j++) P[j].t = 1;
for (let j = cible; j < avant; j++) P[j].t = 0;
return true;
}
function vueSteps(r, P, o_ = {}) {
const { x, y, w, h } = r, { de = debut(), rangs = nVus() / 16, oct = octV(), tambour, gr = "disq", liste_ = MODN } = o_, gx = x + GO, pw = (w - GO) / 16, H = (h - (rangs - 1) * 6) / rangs, LL = longDe(P), J_ = ouJoue(P), PA = tambour ? paramF : param;
const cel = (i) => [gx + (i % 16) * pw, y + ((i - de) >> 4) * (H + 6)], Xc = (i) => cel(i)[0] + pw / 2, mi = H * 0.5, Yc = (i) => cel(i)[1] + mi, ech = lim(Math.min(pw / 80, H / 116), 0.5, 1.3), v = VAL[PA], bs = BASC[PA];
let o = o_.sansModes ? "" : modes(x, y, h, liste_, PA, (t) => (tambour ? (paramF = t) : (param = t)));
const g = (i) => ({
bout: () => poseLong(P, i + 1),
h: m == "chant" && PA == "TIE" ? "Click a note to hold it into the next step or join it to the next note." : "Click: " + (tambour ? "a hit" : "the last note you played") + "; click again: erase. Drag: " + PA.toLowerCase() + (tambour ? ". Wheel: velocity" : (bs || sansTie() ? "" : "; sideways: longer") + ". Wheel: the note; Shift + wheel: the octave") + ". Right click: this step only.",
v0: () => { const n = P[i], neuf = !n.on && !bs; if (neuf) ecritN(P, i, tambour ? 0 : plume); return { neuf, v: PA == "NOTE" ? versDeg(P[i].s) : v ? v.u(P[i]) : 0 }; },
tire: (dy, dx, d) => { if (bs || (!tambour && tireDuree(P, i, d.v0, dy, dx, pw, H + 6))) return; if (PA == "NOTE") { const s = deg(lim(d.v0.v + Math.round(dy / 13), -4, 14)); if (s != P[i].s) { P[i].s = plume = s; essaie(P[i], oct); } } else v.p(P[i], d.v0.v + dy / 130); },
fin: (bouge, d) => { if (bs) bascule(P, i, bs); else if (!bouge && PA == "CONDITION" && P[i].on) menuCond(P[i], Xc(i) - 60, cel(i)[1]); else if (!bouge && !d.v0.neuf) { if (tambour || sansTie()) P[i].on = 0; else effaceNote(P, i); } else if (!bouge) essaie(P[i], oct); },
lp: 1, menu: () => ouvrePas(P[i], i, Xc(i), cel(i)[1], pw / 2),
roule: (s, maj) => (tambour ? rouleCoup(P[i], s, maj, e().ed) : rouleNote(P[i], s, maj, oct)),
});
const N = Math.min(NP, de + 16 * rangs);
for (let i = de; i < N; i++) { const [X, Y] = cel(i); o += zone(g(i), R(X + 2, Y, pw - 4, H, 11, i == J_ ? K.sel : i % 4 ? K.c2 : K.c1, (pasMontre() == P[i] ? 'stroke="#FFF1DC" stroke-width="2"' : "") + (i >= LL ? ' opacity=".35"' : "")), "p"); }
if (!tambour) for (let i = de; i < Math.min(N, LL); i++) o += lien(P, i, Xc, Yc, 12 * ech, (a, b) => a >> 4 == b >> 4);
for (let i = de; i < N; i++) {
const n = P[i], [X0_, Y0_] = cel(i), X = Xc(i), Y = Yc(i); if (i >= LL) { o += T(X0_ + 10, Y0_ + 17, i + 1, 11, FAINT) + creuxFin(n, X, Y, 20 * ech); continue; }
o += T(X0_ + 10, Y0_ + 17, i + 1, 13, i == J_ ? "#FFF" : i % 16 ? (i % 4 ? DIM : INK) : K.txt);
if (!n.on) o += n.t ? C(X, Y, 5, K.d[0], 'pointer-events="none"') : C(X, Y, 24 * ech, "none", `stroke="${K.fil}" stroke-width="1.5" opacity=".5" pointer-events="none"`);
else {
const ra = (20 + (9 * (n.v - 1)) / 126) * ech; o += `<g pointer-events="none">${disque(n, X, Y, ra, Math.max(11, 17 * ech), i == J_, passe[i], tambour ? "" : nom(n.s, oct), gr)}</g>`;
if (n.r > 1) o += T(X0_ + pw - 11, Y0_ + 17, "x" + n.r, 12.5, K.txt, "end"); else if (n.p < 100 && PA != "CHANCE") o += T(X0_ + pw - 11, Y0_ + 17, n.p + (pw > 70 ? " %" : ""), 11.5, INK, "end");
if (v) { const q = lim(v.u(n), 0, 1), ce = PA == "TIMING" || PA == "ENVELOPE" ? 0 : -135, bo = -135 + 270 * q; o += L(arc(X, Y, 38 * ech, -135, 135), K.fil, 5 * ech, 0.35) + (Math.abs(bo - ce) > 2 ? L(arc(X, Y, 38 * ech, ce, bo), K.txt, 5 * ech) : "") + T(X, Y0_ + H - 9, v.t(n), String(v.t(n)).length * 7 > pw - 8 ? 11 : 14, INK, "middle"); }
else if (n.p < 100) o += L(arc(X, Y, ra + 4, 0, 3.6 * n.p), INK, 3);
}
if (bs) { const on = n[bs]; o += `<g pointer-events="none">${C(X, Y0_ + H - 13, on ? 6.5 : 4, on ? K.txt : "none", on ? "" : `stroke="${K.fil}" stroke-width="1.6"`)}</g>`; }
else if (n.on && (n.a || n.sl) && !v) o += T(X, Y0_ + H - 9, (n.a ? "ACC " : "") + (n.sl ? "SLIDE" : ""), 11.5, K.txt, "middle", 'word-spacing="3"');
}
return o;
}
function vueLigne(r, P, o_ = {}) {
const { x, w } = r, { oct = octV(), lo = M().lo ?? -2, hi = M().hi ?? 14, de = debut(), y0 = r.y, H0 = r.h, HN = r.h > 200 ? 20 : 15 } = o_, y = r.y + HN, h = r.h - HN, n_ = nVus(), gx = x + GO, xf = x + w, pw = (w - GO) / n_, gd = h > 200, bas = gd ? 26 : 16, hb = gd ? 58 : 26, hn = h - bas - hb - 8, LL = longDe(P), J_ = ouJoue(P), duo = comme("racine") && e().vue == "DUO", bord = duo ? Math.min(23, hn / 3) : 12, Y = (s) => y + bord + ((hi - s) / (hi - lo)) * (hn - 2 * bord), Xc = (i) => gx + (i - de + 0.5) * pw, k_ = Math.min(1, pw / 44); let o = "";
const iDe = (px) => de + lim(Math.floor((px - gx) / pw), 0, n_ - 1);
o += colonnes(gx, y, pw, h, de, n_, LL, J_) + nums(gx, y0 + HN - 5, pw, de, n_, LL, J_);
o += zone({ h: "Click an empty spot: a note at that pitch. Drag a dot: its note" + (sansTie() ? "" : "; sideways: longer") + ". Right click: this step only.", bout: (p) => poseLong(P, iDe(p.x) + 1), v0: (p) => { const i = iDe(p.x); const s = deg(versDeg(lim(hi - ((p.y - y - bord) / (hn - 2 * bord)) * (hi - lo), lo, hi))); ecritN(P, i, s); plume = s; essaie(P[i], oct); return { i, s: versDeg(s) }; }, pas: (p) => { const i = iDe(p.x); ouvrePas(P[i], i); }, tire: (dy, dx, d) => { if (tireDuree(P, d.v0.i, d.v0, dy, dx, pw)) return; P[d.v0.i].s = plume = deg(lim(d.v0.s + Math.round(dy / 11), versDeg(lo), versDeg(hi))); } }, R(gx, y, xf - gx, hn, 8, "transparent", 'style="cursor:crosshair"'), "");
for (let d = versDeg(lo); d <= versDeg(hi); d++) if ([0, 4].includes(mod(d, GAM.length))) o += L(`M${gx} ${f1(Y(deg(d)))}H${xf}`, K.fil, 1, mod(d, GAM.length) ? 0.18 : 0.4) + T(gx - 10, Y(deg(d)) + 5, nom(deg(d), oct), gd ? 13 : 11, mod(d, GAM.length) ? DIM : INK, "end");
const N = Math.min(de + n_, LL); for (let i = de; i < N; i++) o += lien(P, i, Xc, (j) => Y(P[j].s), gd ? 9 : 7, (a, b) => b < de + n_);
const v = VAL[bar], yb = y + hn + 4;
for (let i = de; i < N; i++) {
const n = P[i], X = Xc(i); if (n.on) { const ra = duo ? Math.min(pw / 2 - 3, 18 + 3 * n.v / 127) : (gd ? 12 : 9) + ((gd ? 6 : 3) * (n.v - 1)) / 126; o += zone({ v0: () => ({ s: versDeg(n.s) }), tire: (dy, dx, d) => { if (tireDuree(P, i, d.v0, dy, dx, pw)) return; const s = deg(lim(d.v0.s + Math.round(dy / 11), versDeg(lo), versDeg(hi))); if (s != n.s) { n.s = plume = s; essaie(n, oct); } }, fin: (b) => { if (!b) effaceNote(P, i); }, roule: (s, maj) => rouleNote(n, s, maj, oct), lp: 1, menu: () => ouvrePas(n, i, X, y0 + 20, pw / 2 + 6), h: "Drag or wheel: its note" + (sansTie() ? "" : "; sideways: longer") + ". Click: erase. Right click: this step only." }, disque(n, X, Y(n.s), ra, duo ? Math.min(20, 2 * ra / nom(n.s, oct).length * 1.4) : gd ? Math.min(12.5, ra * 0.95) : Math.min(10, ra), i == J_, passe[i], nom(n.s, oct)) + (n.p < 100 ? L(arc(X, Y(n.s), ra + 1, 0, 3.6 * n.p), INK, 2.6) : ""), "n"); }
o += zone({ h: "Drag: " + bar.toLowerCase() + ". Slide sideways: several steps at once.", ...traitColonnes((p) => iDe(p.x), (j, y_) => { if (P[j] && P[j].on) v.p(P[j], 1 - (y_ - yb) / hb); }) }, R(X - pw / 2 + 1, yb - 2, pw - 2, hb + 4, 4, "transparent") + R(X - 8 * k_, yb, 16 * k_, hb, 7 * k_, K.noir, 'opacity=".8"') + (n.on ? R(X - 8 * k_, yb + hb - Math.max(10, hb * v.u(n)), 16 * k_, Math.max(10, hb * v.u(n)), 7 * k_, bar == "CHANCE" ? "url(#p)" : "url(#v)") : ""), "n");
[["a", -14], ["sl", 0], ["t", 14]].forEach(([k, d]) => { const on = n[k], XX = X + d * k_, YY = y + h - bas / 2 + 1; o += zone({ clic: () => bascule(P, i, k), h: { a: "Accent", sl: "Slide into the next note", t: "Tie: the note goes on" }[k] }, R(XX - 7 * k_, YY - bas / 2, 14 * k_, bas, 3, "transparent") + (k == "a" ? C(XX, YY, on ? 4.6 : 2.6, on ? K.txt : "none", on ? "" : `stroke="${K.fil}" stroke-width="1.3"`) : k == "sl" ? L(`M${f1(XX - 5 * k_)} ${YY + 3.5}C${f1(XX - 1)} ${YY + 3.5} ${f1(XX + 1)} ${YY - 3.5} ${f1(XX + 5 * k_)} ${YY - 3.5}`, on ? K.txt : K.fil, on ? 3.6 : 1.5) : L(`M${f1(XX - 4 * k_)} ${YY}H${f1(XX + 4 * k_)}`, on ? K.txt : K.fil, on ? 4.4 : 1.5)), "n"); });
}
for (let i = Math.max(de, LL); i < de + n_; i++) o += creuxFin(P[i], Xc(i), Y(P[i].s), 9);
return o + liste(x, yb, 106, 26, bar, () => { menu = { x, y: yb, w: 120, o: Object.keys(VAL), i: Object.keys(VAL).indexOf(bar), f: (i) => (bar = Object.keys(VAL)[i]) }; }, { s: 12, h: "What the bars show" });
}
const tenu = (i) => ACC.findIndex((a, j) => a && j < i && i < j + a.l), apres = (i) => { const j = ACC.findIndex((a, z) => a && z > i); return Math.min(j < 0 ? NP : j, Math.max(longDe(ACC), i + 1)); };
const coupeEn = (i) => { const p = tenu(i); if (p >= 0) ACC[p].l = i - p; };
const poseAcc = (i, z = {}) => { coupeEn(i); const l = lim(z.l || pinceau.l, 1, apres(i) - i); return (ACC[i] = neufAcc({ ...pinceau, ...z, l, v: 96 })); };
const garde = (a) => { Object.assign(pinceau, { d: a.d, g: a.g, inv: a.inv, sp: a.sp, l: a.l }); };
let changeAcc = (a, z) => { if (Object.keys(z).every((k) => a[k] == z[k])) return; Object.assign(a, z); a.n = accord(a.d, a.g, a.inv, a.sp); garde(a); essaieA(a); };
function vuePasAccords(r, de = debut(), rangs = nVus() / 16, sansModes = false) {
const { x, y, w, h } = r, gx = x + GO, pw = (w - GO) / 16, H = (h - (rangs - 1) * 6) / rangs, LL = longDe(ACC), J_ = ouJoue(ACC), cel = (i) => [gx + (i % 16) * pw, y + ((i - de) >> 4) * (H + 6)], fin_ = Math.min(NP, de + 16 * rangs), ech = lim(Math.min(pw / 86, H / 118), 0.56, 1.3), Yd = H * 0.5, v = VALA[paramA], bs = BASC[paramA]; let o = sansModes ? "" : modes(x, y, h, MODA, paramA, (t) => (paramA = t));
const g = (i) => ({ bout: () => poseLong(ACC, i + 1), roule: (s) => ACC[i] && changeAcc(ACC[i], { d: mod(ACC[i].d + s, 7) }), h: "Click: the last chord you played; click again: erase. Drag: " + paramA.toLowerCase() + "; sideways: longer. Wheel: the next chord. Right click: this step only.",
v0: () => { let neuf = false; if (!ACC[i]) { neuf = true; poseAcc(i); } choisi = i; const a = ACC[i]; return { neuf, a: { ...a }, u: v && v.u ? v.u(a) : 0 }; },
tire: (dy, dx, q) => { const a = ACC[i], z = q.v0, n = Math.round(dy / 18); if (tireDuree(ACC, i, z, dy, dx, pw, H + 6)) return; if (paramA == "LENGTH") { a.l = pinceau.l = lim(z.a.l + Math.round(dy / 16), 1, apres(i) - i); return; } if (paramA == "CHORD") changeAcc(a, { d: mod(z.a.d + n, 7) }); else if (paramA == "TYPE") changeAcc(a, { g: lim(z.a.g + n, 0, 3) }); else if (paramA == "INVERT") changeAcc(a, { inv: lim(z.a.inv + n, 0, 3) }); else if (paramA == "SPREAD") changeAcc(a, { sp: dy > 0 ? 1 : 0 }); else if (v && v.p) v.p(a, z.u + dy / 130); },
fin: (b, q) => { const a = ACC[i]; if (b) return; if (paramA == "CONDITION") return menuCond(a, cel(i)[0], cel(i)[1]); if (q.v0.neuf) return essaieA(a); if (bs) return void (a[bs] = a[bs] ? 0 : 1); if (paramA == "SPREAD") return changeAcc(a, { sp: a.sp ? 0 : 1 }); ACC[i] = null; choisi = null; },
lp: 1, menu: () => { if (!ACC[i]) return; choisi = i; ouvrePas(ACC[i], i, cel(i)[0] + pw / 2, cel(i)[1], pw / 2); } });
for (let i = de; i < fin_; i++) { const [X, Y] = cel(i); o += zone(g(i), R(X + 2, Y, pw - 4, H, 11, i == J_ ? K.sel : i % 4 ? K.c2 : K.c1, (choisi == i ? `stroke="${pasOuvert() ? "#FFF1DC" : K.acc}" stroke-width="2"` : "") + (i >= LL ? ' opacity=".35"' : "")), "p"); }
ACC.forEach((a, q) => { if (!a) return; for (let z = q >> 4; z <= (q + a.l - 1) >> 4; z++) { const i = Math.max(q, z * 16), j = Math.min(q + a.l - 1, z * 16 + 15); if (i < de || i >= fin_ || q >= LL || (i == j && i == q)) continue; const X = cel(i)[0] + (i == q ? pw / 2 : 6), X2 = cel(j)[0] + (j == q + a.l - 1 ? pw / 2 + 16 * ech : pw - 6), Y = cel(i)[1] + Yd, c = mel(K.bas, K.haut, lim((a.v - 50) / 77, 0, 1)); o += L(`M${f1(X)} ${f1(Y)}H${f1(X2)}`, c, 12 * ech) + L(`M${f1(X)} ${f1(Y - 2.6)}H${f1(X2)}`, K.d[0], 1.5, 0.45); for (let k = Math.max(i, q + 1); k <= j; k++) o += C(cel(k)[0] + pw / 2, Y, 4.5 * ech, K.d[0], 'pointer-events="none"'); } });
for (let i = de; i < fin_; i++) { const [x_, y_] = cel(i), X = x_ + pw / 2, Y = y_ + Yd, a = ACC[i]; if (i >= LL) { o += T(x_ + 10, y_ + 17, i + 1, 11, FAINT) + creuxFin(a, X, Y, 24 * ech); continue; } o += T(x_ + 10, y_ + 17, i + 1, 13, i == J_ ? "#FFF" : i % 16 ? (i % 4 ? DIM : INK) : K.txt); if (!a) { if (tenu(i) < 0) o += C(X, Y, 24 * ech, "none", `stroke="${K.fil}" stroke-width="1.5" opacity=".5" pointer-events="none"`); continue; }
const ra = (27 + (6 * (a.v - 1)) / 126) * lim(ech, 0.78, 1.2), vif = J_ >= i && J_ < i + a.l, creux = a.p < 100 || passe[i], tx = nomAccord(a.n); let q = vif || a.a ? C(X, Y, ra + 3, K.hi, `filter="url(#lu)" opacity="${vif ? 0.95 : 0.4}"`) : ""; q += C(X, Y, ra + 2.4, K.enc) + C(X, Y, ra, creux ? K.sel : "url(#disq)", creux ? `stroke="${K.bas}" stroke-width="1.5"` : ""); for (const z of [0.86, 0.7]) q += C(X, Y, ra * z, "none", 'stroke="#FFF1DC" stroke-width="1" opacity=".18"'); q += T(X, Y + 6, tx, (tx.length > 6 ? 11.5 : tx.length > 5 ? 13 : tx.length > 3 ? 16 : 19) * lim(ech, 0.82, 1.1), creux ? INK : K.enc, "middle"); if ((a.k && Object.keys(a.k).length) || a.ins) q += C(X + ra * 0.8, Y - ra * 0.8, 5, K.txt, `stroke="${K.enc}" stroke-width="2"`); o += `<g pointer-events="none">${q}</g>`;
if (a.r > 1) o += T(x_ + pw - 11, y_ + 17, "x" + a.r, 12.5, K.txt, "end"); else if (a.p < 100 && paramA != "CHANCE") o += T(x_ + pw - 11, y_ + 17, a.p + (pw > 70 ? " %" : ""), 11.5, INK, "end");
if (v) o += L(arc(X, Y, 41 * ech, -135, 135), K.fil, 5 * ech, 0.35) + (v.u(a) > 0.01 ? L(arc(X, Y, 41 * ech, -135, -135 + 270 * lim(v.u(a), 0, 1)), K.txt, 5 * ech) : "") + T(X, y_ + H - 9, v.t(a), String(v.t(a)).length * 7 > pw - 8 ? 11 : 14, INK, "middle");
else if (bs) o += C(X, y_ + H - 13, a[bs] ? 6.5 : 4, a[bs] ? K.txt : "none", a[bs] ? 'pointer-events="none"' : `stroke="${K.fil}" stroke-width="1.6" pointer-events="none"`);
else { const nn = a.n.map((z) => NOM[mod(z, 12)]); if (a.p < 100) o += L(arc(X, Y, ra + 4, 0, 3.6 * a.p), INK, 3); const s = lim((pw - 6) / (nn.length * 1.62), 8.5, 13.5); o += T(X, y_ + H - 11, nn.join(" "), f1(s), K.txt, "middle", 'word-spacing="2"'); } }
return o;
}
function vueAccLigne(r, de = debut()) {
const { x, w } = r, HN = 19, y = r.y + HN, h = r.h - HN, n_ = nVus(), gx = x + GO, xf = x + w, pw = (w - GO) / n_, haut = 28, hb = 38, hn = h - haut - hb - 8, y1 = y + haut, LL = longDe(ACC), J_ = ouJoue(ACC), lo = GAM.length * Math.floor(ACC.reduce((b, a) => (a ? Math.min(b, versDeg(Math.min(...a.n))) : b), 0) / GAM.length), nd = (ACC.some((a) => a && a.n.some((s) => versDeg(s) > 14)) ? 21 : 15) - lo, ph = hn / nd, yd = (d) => y1 + (nd - 1 - (d - lo)) * ph, Xi = (i) => gx + (i - de) * pw, iDe = (px) => de + lim(Math.floor((px - gx) / pw), 0, n_ - 1), dDe = (py) => lim(lo + nd - 1 - Math.floor((py - y1) / ph), lo, lo + nd - 1), noire = (s) => [1, 3, 6, 8, 10].includes(mod(s, 12)); let o = "";
const couvre = (i) => (ACC[i] ? i : tenu(i));
o += colonnes(gx, y, pw, h, de, n_, LL, J_) + nums(gx, y - 5, pw, de, n_, LL, J_);
o += zone({ h: outil == "CHORD" ? "Click an empty spot: the whole chord, its bass at that pitch. Drag sideways: longer." : "Click: one more note in the chord, or a new chord. Click a note to take it away.",
bout: (p) => poseLong(ACC, iDe(p.x) + 1), v0: (p) => { const i = iDe(p.x), d = dDe(p.y), j = couvre(i); if (outil == "NOTE") { const s = deg(d); if (j >= 0) { const a = ACC[j]; if (!a.n.includes(s)) a.n = [...a.n, s].sort((u, v) => u - v); choisi = j; essaieA(a); return { i: j, l: a.l, fixe: 1 }; } const a = poseAcc(i, { l: pinceau.l }); a.n = [s]; choisi = i; essaieA(a); return { i, l: a.l }; } const a = poseAcc(i, { d: mod(d, GAM.length) }); const oc = 12 * Math.floor(d / 7); a.n = GENRE_[a.g].map((q) => deg(a.d + q) + oc).sort((u, v) => u - v); garde(a); choisi = i; essaieA(a); return { i, l: a.l }; },
tire: (dy, dx, q) => { if (!q.v0.fixe) tireDuree(ACC, q.v0.i, q.v0, dy, dx, pw); } }, R(gx, y1, xf - gx, hn, 8, "transparent", 'style="cursor:crosshair"'), "");
for (let d = lo; d < lo + nd; d++) { const s = deg(d), t = mod(d, GAM.length); if (!t || t == 4) o += R(gx, yd(d), xf - gx, ph, 0, K.sel, `opacity="${t ? 0.16 : 0.34}" pointer-events="none"`); const on = ACC[choisi] && ACC[choisi].n.includes(s); o += zone({ clic: () => essaieA({ n: [s], v: 96 }), h: "Hear " + nom(s, 3) }, R(gx - 40, yd(d) + 0.6, 38, ph - 1.2, 3, on ? K.hi : noire(s) ? "#1C1712" : "#CFC6B2", noire(s) && !on ? `stroke="${K.fil}" stroke-width=".8"` : "") + (ph > 9.5 ? T(gx - 6, yd(d) + ph / 2 + 3.8, nom(s, 3), Math.min(11, ph), noire(s) && !on ? INK : "#2A221A", "end") : "")); }
ACC.forEach((a, q) => { if (!a || q + a.l <= de || q >= de + n_ || q >= LL) return; const X = Xi(Math.max(q, de)), X2 = Xi(Math.min(q + a.l, de + n_)), l = X2 - X - 2, on = choisi == q, vif = J_ >= q && J_ < q + a.l, c = mel(K.bas, K.haut, lim((a.v - 40) / 80, 0, 1)), tx = nomAccord(a.n), yb = y + h - hb;
o += zone({ h: tx + ": drag up or down for another chord; sideways: longer. Click: choose it. Right click: this step only.", v0: () => { const neuf = choisi != q; choisi = q; essaieA(a); garde(a); return { d: a.d, l: a.l, neuf }; }, tire: (dy, dx, z) => { if (!tireDuree(ACC, q, z.v0, dy, dx, pw)) changeAcc(a, { d: mod(z.v0.d + Math.round(dy / 16), 7) }); }, roule: (s) => changeAcc(a, { d: mod(a.d + s, 7) }), lp: 1, menu: () => { choisi = q; ouvrePas(a, q, X + l / 2, r.y + 20, l / 2 + 6); } }, R(X, y, l, haut - 4, 7, on ? "url(#tchOn)" : "url(#tch)") + (l > tx.length * 6 + 12 ? T(X + 9, y + 17, tx, l < tx.length * 8 + 14 ? 11 : 14.5, on ? K.enc : INK) : "") + (l > 40 ? L(`M${f1(X2 - 9)} ${y + 6}V${y + haut - 10}`, on ? K.enc : K.fil, 2.5) : ""), "ew");
for (const s of a.n) { const d = versDeg(s); if (d < lo || d >= lo + nd) continue; o += zone({ h: outil == "NOTE" ? "Click: take this note away" : "Drag: the chord goes up or down in the scale; sideways: longer.", v0: () => { choisi = q; garde(a); if (outil == "NOTE") { a.n = a.n.filter((z) => z != s); if (!a.n.length) { ACC[q] = null; choisi = null; } else essaieA(a); return null; } essaieA(a); return { d: a.d, l: a.l }; }, tire: (dy, dx, z) => { if (!z.v0) return; if (!tireDuree(ACC, q, z.v0, dy, dx, pw)) changeAcc(a, { d: mod(z.v0.d + Math.round(dy / Math.max(ph, 9)), 7) }); }, roule: (s) => changeAcc(a, { d: mod(a.d + s, 7) }), lp: 1, menu: () => { choisi = q; ouvrePas(a, q, X + l / 2, r.y + 20, l / 2 + 6); } }, R(X + 1, yd(d) + 0.8, l, ph - 1.6, Math.min(6, ph / 2), vif ? K.hi : on ? K.haut : c, `opacity="${a.p < 100 ? 0.55 : 1}"`) + R(X + (l > 60 && ph > 10.5 ? 32 : 5), yd(d) + ph * 0.28, Math.max(0, l - (l > 60 && ph > 10.5 ? 40 : 9)), 1.3, 0.6, K.d[0], 'opacity=".5"') + (l > 60 && ph > 10.5 ? T(X + 8, yd(d) + ph / 2 + 4, nom(s, 3), 10.5, K.enc) : ""), "n"); }
const vv = bar == "LENGTH" ? { ...VALA.LENGTH, p: (z, u) => { z.l = pinceau.l = lim(Math.round(u * 16), 1, apres(q) - q); } } : VAL[bar]; o += zone({ h: "Drag: " + bar.toLowerCase(), v0: (p) => (vv.p(a, 1 - (p.y - yb) / hb), 0), tire: (dy, dx, z, p) => vv.p(a, 1 - (p.y - yb) / hb) }, R(X, yb, l, hb, 6, K.noir, 'opacity=".8"') + R(X, yb + hb * (1 - lim(vv.u(a), 0.1, 1)), l, hb * lim(vv.u(a), 0.1, 1), 6, c, 'opacity=".85"') + (l > 38 ? T(X + 8, yb + hb - 8, vv.t(a), 12, INK) : ""), "n"); });
ACC.forEach((a, q) => { if (a && q >= Math.max(LL, de) && q < de + n_) o += R(Xi(q), y, Math.min(a.l, de + n_ - q) * pw - 2, haut - 4, 7, "none", `stroke="${K.bas}" stroke-width="1.4" opacity=".4" pointer-events="none"`); });
o += bouton(x, y1, 68, 30, "CHORD", outil == "CHORD", () => { outil = "CHORD"; }, { s: 13, h: "A click writes the whole chord" }) + bouton(x, y1 + 34, 68, 30, "NOTE", outil == "NOTE", () => { outil = "NOTE"; }, { s: 13, h: "A click adds or takes away a single note" }) + bouton(x, y1 + 72, 68, 30, "DELETE", 0, () => { if (choisi != null) ACC[choisi] = null; choisi = null; }, { s: 12.5, dim: choisi == null, h: "Clear the chosen chord (Delete)" });
return o + liste(x, y + h - hb, 112, 28, bar, () => { menu = { x, y: y + h - hb, w: 120, o: Object.keys(VAL).slice(0, 6), i: Object.keys(VAL).indexOf(bar), f: (i) => (bar = Object.keys(VAL)[i]) }; }, { s: 12, h: "What the bars show" });
}
const GENRE_ = [[0, 2, 4], [0, 2, 4, 6], [0, 2, 4, 6, 8], [0, 3, 4]];
function vuePistes(r, de = debut()) {
nommePistes();
const { x, w } = r, HN = 18, y = r.y + HN, h = r.h - HN, n_ = nVus(), L0 = 262, gx = x + L0, pw = (w - L0) / n_, H = h / 8, LX = cycle(), JX = joue < 0 ? -1 : joue % LX, v = VAL[paramF], so = PISTES.some((p) => p[5].so); let o = nums(gx, y - 5, pw, de, n_, LX, JX);
PISTES.forEach((p, t) => { const yy = y + t * H, on = e().ed == t, q = p[5], tait = q.mu || (so && !q.so), P = SEQ.T[t], LL = longDe(P), J_ = ouJoue(P), k = pisteA(t) + "TLevel", bh = Math.min(H - 3, 40);
o += zone({ clic: () => { e().ed = t; coup(t, { v: 100 }); }, h: p[0] + ", " + nomVoix(t) + ": hear it, and open its sound below. Right click: Initialize", menu: (pt) => { e().ed = t; initTrack(pt, P, false); } }, R(x, yy + 1, L0 - 118, H - 3, 7, on ? K.sel : "transparent", on ? `stroke="${p[4]}" stroke-width="1.3"` : "") + C(x + 14, yy + H / 2, 5.5, tait ? "none" : p[4], `stroke="${p[4]}" stroke-width="2"`) + T(x + 27, yy + H / 2 + (H > 50 ? -1 : 4.8), p[0], L0 > 230 ? 13.5 : 11.5, tait ? FAINT : INK) + (H > 50 ? T(x + 27, yy + H / 2 + 14, nomVoix(t), 11.5, DIM) : ""));
const bx = x + L0 - 114, by = yy + H / 2; o += bouton(bx, by - 10, 22, 20, "M", q.mu, () => { q.mu = !q.mu; }, { s: 11, h: "Mute " + p[0] }) + bouton(bx + 25, by - 10, 22, 20, "S", q.so, () => { q.so = !q.so; }, { s: 11, h: "Hear " + p[0] + " alone" }) + curseur(bx + 54, by - 3, 44, S[k].v, (u) => (S[k].v = u), p[4]);
const debutG = (i) => ({ bout: () => { e().ed = t; poseLong(P, i + 1); }, h: "Click: a hit; click again: erase. Slide sideways: several hits. Drag up or down: " + paramF.toLowerCase() + ". Wheel: velocity.", v0: () => { e().ed = t; const n = P[i], av = n.on; if (!n.on) { ecritN(P, i, 0); if (n.v == 96) n.v = i % 4 ? 84 : 108; coup(t, n); } return { av, u: v.u(n) }; },
tire: (dy, dx, d, pt) => { const z = d.v0; z.sens = z.sens || (Math.abs(dx) > Math.abs(dy) ? "l" : "v"); if (z.sens == "v") return v.p(P[i], z.u + dy / 110); const j = de + lim(Math.floor((pt.x - gx) / pw), 0, n_ - 1); for (let k_ = Math.min(i, j); k_ <= Math.max(i, j); k_++) if (k_ < LL) z.av ? (P[k_].on = 0) : P[k_].on || ecritN(P, k_, 0); }, fin: (b, d) => { if (!b && paramF == "CONDITION" && P[i].on) menuCond(P[i], gx + (i - de) * pw - 40, yy); else if (!b && d.v0.av) P[i].on = 0; }, roule: (s, maj) => rouleCoup(P[i], s, maj, t), lp: 1, menu: () => { e().ed = t; ouvrePas(P[i], i, gx + (i - de + 0.5) * pw, yy, pw / 2 + 4); } });
for (let i = de; i < de + n_; i++) { const X = gx + (i - de) * pw, n = P[i], cx = X + pw / 2, cy = yy + H / 2, vif = i == J_; let g = R(X + 1.2, yy + 1.4, pw - 2.4, H - 2.8, 6, vif ? K.sel : i % 4 ? K.c2 : mel(K.c1, K.sel, 0.45), (i >= LL ? 'opacity=".3" ' : "") + (pasMontre() == n ? 'stroke="#FFF1DC" stroke-width="1.6"' : "")); if (i < LL) { if (n.on) { const max = Math.min(H / 2 - 3, pw / 2 - 3, 24), ra = max * (0.42 + (0.58 * n.v) / 127); g += (vif && !tait ? C(cx, cy, ra + 3, p[4], 'filter="url(#lu)" opacity=".8"') : "") + C(cx, cy, ra + 1.4, K.enc) + C(cx, cy, ra, n.p < 100 || tait ? K.sel : `url(#t${t})`, n.p < 100 || tait ? `stroke="${p[4]}" stroke-width="1.6" stroke-opacity="${tait ? 0.35 : 1}"` : "") + (ra > 7 ? C(cx, cy, ra * 0.62, "none", 'stroke="#FFF1DC" stroke-width=".9" opacity=".22"') : "") + (n.p < 100 ? L(arc(cx, cy, ra + 0.5, 0, 3.6 * n.p), INK, 2.2) : "") + (n.r > 1 ? T(X + pw - 4, yy + 12, "x" + n.r, 10, K.txt, "end") : "") + (n.mi ? L(`M${f1(cx + (n.mi / 12) * (pw / 2 - 3))} ${f1(yy + 5)}V${f1(yy + H - 5)}`, INK, 1.8, 0.8) : "") + (n.c ? C(X + 6, yy + 7, 2.8, "#9CC7FF") : "") + ((n.k && Object.keys(n.k).length) || n.ins ? C(X + pw - 6, yy + H - 7, 3, K.txt) : ""); } else g += C(cx, cy, 2, K.fil, 'opacity=".55"'); } else g += creuxFin(n, cx, cy, Math.min(H / 2 - 4, 9)); o += zone(debutG(i), g, "p"); } });
return o;
}
const teteLigne = (x, y, i) => zone({ clic: () => { e().ed = i; }, h: "Click: the sound of this line opens below" }, R(x, y + 2, 84, 40, 9, e().ed == i ? "url(#tchOn)" : "url(#tch)") + T(x + 42, y + 19, comme("racine") ? "LINE " + "AB"[i] : ["CHORDS", "MELODY"][i], 13, e().ed == i ? K.enc : INK, "middle") + T(x + 42, y + 35, nomsSons()[i], 10.5, e().ed == i ? K.enc : DIM, "middle"));
function vueDuo(r) {
const h = (r.h - 8) / 2, a = { ...r, h }, b = { ...r, y: r.y + h + 8, h }, rg = nVus() / 16;
if (comme("racine")) return vueLigne(a, SEQ.A) + teteLigne(r.x, a.y, 0) + vueLigne(b, SEQ.B, { lo: 5, hi: 21 }) + teteLigne(r.x, b.y, 1);
const md = (y, L_, c, f) => modes(r.x, y + 48, h - 48, L_, c, f); return vuePasAccords(a, debut(), rg, true) + teteLigne(r.x, a.y, 0) + md(a.y, MODA, paramA, (t) => (paramA = t)) + vueSteps(b, SEQ.M, { rangs: rg, sansModes: true }) + teteLigne(r.x, b.y, 1) + md(b.y, MODN, param, (t) => (param = t));
}
const joueNote = (d) => { plume = deg(d); JOUES.push(plume); if (JOUES.length > NP) JOUES.shift(); if (M().joueNote) return M().joueNote(d); if (comme("racine")) essaie({ ...vide(), on: 1, s: plume }, 1); else notePoly && essaie({ ...vide(), on: 1, s: plume }, 4); ecritSuite((i) => ecritN(M().ligne ? M().ligne() : comme("racine") ? SEQ[e().ed ? "B" : "A"] : SEQ.M, i, plume), 1); };
const joueAccord = (d) => { pinceau.d = d; const a = { n: accord(d, pinceau.g, pinceau.inv, pinceau.sp), v: 96 }; essaieA(a); ecritSuite((i) => poseAcc(i), pinceau.l); };
let tete_ = 0; // où écrit la bande quand WRITE est allumé
const ecritSuite = (f, l) => { if (!ecritAuto) return; if (tete_ >= LG[m]) tete_ = 0; f(tete_); choisi = comme("canopee") && l > 1 ? tete_ : null; tete_ += l; montrePas(Math.min(tete_, LG[m] - 1)); };
const accordsLa = () => M().accordsLa ? M().accordsLa() : comme("canopee") && !(e().vue == "MELODY" || (e().vue == "DUO" && e().ed));
function bandeJeu(x, y, w, h = 32) {
let o = bouton(x, y, 74, h, "WRITE", ecritAuto, () => { ecritAuto = !ecritAuto; tete_ = debut(); }, { s: 13, h: "On: each note or chord you play here is written, one after the other" }), X = x + 82, fin = x + w;
if (accordsLa()) {
const lt = 84, reste = 3 * (lt + 6), p = (fin - X - reste - 4) / 7;
ROMAIN.forEach((t, d) => { const on = pinceau.d == d, nm = nomAccord(accord(d, pinceau.g)); o += zone({ clic: () => joueAccord(d), h: `The chord ${nm} (${t}): click to hear it; a click in the sequence writes the last one played. Key ${d + 1} of the keyboard.` }, R(X, y, p - 5, h, 8, on ? "url(#tchOn)" : "url(#tch)") + T(X + (p - 5) / 2, y + h / 2 + 5, nm, nm.length * 8 > p - 8 ? 12 : 15, on ? K.enc : INK, "middle")); X += p; }); X += 4;
const L3 = [["g", GENRE, "Chord of three, four or five notes"], ["inv", ["ROOT", "1ST", "2ND", "3RD"], "Inversion: another note at the bottom"], ["sp", ["CLOSE", "WIDE"], "The notes close together or spread out"]];
for (const [k, l, h_] of L3) { const xx = X; o += liste(xx, y, lt, h, l[pinceau[k]], () => { menu = { x: xx, y, w: 96, o: l, i: pinceau[k], f: (i) => { pinceau[k] = i; if (choisi != null && ACC[choisi]) changeAcc(ACC[choisi], { [k]: i }); else essaieA({ n: accord(pinceau.d, pinceau.g, pinceau.inv, pinceau.sp), v: 96 }); } }; }, { s: 12.5, h: h_ }); X += lt + 6; }
return o;
}
const n = 15, p = (fin - X - 62) / n; o += bouton(X, y, 26, h, "‹", 0, () => { octJ = Math.max(-1, octJ - 1); }, { h: "One octave lower" }); X += 31;
for (let k = 0; k < n; k++) { const d = k + GAM.length * octJ, s = deg(d), on = plume == s, bl = mod(d, GAM.length) == 0; o += zone({ clic: () => joueNote(d), h: `${nom(s, octV())}: click to hear it; a click in the sequence writes the last one played` }, R(X, y, p - 4, h, 7, on ? "url(#tchOn)" : bl ? K.sel : "url(#tch)") + T(X + (p - 4) / 2, y + h / 2 + 5, nom(s, octV()), p < 44 ? 12 : 14, on ? K.enc : INK, "middle")); X += p; }
return o + bouton(fin - 26, y, 26, h, "›", 0, () => { octJ = Math.min(1, octJ + 1); }, { h: "One octave higher" });
}
const X0 = 16, XF = 1668;
function plan() { // les places, en coordonnées de la machine
if (dansPage) return { seq: { x: X0, y: 4000, w: XF - X0, h: 0 } };
const fin = tiroir ? 744 : 936, w = XF - X0, sd = M().sansDefil && M().sansDefil(), hs = tiroir ? 322 : 470, h8 = tiroir ? 96 : 108, yt = 96 + hs + 8, y8 = yt + 38, ys = y8 + h8 + 6;
return { barre: { x: X0, y: 60, w }, seq: { x: X0, y: 96, w, h: sd ? hs : hs - 26 }, defil: sd ? null : { x: X0, y: 96 + hs - 20, w, h: 20 }, tete: { x: X0, y: yt, w }, jeu: comme("foret") || M().sansJeu ? null : { x: M().xJeu || 760, y: yt, w: XF - (M().xJeu || 760) }, huit: { x: X0, y: y8, w, h: h8 }, son: { x: X0, y: ys, w, h: fin - ys } };
}
const vaA = (o, p) => { e().ong = o; if (p) e().pages[o] = p; };
let pleins = (B_) => B_.filter((b) => visibles(b[2]).length); // les blocs qui ont quelque chose à montrer pour ce son
let pagesDe = () => { const o = M().ong[e().ong]; return Object.keys(o).filter((p) => typeof o[p] == "string" || pleins(o[p]).length); };
let pageDe = () => { const o = pagesDe(), p = e().pages[e().ong]; return o.includes(p) ? p : o[0]; };
const AIDE = { SOURCE: "where the sound comes from", FILTER: "what you take out of it, what you add to it", AMP: "its length and its strength", FX: "the effects", MOD: "what moves on its own", SEQ: "how the notes play and are written", SETUP: "keep a sound, who plays it, its mixer channel, the whole machine" };
const contenu = (x, y, w, h) => { const B_ = M().ong[e().ong][pageDe()]; return B_ == "accord" ? (ligneOuverte() == ACC ? pageAccord(x, y, w, h) : pagePas(x, y, w, h)) : B_ == "lePas" ? pagePas(x, y, w, h) : typeof B_ == "string" ? M()[B_](x, y, w, h) /* une page que la machine dessine elle-même */ : range(pleins(B_), x, y, w, h); };
// le nom de la page des réglages propres au moteur : celui du moteur, ou de ce qu'elle montre
let nomPropre = () => { const f = S[id("Family")], g = S[id("Engine")]; return f ? (f.o[f.v] == "XPANDER" ? "MATRIX" : "ALL OF " + f.o[f.v]) : /^(brume|friche)$/.test(m) ? "MATRIX" : g ? String(g.o[g.v]).toUpperCase() : "ITS OWN"; };
const nomPage = (t) => t == "ITS OWN" ? nomPropre() : t == "CHORD" && M().ong[e().ong][t] == "accord" && ligneOuverte() != ACC ? "THIS STEP" : M().nomPage ? M().nomPage(t) : t == "JUNO-106" ? S[id("Engine")].o[S[id("Engine")].v].toUpperCase() : t == "NATIVE" ? S[id("Family")].o[S[id("Family")].v] : t;
const pastille = (x, y, w, h, t, on, f, h_, init = {}) => zone({ clic: f, ...init, h: h_ }, // the help finds a tab and a page by this text (pageSpot)
  R(x, y, w, h, h / 2, on ? K.sel : "transparent", `stroke="${on ? K.acc : K.fil}" stroke-width="1.2" stroke-opacity="${on ? 1 : 0.5}"`) + T(x + w / 2, y + h / 2 + 4.8, t, 13, on ? K.txt : INK, "middle"));
// Keep the layer that started the link even when the player opens another layer.
let rangLent = 0, lentVu = "", liensHorsPage = () => [];
function autresReglages(x, y, h, lent) {
const s = lent ? "SLOW LFO " + (e().ed + 1) : "LFO 1";
const ouvre = (src) => { replie = rangG = 0; cherche = ""; versSource(src); };
let o = bouton(x, y, 134, 27, "ANY OTHER SETTING", 1, () => ouvre(s), { s: 11.5, h: "Open LINKS on " + s + ". Drag a knob to set how far it moves." });
if (!lent) return o;
if (lentVu != m + s) { lentVu = m + s; rangLent = 0; }
// Older LFO 1 links follow the destination layer, or the selected layer for global controls.
const l = liensDe().filter((z) => z.o.s == s || (z.o.s == "LFO 1" && (M().commun.has(z.k.split(".")[1]) || elDe(z.k) == e().ed)));
l.push(...liensHorsPage(s, l));
if (!l.length) return o + T(x + 67, y + 48, "Drag a knob in LINKS", 12, DIM, "middle");
const n = Math.max(1, Math.floor((h - 60) / 22)), de = rangLent < l.length ? rangLent : 0;
l.slice(de, de + n).forEach(({ k, o: q, titre }, i) => {
const Y = y + 31 + i * 22, nom = titre || (M().commun.has(k.split(".")[1]) ? "" : (elDe(k) + 1) + " ") + nomReg(k), dose = signe(Math.round(q.a * 100)) + "%";
o += zone({ clic: () => ouvre(q.s), h: q.s + " · " + nom + " " + dose + (q.off ? " (off)" : "") }, R(x, Y, 134, 21, 5, K.noir) + T(x + 4, Y + 15, court(nom, 13), 12, q.off ? DIM : INK) + T(x + 130, Y + 15, dose, 12, q.off ? DIM : K.txt, "end"));
});
return o + tourne_(x, y + 32 + n * 22, 134, de, n, l.length, (v) => { rangLent = v; });
}
function panneauSon(r) { // deux colonnes : les onglets, puis les pages de l'onglet ouvert ; à droite, ses réglages
const plus = e().ong == "MOD" && /^(brume|friche|foret|racine|spore|rosee|graine|epine|canopee|pollen|source|lisiere|atelier)$/.test(m);
const { x, y, w, h } = r, N = Object.keys(M().ong), on_ = e().ong, L_ = [...pagesDe(), ...(on_ == "MOD" ? ["LINKS + SÈVE"] : [])], cours = pageDe(), p = (h + 4) / N.length, room = h - 14 - (plus ? 32 : 0);
const many = room < L_.length * 26, rows = many ? Math.max(1, Math.floor((room - 32) / 30)) : L_.length;
const start = Math.floor(Math.max(0, L_.indexOf(cours)) / rows) * rows, q = Math.min(32, (room - (many ? 32 : 0)) / rows);
const openPage = (t) => t == "LINKS + SÈVE" ? ouvreLiens() : vaA(on_, t); let o = "";
N.forEach((t, i) => (o += zone({ clic: () => vaA(t), ...initGroup(Object.keys(M().ong[t]).reduce((l, p) => Array.isArray(M().ong[t][p]) ? l.concat(M().ong[t][p]) : l, []), t), h: t + ": " + ((M().aide || {})[t] || AIDE[t]) }, R(x, y + i * p, 118, p - 4, 8, t == on_ ? "url(#tchOn)" : "url(#tch)") + T(x + 14, y + i * p + (p - 4) / 2 + 5, t, 14, t == on_ ? K.enc : INK, "start", 'letter-spacing="1"') + T(x + 107, y + i * p + (p - 4) / 2 + 5, "›", 14, t == on_ ? K.enc : DIM, "end"))));
o += R(x + 124, y, w - 124, h, 12, K.c2, `stroke="${K.acc}" stroke-width="1.2" stroke-opacity=".55"`);
L_.slice(start, start + rows).forEach((t, i) => (o += pastille(x + 132, y + 8 + i * q, 134, q - 5, nomPage(t), t == cours, () => openPage(t), "The page " + nomPage(t), Array.isArray(M().ong[on_][t]) ? initGroup(M().ong[on_][t], "this page") : {})));
const bottom = y + 8 + q * rows;
if (many) o += liste(x + 132, bottom, 134, 27, "All " + L_.length + " pages", MENU(x + 132, bottom, 220, L_.map((t) => nomPage(t)), (i) => openPage(L_[i]), L_.indexOf(cours)), { s: 13, h: "Choose any page of " + on_ });
if (plus) { const top = bottom + (many ? 32 : 0); o += autresReglages(x + 132, top, y + h - 6 - top, m == "brume" || m == "friche"); }
return o + contenu(x + 272, y + 6, w - 278, h - 12);
}
// ce qui prend la place d'un des huit quand le moteur choisi ne l'a pas
const SINON8 = ["Echo", "Chorus", "Cutoff", "Reso", "Attack", "Release", "Reverb", "Fold", "Level", "Pan"];
function bandeHuit(r) {
// OUT stays outside the eight slots saved with the session.
const { x, y, w, h } = r, out = S[id("Master")], reserve = out && out.lien !== null ? 112 : 0;
const p = (w - 20 - reserve) / 8, ra = tiroir ? 24 : 29, milieu = y + h / 2 + 1;
let o = R(x, y, w, h, 13, "url(#tir)");
const choix = () => Object.keys(M().ou).filter((q) => S[id(q)].t == ":" && !/^(In\d+P|N\d$|Own)/.test(q) && visibles([q]).length);
const huitActifs = (M().huitSon && M().huitSon()) || HUIT[m];
const la8 = huitActifs.map((z) => z.split("~")[0]), sinon = SINON8.filter((k) => S[id(k)] && !la8.includes(k) && visibles([k]).length);
huitActifs.forEach((z, i) => { const X = x + 10 + p * (i + 0.5); let [k, nn] = z.split("~"); if (S[id(k)] && S[id(k)].lien === null && !visibles([k]).length && sinon.length) { k = sinon.shift(); nn = null; } if (!S[id(k)] || !visibles([k]).length) return; const n_ = S[id(k)].n, vague = /^(Amount|Level|Mix|Rate|Depth|Tune|Decay|Attack|Release|Time|Tone|Size)$/.test(n_) && !/^X\d/.test(k); const nom = (M().nomHuit && M().nomHuit(k)) || nn || (vague && !["Decay", "Attack", "Release"].includes(k) && !new RegExp("^(How|What|In|The|" + n_ + ")\\b", "i").test(blocCourt(k)) ? blocCourt(k) + " " + n_ : n_);
const fleche = X + p / 2 - 20;
o += regl(k, X, milieu, ra, p - 8, Math.min(14.5, (p - 12) / (0.63 * Math.max(1, nom.length))), nom) + zone({ clic: () => { const L_ = choix(); menu = { x: X + 40, y, w: 200, o: L_.map((q) => M().ou[q][0] + "  " + S[id(q)].n), i: L_.indexOf(k), f: (j) => { HUIT[m][i] = L_[j]; gardeHuit(); } }; }, h: "Put another setting in this place" }, C(fleche, milieu, 12, "transparent") + T(fleche, milieu + 4, "▾", 12, DIM, "middle")); });
if (reserve) {
const bord = x + w - reserve;
o += R(bord, y + 3, reserve - 3, h - 6, 11, K.noir) + regl("Master", bord + reserve / 2 - 2, milieu, ra, reserve - 12, 16, "OUT");
}
return o + rappelPas(x + 2, milieu - 10);
}
const blocCourt = (k) => { for (const o in M().ong) for (const p in M().ong[o]) if (typeof M().ong[o][p] != "string") for (const b of M().ong[o][p]) if (b[2].includes(k)) return b[0].split(" ").slice(0, 2).map((t) => t[0] + t.slice(1).toLowerCase()).join(" "); return ""; };
function pageAccord(x, y, w, h) {
const a = choisi != null ? ACC[choisi] : null, q = a || pinceau, met = (z) => { if (a) changeAcc(a, z); else { Object.assign(pinceau, z); essaieA({ n: accord(q.d, q.g, q.inv, q.sp), v: 96 }); } }, wg = 600, wt = 448, hg = h, hb = Math.min(76, (hg - 82) / 1.2);
let o = R(x, y, wg, hg, 12, "url(#tir)") + T(x + 16, y + 21, a ? "CHORD OF STEP " + (choisi + 1) : "NEXT CHORD", 15, K.acc, "start", 'letter-spacing="2"') + T(x + wg - 16, y + 21, "in " + TON.nom, 13.5, DIM, "end"); const p = (wg - 24) / 7;
ROMAIN.forEach((t, d) => { const on = q.d == d, X = x + 12 + d * p, nm = nomAccord(accord(d, q.g)); o += zone({ clic: () => met({ d }), h: a ? "The chosen step takes this chord" : "Hear it; the next click on a step writes it" }, R(X + 3, y + 30, p - 6, hb, 9, on ? "url(#tchOn)" : "url(#tch)") + T(X + p / 2, y + 30 + hb / 2 + 1, nm, nm.length * 9 > p - 10 ? 13 : 17, on ? K.enc : INK, "middle") + T(X + p / 2, y + 30 + hb / 2 + 17, t, 12, on ? K.enc : DIM, "middle")); });
const yb = y + 38 + hb, hb2 = Math.min(34, hg - hb - 46), L_ = [...GENRE.map((t, g) => [t, q.g == g, { g }]), null, ...["1ST", "2ND", "3RD"].map((t, i) => [t, q.inv == i + 1, { inv: q.inv == i + 1 ? 0 : i + 1 }]), null, ["SPREAD", q.sp, { sp: q.sp ? 0 : 1 }]], l = (wg - 30 - 2 * 14) / 8.4; let X = x + 15; for (const b of L_) { if (!b) { X += 14; continue; } o += bouton(X, yb, l - 6, hb2, b[0], b[1], () => met(b[2]), { s: 13 }); X += l; }
const xk = x + wg + 10, yk = y, wk = w - wg - wt - 20, hh = h, n = a ? a.n : accord(q.d, q.g, q.inv, q.sp), bl = [0, 2, 4, 5, 7, 9, 11], bw = (wk - 32) / 21, hk = Math.min(hh - 40, 190); o += R(xk, yk, wk, hh, 12, "url(#tir)") + T(xk + 16, yk + 21, "NOTES", 15, K.acc, "start", 'letter-spacing="2"') + T(xk + wk - 16, yk + 21, [...n].map((z) => nom(z, 3)).join("  "), 14, INK, "end");
const touche = (z, noire) => { const c = Math.floor(z / 12) * 7 + bl.indexOf(mod(noire ? z - 1 : z, 12)), XX = xk + 16 + c * bw + (noire ? bw * 0.68 : 0), on = n.includes(z - TON.r); return zone({ clic: () => { if (!a) return; z -= TON.r; a.n = on ? a.n.filter((v) => v != z) : [...a.n, z].sort((u, v) => u - v); essaieA(a); }, h: a ? "Add or take away this note" : "Choose a chord in the sequence first" }, noire ? R(XX, yk + 31, bw * 0.64, hk * 0.6, 3, on ? K.hi : "#15110D", 'stroke="#000"') : R(XX + 0.5, yk + 31, bw - 1, hk, 4, on ? K.hi : "#CFC6B2", `opacity="${on ? 1 : 0.82}"`) + (z % 12 ? "" : T(XX + bw / 2, yk + hk + 24, "C" + (3 + z / 12), 11, "#4A4238", "middle"))); };
for (const noire of [0, 1]) for (let z = 0; z < 36; z++) if (bl.includes(mod(z, 12)) != !!noire) o += touche(z, noire); return o + pasAccord(x + w - wt, y, wt, h);
}
const caseScene = (x, z) => { const s = laScene(), on = z == sceneIci(); return zone({ clic: () => vaS(z), menu: () => menuScene(x, 10, z), h: "Scene " + nomScene(z) + (suitS(z) ? ", then " + nomScene((z + 1) % 32) : "") + ". Right click, or SCENE on the left: keep it, copy it, empty it" + (M().sansChaine ? "" : ", chain it") }, R(x, 10, 33, 32, 8, on ? "url(#tchOn)" : "url(#tch)", s.veut == z ? `stroke="${K.txt}" stroke-width="2"` : "") + (M().pucesScene ? M().pucesScene(z, x, on) : "") + T(x + 16.5, M().pucesScene && pleineS(z) ? 27 : 31, (z % 8) + 1, 14, on ? K.enc : pleineS(z) ? INK : DIM, "middle") + (suitS(z) ? L(`M${x + 20} 47H${x + 46}L${x + 41} 43M${x + 46} 47L${x + 41} 51`, K.txt, 2) : "")); };
let ancre = () => {}; // back to the pattern before the first MUTATE (pont.js)
const vaGen = () => { const g = (M().gestes || {}).gen || ["SEQ", "GEN"]; vaA(g[0], g[1]); };
let copieVers = null; const COPIE_ = ["chant", "racine", "spore", "canopee", "pollen", "source", "atelier", "lisiere"]; // the machines whose phrase can be written into another
let palit = () => ({}); // the lines of a list that can do nothing now, and why (pont.js)
const MENU = (x, y, w, o, f, i = -1) => () => { menu = { x, y, w, o, i, f: f || (() => {}) }; };
const lignesDe = () => (M().lignes ? M().lignes() : comme("foret") ? SEQ.T : comme("racine") ? [SEQ.A, SEQ.B] : [SEQ.M]);
function motif(i) { // CLEAR vide tout ; DOUBLE recopie chaque ligne à la suite d'elle-même
if (i == 5) { if (comme("canopee")) ACC.fill(null); lignesDe().forEach((P) => P.forEach((n) => Object.assign(n, vide()))); }
if (i == 2) for (const P of comme("canopee") ? [ACC, ...lignesDe()] : lignesDe()) { const L_ = longDe(P); for (let k = 0; k < L_ && k + L_ < NP; k++) P[k + L_] = P[k] && { ...P[k], ...(P[k].n ? { n: [...P[k].n] } : {}) }; poseLong(P, L_ * 2); }
}
let geleIci = () => false, geler = () => {}; // the machine's (pont.js)
const GEL = ["foret", "racine", "canopee", "spore", "atelier", "brume", "epine", "graine", "liane", "lisiere", "rosee", "friche"];
function tete() {
const G_ = M().gestes || {}, sansGen = G_.gen === null; let mn = G_.motif || ["PATTERN ▾", ["Copy", "Paste", "Double", "Quantize", ...(comme("foret") ? ["Copy one track to..."] : []), "Clear"], (i) => motif(i == 4 && !comme("foret") ? 5 : i), "The whole pattern: copy, paste, double, clear"];
let o = C(X0 + 20, 26, 17, "none", `stroke="${K.acc}" stroke-width="2.6"`) + C(X0 + 20, 26, 8, K.acc) + T(X0 + 50, 36, M().nom, M().nom.length > 8 ? 24 : 29, INK, "start", 'letter-spacing="3"') + (M().sansScene ? "" : (suitScene(), bouton(222, 10, 72, 32, "SCENE ▾", 0, () => menuScene(222, 10, laScene().la ?? sceneIci()), { s: 13, h: "For the last scene you chose: go there now, keep what plays there, copy it, empty it, chain it" }))), x = 300;
if (M().sansScene) x -= 22; else {
const pg = e().pgS || 0, L_ = ["A", "B", "C", "D"]; o += bouton(x, 10, 40, 32, L_[pg] + " ▾", 0, MENU(x, 10, 120, L_.map((l) => l + "1 - " + l + "8"), (i) => { e().pgS = i; }, pg), { s: 14, h: "The page of scenes: A to D, eight scenes each" }); x += 46;
for (let i = 1; i < 9; i++) { o += caseScene(x, pg * 8 + i - 1); x += 37; } } x += 22; const X = x;
if (GARDE_.includes(m) || HASARD_.includes(m)) { const l = mn[1].length, f0 = mn[2], P_ = [...(GARDE_.includes(m) ? ["Keep what I just played"] : []), "Write down what chance chose"]; mn = [mn[0], [...mn[1], ...P_], (i) => (i < l ? f0 && f0(i) : P_[i - l][0] == "K" ? gardeJoue() : ecritHasard()), mn[3]]; }
const gele = GEL.includes(m) && geleIci(), qg = gele && GEL.includes(m) ? mn[1].length : -1; if (GEL.includes(m)) { const l = mn[1].length, f0 = mn[2]; mn = [gele ? "BOUNCED ▾" : mn[0], [...mn[1], gele ? "Back live" : "Bounce its loop (less CPU)"], (i) => (i == l ? geler(!gele) : f0 && f0(i)), mn[3]]; }
if (copieVers && COPIE_.includes(m)) { const l = mn[1].length, f0 = mn[2]; mn = [mn[0], [...mn[1], "Copy it into another machine..."], (i) => (i == l ? copieVers(X, 10) : f0 && f0(i)), mn[3]]; } // pont.js knows the machines
o += bouton(X, 10, 112, 32, mn[0], gele, MENU(X, 10, GEL.includes(m) || HASARD_.includes(m) || COPIE_.includes(m) ? 214 : 170, mn[1], mn[2], qg), { h: mn[3] + (GEL.includes(m) ? ". Bounce: it plays back the recording of its loop and the processor is free; touch a knob to bring it back live" : "") }) + (sansGen ? "" : bouton(X + 124, 10, 58, 32, "GEN", 0, () => genere("GEN"), { h: m == "ecorce" ? "New master processing" : m == "orage" ? "A new transition" : m == "luciole" ? "A new picture" : "A new pattern" }) + bouton(X + 184, 10, 26, 32, "▾", 0, () => vaGen(), { h: "The settings of GEN" }) + bouton(X + 218, 10, 84, 32, "MUTATE", 0, () => genere("MUTATE"), { h: "The same pattern, slightly changed" }) + bouton(X + 304, 10, 26, 32, "▾", 0, MENU(X + 250, 10, 190, ["Back to the anchor", "What it changes...", ...(comme("racine") ? ["New dice for the next one"] : [])], (i) => (i == 2 ? genere("DICE") : i ? vaGen() : ancre())), { h: "The anchor: the pattern as it was before the first MUTATE" })) + bouton(X + 342, 10, 54, 32, "UNDO") + bouton(X + 400, 10, 54, 32, "REDO", 0, null, { dim: 1 }) + bouton(X + 550, 10, 50, 32, "MIDI", midiLa(), ouvreMidi, { s: 13, h: "Link a button of your controller: click a knob here, then move the controller" }) + bouton(X + 462, 10, 84, 32, "LINKS  " + (M().nbLiens ? M().nbLiens() : liensDe().length), M().lesLiens ? e().vue == "MAP" : bulle && (bulle.q == "liens" || bulle.q == "mv"), () => ouvreLiens(), { h: M().lesLiens ? "The sixteen curves, and all they move in every machine" : "What moves on its own in this machine: its sources, the curves of SÈVE, and every setting they move" });
const rq = G_.qui && S[m + "." + G_.qui[3]], sw = rq || S[m + ".SuWho"], quiO = G_.qui ? G_.qui[1] : ["Nobody", "CHANT", "CHORDS", "The keys (MIDI)"], qui = G_.qui ? (sw && (rq || sw.bouge) ? quiO[sw.v] : G_.qui[0]) : sw && sw.v ? (sw.v == 3 ? "The keys play this machine" : quiO[sw.v] + " plays this machine") : "Nobody else plays it"; return o + (G_.qui === null ? "" : liste(W - 414, 10, 230, 32, qui, MENU(W - 414, 10, 230, quiO, sw && ((i) => { sw.v = i; sw.bouge = 1; }), sw ? sw.v : Math.max(0, quiO.indexOf(qui))), { h: G_.qui ? G_.qui[2] : "Who plays this machine" })) + (G_.sons === null ? "" : bouton(W - 176, 10, 160, 32, G_.sons ? G_.sons[0] : m == "foret" ? "KITS ▾" : "SOUNDS ▾", 0, MENU(W - 196, 10, 180, G_.sons ? G_.sons[1] : ["Browse", "Keep this one", "Mine", "Start again"], G_.sons && G_.sons[2]), { menu: G_.again ? (pt) => {
  initTrack(pt, ligneOuverte(), true);
} : null, h: (G_.sons && G_.sons[3] ? G_.sons[3] : "Choose, keep, find a sound") + (G_.again ? ". Right click: Initialize" : "") }));
}
function barreSeq(r) {
if (M().barre) return M().barre(r);
const { x, y } = r, vs = M().vues, lv = 84; let o = bouton(x, y, 72, 28, muet[m] ? "SEQ OFF" : "SEQ ON", !muet[m], () => { muet[m] = !muet[m]; }, { s: 13, h: "The sequence plays, or not" }) + liste(x + 78, y, 90, 28, TON.nom, () => sylve.key(), { s: 13, h: "The scale of every machine" });
const xv = x + 182; vs.forEach((t, i) => (o += bouton(xv + i * lv, y, lv - 4, 28, t, e().vue == t, () => { e().vue = t; choisi = null; bulle = null; if (M().vaVue) M().vaVue(t); else if (t != "DUO") if (!comme("foret")) e().ed = 0; }, { s: 13, h: (M().ditVues || {})[t] || { STEPS: "One step, one square", LINE: comme("canopee") ? "The chords and their notes, at their pitch" : "The notes at their pitch", DUO: "Two sequences one over the other, each with its own sound", CHORDS: "The chords, one per step", MELODY: "The melody alone", TRACKS: "The eight tracks" }[t] })));
let xb = xv + vs.length * lv + 12; if (comme("foret") && e().vue == "TRACKS") { o += liste(xb, y, 118, 28, paramF, MENU(xb, y, 120, MODF, (i) => (paramF = MODF[i]), MODF.indexOf(paramF)), { s: 12.5, h: "What dragging a hit up or down changes" }); xb += 130; }
const L0 = ligneOuverte(), n = longDe(L0), pi = M().piste ? M().piste() : comme("foret") ? PISTES[e().ed] : null, qui = pi ? pi[0] : e().vue == "DUO" ? (comme("racine") ? "LINE " + "AB"[e().ed ? 1 : 0] : L0 == ACC ? "CHORDS" : "MELODY") : "", CHOIX = [8, 12, 16, 24, 32, 48, 64, 96, 128], met = (v) => { poseLong(L0, v); if (debut() >= longDe(L0) && !comme("foret")) e().de = 0; };
xb += 14; const lq = qui ? qui.length * 7.6 + 8 : 0; if (qui) o += T(xb, y + 19, qui, 13.5, pi ? pi[4] : K.txt); xb += lq; o += T(xb, y + 19, "LENGTH", 13, INK); xb += 56;
const h_ = "Length" + (qui ? " of " + qui : "") + ": ", saut = (z) => (ev) => met(n + z * (ev && ev.shiftKey ? 16 : 1));
o += bouton(xb, y, 28, 28, "−", 0, saut(-1), { s: 17, h: h_ + "one step less (Shift: 16)" }) + zone({ h: h_ + "click for the list; drag or wheel: one step at a time. Alt + click on a step: it ends here.", v0: () => n, tire: (dy, dx, d) => met(d.v0 + Math.round(dy / 4)), fin: ((X) => (b) => { if (!b) menu = { x: X, y, w: 166, o: CHOIX.map((q) => q + " steps" + barres(q)), i: CHOIX.indexOf(n), f: (z) => met(CHOIX[z]) }; })(xb + 32), roule: (u) => met(n + u) }, R(xb + 32, y, 166, 28, 8, K.noir) + T(xb + 43, y + 19, n + " steps" + barres(n), 13.5, K.txt) + T(xb + 185, y + 19, "▾", 12, DIM, "middle"), "n") + bouton(xb + 202, y, 28, 28, "+", 0, saut(1), { s: 17, h: h_ + "one step more (Shift: 16)" }); xb += 244;
if (pi && comme("foret")) { const us = usuelle(); o += T(xb + 6, y + 19, "ALL TRACKS", 13, INK) + liste(xb + 84, y, 166, 28, us + " steps" + barres(us), MENU(xb + 84, y, 166, CHOIX.map((q) => q + " steps" + barres(q)), (z) => { LG.foret = CHOIX[z]; if (debut() >= CHOIX[z]) e().de = 0; }, CHOIX.indexOf(us)), { s: 13.5, h: "The same length for the eight tracks at once" }); }
return o + (M().barrePlus ? M().barrePlus(xb + (pi && comme("foret") ? 264 : 0), y) : "");
}
function barreDefil(r) {
const { y, h } = r, gx = r.x + (M().gauche ? M().gauche() : e().vue == "TRACKS" ? 262 : GO), wt = r.x + r.w - gx, pp = wt / NP, L_ = cycle(), LT = SEQ.T.map(longDe), P0 = ligneOuverte(), de = debut(), n = nVus(), X = (i) => gx + i * pp, met = (v) => { e().suit = false; e().de = lim(Math.round(v / unite()) * unite(), 0, NP - n); }, xc = X(de), wc = n * pp;
let g = R(gx, y, wt, h, 6, K.noir) + (L_ < NP ? R(X(L_), y, wt - L_ * pp, h, 6, K.c1, 'opacity=".7"') : "");
for (let j = 0; j < L_; j++) { if (M().miniature) g += M().miniature(j, X, pp, y, h); else if (comme("foret")) SEQ.T.forEach((P, t) => { if (P[j].on && j < LT[t]) g += R(X(j) + 1, y + 2 + t * 2, pp - 3, 1.5, 0.7, PISTES[t][4]); }); else if (j >= longDe(P0)) break; else if (P0 == ACC) { const a = ACC[j]; if (a) a.n.forEach((s) => (g += R(X(j) + 1, y + h - 3 - s * 0.45, a.l * pp - 3, 1.5, 0.7, K.haut))); } else if (P0[j].on) g += R(X(j) + 1, y + h - 7 - lim(P0[j].s, -4, 16) * 0.5, pp - 3, 2.6, 1.3, K.haut); }
for (let b = 1; b < 8; b++) g += L(`M${f1(X(b * 16))} ${y + 3}V${y + h - 3}`, K.fil, 1, 0.5);
if (joue >= 0) g += R(X(joue % L_), y, Math.max(2.5, pp - 2), h, 1, "#FFF1DC");
const t = `${de + 1} – ${de + n}`, cx = xc + wc / 2, prise_ = [-46, -41, 41, 46].map((d) => L(`M${f1(cx + d)} ${y + 6}V${y + h - 6}`, K.enc, 1.6, 0.7)).join("");
return zone({ h: "Scroll bar: drag it, or click elsewhere on it, to see the other steps (128 at most).", roule: (s) => defile(-s), v0: (q) => { if (q.x < xc || q.x > xc + wc) met((q.x - gx) / pp - n / 2); return debut(); }, tire: (dy, dx, q) => met(q.v0 + dx / pp) }, g + R(xc, y - 1, wc, h + 2, 7, "url(#tchOn)", 'opacity=".93"') + prise_ + T(cx, y + h / 2 + 5, t, 13.5, K.enc, "middle") + R(gx, y - 3, wt, h + 6, 0, "transparent"), "ew");
}
/// The last line of the page the hand can see: a menu, a window stop above it (pont.js: the height of the window).
let basVu = () => (tiroir ? 746 : 934);
/// What the sounds of this machine are called now: the family or the engine each one has (POLLEN: its sound, both are grains).
const nomsSons = () => M().son.map((t, i) => { const q = m + (i ? i + 1 : "") + ".", a = S[q + "Family"] || S[q + (m == "pollen" ? "Sound" : "Engine")]; return a && a.o && a.o[a.v] != null ? String(a.o[a.v]).toUpperCase().slice(0, 14) : t; });
/// The menu under the name of a sound: another source for it, and what the machine does with its two sounds.
const menuSon = (i, x, y) => { const AB = comme("racine"), k = m + (i ? i + 1 : "") + "." + (AB ? "Family" : m == "pollen" ? "Sound" : "Engine"), vers_ = AB ? "AB"[1 - i] : 2 - i; return MENU(x, y, 230, [AB ? "Another family..." : m == "pollen" ? "Another sound..." : "Another engine...", "Browse the sounds", "Copy it to sound " + vers_, "Exchange the two sounds", AB ? "Start this sound again" : "Start again"], (j) => { e().ed = i; suitElement(); if (!j) ouvreMenu(k, x, y, 150)(); else if (j == 1) fait("SOUNDS/Browse"); else agit(m + "." + ["SuCopy", "SuSwap", "SuInit"][j - 2], x, y, 200); }); };
const SetH_ = { SuFind: "Search every sound by a word, hear it, put it on this track", SuFile: "A sound file from the disk on this track", SuKeepV: "Keep the sound of this track, to find it again" };
function teteSon(r) {
if (M().tete) return M().tete(r);
const { x, y, w } = r, duo = e().vue == "DUO"; let o = "", X = x;
if (comme("foret")) {
const t = e().ed, p = PISTES[t]; if (e().vue == "TRACKS") { o += C(X + 13, y + 16, 9, p[4]) + T(X + 32, y + 23, p[0], 20, INK, "start", 'letter-spacing="1.3"'); X += 190; } else { const l = 94; PISTES.forEach((q, i) => { o += zone({ clic: () => { e().ed = i; coup(i, { v: 100 }); }, h: q[0] + ": hear it, and open its sound" }, R(X, y, l, 32, 8, i == t ? K.sel : "url(#tch)", i == t ? `stroke="${q[4]}" stroke-width="1.6"` : "") + C(X + 13, y + 16, 5, q[4]) + T(X + 24, y + 21, q[0], 12.5, i == t ? INK : DIM)); X += l + 5; }); X += 14; }
const y2 = y, X1 = X, a = id("TLevel"), b = id("TPan"), q = laVoix(t); let fin = X1 + 296;
if (q) {
const choix = choixForet(q, t), i = choix.i, va = choix.va, nom = choix.nomIci;
fin += 60;
o += liste(X1, y2, 104, 32, q.fam, () => { menu = { x: X1, y: y2, w: 124, o: q.familles(), i: q.f, f: (z) => q.famille(z) }; }, { h: "What this track is: a kick, a snare, a hat... EMPTY: nothing" });
o += liste(X1 + 110, y2, 126, 32, nom.length > 10 ? nom.slice(0, 9) + "..." : nom, () => menuForet(q, choixForet(q, t), X1 + 110, y2), { h: nom + " - " + choix.total + " sounds in this family" });
if (choix.titre) o += R(X1 + 240, y2 + 5, 56, 22, 5, K.sel) + T(X1 + 268, y2 + 20, choix.titre, 11, K.txt, "middle");
o += bouton(X1 + 300, y2 + 3, 24, 26, "‹", 0, () => va(i - 1), { s: 16, dim: i < 1, h: "The sound before, heard at once" }) + bouton(X1 + 327, y2 + 3, 24, 26, "›", 0, () => va(i + 1), { s: 16, dim: i >= choix.total - 1, h: "The next sound, heard at once" });
} else o += T(X1, y2 + 21, p[2], 14, DIM);
let xb = fin + 324; for (const [k, l, n] of [["SuFind", 124, "FIND A SOUND"], ["SuFile", 132, "LOAD A SAMPLE"], ["SuKeepV", 88, "KEEP IT"]]) if (S[id(k)] && xb + l <= x + w) { const X_ = xb; o += bouton(X_, y2, l, 32, n, 0, () => agit(id(k), X_, y2, l), { s: 12.5, h: SetH_[k] }); xb += l + 6; }
const xl = fin + 14, lc = 100; o += T(xl, y2 + 21, "LEVEL", 12.5, DIM) + curseur(xl + 48, y2 + 12, lc, S[a].v, (u) => (S[a].v = u), p[4]) + T(xl + lc + 68, y2 + 21, "PAN", 12.5, DIM) + curseur(xl + lc + 104, y2 + 12, 100, S[b].v, (u) => (S[b].v = Math.abs(u - 0.5) < 0.04 ? 0.5 : u), p[4], 1); return o;
}
nomsSons().forEach((t, i) => { const on = e().ed == i, muette = comme("canopee") && i && !duo && !V("Combine"), X_ = X, l = t.length * 12.6 + 4; o += bouton(X, y, 34, 32, comme("racine") ? "AB"[i] : i + 1, on, () => { e().ed = i; }, { h: "Set up this sound" }) + zone({ clic: menuSon(i, X_, y), h: "Another source for this sound, or copy it to the other one" }, R(X + 38, y, l + 20, 32, 6, "transparent") + T(X + 44, y + 23, t, 20, on ? INK : muette ? FAINT : DIM, "start", 'letter-spacing="1.3"') + T(X + 50 + l, y + 22, "▾", 12, DIM)); X += 78 + l; });
if (comme("racine") && !duo && S[m + ".AB"]) { const ab = S[m + ".AB"], xc = X + 14, lc = Math.min(230, 746 - xc - 30); o += T(xc - 12, y + 22, "A", 14, INK, "middle") + curseur(xc + 2, y + 13, lc, ab.v, (u) => (ab.v = u), K.acc) + T(xc + lc + 20, y + 22, "B", 14, DIM, "middle"); }
return o;
}
function sequence(r) { const v = e().vue; if (M().seq) { const o = M().seq(r, v); if (o != null) return o; } if (v == "DUO") return vueDuo(r); if (comme("foret")) return v == "TRACKS" ? vuePistes(r) : vueSteps(r, SEQ.T[e().ed], { tambour: 1, liste_: MODF, gr: "t" + e().ed }); if (comme("racine")) return v == "STEPS" ? vueSteps(r, SEQ.A) : vueLigne(r, SEQ.A); return v == "CHORDS" ? vuePasAccords(r) : v == "LINE" ? vueAccLigne(r) : vueSteps(r, SEQ.M); }
function machine() {
const p = plan(); if (joue >= 0) montrePas(joue % cycle());
let o = R(0, 0, W, HM, 0, "url(#fd)") + deco() + tete() + L(`M0 52H${W}`, K.acc, 1.6, 0.7) + barreSeq(p.barre) + sequence(p.seq) + (p.defil ? barreDefil(p.defil) : "") + teteSon(p.tete); if (p.jeu) o += (M().jeu || bandeJeu)(p.jeu.x, p.jeu.y, p.jeu.w); o += bandeHuit(p.huit) + panneauSon(p.son);
if (bulle) o += bulle.q == "liens" || bulle.q == "mv" ? fenLiens({ ...p.seq, h: Math.min(334, p.seq.h) }) : bulle.q == "midi" ? fenMidi(p.seq) : fenPas();
if (menu && menu.grille) o += menu.grille(); // a window of its own: the places of SEND
else if (menu) { const pq = menu.pales || (menu.pales = palit(menu.o)); const c = menu.o.length > 14 ? Math.ceil(menu.o.length / Math.min(13, Math.floor((basVu() - 24) / 30))) : 1, n = Math.ceil(menu.o.length / c), lc = Math.max(menu.w, 120), w = lc * c, h = n * 30 + 12, bout = basVu(), yy = menu.y + 34 + h > bout ? Math.max(8, menu.y - h - 4) : menu.y + 34, y1 = Math.max(4, Math.min(yy, bout - h)), x = lim(menu.x, 8, Math.max(8, W - w - 8));
o += `<g filter="url(#om)">` + zone({}, R(x, y1, w, h, 10, K.bulle, `stroke="${K.acc}" stroke-width="1.6"`), "") + "</g>" + menu.o.map((t, i) => { const X = x + Math.floor(i / n) * lc, Y = y1 + 6 + (i % n) * 30; return zone(pq[i] ? { clic: () => { menu.dit = i; }, garde: 1, h: pq[i] } : { clic: () => { const f = menu.f; menu = null; f(i); }, garde: 1 }, R(X + 5, Y, lc - 10, 29, 6, i == menu.i || (pq[i] && i === menu.dit) ? K.sel : "transparent") + (i == menu.i ? R(X + 5, Y + 5, 3, 19, 1.5, K.txt) : "") + T(X + 16, Y + 20, pq[i] && i === menu.dit ? pq[i] : t, 14, pq[i] ? (i === menu.dit ? K.txt : FAINT) : i == menu.i ? K.txt : INK)); }).join(""); }
return o;
}
const b_ = (x, y, w, t, on, f, h) => zone({ clic: f, h }, R(x, y, w, 24, 6, on ? "#E89A3C" : "#2A211A") + T(x + w / 2, y + 17, t, 12.5, on ? "#1B0F08" : INK, "middle"));
function bas() {
const y = tiroir ? 846 : 1040; let o = R(236, y, 1684, 1080 - y, 0, "#17120E");
["MIXER", "NOTES", "SOUNDS", "XL AND MACROS", "MIDI", "RECORDING", "SETTINGS", "KEYBOARD"].forEach((t, i) => (o += b_(252 + i * 128, y + 8, 120, t, tiroir == t, () => { tiroir = tiroir == t ? null : t; }, "Click to open, click again to close: the machine takes the full height")));
if (tiroir == "MIXER") [["FORÊT", "#E89A3C", 0.8], ["RACINE", "#D0704A", 0.8], ["CANOPÉE", "#4FCBA0", 0.72], ["CHANT", "#E57AA5", 0.6], ...(NEUVES[m] && !["chant", "pushcore", "session", "sentier", "seve", "turing", "keys", "steps", "chance", "knobs"].includes(m) ? [[M().nom, M().teinte, 0.76]] : []), ["MASTER", "#EFE6D2", 0.92]].forEach(([t, c, v], i) => { const x = 252 + i * 104; o += R(x, y + 42, 96, 184, 8, "#211A14") + R(x + 8, y + 42, 80, 2, 1, c) + T(x + 48, y + 64, t, 13, INK, "middle") + R(x + 32, y + 76, 32, 140, 6, "#0B0907") + R(x + 32, y + 76 + 130 * (1 - v), 32, 9, 4, INK); });
else if (tiroir) o += T(252, y + 74, "Not in this demo", 14, DIM); return o;
}
let aide = "";
let porte = null; // ce qu'on emporte à la souris
const emporte = () => (porte ? `<g pointer-events="none">${R(porte.x + 10, porte.y - 14, Math.max(70, porte.nom.length * 8 + 24), 28, 8, K.sel, `stroke="${K.acc}" stroke-width="1.6"`)}${T(porte.x + 22, porte.y + 5, porte.nom, 13.5, INK)}</g>` : "");
function dessine() { Z = [];  svg.innerHTML = defs() + `<defs>${PISTES.map((p, t) => `<radialGradient id="t${t}" cx=".36" cy=".28" r=".85"><stop offset="0" stop-color="${mel(p[4], "#FFFFFF", 0.45)}"/><stop offset=".58" stop-color="${p[4]}"/><stop offset="1" stop-color="${mel(p[4], "#000000", 0.35)}"/></radialGradient>`).join("")}</defs>` + cadre() + `<clipPath id="cm"><rect width="1684" height="${tiroir ? 752 : 946}"/></clipPath><g id="mach" clip-path="url(#cm)" transform="translate(236 92)">${machine()}${emporte()}</g>` + bas(); $("#dit").textContent = aide || "Move the mouse over a button: this line says what it does."; }
const pose = () => { K = TH[m]; dessine(); };
const DECO = {}; // des racines sous RACINE, des feuilles sur CANOPÉE, à peine visibles
function deco() {
if (DECO[m]) return DECO[m]; let g = 7, o = ""; const h = () => (g = (g * 16807) % 2147483647) / 2147483647;
if (M().deco) return DECO[m] = M().deco(h); if (NEUVES[m]) return DECO[m] = "";
if (m == "racine") { const pousse = (x, y, a, l, e_) => { if (e_ < .7) return; const x2 = x + Math.cos(a) * l, y2 = y + Math.sin(a) * l, k = (h() - .5) * 46; o += L(`M${f1(x)} ${f1(y)}Q${f1((x + x2) / 2 + k)} ${f1((y + y2) / 2)} ${f1(x2)} ${f1(y2)}`, "#E8A878", f1(e_), .085); const n = h() < .55 ? 2 : 1; for (let i = 0; i < n; i++) pousse(x2, y2, a + (h() - .5) * .95, l * (.72 + h() * .3), e_ * .74); }; for (let i = 0; i < 9; i++) pousse(70 + i * 196 + h() * 60, 52, Math.PI / 2 + (h() - .5) * .5, 105, 8); }
else if (m == "foret") for (let i = 0; i < 15; i++) { const x = 60 + h() * (W - 120), y = 90 + h() * 820, n = 4 + Math.floor(h() * 6), p = 9 + h() * 11; for (let k = 1; k <= n; k++) o += `<ellipse cx="${f1(x + h() * 4)}" cy="${f1(y + h() * 4)}" rx="${f1(k * p)}" ry="${f1(k * p * (.9 + h() * .1))}" transform="rotate(${f1(h() * 40)} ${f1(x)} ${f1(y)})" fill="none" stroke="#FFCF8A" stroke-width="${f1(1 + h() * 1.4)}" opacity=".05" pointer-events="none"/>`; }
else for (let i = 0; i < 95; i++) { const x = h() * W, y = 52 + h() ** 1.7 * 860, r = 12 + h() * 26, a = h() * 360; o += `<path d="M0 0C${f1(r * .55)} ${f1(-r * .6)} ${f1(r * 1.2)} ${f1(-r * .45)} ${f1(r * 1.7)} 0C${f1(r * 1.2)} ${f1(r * .45)} ${f1(r * .55)} ${f1(r * .6)} 0 0M${f1(r * .15)} 0H${f1(r * 1.5)}" transform="translate(${f1(x)} ${f1(y)}) rotate(${f1(a)})" fill="#7BF0C0" stroke="#7BF0C0" stroke-width=".8" fill-opacity=".5" opacity="${f1(5 + h() * 5) / 100}" pointer-events="none"/>`; }
return DECO[m] = o;
}
const local = (ev) => {
const g = $("#mach").getScreenCTM().inverse(),
p = new DOMPoint(ev.clientX, ev.clientY).matrixTransform(g);
return { x: p.x, y: p.y };
},
vise = (ev) => {
const c = ev.target.closest && ev.target.closest("[data-z]");
return c ? Z[+c.dataset.z] : null;
};
svg.addEventListener("pointerdown", (ev) => {
if (ev.button) return;
const g = vise(ev),
p = local(ev);
if (menu && !(g && g.garde)) {
menu = null;
return dessine();
}
if (ev.altKey && g && g.bout) {
g.bout(p); // comme dans Sylve : Alt + clic = le dernier pas
return dessine();
}
if (!g) {
if (saisie) finSaisie(true);
if (bulle && bulle.q != "liens" && bulle.q != "midi" && bulle.q != "mv") {
bulle = null;
dessine();
}
return;
}
if (saisie && !g.saisie) finSaisie(true);
if (g.tire || g.fin || g.glisse) {
prise = { g, x: p.x, y: p.y, bouge: 0, v0: g.v0 ? g.v0(p) : 0 };
choisitPas(g, p);
svg.setPointerCapture(ev.pointerId);
dessine();
} else if (g.clic) {
g.clic(ev);
dessine();
}
});
svg.addEventListener("pointermove", (ev) => {
if (!prise) {
const g = vise(ev),
t = (g && g.h) || "";
if (t != aide) {
aide = t;
$("#dit").textContent = t;
}
return;
}
const p = local(ev),
dx = p.x - prise.x;
let dy = prise.y - p.y;
if (prise.g.doux) { // the way done with Shift counts for an eighth, whenever it is pressed or let go
prise.fait = (prise.fait || 0) + ((prise.vu == null ? prise.y : prise.vu) - p.y) * (ev.shiftKey ? 0.125 : 1);
prise.vu = p.y;
dy = prise.fait;
}
if (Math.abs(dx) + Math.abs(dy) > 4) prise.bouge = 1;
if (prise.bouge && prise.g.glisse) {
porte = { ...prise.g.glisse, x: p.x, y: p.y }; // on emporte quelque chose : zone { glisse: { quoi, nom } }, déposé sur une zone { recoit(quoi) }
return dessine();
}
if (prise.bouge && prise.g.tire) {
prise.g.tire(dy, dx, prise, p);
dessine();
}
});
addEventListener("pointerup", (ev) => {
const d = prise;
prise = null;
if (!d) return;
if (porte) {
const q = document.elementsFromPoint(ev.clientX, ev.clientY).map((n) => n.closest && n.closest("[data-z]")).find((n) => n && Z[+n.dataset.z].recoit);
const { quoi } = porte;
porte = null;
if (q) Z[+q.dataset.z].recoit(quoi);
} else if (d.g.glisse && !d.bouge && d.g.clic) d.g.clic();
if (d.g.fin) d.g.fin(d.bouge, d);
dessine();
});
svg.addEventListener("contextmenu", (ev) => {
ev.preventDefault();
const g = vise(ev);
if (g && g.menu) {
menu = null;
g.menu(local(ev));
dessine();
}
});
svg.addEventListener("dblclick", (ev) => {
const g = vise(ev);
if (g && g.double) {
g.double(local(ev));
dessine();
}
});
let roule = 0, tourne = { k: "", v: 0, t: 0 }; // the knob under the wheel: quick notches start from the last one
svg.addEventListener("wheel", (ev) => {
ev.preventDefault();
const g = vise(ev);
if (!g || !g.roule || prise) return;
const d = ev.deltaY || ev.deltaX;
if (roule * d < 0) roule = 0;
roule += d * (ev.deltaMode ? 40 : 1);
if (Math.abs(roule) < 60) return;
g.roule(roule < 0 ? 1 : -1, ev.shiftKey);
roule = 0;
dessine();
}, { passive: false });
addEventListener("keydown", (ev) => {
if (ev.key == "PageDown" || ev.key == "PageUp") { ev.preventDefault(); const n = nVus() / (enRangs() ? 16 : 8); defile(ev.key == "PageDown" ? n : -n); dessine(); }
if (ev.key == "Escape") {
if (menu) menu = null;
else if (bulle) bulle = null;
else reglePas = false;
dessine();
}
if (ev.key == " ") {
ev.preventDefault();
lecture();
}
const n_ = /^Digit[1-8]$/.test(ev.code) ? +ev.code[5] : "ASDFGHJK".indexOf((ev.code || "").replace("Key", "")) + 1;
if (n_ > 0 && ev.code.length > 3 && !ev.repeat && !ev.ctrlKey) { if (M().touche && M().touche(n_ - 1)) ; else if (comme("foret")) { e().ed = n_ - 1; coup(n_ - 1, { v: 100 }); } else if (accordsLa()) { if (n_ < 8) joueAccord(n_ - 1); } else joueNote(n_ - 1 + GAM.length * octJ); dessine(); }
if ((ev.key == "Delete" || ev.key == "Backspace") && choisi != null) {
ACC[choisi] = null;
choisi = null;
dessine();
}
});
setInterval(() => {
if (!marche || document.hidden) return;
const t = ac.currentTime;
document.querySelectorAll(".vif").forEach((g) => {
const a = S[g.dataset.k],
[x, y, r] = g.dataset.c.split(",").map(Number);
let v = a.v;
a.mv.forEach(
(q, i) => (v += q.a * Math.sin(t * 2 * Math.PI * (0.25 + 0.17 * i))),
);
v = lim(v, 0, 1);
const w = ((-135 + 270 * v) * Math.PI) / 180;
g.innerHTML = C(
x + (r + 5) * Math.sin(w),
y - (r + 5) * Math.cos(w),
4.5,
"#FFFFFF",
'pointer-events="none"',
);
});
}, 50);
