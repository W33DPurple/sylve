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
const TE = ["#F07A6A", "#F0A84A", "#F0DC5A", "#8CD870", "#5CD6D2", "#7FA6FF", "#C890E8", "#F08CC0"], coupes = N8_.map(() => ({ mu: false, so: false }));
const li = () => SEQ.I, P = (i) => SEQ.I[i], long = (i) => Math.min(32, longDe(P(i))), ici = (i) => ouJoue(P(i));
const MO = ["NOTE", "VELOCITY", "CHANCE", "GATE"]; let quoi = "NOTE";
/// Beside no machine, nothing it writes is heard: said on the page, with what to do.
const sansHote = (q) => { const l = vraieListe("host"); return l.some((z) => z[1] && z[0] != "Nobody") ? "" : T(q.x + q.w - 2, q.y + 19, l.length > 1 ? "IT PLAYS NO MACHINE YET: CHOOSE ONE AT THE TOP RIGHT" : "IT PLAYS NO MACHINE YET: ADD ONE, THEN CHOOSE IT AT THE TOP RIGHT", 13, K.hi, "end"); };
NEUVES.steps = {
nom: "STEPS", teinte: "#F0DC5A", n: 8, son: N8_.map((i) => "LINE " + (i + 1)), vues: ["LINES", "STEPS", "NOTES"], ditVues: { LINES: "The eight lines at once", STEPS: "The open line, one step per square", NOTES: "The open line, its notes at their pitch" }, oct: 2, lo: 0, hi: 48, vaVue() {},
huit: ["Octave", "Transp~Transpose", "Swing", "Len~Length", "Energy", "PenV~New Velocity", "PenP~New Chance", "PenG~New Gate"],
aide: { LINE: "the open line", "NEW STEPS": "how the steps you add are made" },
gestes: { motif: ["LINE ▾", ["Copy", "Paste", "Double", "Turn it by one step", "Clear this line", "Clear all"], (i) => { const Q = P(e().ed), n = long(e().ed); if (i == 2) { for (let k = 0; k < n && k + n < 32; k++) Object.assign(Q[k + n], Q[k]); poseLong(Q, Math.min(32, n * 2)); } if (i == 3) { const z = { ...Q[n - 1] }; for (let k = n - 1; k > 0; k--) Object.assign(Q[k], Q[k - 1]); Object.assign(Q[0], z); } if (i == 4) Q.forEach((z) => Object.assign(z, vide())); if (i == 5) li().forEach((q) => q.forEach((z) => Object.assign(z, vide()))); }, "The open line: copy, double, turn, empty"], gen: ["LINE", "LINE"], qui: null, sons: null },
ong: {
LINE: { LINE: [["THIS LINE", "tour", ["Div~Speed=1/32|1/16|1/8|1/4", "Len~Length:.1181", "Swing:0"]], ["ITS NOTES", null, ["Octave:.5", "Transp~Transpose:.5"]], ["ALL THE LINES", null, ["Energy*:.5"]]] },
"NEW STEPS": { "NEW STEPS": [["A STEP YOU ADD HAS", null, ["PenV*~Velocity:.787", "PenP*~Chance:1", "PenG*~Gate:.5"]]] },
},
depart: { ...Object.fromEntries(N8_.map((i) => ["steps" + (i ? i + 1 : "") + ".Div", ["1/16", "1/16", "1/16", "1/8", "1/16", "1/4", "1/16", "1/16"][i]])), ...Object.fromEntries([16, 16, 12, 8, 7, 4, 16, 16].map((n, i) => ["steps" + (i ? i + 1 : "") + ".Len", (n - 1) / 127])) },
prepare() {
SEQ.I = [[[0, 0, 112], [3, 0, 80], [6, 3, 96], [8, 0, 104], [11, 7, 88], [14, 5, 100]], [[0, 0, 118], [4, 0, 110], [8, 0, 118], [12, 0, 110], [15, 0, 70, { p: 50 }]], [[0, 12, 90], [2, 15, 84], [5, 19, 100], [7, 17, 80], [9, 15, 92], [11, 24, 76, { p: 60 }]], [[0, 12, 80], [2, 15, 80], [4, 19, 80], [6, 17, 80]], [[0, 24, 88], [2, 31, 70], [3, 27, 96], [5, 24, 80]], [[0, 12, 84], [2, 8, 84]], [], []].map((l, i) => { const p = ecrits(l, 128); p.cle = "steps" + (i ? i + 1 : "") + ".Len"; return p; });
},
sansVerrou: 1, pasPlus: (n, i, x, y, w, h) => curseursPas(n, x, y, w, h, ["VELOCITY", "CHANCE", "LENGTH"], { LENGTH: "GATE" }), // STEPS n'a pas de son : un pas garde sa note, sa force, sa chance, sa durée
ecrits: ["PenV", "PenP", "PenG"], neuf: () => ({ v: Math.round(1 + S["steps.PenV"].v * 126), p: Math.round(S["steps.PenP"].v * 100), g: S["steps.PenG"].v }), // NEW STEPS, in every view
ligne: () => P(e().ed), lignes: li, voies: () => coupes, cycle: () => long(e().ed), piste: () => ["LINE " + (e().ed + 1), 0, 0, 0, TE[e().ed]], sansDefil: () => true, sansScene: 1, enRangs: () => e().vue == "STEPS",
valeur: (k, v) => ({ Octave: () => { const n = Math.round(v * 6 - 3); return (n > 0 ? "+" : "") + n; }, Transp: () => { const n = Math.round(v * 14 - 7); return (n > 0 ? "+" : "") + n + " notes"; }, Len: () => Math.min(32, 1 + Math.round(v * 127)) + " steps", PenV: () => Math.round(1 + v * 126) + "", PenG: () => Math.round(v * 100) + " %" }[k] || (() => null))(),
genere(t) { const Q = P(e().ed), n = long(e().ed), mu = t == "MUTATE", bat = e().ed == 1; for (let i = 0; i < n; i++) if (!mu || Math.random() < 0.3) Object.assign(Q[i], vide(), Math.random() < (i % 4 ? 0.4 : 0.8) ? { on: 1, s: bat ? 0 : deg([0, 0, 2, 4, 4, 6, 7, 9][Math.floor(Math.random() * 8)] + (e().ed > 1 ? 7 : 0)), v: 70 + Math.floor(Math.random() * 50) } : {}); },
pas(i, t) { li().forEach((Q, k) => { if (coupes[k].mu) return; const n = Q[ici(k)]; if (n && n.on) (k == 1 ? coup(0, n, t) : k < 1 ? coupBasse(n, t, 0.14, 0, "A") : notePoly(n.s, n.v * 0.7, t, 0.18, n)); }); return true; },
barre(q) { const i = e().ed; return barreI(q, [TON_, ...["LINES", "STEPS", "NOTES"].map((t) => bout_(70, t, e().vue == t, () => { e().vue = t; }, M().ditVues[t])), [10], mot_(62, "LINE " + (i + 1), TE[i], 13.5), long_(long(i), (n) => poseLong(P(i), lim(n, 1, 32)), [4, 5, 6, 8, 12, 16, 24, 32], "Length of line " + (i + 1)), list_(72, "Div", "Its speed"), [10], ...(e().vue == "LINES" ? [mot_(46, "DRAG"), [116, (x, y) => liste(x, y, 110, 28, quoi, MENU(x, y, 116, MO, (k) => { quoi = MO[k]; }, MO.indexOf(quoi)), { s: 13, h: "What dragging a step changes" })]] : [])]) + sansHote(q); },
tete(q) { const l = (736 - 7 * 4) / 8; return N8_.map((i) => { const X = q.x + i * (l + 4), on = e().ed == i, n = P(i).slice(0, long(i)).filter((z) => z.on).length; return zone({ clic: () => { e().ed = i; }, h: "Set up line " + (i + 1) }, R(X, q.y, l, 32, 8, on ? K.sel : "url(#tch)", on ? `stroke="${TE[i]}" stroke-width="1.6"` : "") + T(X + 9, q.y + 21, i + 1, 14, TE[i]) + T(X + 22, q.y + 21, coupes[i].mu ? "silent" : n ? n + (n > 1 ? " notes" : " note") : "empty", 11.8, n && !coupes[i].mu ? (on ? K.txt : INK) : FAINT)); }).join(""); },
seq(q, vue) {
for (const Q of li()) if (longDe(Q) > 32) poseLong(Q, 32);
if (vue == "STEPS") return vueSteps(q, P(e().ed), { de: 0, rangs: 2 }); if (vue == "NOTES") return vueLigne(q, P(e().ed), { de: 0, lo: 0, hi: 36 });
const { x, y, w, h } = q, xg = x + 132, pw = (w - 132) / 32, ph = (h - 18) / 8; let o = nums(xg, y + 12, pw, 0, 32, 32, -1);
li().forEach((Q, i) => {
const Y = y + 18 + i * ph, H = ph - 4, on = e().ed == i, n = long(i), J = ici(i), max = Math.max(12, ...Q.slice(0, 32).map((z) => (z.on ? z.s : 0)));
o += zone({ clic: () => { e().ed = i; }, h: "Open the line " + (i + 1) }, R(x, Y, 126, H, 8, on ? K.sel : K.c2, on ? `stroke="${TE[i]}" stroke-width="1.5"` : "") + T(x + 13, Y + H / 2 + 5, i + 1, 14, TE[i]) + T(x + 32, Y + H / 2 + 5, n + " st", 12.5, coupes[i].mu ? FAINT : INK)) + bouton(x + 90, Y + H / 2 - 11, 28, 22, "M", coupes[i].mu, () => { coupes[i].mu = !coupes[i].mu; }, { s: 12, h: "Mute this line" });
for (let k = 0; k < 32; k++) {
const z = Q[k], X = xg + k * pw, hors = k >= n, val = quoi == "NOTE" ? null : quoi == "VELOCITY" ? z.v / 127 : quoi == "CHANCE" ? z.p / 100 : z.g;
o += zone({ bout: () => poseLong(Q, k + 1), h: `Click: the last note you played; click again: erase. Drag: ${quoi.toLowerCase()}. Wheel: the note. Alt + click: it ends here.`, v0: () => { const neuf = !z.on; e().ed = i; if (neuf) Object.assign(z, vide(), M().neuf(), { on: 1, s: plume }); return { neuf, d: versDeg(z.s), v: z.v, p: z.p, g: z.g }; }, tire: (dy, dx, d) => { if (quoi == "NOTE") z.s = plume = deg(lim(d.v0.d + Math.round(dy / 11), 0, 28)); else if (quoi == "VELOCITY") z.v = lim(Math.round(d.v0.v + dy), 1, 127); else if (quoi == "CHANCE") z.p = lim(Math.round(d.v0.p + dy), 0, 100); else z.g = lim(d.v0.g + dy / 100, 0.05, 1); }, fin: (b, d) => { if (!b && !d.v0.neuf) z.on = 0; else if (!b) essaie(z, 2); }, roule: (s, maj) => rouleNote(z, s, maj, 2), lp: 1, menu: () => ouvrePas(z, k, X + pw / 2, Y, pw / 2) }, R(X + 1.5, Y, pw - 3, H, 6, k == J && !coupes[i].mu ? K.sel : k % 4 ? K.c2 : K.c1, hors ? 'opacity=".35"' : "") + (z.on ? R(X + 3, f1(quoi == "NOTE" ? Y + H - 9 - (z.s / max) * (H - 13) : Y + H - 3 - (H - 6) * val), f1((pw - 6) * (quoi == "GATE" ? 1 : 0.3 + 0.7 * z.g)), quoi == "NOTE" ? 6 : f1((H - 6) * val), 3, k == J ? "#FFF1DC" : TE[i], `opacity="${hors || coupes[i].mu ? 0.28 : 0.45 + (0.55 * z.p) / 100}"`) : ""), "p");
}
});
return o;
},
dessins: { tour(x, y, w, h) { const n = long(e().ed), r = Math.min(w, h) / 2 - 12, cx = x + w / 2, cy = y + h / 2, J = ici(e().ed); let o = C(cx, cy, r, "none", `stroke="${K.fil}" stroke-width="1.4"`); for (let k = 0; k < n; k++) { const a = (2 * Math.PI * k) / n - Math.PI / 2, z = P(e().ed)[k]; o += C(cx + r * Math.cos(a), cy + r * Math.sin(a), z.on ? 5 : 2.4, k == J ? "#FFF1DC" : z.on ? TE[e().ed] : K.fil); } return o + T(cx, cy + 5, n, 15, INK, "middle"); } },
remets() { quoi = "NOTE"; for (const c of coupes) c.mu = false; [16, 16, 12, 8, 7, 4, 16, 16].forEach((n, i) => poseLong(P(i), n)); },
essai({ dit, clic, tire, droit, molette, sur }) {
M().remets(); dessine(); const q = plan().seq, pw = (q.w - 132) / 32, ph = (q.h - 18) / 8, ca = (i, k) => [q.x + 132 + (k + 0.5) * pw, q.y + 18 + (i + 0.45) * ph]; clic(...ca(6, 2)); dit("clic = un pas, et sa ligne s'ouvre", P(6)[2].on == 1 && e().ed == 6); clic(...ca(6, 2)); dit("second clic = effacé", !P(6)[2].on);
{ const [x, y] = ca(0, 0), s = P(0)[0].s; tire(x, y, x, y - 34); dit("tirer = sa note", P(0)[0].s > s); molette(x, y, -1); dit("la molette aussi", P(0)[0].s > s); } sur("+"); dit("LENGTH de la ligne ouverte", long(0) == 17); e().ed = 4; dessine(); for (let i = 0; i < 3; i++) sur("−"); dit("4 pas", long(4) == 4);
e().vue = "NOTES"; dessine(); dit("la ligne à sa hauteur", plan().defil == null); e().vue = "LINES";
},
cas: { joue() { joue = 13; e().ed = 2; }, notes() { e().vue = "NOTES"; e().ed = 2; joue = 5; }, pas() { e().vue = "STEPS"; e().ed = 0; joue = 6; } },
};
}
