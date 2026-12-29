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
// What the machine says (etat_): KN = the eight [machine, colour, its number, setting, what it says, 1 learned or 2 of the machine beside, bars, stopped, once, the 65 places of its movement or null],
// SN = the kept settings, MM = the machines there. In courbes_, VA = the eight values and how far each movement is. A gesture shows at once and asks the machine.
const DUREES = [1, 2, 4, 8, 16], CLE_ = (i, k) => "knobs" + (i ? i + 1 : "") + "." + k;
let KN = [], SN = [], MM = [], VA = null, la = -1, attend = -1, rec = 0, apprend = -1; const vaut = (i) => (VA ? VA[0][i] / 1e4 : 0), ici = (v, i, n = 0, plus = "") => demande(v, n, i + (plus ? " " + plus : "")), coul = (i) => (KN[i] && KN[i][5] ? KN[i][1] : K.fil);
const metMachine = (i, id, x, y) => { const l = JSON.parse(String(sylve.act("settings", id, 0)).slice(1) || "[]"), page = (d) => { const p = l.slice(d, d + 64), plus = l.length > d + 64; menu = { x, y, w: 150, o: [...p.map((z) => z[0]), ...(plus ? ["MORE…"] : [])], i: KN[i][2] == id ? p.findIndex((z) => z[0] == KN[i][3]) : -1, f: (k) => { if (k == p.length) return page(d + 64); const c = MM.find((z) => z[2] == id); KN[i] = [c ? c[0] : "", c ? c[1] : K.acc, id, p[k][0], "", 1, 0, 0, 0, null]; ici("aim", i, 0, id + " " + p[k][1]); } }; }; if (l.length) page(0); };
const metBarres = (i, n) => { if (KN[i][6]) KN[i][6] = n; ici("lasts", i, n); }, arrete = (i, v) => { KN[i][7] = v; ici("stop", i, v); }, oteMouv = (i) => { KN[i][6] = 0; KN[i][9] = null; demande("clear", i); };
function accorde() {
KN.forEach((z, i) => {
const k = "knobs.K" + (i + 1); if (VA) tiens(k, z[2] + z[3], VA[0][i], (v) => Math.round(v * 1e4), (x) => x / 1e4, (v) => { VA[0][i] = v; if (z[5]) ici("turn", i, v); });
const b = CLE_(i, "SuMovT"), f = CLE_(i, "Freeze"), n = z[6] && !DUREES.includes(z[6]) ? [...DUREES, z[6]] : DUREES; if (S[b]) { S[b].o = n.map((q) => q + (q > 1 ? " bars" : " bar")); tiens(b, n.length, Math.max(0, n.indexOf(z[6])), (v) => v, (v) => v, (v) => metBarres(i, n[v])); }
tiens(f, "", z[7], (v) => +v, (v) => v, (v) => arrete(i, v));
});
}
NEUVES.knobs = {
nom: "KNOBS", teinte: "#EBCB58", n: 8, son: N8_.map((i) => "KNOB " + (i + 1)), vues: ["KNOBS"], sansJeu: 1, huit: N8_.map((i) => `K${i + 1}`),
aide: { KNOB: "what the open knob turns, and its movement", KEPT: "the eight kept settings" },
gestes: { motif: ["KNOBS ▾", ["Forget them all", "Clear every movement", "Take the eight best of the next machine"], null, "The eight at once"], gen: null, qui: null, sons: null },
ong: {
KNOB: { "THIS KNOB": [["WHAT IT TURNS", null, ["Learn~Take The Next Knob I Touch^", "Forget~Forget It^"]], ["ITS MOVEMENT", null, ["SuMovT~It Lasts=1 bar|2 bars|4 bars|8 bars|16 bars", "Clear~Clear The Movement^", "Freeze~Stop The Movement!0"]]] },
KEPT: { SNAPSHOTS: [["KEEP THE EIGHT VALUES", null, ["Keep~Keep Them In The Next Free Place^"]], ["THE EIGHT", null, N8_.map((i) => `K${i + 1}*~Knob ${i + 1}:.4`)]] },
},
sansDefil: () => true, enRangs: () => false, ligne: () => SEQ.A, cycle: () => 256, scene: () => la + 1, vaScene: (i) => rappelle(i - 1), pleine: (i) => !!(SN[i - 1] || []).length,
etat_(j) { KN = j.k.map((z) => { const c = connue(z[0]); return [z[0] && c[0], c[1], z[1], z[2], z[3], z[4], z[5], z[6], z[7], z[8] ? z[8].match(/../g).map((q) => parseInt(q, 16) / 255) : null]; }); MM = j.m.map((z) => { const c = connue(z[0]); return [c[0], c[1], z[1]]; }); SN = j.snap; la = j.last; attend = j.wait; rec = j.rec; apprend = j.learn; },
courbes_: (j) => { if (!j) return 1; VA = j; },
barre: (q) => barreI(q, [bout_(160, rec == 2 ? "■ STOP" : rec ? "NEXT BAR…" : "● RECORD MOVES", rec, () => { rec = rec ? 0 : 1; demande("rec"); }, "From the next bar, each knob you turn writes its movement, which then goes round in a loop"), [12], mot_(470, apprend >= 0 ? "Now turn any knob, in any machine: knob " + (apprend + 1) + " takes it" : "Draw a movement in a column, or press RECORD MOVES and turn the knobs", apprend >= 0 ? K.txt : DIM)]),
tete(q) { accorde(); const p = q.w / 8; return N8_.map((i) => { const X = q.x + i * p, z = (SN[i] || []).length ? SN[i] : null, on = attend == i ? joue % 4 < 2 : la == i; return zone({ clic: () => (z ? rappelle(i) : gardeIci(i)), menu: () => { menu = { x: X, y: q.y - 90, w: 150, o: ["Keep here", "Clear"], i: -1, f: (k) => { if (!k) gardeIci(i); else if (z) { SN[i] = []; if (la == i) la = -1; demande("drop", i); } } }; }, h: z ? "Bring these eight values back at the next bar. Right click: keep the present ones there." : "Keep the eight values here" }, R(X + 2, q.y, p - 6, 32, 8, on ? K.sel : "url(#tch)", on ? `stroke="${K.acc}" stroke-width="1.6"` : "") + T(X + 14, q.y + 21, i + 1, 13.5, on ? K.txt : z ? INK : FAINT) + (z ? z.map((v, k) => R(X + 38 + k * 18, f1(q.y + 27 - v * 0.22), 12, f1(2 + v * 0.22), 2, on ? K.cerne : K.fil)).join("") : T(X + 38, q.y + 21, "keep here", 13, FAINT))); }).join(""); },
nomHuit: (k) => { const z = KN[+k.slice(1) - 1]; return z && z[5] ? z[3] : "–"; },
seq(q) {
if (!KN.length) return ""; accorde(); const { x, y, w, h } = q, p = (w - 20) / 8, hc = h - 78; let o = "";
N8_.forEach((i) => {
const X = x + 10 + i * p, k_ = KN[i], z = k_[5] ? k_ : null, on = e().ed == i, L_ = k_[6] && k_[9] ? k_[9] : null, c = coul(i), yc = y + 66, wc = p - 12, v = vaut(i), va = VA ? VA[1][i] : -1; o += zone({ clic: () => { e().ed = i; }, h: "Open this knob" }, R(X + 2, y, p - 4, h, 12, on ? K.c1 : K.c2, on ? `stroke="${c}" stroke-width="1.6"` : "") + R(X + 14, y + 3, p - 28, 3, 1.5, c));
if (apprend == i) o += R(X + 8, y + 12, p - 16, 46, 8, "#3A1512", 'stroke="#FF8A7A" stroke-width="1.6"') + T(X + p / 2, y + 40, "turn a knob…", 13.5, "#FFB4A8", "middle") + zone({ clic: () => { apprend = -1; demande("learn", i); }, h: "It waits for a knob: turn one, in any machine. Click: it no longer waits." }, R(X + 8, y + 12, p - 16, 46, 8, K.c1, 'opacity="0"'), "");
else o += liste(X + 8, y + 11, p - 16, 23, z ? z[0] : "choose…", () => { e().ed = i; menu = { x: X + 8, y: y + 8, w: 150, o: MM.length ? MM.map((q) => q[0]) : ["No other machine yet"], i: z ? MM.findIndex((q) => q[2] == z[2]) : -1, f: (k) => MM[k] && metMachine(i, MM[k][2], X + 8, y + 34) }; }, { s: 13, c: z ? c : DIM, h: z && z[5] == 2 ? "The machine beside it gives it this one. Click: another machine" : "Which machine" }) + (z ? liste(X + 8, y + 37, p - 16, 23, z[3], () => { e().ed = i; metMachine(i, z[2], X + 8, y + 34); }, { s: 13.5, c: INK, h: "Which setting" + (z[4] ? ". Now: " + z[4] : "") }) : bouton(X + 8, y + 37, p - 16, 23, "TURN TO LEARN", 0, () => { apprend = i; e().ed = i; demande("learn", i); }, { s: 11.5, h: "Then turn any knob, in any machine" }));
const U = (pt) => [lim((pt.x - X - 6) / wc, 0, 1), lim(1 - (pt.y - yc - 4) / (hc - 8), 0, 1)], met = (pt, d) => { if (rec == 2) return; const [u, w_] = U(pt), C_ = k_[9] || (k_[9] = Array(65).fill(v)), k = Math.round(u * 64), g = Math.max(0, Math.min(k, d.v0.k) - 1), f = Math.min(64, Math.max(k, d.v0.k) + 1); if (!k_[6]) k_[6] = 4; for (let j = Math.min(k, d.v0.k); j <= Math.max(k, d.v0.k); j++) C_[j] = d.v0.k == k ? w_ : d.v0.w + ((w_ - d.v0.w) * (j - d.v0.k)) / (k - d.v0.k); ici("draw", i, d.v0.n ? 0 : 1, g + " " + C_.slice(g, f + 1).map((q) => Math.round(q * 255).toString(16).padStart(2, "0")).join("")); d.v0 = { k, w: w_, n: 1 }; };
const d = L_ ? L_.map((a, k) => (k ? "L" : "M") + f1(X + 6 + (k / 64) * wc) + " " + f1(yc + hc - 4 - a * (hc - 8))).join("") : ""; o += zone(z ? { v0: (pt) => { e().ed = i; const [u, w_] = U(pt); return { k: Math.round(u * 64), w: w_ }; }, tire: (dy, dx, d_, pt) => met(pt, d_), menu: () => { if (!L_) { menu = { x: X + 20, y: yc, w: 210, o: ["No movement yet: draw one"], i: -1, f() {} }; return; } menu = { x: X + 20, y: yc, w: 170, o: ["1 bar", "2 bars", "4 bars", "8 bars", "16 bars", L_ && k_[7] ? "Let it move" : "Stop the movement", "Clear the movement"], i: L_ ? DUREES.indexOf(k_[6]) : -1, f: (k) => { if (!L_) return; if (k < 5) metBarres(i, DUREES[k]); else if (k == 5) arrete(i, k_[7] ? 0 : 1); else oteMouv(i); } }; }, h: "Draw its movement. Right click: its length, stop it, clear it." } : { clic: () => { e().ed = i; }, h: "Choose a setting first" }, R(X + 6, yc, wc, hc, 8, K.noir) + (L_ ? `<path d="${d}V${yc + hc - 2}H${X + 6}Z" fill="${c}" opacity="${k_[7] ? 0.07 : 0.2}" pointer-events="none"/>` + L(d, k_[7] ? K.fil : c, 2.6) : z ? L(`M${X + 8} ${f1(yc + hc - 4 - v * (hc - 8))}H${X + wc + 4}`, c, 2, 0.6) + T(X + p / 2, yc + hc - 14, "draw here", 12, FAINT, "middle") : T(X + p / 2, yc + hc / 2, "empty", 13, FAINT, "middle")) + (L_ ? T(X + 14, yc + 18, k_[6] + (k_[6] > 1 ? " bars" : " bar") + (k_[7] ? ", stopped" : k_[8] ? ", once" : ""), 12, DIM) + (joue >= 0 && va >= 0 ? L(`M${f1(X + 6 + (va / 1000) * wc)} ${yc + 3}V${yc + hc - 3}`, "#FFF1DC", 1.6) + C(f1(X + 6 + (va / 1000) * wc), f1(yc + hc - 4 - v * (hc - 8)), 5.5, "#FFF1DC") : "") : ""), "p");
});
return o;
},
remets() { KN = []; SN = []; MM = []; VA = null; la = attend = apprend = -1; rec = 0; },
};
function rappelle(i) { if (!(SN[i] || []).length) return; if (joue >= 0) attend = i; else la = i; demande("recall", i); }
function gardeIci(i) { SN[i] = N8_.map((k) => Math.round(vaut(k) * 100)); la = i; demande("keepat", i); }
}
