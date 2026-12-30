const LM = {"tenue": ["1 st", "2 st", "4 st", "8 st", "16 st", "32 st"]};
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
const LL_ = [2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16], neuf = () => 0xb5a3;
let reg = neuf(), mem = N8_.map(() => null), la = -1, avant = null, garde_ = 0.15, tour = 0, court = false; // reg: the loop from its first step; tour: the step it is at
const len = () => LL_[S["turing.Length"].v], met = (n) => { S["turing.Length"].v = LL_.indexOf(lim(n, 2, 16)); };
/// The loop, its place and its memories are the machine's: read before a drawing, a click asks for the change.
const lit_ = () => {
const t = String(sylve.act("loop", "", 0)); if (t[0] != "1" || t.length < 9) return; const v = t.slice(1).split(",").map(Number), n = len();
tour = mod(v[1] - 1, n); avant = v[2] ? 1 : null; court = !!v[3]; la = v[4]; mem = v.slice(5).map((z) => (z < 0 ? null : z));
reg = 0; for (let i = 0; i < 16; i++) if ((v[0] >> mod(i + tour, n)) & 1) reg |= 1 << i;
}, demande = (w, i = 0) => { sylve.act(w, "", i); };
const plusTard = (g, k, n) => { for (let i = 0; i < k % (16 * n); i++) g = ((g << 1) | ((g >> (n - 1)) & 1)) & 0xffff; return g; };
const voix = (g, b) => { const v = (g >> (b * 8)) & 255, r = 1 + Math.round(S["turing.Range"].v * 5); return { on: (g >> (b * 8)) & 1, d: Math.floor((v * r * 7) / 256) + Math.round(S["turing.Transp"].v * 14 - 7), v: 0.3 + (0.7 * ((g >> 8) & 15)) / 15 }; };
const octT = () => 3 + Math.round(S["turing.Octave"].v * 6 - 3);
function anneau(cx, cy, R0, g, n, o_ = {}) {
let o = ""; const ra = o_.petit ? Math.min(R0 * 0.24, (Math.PI * R0) / n - 0.8) : Math.min(R0 * 0.17, (Math.PI * R0) / n - 3);
for (let k = 1; k < 6; k++) o += C(cx, cy, f1((R0 * k) / 6.4), "none", `stroke="${K.cerne}" stroke-width="1" opacity="${o_.petit ? 0.16 : 0.24}"`);
o += C(cx, cy, R0, "none", `stroke="${K.fil}" stroke-width="1.6" opacity=".6"`);
for (let i = 0; i < n; i++) { const a = (2 * Math.PI * i) / n - Math.PI / 2, X = cx + R0 * Math.cos(a), Y = cy + R0 * Math.sin(a), on = (g >> i) & 1, tete_ = !o_.petit && i == n - 1, p = (on ? C(X, Y, ra + 3, K.hi, 'filter="url(#lu)" opacity=".4"') : "") + C(X, Y, ra, on ? "url(#disq)" : K.noir, `stroke="${on ? K.enc : K.fil}" stroke-width="${o_.petit ? 0.8 : 1.6}"`) + (tete_ ? C(X, Y, ra + 5, "none", 'stroke="#FFF1DC" stroke-width="1.8" stroke-dasharray="4 4"') : ""); o += o_.petit ? p : zone({ clic: () => demande("bead", i), h: tete_ ? "The bead that goes out and comes back in: this is where the draw can turn it over. Click: turn it over yourself." : "Turn this bead over: the melody changes" }, p); }
return o;
}
/// Beside no machine, nothing it writes is heard: said on the page, with what to do.
const sansHote = (q) => { const l = vraieListe("host"); const a = l.filter((z) => z[1] && z[0] != "Nobody")[0]; return a ? (a[2] ? T(q.x + q.w - 2, q.y + 19, a[2], 13, K.hi, "end") : "") : T(q.x + q.w - 2, q.y + 19, l.length > 1 ? "IT PLAYS NO MACHINE YET: CHOOSE ONE AT THE TOP RIGHT" : "IT PLAYS NO MACHINE YET: ADD ONE, THEN CHOOSE IT AT THE TOP RIGHT", 13, K.hi, "end"); };
NEUVES.turing = {
nom: "TURING", teinte: "#DE86E8", n: 1, son: ["LOOP"], vues: ["LOOP"], sansJeu: 1, huit: ["Chance~Chance", "Range~Range", "Octave~Octave", "Transp~Transpose", "Gate~Gate", "Slew~Slew", "MSlew~Curve Slew", "Energy~Energy"],
aide: { LOOP: "the loop and the notes it gives", MOVES: "what it moves in another machine" },
gestes: { motif: ["LOOP ▾", ["New loop", "Clear", "Turn every bead over", "Keep it in the next free place"], null, "The whole loop"], gen: null, qui: ["It plays RACINE", ["It plays RACINE", "It plays SPORE", "It plays CANOPÉE", "It plays nobody"], "Which machine plays its notes"], sons: null },
ong: {
LOOP: { LOOP: [["THE LOOP", "verrou", ["Length=" + LL_.join("|"), "Div~Speed=1/32|1/16|1/8|1/4", "Chance:.15", "Energy:.5"]], ["ITS NOTES", null, ["Range:.2", "Octave:.5", "Transp~Transpose:.5"]], ["HOW THEY SOUND", null, ["Gate:.474", "Slew:0"]]] },
MOVES: { "WHAT IT MOVES": [["THE LOOP AS A CURVE", "courbe", ["Hold~A New Value Every=" + LM.tenue.map((t) => t.replace(" st", t == "1 st" ? " step" : " steps")).join("|"), "MSlew~Slew:0"]]] },
},
depart: { "turing.Length": "16", "turing.Div": "1/16" },
sansDefil: () => true, enRangs: () => false, ligne: () => SEQ.A, scene: () => la + 1, vaScene: (i) => prends(i - 1), pleine: (i) => mem[i - 1] != null,
valeur: (k, v) => ({ Range: () => 1 + Math.round(v * 5) + " oct", Octave: () => { const n = Math.round(v * 6 - 3); return (n > 0 ? "+" : "") + n; }, Transp: () => { const n = Math.round(v * 14 - 7); return (n > 0 ? "+" : "") + n + " notes"; }, Slew: () => Math.round(v * 500) + " ms", MSlew: () => (2 * v).toFixed(2) + " s", Gate: () => Math.round(5 + 95 * v) + " %" }[k] || (() => null))(),
barre: (q) => (lit_(), barreI(q, [TON_, long_(len(), met, LL_, "Length of the loop"), list_(74, "Div", "Its speed"), [14], bout_(84, V("Chance") ? "LOCK" : "LOCKED", !V("Chance"), () => { const c = S["turing.Chance"]; if (c.v) { garde_ = c.v; c.v = 0; } else c.v = garde_; }, "Nothing changes any more: the loop is kept as it is. Again: the draw comes back."), bout_(92, "NEW LOOP", 0, () => demande("new"), "Another loop, with new dice"), ...(avant != null ? [bout_(126, "THE ONE BEFORE", 0, () => demande("before"), "Take back the loop before")] : [])]) + sansHote(q)),
tete(q) { const c = S["turing.Chance"], w = q.w - 190; return T(q.x + 6, q.y + 22, "LOCKED", 14, c.v < 0.02 ? K.txt : DIM) + curseur(q.x + 84, q.y + 13, w - 60, c.v, (u) => { c.v = u < 0.02 ? 0 : u; }, K.acc, 0, () => resetSetting("turing.Chance")) + T(q.x + q.w - 4, q.y + 22, "ALL RANDOM", 14, c.v > 0.98 ? K.txt : DIM, "end"); },
seq(q) {
const { x, y, w, h } = q, n = len(), R0 = Math.min(h / 2 - 32, 168), cx = x + 206, cy = y + h / 2, k0 = tour, g0 = plusTard(reg, k0, n); let o = R(x, y, 412, h, 13, K.c2) + anneau(cx, cy, R0, g0, n);
const v0 = voix(g0, 0); o += C(cx, cy, R0 * 0.36, v0.on ? "url(#disq)" : K.sel, v0.on && court ? `stroke="#FFF1DC" stroke-width="2"` : "") + T(cx, cy + 7, nom(deg(v0.d), octT()), 21, v0.on ? K.enc : DIM, "middle");
const xn = x + 424, wn = w - 424 - 318, pw = (wn - 50) / 16, xg = xn + 50, L0 = Array.from({ length: 16 }, (_, k) => plusTard(reg, k, n)), tous = L0.flatMap((g) => [voix(g, 0).d, voix(g, 1).d + 7]), lo = Math.min(...tous) - 1, hi = Math.max(...tous, lo + 9) + 1, Y = (d) => y + 34 + ((hi - d) / (hi - lo)) * (h - 52);
o += R(xn, y, wn, h, 13, K.c2) + colonnes(xg, y + 24, pw, h - 32, 0, 16, n, court ? k0 : -1) + nums(xg, y + 17, pw, 0, 16, n, court ? k0 : -1);
for (let d = lo; d <= hi; d++) if (mod(d, GAM.length) == 0) o += L(`M${xg} ${f1(Y(d))}H${xn + wn - 4}`, K.fil, 1, 0.35) + T(xg - 8, Y(d) + 5, nom(deg(d), octT()), 12.5, DIM, "end");
for (const b of [1, 0]) L0.forEach((g, k) => { const z = voix(g, b); if (!z.on || k >= n) return; const X = xg + (k + 0.5) * pw, yy = Y(z.d + 7 * b), lg = pw * (0.05 + 0.95 * V("Gate")); o += (b ? "" : R(X, yy - 4, lg, 8, 4, K.d[2], 'opacity=".8"')) + C(X, yy, b ? 7 : 9 + 7 * z.v, b ? K.sel : "url(#disq)", `stroke="${b ? K.haut : K.enc}" stroke-width="1.6"`) + (b ? "" : T(X, yy + 4.5, nom(deg(z.d), octT()), 11.5, K.enc, "middle")); });
o += C(xg + 8, y + h - 14, 6, "url(#disq)") + T(xg + 20, y + h - 9, "VOICE 1", 12, INK) + C(xg + 96, y + h - 14, 5, K.sel, `stroke="${K.haut}" stroke-width="1.5"`) + T(xg + 108, y + h - 9, "VOICE 2", 12, DIM);
return o + memoires(x + w - 310, y, 310, h, 2, { la: () => la, plein: (i) => mem[i] != null, prend: prends, image: (i, X, Yy, W_, H_) => anneau(X + W_ / 2, Yy + H_ / 2, H_ / 2 - 13, mem[i], n, { petit: 1 }), menu: (i) => ["Keep the loop here", "Clear"], fait: (i, k) => sylve.scene(k ? "clear" : "keep", i, 0), h: (i) => "Bring back loop " + (i + 1) + ". Right click: keep the one that plays here." });
},
dessins: {
verrou(x, y, w, h) { const c = V("Chance"), cx = x + w / 2, cy = y + h / 2, r = Math.min(h, w) * 0.4; let o = C(cx, cy, r, "none", `stroke="${K.fil}" stroke-width="2"`); for (let i = 0, n = len(); i < n; i++) { const a = (2 * i * Math.PI) / n - Math.PI / 2, z = c * (tirage(i, tour) - 0.5) * r * 0.9; o += C(cx + (r + z) * Math.cos(a), cy + (r + z) * Math.sin(a), 3.4, (reg >> i) & 1 ? K.cerne : K.fil); } return o; },
courbe(x, y, w, h) { const n = len(), p = [1, 2, 4, 8, 16, 32][V("Hold")], s = V("MSlew"), val = (k) => (plusTard(reg, k - (k % p), n) & 255) / 255; let v = val(0); return L(trace(192, (u) => x + 4 + (w - 8) * u, (u) => { const c = val(Math.floor(u * 15.99)); v += (c - v) * (s ? 0.35 * (1 - s) + 0.03 : 1); return y + h - 8 - v * (h - 16); }), K.cerne, 2.6) + R(x, y, 1, 1, 0, "none"); },
},
remets() {},
essai({ dit, clic, droit, sur, ou }) {
const q = plan().seq, R0 = Math.min(q.h / 2 - 32, 168), g = reg; clic(q.x + 206, q.y + q.h / 2 - R0); dit("retourner une perle", (reg ^ g) == 1);
sur("NEW LOOP"); dit("une autre boucle", reg != g); sur("THE ONE BEFORE"); dit("reprendre celle d'avant", (reg ^ g) == 1); sur("LOCK"); dit("LOCK arrête le tirage", S["turing.Chance"].v == 0); sur("LOCKED"); dit("et le rend", S["turing.Chance"].v == 0.15);
{ const t = ou("−"); clic(t.x, t.y - 5); dit("15 pas", len() == 15); } droit(q.x + q.w - 230, q.y + q.h * 0.4); sur("Keep the loop here"); dit("garder la boucle", mem.includes(reg));
},
cas: { sept() { met(7); joue = 3; S["turing.Range"].v = 0.4; }, courbe() { vaA("MOVES"); S["turing.Hold"].v = 1; S["turing.MSlew"].v = 0.3; } },
};
function prends(i) { if (mem[i] != null) sylve.scene("go", i, 0); }
}
