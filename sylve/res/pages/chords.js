const LM = {};
const N8_ = [0, 1, 2, 3, 4, 5, 6, 7];
const barreI = (q, l) => { let X = q.x, o = ""; for (const [w, f] of l) { if (f) o += f(X, q.y); X += w; } return o; };
const TON_ = [184, (x, y) => bouton(x, y, 72, 28, muet[m] ? "SEQ OFF" : "SEQ ON", !muet[m], () => { muet[m] = !muet[m]; }, { s: 13, h: "The sequence of this machine plays, or not" }) + liste(x + 78, y, 90, 28, TON.nom, () => sylve.key(), { s: 13, h: "The scale of every machine" })];
const mot_ = (w, t, c = DIM, s = 13) => [w, (x, y) => T(x, y + 19, t, s, c)];
const bout_ = (w, t, on, f, h) => [w + 6, (x, y) => bouton(x, y, w, 28, t, on, f, { s: 13, h })];
const list_ = (w, k, h) => [w + 6, (x, y) => { const a = S[id(k)]; return liste(x, y, w, 28, a.o[a.v], MENU(x, y, Math.max(w, 110), a.o, (i) => { a.v = i; }, a.v), { s: 13, h }); }];
const long_ = (n, met, choix, h, dit = (v) => v + " steps") => [258, (x, y) => T(x, y + 19, "LENGTH", 13, INK) + bouton(x + 56, y, 28, 28, "−", 0, () => met(n - 1), { s: 17, h: h + ": one step less" }) + zone({ h: h + ": click for the list; drag or wheel: one step at a time.", v0: () => n, tire: (dy, dx, d) => met(d.v0 + Math.round(dy / 6)), fin: (b) => { if (!b) menu = { x: x + 88, y, w: 124, o: choix.map(dit), i: choix.indexOf(n), f: (i) => met(choix[i]) }; }, roule: (u) => met(n + u) }, R(x + 88, y, 118, 28, 8, K.noir) + T(x + 99, y + 19, dit(n), 13.5, K.txt) + T(x + 193, y + 19, "▾", 12, DIM, "middle"), "n") + bouton(x + 210, y, 28, 28, "+", 0, () => met(n + 1), { s: 17, h: h + ": one step more" })];
const degres = (r, c, o) => c + r * o.rangs + (o.tr || 0);
function carre(x, y, w, h, o) {
const pw = w / 8, ph = h / 8; let s = "";
for (let r = 0; r < 8; r++) for (let c = 0; c < 8; c++) {
const d = degres(r, c, o), X = x + c * pw, Y = y + (7 - r) * ph, f = o.force(r, c), jeu = o.vif && o.vif(r, c), rac = mod(d, GAM.length) == 0, st = deg(d), g = Math.max(2, ph * 0.05);
s += zone({ clic: () => o.clic(r, c, d), menu: o.menu && (() => o.menu(r, c, d, X, Y)), h: o.h(nom(st, o.oct)) }, (jeu ? R(X + g, Y + g, pw - 2 * g, ph - 2 * g, 8, K.hi, 'filter="url(#lu)" opacity=".7" pointer-events="none"') : "") + R(X + g, Y + g, pw - 2 * g, ph - 2 * g, 8, jeu || f ? "url(#disq)" : rac ? K.sel : "url(#tch)") + (f ? R(X + g, Y + g, pw - 2 * g, ph - 2 * g, 8, "none", `stroke="#FFF1DC" stroke-width="${f1(1 + 2.4 * f)}"`) : "") + T(X + pw / 2, Y + ph / 2 + 5, nom(st, o.oct), ph > 30 ? 14.5 : 12.5, jeu || f ? K.enc : rac ? K.txt : INK, "middle") + (o.sous ? T(X + pw - 10, Y + 14, o.sous(r, c, d), 10.5, DIM, "end") : ""), "p");
}
return s;
}
function memoires(x, y, w, h, cols, o) {
const n = 8 / cols, pw = w / cols, ph = h / n; let s = "";
N8_.forEach((i) => { const X = x + (i % cols) * pw, Y = y + Math.floor(i / cols) * ph, la = o.la() == i, p = o.plein(i); s += zone({ clic: () => o.prend(i), menu: () => { menu = { x: X + 20, y: Y + 10, w: 150, o: o.menu(i), i: -1, f: (k) => o.fait(i, k) }; }, h: p ? o.h(i) : o.vide || "Empty. Right click: keep here what plays." }, R(X + 3, Y + 3, pw - 6, ph - 6, 9, la ? K.sel : K.c2, la ? `stroke="${K.acc}" stroke-width="1.7"` : "") + (p ? o.image(i, X + 3, Y + 3, pw - 6, ph - 6, la) : T(X + pw / 2, Y + ph / 2 + 5, "empty", 12, FAINT, "middle")) + T(X + 13, Y + 19, i + 1, 12.5, la ? K.txt : p ? INK : FAINT)); });
return s;
}
const titre_ = (x, y, t) => T(x, y, t, 13.5, K.acc, "start", 'letter-spacing="1.8"');
const tirage = (a, b = 0, c = 0) => { const v = Math.sin(a * 12.9898 + b * 78.233 + c * 37.719) * 43758.5453; return v - Math.floor(v); };
const sensible = (k, x) => S[id(k)].v = x;
{
const PLAIN = ["Basic", "Wide", "Low", "High", "7th", "9th", "Sus", "Sparse"], JAZZ = ["7th", "9th", "6th", "min 6", "6/9", "13th", "V7", "Alt"], jazz = () => S["chords.Rows"].v > 0, GOUT = () => (jazz() ? JAZZ : PLAIN), DE = ["i", "ii°", "III", "iv", "v", "VI", "VII", "i +"], ac_ = (d, f) => { const a = [() => accord(d % 7, 0), () => accord(d % 7, 0, 0, 1), () => accord(d % 7, 0).map((s) => s - 12), () => accord(d % 7, 0).map((s) => s + 12), () => accord(d % 7, 1), () => accord(d % 7, 2), () => accord(d % 7, 3), () => [deg(d % 7), deg((d % 7) + 4)]][f](); return d == 7 ? a.map((s) => s + 12) : a; }, nomA_ = (d, f) => { if (d < 0) return "rest"; if (jazz()) return DE[d] + " " + JAZZ[f]; const a = ac_(d, f), n = nomAccord(a); return f == 7 || n.includes("+") ? a.map((s) => NOM[mod(s, 12)]).join(" ") : n; };
// the rows, what plays and what sounds are the machine's, read before a drawing; a gesture asks for the change. A chord: [degree, pad row, bars]
let suites = N8_.map(() => []), la = 0, sonne = [0, 5], notesJ = [], enreg = -1, joueR = -1, ou_ = -1;
const lit_ = () => {
const t = String(sylve.act("rows", "", 0)); if (t[0] != "1" || t.length < 9) return; const v = JSON.parse(t.slice(1));
suites = v.rows; enreg = v.rec; ou_ = v.pos; notesJ = v.on ? v.notes : []; if (v.d >= 0 && v.f >= 0) sonne = [v.d, v.f]; if (v.play != joueR) { joueR = v.play; if (joueR >= 0) la = joueR; }
}, demande = (w, n) => { sylve.act(w, "", n); }, pose = (r, i, [d, f]) => demande("put", r * 1024 + i * 64 + f * 8 + d), copie_ = (k, r) => demande(["copy", "paste", "clear"][k], r);
const joueA = (d, f) => { if (d < 0) return; sonne = [d, f]; demande("pad", f * 8 + d); }, cours = () => sonne, notes_ = () => (notesJ.length ? notesJ : ac_(...cours())), dure = (t) => (t == 1 ? "One bar" : t + " bars");
/// Beside no machine and without its own sound, nothing is heard: said on the page, with a click that ends it.
const sansHote = (q) => (V("Voice") || vraieListe("host").some((z) => z[1] && z[0] != "Nobody" && !z[2]) ? "" : T(q.x + q.w - 168, q.y + 19, vraieListe("host").filter((z) => z[1] && z[2]).map((z) => z[2])[0] || "CHOOSE A HOST AT THE TOP RIGHT, OR", 13, K.hi, "end") + bouton(q.x + q.w - 160, q.y, 160, 28, "USE ITS OWN SOUND", 0, () => { S["chords.Voice"].v = 1; vaA("SOUND"); }, { s: 13, h: "CHORDS plays its chords itself, with a simple sound of its own" }));
NEUVES.chords = {
ecrits: ["Dice", "Keep"], // geste
nom: "CHORDS", teinte: "#7FA6FF", n: 1, son: ["CHORDS"], vues: ["CHORDS"], sansJeu: 1, huit: ["Tension", "Spread", "Octave", "Strum", "Glide", "Vel~Velocity", "Gate", "Space"],
aide: { CHORD: "how the chord is laid out", PLAY: "how it is played", GEN: "the player that wanders through the chords", SOUND: "its own sound, if you want one" },
gestes: { motif: ["CHORDS ▾", ["Copy", "Paste", "Clear these chords", "Clear all eight"], null, "The open row of chords"], gen: ["GEN", "GEN"], qui: ["It plays CANOPÉE", ["CANOPÉE, all the notes", "CANOPÉE, the lowest note", "CANOPÉE, the highest note", "RACINE, the lowest note", "BRUME, all the notes", "Nobody"], "Which machine plays its chords, and which notes"], sons: null },
setup: { jeu: [["THE QUANTIZER", null, ["SuQuant*~Always Follows The Mood!0"]]] },
ong: {
CHORD: { CHORD: [["THE CHORD", "touches", ["Tension:0", "Spread:0", "Octave:.5"]], ["FROM ONE TO THE NEXT", null, ["Strum:0", "Glide:0"]], ["HOW THEY ARE PLAYED", null, ["Vel~Velocity:.5", "Gate:1"]]] },
PLAY: { ARP: [["THE PADS", null, ["Latch~The Chord Goes On!1", "Rows~The Eight Rows=PLAIN|JAZZ|JAZZ ROOTLESS|JAZZ DROP 2"]], ["ARPEGGIO", "monte", ["Arp~Way=OFF|UP|DOWN|UP + DOWN|RANDOM", "ArpRate~Speed=1/8|1/16|1/32"]], ["THE OTHER MELODIES", null, ["QMode~They Follow=THE CHORD|THE SCALE"]]] },
GEN: { GEN: [["IT WANDERS THROUGH YOUR CHORDS", "balade", ["GenOn~Wanders!0", "Drift:.35", "Density:1", "Range:.5"]], ["ITS CHOICES", null, ["Dice~Other Choices^", "Keep~Keep What It Played^"]]] },
SOUND: { SOUND: [["ITS OWN SOUND", null, ["Voice~Plays Too!0", "Bright:.5", "Length:.14"]], ["IN THE ROOM", null, ["Space:.2"]]] },
},
depart: { "chords.ArpRate": "1/16" },
sansDefil: () => true, enRangs: () => false, choisi: () => la, scene: () => la + 1, vaScene: (i) => { la = i - 1; }, pleine: (i) => suites[i - 1].length,
valeur: (k, v) => ({ Octave: () => { const n = Math.round(v * 4 - 2); return (n > 0 ? "+" : "") + n; }, Strum: () => Math.round(v * 250) + " ms", Glide: () => Math.round(v * 500) + " ms", Gate: () => (v > 0.995 ? "legato" : v >= 0.9 ? "full" : (0.05 * Math.pow(160, v / 0.9)).toFixed(2) + " s"), Vel: () => Math.round(v * 200) + " %", Length: () => (0.05 + 3.95 * v).toFixed(2) + " s", Tension: () => Math.round(3 * v) + "", Spread: () => Math.round(2 * v) + "" }[k] || (() => null))(),
visibles: (ks) => ks.filter((k) => !((k == "ArpRate" && !V("Arp")) || (/^(Bright|Length)$/.test(k) && !V("Voice")) || (/^(Drift|Density|Range|Dice|Keep)$/.test(k) && !V("GenOn")))),
barre: (q) => (lit_(), barreI(q, [TON_, bout_(66, "LATCH", V("Latch"), () => { S["chords.Latch"].v ^= 1; }, "The chord goes on when you let go"), [10], mot_(44, "ARP"), list_(108, "Arp", "The chord played note by note"), ...(V("Arp") ? [list_(70, "ArpRate", "Its speed")] : []), [14], bout_(82, "WANDERS", V("GenOn"), () => { S["chords.GenOn"].v ^= 1; if (V("GenOn")) vaA("GEN"); }, "Plays the row with variations, on its own"), bout_(132, enreg >= 0 ? "PLAY THE CHORDS…" : "RECORD CHORDS " + (la + 1), enreg >= 0, () => demande("record", la), "Then click chords, sixteen at most: a bar each, or in time while the clock runs. Again: done")]) + sansHote(q)),
tete(q) { const P = suites[la], k = joueR == la ? ou_ : -1; const ajoute = (x, w) => zone({ recoit: (z) => { if (z.d >= 0 && P.length < 16) pose(la, P.length, [z.d, z.f]); }, clic: () => pose(la, P.length, sonne), h: "Drop a chord here or click to add the last one played" }, R(x, q.y, w, 32, 8, K.noir) + T(x + 12, q.y + 21, P.length ? "+" : "CHORDS " + (la + 1) + "  ?  Drop chords here or press RECORD", 14, INK));
if (!P.length) return ajoute(q.x, q.w);
const l = Math.min(150, (q.w - (P.length < 16 ? 140 : 100)) / P.length); return T(q.x + 6, q.y + 22, "CHORDS " + (la + 1), 14, K.txt) + P.map(([d, f], i) => zone({ clic: () => joueA(d, f), menu: () => demande("cut", la * 16 + i), glisse: { quoi: { d, f }, nom: nomA_(d, f) }, recoit: (z) => z.d >= 0 && pose(la, i, [z.d, z.f]), h: dure(P[i][2]) + ". Click: hear it. Right click: take it away. Drop a chord on it to change it." }, R(q.x + 92 + i * l, q.y, l - 5, 32, 8, i == k ? "url(#tchOn)" : "url(#tch)") + T(q.x + 92 + i * l + l / 2 - 2, q.y + 21, nomA_(d, f), l < 80 ? 12.5 : 14.5, i == k ? K.enc : INK, "middle"))).join("") + (P.length < 16 ? ajoute(q.x + 92 + P.length * l, q.w - 92 - P.length * l) : ""); },
seq(q) {
const { x, y, w, h } = q, wl = 74, wg = 1010, pw = (wg - wl) / 8, ht = 20, ph = (h - ht) / 8, [cd, cf] = cours(); let o = "";
DE.forEach((t, d) => (o += T(x + wl + (d + 0.5) * pw, y + 14, t, 13.5, cd == d ? K.txt : DIM, "middle")));
GOUT().forEach((t, f) => { const Y = y + ht + (7 - f) * ph; o += T(x + wl - 12, Y + ph / 2 + 5, t, 13.5, cf == f ? K.txt : DIM, "end"); DE.forEach((_, d) => { const on = cd == d && cf == f, X = x + wl + d * pw, na = nomA_(d, f), ds = suites[la].some((z) => z[0] == d && z[1] == f); o += zone({ clic: () => joueA(d, f), glisse: { quoi: { d, f }, nom: na }, h: `${na}: click to hear it. Drag it onto the row below to put it there.` }, (on ? R(X + 2, Y + 2, pw - 4, ph - 4, 8, K.hi, 'filter="url(#lu)" opacity=".55" pointer-events="none"') : "") + R(X + 2, Y + 2, pw - 4, ph - 4, 8, on ? "url(#disq)" : d % 7 == 0 ? K.sel : "url(#tch)", ds && !on ? `stroke="${K.acc}" stroke-width="1.4"` : "") + T(X + pw / 2, Y + ph / 2 + 5, na, na.length * 8 > pw - 8 ? 12 : 15, on ? K.enc : INK, "middle"), "p"); }); });
const X2 = x + wg + 14, w2 = w - wg - 14, n = notes_(), hk = Math.min(118, h * 0.36), bl = [0, 2, 4, 5, 7, 9, 11], bw = (w2 - 28) / 28; o += R(X2, y, w2, hk, 12, "url(#tir)") + T(X2 + 14, y + 27, nomA_(cd, cf), 21, K.txt) + T(X2 + w2 - 14, y + 25, n.map((s) => nom(s, 4)).join("  "), 14, INK, "end");
for (const no of [0, 1]) for (let z = -12; z < 36; z++) { if (bl.includes(mod(z, 12)) == !!no) continue; const c = (Math.floor(z / 12) + 1) * 7 + bl.indexOf(mod(no ? z - 1 : z, 12)), on = n.includes(z), X = X2 + 14 + c * bw + (no ? bw * 0.66 : 0), H = hk - 50; o += no ? R(f1(X), y + 38, f1(bw * 0.66), f1(H * 0.6), 2.5, on ? K.hi : "#15110D", 'stroke="#000"') : R(f1(X + 0.5), y + 38, f1(bw - 1), H, 3, on ? K.hi : "#CFC6B2", `opacity="${on ? 1 : 0.8}"`); }
const y3 = y + hk + 10, p3 = (h - hk - 10) / 8; suites.forEach((P, i) => { const Y = y3 + i * p3, on = la == i; o += zone({ clic: () => { la = i; if (P.length) demande("play", i); }, recoit: (z) => { if (P.length < 16 && z.d >= 0) pose(i, P.length, [z.d, z.f]); }, menu: () => { menu = { x: X2 + 40, y: Y, w: 130, o: ["Copy", "Paste", "Clear"], i: -1, f: (k) => copie_(k, i) }; }, h: P.length ? "Play these chords; again: stop" : "Empty: click it then RECORD, or drag chords here" }, R(X2, Y, w2, p3 - 3, 7, on ? K.sel : K.c2, on ? `stroke="${K.acc}" stroke-width="1.4"` : "") + T(X2 + 12, Y + p3 / 2 + 3.5, i + 1, 13, on ? K.txt : P.length ? INK : FAINT) + T(X2 + 36, Y + p3 / 2 + 3.5, enreg == i ? "recording: play the chords" : P.length ? P.slice(0, 7).map((z) => nomA_(...z)).join("   ") + (P.length > 7 ? "  +" + (P.length - 7) : "") : "empty", 13.5, P.length ? (on ? INK : DIM) : FAINT)); });
return o;
},
dessins: {
touches(x, y, w, h) { const n = notes_(), te = notesJ.length ? 0 : Math.round(V("Tension") * 3), sp = notesJ.length ? 0 : V("Spread") * 2, L_ = n.map((s, i) => s + (i % 2 ? 12 * Math.round(sp) : 0)); if (te >= 1) L_.push(L_[0] + 14); if (te >= 2) L_.push(L_[0] + 17); return L_.map((s, i) => R(x + 16 + i * ((w - 32) / L_.length), y + h - 16 - ((s + 8) / 44) * (h - 30), (w - 32) / L_.length - 6, 8, 4, i < n.length ? K.cerne : K.fil)).join(""); },
monte(x, y, w, h) { const n = notes_(), a = V("Arp"), N = [4, 8, 16][V("ArpRate")]; if (!a) return n.map((s) => R(x + 14, y + h - 14 - ((s + 4) / 30) * (h - 28), w - 28, 6, 3, K.cerne)).join(""); const o_ = Array.from({ length: N }, (_, i) => { const k = n.length; return a == 1 ? i % k : a == 2 ? k - 1 - (i % k) : a == 3 ? Math.abs(((i + k - 1) % (2 * k - 2 || 1)) - (k - 1)) : Math.floor(tirage(i, 3) * k); }); return o_.map((j, i) => R(x + 10 + (i * (w - 20)) / N, y + h - 14 - ((n[j] + 4) / 30) * (h - 28), (w - 20) / N - 3, 6, 3, K.cerne)).join(""); },
balade(x, y, w, h) { const P = suites[la].length ? suites[la] : [[0, 0]], dr = V("GenOn") ? V("Drift") : 0, X = (i) => x + 18 + (i * (w - 36)) / 11, Y = (d) => y + h - 14 - (Math.max(0, d) / 7) * (h - 28); let a = "", b = "", o = ""; for (let i = 0; i < 12; i++) { const d = P[i % P.length][0], z = lim(d + (tirage(i, 9) < dr ? Math.round((tirage(i, 4) - 0.5) * 8 * V("Range") + 0.5) : 0), 0, 7); a += (i ? "L" : "M") + f1(X(i)) + " " + f1(Y(d)); b += (i ? "L" : "M") + f1(X(i)) + " " + f1(Y(z)); if (tirage(i, 7) <= V("Density")) o += C(X(i), Y(z), 5, z == d ? K.cerne : K.hi); } return L(a, K.fil, 1.5, 0.8) + L(b, K.cerne, 2) + o; },
},
geste(k) { // Dice, Keep: said on the button when the machine cannot
const r = String(sylve.act(k.endsWith("Keep") ? "keep" : "dice", "", la)); if (r.length > 1 && r[0] == "0") sylve.hint(r.slice(1));
},
remets() {},
essai({ dit, clic, tire, sur, sons }) {
const q = plan().seq, pw = (1010 - 74) / 8, ph = (q.h - 20) / 8, ca = (d, f) => [q.x + 74 + (d + 0.5) * pw, q.y + 20 + (7 - f + 0.5) * ph], n = sons(); clic(...ca(3, 0)); dit("un clic joue l'accord", sons() > n && sonne[0] == 3);
{ const t = plan().tete, l = suites[0].length; tire(...ca(5, 4), t.x + 92 + 4 * 150 + 16, t.y + 16); dit("tirer un accord sur la suite l'ajoute", suites[0].length == l + 1 && suites[0][l][0] == 5); }
la = 3; dessine(); sur("RECORD CHORDS 4"); clic(...ca(0, 0)); clic(...ca(5, 5)); sur("PLAY THE CHORDS…"); dit("enregistrer deux accords", suites[3].length == 2 && enreg == -1); vaA("GEN"); dessine(); dit("le joueur ne montre ses réglages qu'allumé", !visibles(["Drift"]).length); sur("WANDERS"); dit("puis les montre", visibles(["Drift"]).length == 1);
},
cas: { gen() { S["chords.GenOn"].v = 1; vaA("GEN"); joue = 37; }, arp() { S["chords.Arp"].v = 3; vaA("PLAY"); la = 2; } },
};
}
