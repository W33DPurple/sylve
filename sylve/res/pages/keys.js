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
const RO_ = [[0, 0], [0, 2], [0, 4]]; let tenues = {}, dernier = null;
const o_ = () => ({ rangs: 1 + Math.round(S["keys.Rows"].v * 7), tr: Math.round(S["keys.Transp"].v * 14 - 7), oct: 3 + Math.round(S["keys.Octave"].v * 6 - 3) }), cle = (r, c) => r * 8 + c;
let clicA = -1e9; // the pads are the machine's: a click presses one, what is held is read from it
const joueC = (r, c, d) => { const l = V("Latch"), k = cle(r, c); sylve.act("pad", "", k); clicA = sylve.now(); if (l && tenues[k]) { delete tenues[k]; return; } if (!l || V("Mono")) tenues = {}; tenues[k] = { d, f: 0.75 }; dernier = k; plume = deg(d); };
const lisTenues = () => { if (sylve.now() - clicA < 60) return; const t = String(sylve.act("held", "", 0)); if (t[0] != "1") return; const o = o_(), n = {}; if (t.length > 1) for (const z of t.slice(1).split(",")) { const k = +z; n[k] = { d: degres(Math.floor(k / 8), k % 8, o), f: tenues[k] ? tenues[k].f : 0.6 }; } tenues = n; };
const notes_ = () => [...new Set(Object.values(tenues).flatMap((t) => (V("Chord") ? [t.d, t.d + 2, t.d + 4] : [t.d])))].sort((a, b) => a - b), ordre = (i, k) => { const a = V("Arp"); return a == 1 ? i % k : a == 2 ? k - 1 - (i % k) : a == 3 ? (k < 2 ? 0 : k - 1 - Math.abs((i % (2 * k - 2)) - (k - 1))) : Math.floor(tirage(i, 5) * k); }, pasA = () => [4, 6, 8, 12, 16, 24, 32, 48][V("Repeat")];
/// Beside no machine, nothing it writes is heard: said on the page, with what to do.
const sansHote = (q) => { const l = vraieListe("host"); const a = l.filter((z) => z[1] && z[0] != "Nobody")[0]; return a ? (a[2] ? T(q.x + q.w - 2, q.y + 19, a[2], 13, K.hi, "end") : "") : T(q.x + q.w - 2, q.y + 19, l.length > 1 ? "IT PLAYS NO MACHINE YET: CHOOSE ONE AT THE TOP RIGHT" : "IT PLAYS NO MACHINE YET: ADD ONE, THEN CHOOSE IT AT THE TOP RIGHT", 13, K.hi, "end"); };
NEUVES.keys = {
nom: "KEYS", teinte: "#5FD8D0", n: 1, son: ["KEYS"], vues: ["KEYS"], sansJeu: 1, sansScene: 1, huit: ["Octave", "Rows", "Transp~Transpose", "Glide", "VelCurve~Velocity", "Press~Pressure", "Energy", "Gate"],
aide: { KEYS: "where the notes are, and how they answer your fingers", PLAY: "what plays on its own while you hold notes" },
gestes: { motif: ["NOTES ▾", ["All notes off", "Hold these as a chord"], (i) => { if (!i) tenues = {}; else S["keys.Latch"].v = 1; }, "The held notes"], gen: null, qui: ["It plays CANOPÉE", ["It plays CANOPÉE", "It plays RACINE", "It plays BRUME", "It plays the machine you see"], "Which machine plays these notes"], sons: null },
ong: {
KEYS: { KEYS: [["WHERE THE NOTES ARE", null, ["Octave:.5", "Rows:.2857", "Transp~Transpose:.5"]], ["UNDER THE FINGERS", "touche", ["VelCurve~Velocity:.5", "Press~Pressure:1", "Glide:0", "Energy:.7"]], ["ONE OR MANY", null, ["Latch!0", "Mono~One Note!0", "Chord~A Chord On Each Key!0"]]] },
PLAY: { ARP: [["ARPEGGIO", "monte", ["Arp~Way=OFF|UP|DOWN|UP + DOWN|RANDOM", "Repeat~Speed=1/4|1/4T|1/8|1/8T|1/16|1/16T|1/32|1/32T", "Gate:1"]]] },
},
depart: { "keys.Repeat": "1/16" },
sansDefil: () => true, enRangs: () => false, ligne: () => SEQ.A,
valeur: (k, v) => ({ Octave: () => { const n = Math.round(v * 6 - 3); return (n > 0 ? "+" : "") + n; }, Rows: () => "+" + (1 + Math.round(v * 7)) + " notes", Transp: () => { const n = Math.round(v * 14 - 7); return (n > 0 ? "+" : "") + n + " notes"; }, Glide: () => Math.round(v * 500) + " ms", VelCurve: () => (v < 0.01 ? "fixed" : Math.round(v * 100) + " %") }[k] || (() => null))(),
joueNote: (d) => { const o = o_(); for (let r = 0; r < 8; r++) for (let c = 0; c < 8; c++) if (degres(r, c, o) == d) return joueC(r, c, d); },
barre: (q) => (lisTenues(), barreI(q, [[106, (x, y) => liste(x, y, 100, 28, TON.nom, () => sylve.key(), { s: 13, h: "The scale of every machine" })], ...[["Latch", "LATCH", 74, "Tap again to release. Held notes clear when you reopen the session."], ["Mono", "ONE NOTE", 88, "One note at a time, joined"], ["Chord", "CHORDS", 80, "Each key plays a three-note chord"]].map(([k, t, l, h]) => bout_(l, t, V(k), () => { S["keys." + k].v ^= 1; }, h)), [14], mot_(44, "ARP"), list_(108, "Arp", "The held notes, one after the other"), ...(V("Arp") ? [list_(80, "Repeat", "Its speed")] : []), [14], mot_(110, "EACH ROW GOES"), [110, (x, y) => { const a = S["keys.Rows"], n = 1 + Math.round(a.v * 7); return liste(x, y, 104, 28, "+" + n + " notes", MENU(x, y, 110, N8_.map((i) => "+" + (i + 1) + " notes"), (i) => { a.v = i / 7; }, n - 1), { s: 13, h: "How far each row goes up: +3 gives fourths, like the Push" }); }]]) + sansHote(q)),
tete(q) { const n = notes_(); return n.length ? T(q.x + 6, q.y + 22, "SOUNDS", 13.5, K.acc, "start", 'letter-spacing="1.6"') + T(q.x + 84, q.y + 22, n.map((d) => nom(deg(d), o_().oct)).join("   ") + (n.length > 2 ? "      " + nomAccord(n.map((d) => deg(d))) : ""), 16, INK) + bouton(q.x + q.w - 128, q.y, 128, 32, "ALL NOTES OFF", 0, () => { tenues = {}; sylve.act("off", "", 0); }, { s: 13, h: "Everything stops" }) : T(q.x + 6, q.y + 22, "Click a key, or play the keyboard: A S D F G H J K", 14, DIM); },
seq(q) {
const { x, y, w, h } = q, o = o_(), wg = 1120, n = notes_(), k = n.length, viv = V("Arp") && k && joue >= 0 ? n[ordre(Math.floor((joue * pasA()) / 16), k)] : null; let s = carre(x, y, wg, h, { ...o, force: (r, c) => (tenues[cle(r, c)] ? tenues[cle(r, c)].f * V("Press") + 0.15 : 0), vif: (r, c) => (viv != null ? degres(r, c, o) == viv : k && !V("Arp") && V("Chord") && n.includes(degres(r, c, o))), clic: joueC, h: (t) => t + ": click to play it" });
const X = x + wg + 14, W_ = w - wg - 14, bx = X + 56, bw = W_ - 72; s += R(X, y, W_, h, 13, K.c2) + titre_(X + 16, y + 25, V("Arp") ? "THE ARPEGGIO" : "WHAT IT PLAYS"); if (!k) return s + T(X + W_ / 2, y + h / 2, "nothing is held", 14, FAINT, "middle");
const lo = n[0] - 2, hi = Math.max(n[k - 1] + 2, lo + 8), Y = (d) => y + h - 26 - ((d - lo) / (hi - lo)) * (h - 76); n.forEach((d) => (s += T(bx - 10, Y(d) + 5, nom(deg(d), o.oct), 13.5, INK, "end") + L(`M${bx} ${f1(Y(d))}H${bx + bw}`, K.fil, 1, 0.4)));
if (V("Arp")) { const N = Math.min(16, pasA()), p = bw / N, vu_ = joue >= 0 ? Math.floor((joue * pasA()) / 16) % N : -1; for (let i = 0; i < N; i++) { const d = n[ordre(i, k)]; s += R(f1(bx + i * p + 1), f1(Y(d) - 6), f1(Math.max(4, p * (0.1 + 0.88 * V("Gate")))), 12, 6, i == vu_ ? "#FFF1DC" : "url(#disq)"); } }
else n.forEach((d) => (s += R(bx, f1(Y(d) - 8), bw * 0.86, 16, 8, "url(#disq)") + C(bx + bw * 0.86, Y(d), 6 + 9 * V("Press"), "none", `stroke="${K.haut}" stroke-width="2"`)));
return s;
},
dessins: {
touche(x, y, w, h) { const c = V("VelCurve"), f = (u) => (c < 0.01 ? 0.8 : Math.pow(u, Math.pow(4, 1 - 2 * c))); return L(trace(60, (u) => x + 10 + (w - 20) * u, (u) => y + h - 10 - f(u) * (h - 24)), K.cerne, 2.8) + T(x + 12, y + 17, "soft", 11, DIM) + T(x + w - 12, y + h - 12, "hard", 11, DIM, "end"); },
monte(x, y, w, h) { const n = notes_().length ? notes_() : [0, 2, 4, 7], k = n.length, N = Math.min(16, pasA()), hi = n[k - 1] - n[0] || 1; return Array.from({ length: N }, (_, i) => { const d = V("Arp") ? n[ordre(i, k)] : null; return d == null ? "" : R(x + 10 + (i * (w - 20)) / N, y + h - 18 - ((d - n[0]) / hi) * (h - 34), ((w - 20) / N) * (0.1 + 0.86 * V("Gate")), 7, 3.5, K.cerne); }).join("") || T(x + w / 2, y + h / 2 + 5, "off", 14, FAINT, "middle"); },
},
remets() { tenues = {}; dernier = null; },
essai({ dit, clic, sur, ou, touche, sons }) {
const q = plan().seq, ca = (r, c) => [q.x + (c + 0.5) * 140, q.y + (7 - r + 0.5) * (q.h / 8)], n = sons(); clic(...ca(1, 2)); dit("une touche joue sa note", sons() > n && Object.keys(tenues).length == 1); clic(...ca(1, 4)); dit("la suivante remplace", Object.keys(tenues).length == 1);
sur("LATCH"); clic(...ca(2, 1)); clic(...ca(2, 3)); dit("LATCH les garde", Object.keys(tenues).length == 3); clic(...ca(2, 3)); dit("encore dessus = elle s'arrête", Object.keys(tenues).length == 2); sur("ALL NOTES OFF"); dit("tout s'arrête", !Object.keys(tenues).length);
sur("CHORDS"); clic(...ca(0, 0)); dit("un accord par touche", notes_().length == 3); touche("KeyF"); dit("les touches du clavier jouent", Object.keys(tenues).length >= 1);
},
cas: { accord() { S["keys.Latch"].v = 1; for (const [r, c] of [[1, 1], [2, 0], [2, 2], [3, 2]]) tenues[cle(r, c)] = { d: degres(r, c, o_()), f: 0.4 + 0.15 * r }; }, arp() { this.accord(); S["keys.Arp"].v = 3; vaA("PLAY"); joue = 6; } },
};
}
