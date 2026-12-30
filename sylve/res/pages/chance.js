const LM = {"div": ["OFF", "1/32", "1/16T", "1/16", "1/8T", "1/8", "1/4", "1/2", "1 BAR"]};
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
const TE = ["#F07A6A", "#F0A84A", "#F0DC5A", "#8CD870", "#5CD6D2", "#7FA6FF", "#C890E8", "#F08CC0"], DU = [0, 0.5, 2 / 3, 1, 4 / 3, 2, 4, 8, 16], CLE = (i, k) => S["chance" + (i ? i + 1 : "") + "." + k];
// the last two bars, from the machine: what came in, what went through, gate by gate; `ici_` the 16th it is at, `vus` those heard
let graine = 1, ici_ = -1, vus = 0, nourri = 0, entre = [], sort = [];
const bit_ = (n, k) => Math.floor(n / 2 ** k) % 2 == 1;
const lit_ = () => { const t = String(sylve.act("bars", "", 0)); if (t[0] != "1" || t.length < 9) return; const v = t.slice(1).split(",").map(Number); ici_ = v[0]; vus = v[1]; nourri = v[2]; for (const i of N8_) { entre[i] = v[3 + 2 * i]; sort[i] = v[4 + 2 * i]; } };
const arrive = (i, k) => { if (bit_(nourri, i)) return bit_(entre[i], k % 32); const d = DU[CLE(i, "Div").v]; return d ? (d <= 1 ? true : Math.floor(k / d) != Math.floor((k - 1) / d) || k % 16 == 0) : false; };
NEUVES.chance = {
nom: "CHANCE", teinte: "#F0708E", n: 8, son: N8_.map((i) => "GATE " + (i + 1)), vues: ["GATES"], sansJeu: 1, sansScene: 1, huit: ["Prob~Chance", "Ratchet~Repeats", "Density", "Delay", "Gate", "Jitter", "DejaVu~Déjà Vu", "Loop"],
aide: { GATE: "the open gate", ALL: "the eight gates together" },
gestes: { motif: ["GATES ▾", ["All the same as this one", "All always", "Other dice", "Start again"], null, "The eight gates"], gen: null, qui: null, sons: null },
ong: {
GATE: { GATE: [["ITS OWN HITS", null, ["Div~Its Own Speed=" + LM.div.join("|")]], ["WHAT GETS THROUGH", "porte", ["Prob~Chance:1", "Ratchet~Repeats:0", "Mute!0"]]] },
ALL: { "ALL GATES": [["ALL TOGETHER", null, ["Density*:.6667", "Gate*:.3684"]], ["OUT OF TIME", "retard", ["Delay*:0", "Jitter*:0"]], ["THE SAME LUCK AGAIN", "deja", ["DejaVu*~Déjà Vu:0", "Loop*:.4667"]]] },
},
depart: { ...Object.fromEntries([1, 0.9, 0.7, 0.8, 0.55, 0.4, 0.25, 1].map((v, i) => ["chance" + (i ? i + 1 : "") + ".Prob", v])), ...Object.fromEntries(N8_.map((i) => ["chance" + (i ? i + 1 : "") + ".Div", ["1/16", "1/16", "1/16", "1/16", "1/16", "1/8", "1/16", "OFF"][i]])), "chance3.Ratchet": 1 / 3 },
sansDefil: () => true, enRangs: () => false, ligne: () => SEQ.A, cycle: () => 32,
valeur: (k, v) => ({ Ratchet: () => "x" + (1 + Math.round(v * 3)), Density: () => Math.round(v * 150) + " %", Delay: () => Math.round(v * 50) + " %", Jitter: () => Math.round(v * 50) + " %", Gate: () => Math.round(5 + v * 95) + " %", Loop: () => 1 + Math.round(v * 15) + " hits", Prob: () => (v > 0.995 ? "always" : v < 0.005 ? "never" : Math.round(v * 100) + " %") }[k] || (() => null))(),
visibles: (ks) => ks.filter((k) => !(k == "Div" && bit_(nourri, e().ed))),
barre: (q) => (lit_(), barreI(q, [mot_(72, "DENSITY", K.txt), [330, (x, y) => curseur(x, y + 10, 270, S["chance.Density"].v, (u) => { S["chance.Density"].v = Math.abs(u - 2 / 3) < 0.02 ? 2 / 3 : u; }, K.acc, 0, () => resetSetting("chance.Density")) + T(x + 284, y + 19, Math.round(S["chance.Density"].v * 150) + " %", 13.5, K.txt)], [24], mot_(196, "THE SAME LUCK COMES BACK"), [310, (x, y) => curseur(x, y + 10, 250, S["chance.DejaVu"].v, (u) => { S["chance.DejaVu"].v = u < 0.02 ? 0 : u > 0.98 ? 1 : u; }, K.acc) + T(x + 264, y + 19, S["chance.DejaVu"].v ? Math.round(S["chance.DejaVu"].v * 100) + " %" : "never", 13.5, K.txt)], mot_(76, "EVERY"), [120, (x, y) => { const a = S["chance.Loop"], n = 1 + Math.round(a.v * 15); return liste(x - 28, y, 104, 28, n + " hits", MENU(x - 28, y, 110, [1, 2, 3, 4, 5, 6, 8, 12, 16].map((v) => v + " hits"), (i) => { a.v = ([1, 2, 3, 4, 5, 6, 8, 12, 16][i] - 1) / 15; }, [1, 2, 3, 4, 5, 6, 8, 12, 16].indexOf(n)), { s: 13, h: "After how many hits the same draw comes back" }); }], bout_(96, "OTHER DICE", 0, () => { graine++; sylve.act("dice", "", 0); }, "Another draw")]) + zone({ h: "Its eight gates go to other machines by cables: menu of its name, the old panels, then F4. Alone, CHANCE is not heard." }, R(q.x + q.w - 214, q.y, 214, 28, 7, "transparent") + T(q.x + q.w - 2, q.y + 19, "GATES ONLY - PATCH A CABLE", 12.5, DIM, "end"))),
tete(q) { const l = (q.w - 7 * 5) / 8; return N8_.map((i) => { const X = q.x + i * (l + 5), on = e().ed == i, f = bit_(nourri, i); return zone({ clic: () => { e().ed = i; }, h: "Set up gate " + (i + 1) }, R(X, q.y, l, 32, 8, on ? K.sel : "url(#tch)", on ? `stroke="${TE[i]}" stroke-width="1.6"` : "") + C(X + 16, q.y + 16, 5, TE[i]) + T(X + 30, q.y + 21, i + 1, 14, INK) + T(X + 48, q.y + 21, f ? "from outside" : "its own " + CLE(i, "Div").o[CLE(i, "Div").v], 13, on ? K.txt : DIM)); }).join(""); },
seq(q) {
const { x, y, w, h } = q, ph = (h - 18) / 8, xa = x + 176, wa = 366, xc = xa + wa + 14, wc = 420, xr = xc + wc + 12, xs = xr + 116, ws = x + w - xs, J = ici_; let o = T(xa, y + 12, "WHAT COMES IN", 12, DIM, "start", 'letter-spacing="1.4"') + T(xc, y + 12, "ITS CHANCE", 12, DIM, "start", 'letter-spacing="1.4"') + T(xr, y + 12, "REPEATS", 12, DIM, "start", 'letter-spacing="1.4"') + T(xs, y + 12, "WHAT GETS THROUGH", 12, DIM, "start", 'letter-spacing="1.4"');
N8_.forEach((i) => {
const Y = y + 18 + i * ph, H = ph - 4, on = e().ed == i, mu = CLE(i, "Mute").v, p = CLE(i, "Prob"), ra = CLE(i, "Ratchet"), nr = 1 + Math.round(ra.v * 3), col = mu ? K.fil : TE[i], f = bit_(nourri, i), pw = wa / 32, ps = ws / 32;
o += zone({ clic: () => { e().ed = i; }, h: "Open this gate" }, R(x, Y, 170, H, 8, on ? K.sel : K.c2, on ? `stroke="${TE[i]}" stroke-width="1.5"` : "") + T(x + 13, Y + H / 2 + 5, i + 1, 14, TE[i]) + T(x + 30, Y + H / 2 + 5, f ? "from outside" : CLE(i, "Div").v ? "own " + CLE(i, "Div").o[CLE(i, "Div").v] : "off", 12.5, mu ? FAINT : INK)) + bouton(x + 134, Y + H / 2 - 11, 28, 22, "M", mu, () => { CLE(i, "Mute").v ^= 1; }, { s: 12, h: "Close this gate" });
o += R(xa, Y, wa, H, 7, K.noir); for (let k = 0; k < 32; k++) if (arrive(i, k)) o += R(f1(xa + k * pw + 2), Y + 6, f1(pw - 4), H - 12, 2.5, k == J ? "#FFF1DC" : col, 'opacity=".55"');
const wp = Math.max(16, wc * p.v), dens = lim(p.v * S["chance.Density"].v * 1.5, 0, 1); o += zone({ h: "Drag sideways: the chance that each hit goes through. Double click: always.", v0: (z) => { e().ed = i; p.v = lim((z.x - xc) / wc, 0, 1); return 0; }, tire: (dy, dx, d, z) => { const v = (z.x - xc) / wc; p.v = v < 0.02 ? 0 : v > 0.98 ? 1 : lim(v, 0, 1); }, roule: (s) => { p.v = lim(p.v + s * 0.05, 0, 1); }, ...initDial("chance" + (i ? i + 1 : "") + ".Prob") }, R(xc, Y, wc, H, 8, K.noir) + (p.v ? R(xc, Y, wp, H, 8, col, 'opacity=".34"') + R(xc, Y, Math.max(8, wc * dens), H, 8, col, 'opacity=".5"') + R(f1(xc + wp - 5), Y, 5, H, 2.5, "#FFF1DC") : "") + T(p.v < 0.86 ? xc + wp + 10 : xc + wp - 14, Y + H / 2 + 5, p.v > 0.995 ? "always" : p.v < 0.005 ? "never" : Math.round(p.v * 100) + " %", 14, p.v < 0.86 ? K.txt : INK, p.v < 0.86 ? "start" : "end"), "ew");
for (let k = 1; k < 5; k++) o += zone({ clic: () => { ra.v = (k - 1) / 3; e().ed = i; }, h: "Each hit that goes through repeats " + k + " times" }, R(xr + (k - 1) * 26, Y, 24, H, 6, k <= nr ? K.sel : K.c2) + C(xr + (k - 1) * 26 + 12, Y + H / 2, k <= nr ? 5.5 : 3, k <= nr ? col : K.fil));
o += R(xs, Y, ws, H, 7, K.c2); const g = 0.05 + 0.95 * S["chance.Gate"].v, re = S["chance.Delay"].v * 0.5, ji = S["chance.Jitter"].v * 0.5; for (let k = 0; k < 32; k++) if (arrive(i, k)) { const vu_ = bit_(vus, k), ok = !vu_ || bit_(sort[i], k), X = xs + (k + re + ji * tirage(i, k, 9)) * ps; if (!ok) o += C(f1(X + ps / 2), Y + H / 2, 2.4, "none", `stroke="${K.fil}" stroke-width="1.2"`); else for (let r = 0; r < nr; r++) o += R(f1(X + 1 + (r * (ps - 2)) / nr), Y + 4, f1(Math.max(2, ((ps - 2) / nr) * g - 1)), H - 8, 2, k == J ? "#FFF1DC" : col, vu_ ? "" : `opacity="${f1(0.05 + 0.3 * (mu ? 0 : lim(p.v * S["chance.Density"].v * 1.5, 0, 1)))}"`); }
});
return o;
},
dessins: {
porte(x, y, w, h) { let o = ""; const v = V("Prob"); for (let k = 0; k < 60; k++) { const X = x + 14 + (k % 12) * ((w - 28) / 11), Y = y + 16 + Math.floor(k / 12) * ((h - 32) / 4); o += C(X, Y, 3.6, tirage(k, 2) < v ? K.cerne : "none", `stroke="${K.fil}" stroke-width="1.2"`); } return o; },
retard(x, y, w, h) { let o = ""; for (let k = 0; k < 4; k++) { const X = x + 14 + (k * (w - 28)) / 4, l = (w - 28) / 4; o += L(`M${X} ${y + 10}V${y + h - 10}`, K.fil, 1.4) + R(X + l * (V("Delay") * 0.5 + V("Jitter") * 0.5 * tirage(k, 8)), y + 24, l * 0.3, h - 48, 3, K.cerne); } return o; },
deja(x, y, w, h) { const lo = 1 + Math.round(V("Loop") * 15), N = 32, p = (w - 20) / N; let o = ""; for (let k = 0; k < N; k++) { const a = tirage(1, k, 3) < V("DejaVu") ? tirage(2, k % lo, graine) : tirage(2, k, graine); o += R(x + 10 + k * p, y + h - 10 - a * (h - 24), Math.max(2, p - 2), a * (h - 24), 1.5, k % lo ? K.fil : K.cerne); } return o; },
},
remets() { graine = 1; },
essai({ dit, clic, tire, sur }) {
const q = plan().seq, ph = (q.h - 18) / 8, Y = (i) => q.y + 18 + (i + 0.45) * ph, xc = q.x + 176 + 366 + 14; tire(xc + 380, Y(3), xc + 105, Y(3)); dit("tirer la chance", Math.abs(CLE(3, "Prob").v - 0.25) < 0.02 && e().ed == 3); clic(xc + 432 + 26 * 2 + 12, Y(0)); dit("trois répétitions", Math.abs(CLE(0, "Ratchet").v - 2 / 3) < 0.01);
CLE(5, "Prob").v = 0; dit("jamais = rien ne passe", !Array.from({ length: 32 }, (_, k) => passe_(5, k)).some(Boolean)); S["chance.DejaVu"].v = 1; S["chance.Loop"].v = 7 / 15; dit("déjà vu à 100 % : le même tirage tous les huit coups", Array.from({ length: 24 }, (_, k) => passe_(4, k) == passe_(4, k + 8)).every(Boolean)); { const g = graine; sur("OTHER DICE"); dit("un autre tirage", graine == g + 1); }
},
cas: { joue() { joue = 12; S["chance.DejaVu"].v = 0.6; vaA("ALL"); } },
};
}
