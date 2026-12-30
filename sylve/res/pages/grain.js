const LM = {"tailles": ["whole", "500ms", "250ms", "120ms", "60ms", "30ms", "15ms", "8ms"], "gestes": ["Rev", "Stut", "Freez", "Crush", "Ring", "Comb", "Wow", "Half"]};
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
const ms = [0, 500, 250, 120, 60, 30, 15, 8], TORD = LM.gestes, DIT = { Rev: ["REVERSE", "backwards"], Stut: ["STUTTER", "stutters"], Freez: ["FREEZE", "stays in place"], Crush: ["CRUSH", "crushed"], Ring: ["RING", "like a bell"], Comb: ["COMB", "like a pipe"], Wow: ["WOW", "a tape that wavers"], Half: ["HALF", "one octave lower"] };
// its eight sounds, their cuts, where it plays are the machine's: a click asks it, what it has is read before a drawing
const RIEN_ = () => N8_.map(() => "");
let sl = 0, noms = RIEN_(), durees = [], revs = [], ondes_ = [], coupes = [0, 1], rec = -1, tete_ = -1, lit = 0, src = "", pas_ = 0, clicA = -1e9;
const prend = (i) => { sl = i; clicA = sylve.now(); sylve.act("slot", "", i); }, enreg = () => { sylve.act("rec", "", 0); }, joue_ = () => { sylve.act("play", "", 0); };
const lit_ = () => {
const s = String(sylve.act("slots", "", 0)); if (s[1] != "{") return;
const j = JSON.parse(s.slice(1)); if (sylve.now() - clicA > 60) sl = j.on; rec = j.rec; tete_ = j.head; lit = j.play; src = j.src;
if (j.pitch != pas_) { pas_ = j.pitch; plume = deg(pas_); }
coupes = j.cuts.map((v) => v / 10000); if (!coupes.length) coupes = [0]; coupes.push(1);
j.slots.forEach((z, i) => {
noms[i] = z ? z[0] || "sound " + (i + 1) : ""; durees[i] = z ? z[1] : 0;
if (z && z[2] != revs[i]) { const w = String(sylve.act("wave", "", i)), l = []; for (let k = 1; k < w.length; k++) l.push((w.charCodeAt(k) - 48) / 63); ondes_[i] = l; }
revs[i] = z ? z[2] : 0;
});
};
const amp = (s, u) => { const w = ondes_[s]; return noms[s] && w && w.length ? Math.max(0.015, w[Math.min(w.length - 1, Math.floor(u * w.length))]) : 0; };
const deb = () => S["grain.Start"].v, fin_ = () => Math.min(1, deb() + 0.01 + 0.99 * S["grain.Length"].v);
const onde_ = (x, y, w, h, s, c, n = 220, o_ = 1) => { let a = "", b = ""; const mi = y + h / 2; for (let i = 0; i <= n; i++) { const X = f1(x + (w * i) / n), v = amp(s, i / n) * h * 0.47; a += (i ? "L" : "M") + X + " " + f1(mi - v); b = "L" + X + " " + f1(mi + v) + b; } return `<path d="${a}${b}Z" fill="${c}" opacity="${o_}" pointer-events="none"/>`; };
NEUVES.grain = {
choisi: () => sl,
nom: "GRAIN", teinte: "#F090C4", n: 1, son: ["SOUND"], vues: ["SOUND"], xJeu: 760, huit: ["Start", "Length", "Pitch", "Density", "Spray", "Energy~How Deep", "Tone", "Space"], oct: 3,
aide: { SOUND: "which part plays, and at which pitch", GRAINS: "how it is broken into crumbs", BEND: "what bends it", OUT: "its tone and its room" },
gestes: { motif: ["SOUND ▾", ["Open a file…", "Copy", "Paste", "Export as WAV…", "Export the slices as a kit…", "Clear"], null, "The sound of the open slot"], gen: null, qui: ["Its own keys play it", ["Its own keys", "CHANT", "STEPS", "TURING", "The keys (MIDI)"], "Who plays its notes"], sons: ["SAMPLES ▾", ["Find a sound…"], null, "Look for a sound and hear it before you take it"] },
setup: { sons: [["THIS SOUND", null, ["SuFile*~Open A File>A file window opens", "SuFind*~Find A Sound>The search opens", "SuExp*~Export As WAV>A file window opens", "SuVide*~Clear It>Empty"]], ["ITS SLICES", null, ["SuSlice*~Cut On The Attacks>Cut", "SuExpK*~Export As A Kit>A file window opens"]]] },
ong: {
SOUND: { REGION: [["WHAT PLAYS", null, ["Start:0", "Length:1", "Pitch:.5"]], ["HOW IT PLAYS", null, ["Latch~Keeps Playing!0", "Quant~On The 1/16!0", "Octave=0|-2|-1|+1|+2"]], ["ITS SLICES", null, ["Auto~Cut On The Attacks!1"]]] },
GRAINS: { GRAINS: [["GRAINS", "miettes", ["Size~One Grain=" + LM.tailles.map((t) => t.replace("ms", " ms")).join("|"), "Density:.2857", "Spray:0"]]] },
BEND: { "BEND IT": [["TURN THEM ON, TOGETHER OR NOT", null, TORD.map((t, i) => `D${i + 1}~${DIT[t][0][0] + DIT[t][0].slice(1).toLowerCase()}!0`)], ["HOW MUCH", null, ["Energy~How Deep:.5", "StutR~Stutter Speed=1/8|1/8T|1/16|1/16T|1/32|1/32T"]]] },
OUT: { OUT: [["TONE", null, ["Tone:1"]], ["IN THE ROOM", null, ["Space:.2"]]], RECORD: [["RECORD", null, ["Host~The Machine Beside It!1", "Hear~Hear What Comes In!0"]]] },
},
depart: { "grain.StutR": "1/16" },
sansDefil: () => true, sansScene: 1, enRangs: () => false, ligne: () => SEQ.A, pleine: (i) => !!noms[i - 1],
valeur: (k, v) => ({ Pitch: () => { const n = Math.round(v * 48 - 24); return (n > 0 ? "+" : "") + n + " st"; }, Density: () => "x" + (1 + 7 * v).toFixed(1), Start: () => Math.round(v * 100) + " %" }[k] || (() => null))(),
essaie: (n, t) => notePoly(n.s + 12, n.v, t, 0.25, n), joueNote: (d) => { sylve.act("pitch", "", d); },
barre: (q) => (lit_(), barreI(q, [bout_(150, rec >= 0 ? "■ STOP  " + (durees[rec] || 0).toFixed(1) + " s" : "● RECORD HERE", rec >= 0, enreg, (src ? "Record " + src + " into this slot" : "Record into this slot. Nothing comes in yet: put GRAIN beside a machine, or plug a cable") + ", eight seconds at most; again: done"), [14], ...TORD.map((t, i) => bout_(78, DIT[t][0], S["grain.D" + (i + 1)].v, () => { S["grain.D" + (i + 1)].v ^= 1; }, "The sound " + DIT[t][1] + ". Again: normal.")), ...(S["grain.D2"].v ? [list_(74, "StutR", "The speed of the stutter")] : []), [14], bout_(68, "LATCH", V("Latch"), () => { S["grain.Latch"].v ^= 1; }, "It goes on when you let go"), bout_(104, "ON THE 1/16", V("Quant"), () => { S["grain.Quant"].v ^= 1; }, "The hits land on the sixteenth")])),
tete(q) { return T(q.x + 6, q.y + 22, noms[sl] || "empty", 17, noms[sl] ? INK : FAINT) + T(q.x + 230, q.y + 22, noms[sl] ? (durees[sl] || 0).toFixed(1) + " s   ·   plays " + Math.round(deb() * 100) + " % to " + Math.round(fin_() * 100) + " %" : "record here, or drop a file on the wave", 13.5, DIM) + bouton(q.x + 520, q.y, 108, 32, "WHOLE SOUND", 0, () => { S["grain.Start"].v = 0; S["grain.Length"].v = 1; }, { s: 12.5, h: "Play the whole sound" }) + bouton(q.x + 634, q.y, 100, 32, "PLAY", lit, joue_, { s: 13, h: "Hear it; again: stop" }); },
seq(q) {
const { x, y, w, h } = q, hm = 62, ho = h - hm - 10, a = deb(), b = fin_(), X = (u) => x + 6 + u * (w - 12), tr = coupes, U = (px) => lim((px - x - 6) / (w - 12), 0, 1); let o = R(x, y, w, ho, 13, K.noir);
if (!noms[sl]) o += zone({ clic: () => fait("PATTERN/Open a file…"), h: "Open a file, or drop a sound here" }, R(x, y, w, ho, 13, "transparent") + T(x + w / 2, y + ho / 2, rec == sl ? "listening…" : "DROP A SOUND HERE", 22, rec == sl ? "#FF8A7A" : DIM, "middle", 'letter-spacing="2"') + T(x + w / 2, y + ho / 2 + 26, rec == sl ? "" : "or press RECORD HERE", 14, FAINT, "middle"));
else {
o += onde_(x + 6, y + 18, w - 12, ho - 28, sl, K.fil, 420, 0.7) + `<clipPath id="reg"><rect x="${f1(X(a))}" y="${y}" width="${f1(X(b) - X(a))}" height="${ho}"/></clipPath>` + R(X(a), y, X(b) - X(a), ho, 6, K.sel, 'opacity=".45"') + `<g clip-path="url(#reg)">${onde_(x + 6, y + 18, w - 12, ho - 28, sl, K.cerne, 420)}</g>`;
const viv = tete_ >= 0 ? tete_ / 1000 : null;
for (let i = 0; i + 1 < tr.length; i++) { const X1 = X(tr[i]), X2 = X(tr[i + 1]), de = tr[i] >= a - 0.004 && tr[i] < b; o += zone({ clic: () => { sylve.act("slice", "", i); }, bout: () => { S["grain.Length"].v = lim((tr[i + 1] - a - 0.01) / 0.99, 0, 1); }, menu: () => { menu = { x: X1, y: y + 30, w: 170, o: ["Start here", "End here", "Only this slice"], i: -1, f: (k) => { if (k == 0) { const f = b; S["grain.Start"].v = tr[i]; S["grain.Length"].v = lim((f - tr[i] - 0.01) / 0.99, 0, 1); } if (k == 1) S["grain.Length"].v = lim((tr[i + 1] - a - 0.01) / 0.99, 0, 1); if (k == 2) { S["grain.Start"].v = tr[i]; S["grain.Length"].v = lim((tr[i + 1] - tr[i] - 0.01) / 0.99, 0, 1); } } }; }, h: `Slice ${i + 1}: click to hear it. Right click: start or end here. Alt + click: end here.` }, R(f1(X1 + 1), y + 2, f1(X2 - X1 - 2), ho - 4, 5, viv != null && viv >= tr[i] && viv < tr[i + 1] ? "rgba(255,241,220,.16)" : "transparent") + L(`M${f1(X1)} ${y + 18}V${y + ho - 4}`, de ? K.haut : K.fil, 1, 0.55) + (X2 - X1 > 15 ? T((X1 + X2) / 2, y + 14, i + 1, 11, de ? INK : FAINT, "middle") : ""), "p"); }
const c0 = viv ?? a + (b - a) * 0.3, n = Math.round((1 + 7 * V("Density")) * 4), ms_ = ms[V("Size")]; if (ms_) for (let k = 0; k < n; k++) { const u = lim(c0 + (tirage(k, Math.max(0, joue), 2) - 0.5) * (0.02 + V("Spray") * 0.5), 0, 1), r = 4 + ms_ / 45; o += C(f1(X(u)), f1(y + ho / 2 + (tirage(k, 5, Math.max(0, joue)) - 0.5) * ho * 0.62), f1(r), "url(#disq)", 'opacity=".75" pointer-events="none"'); }
if (viv != null) o += L(`M${f1(X(viv))} ${y + 4}V${y + ho - 4}`, "#FFF1DC", 2.2);
for (const [u, t, f] of [[a, "START", (v) => { const e_ = b; S["grain.Start"].v = Math.min(v, e_ - 0.01); S["grain.Length"].v = lim((e_ - S["grain.Start"].v - 0.01) / 0.99, 0, 1); }], [b, "END", (v) => { S["grain.Length"].v = lim((v - deb() - 0.01) / 0.99, 0, 1); }]]) o += zone({ v0: () => 0, ...initAxes([t == "START" && "grain.Start", "grain.Length"]), tire: (dy, dx, d, p) => f(U(p.x)), h: t == "START" ? "Drag: where it starts" : "Drag: where it ends" }, R(X(u) - (t == "END" ? 9 : -1), y + 1, 8, ho - 2, 4, K.acc) + R(X(u) - 14, y + ho / 2 - 24, 28, 48, 6, "transparent"), "ew");
}
return o + memoires(x, y + ho + 8, w, hm, 8, { la: () => sl, plein: (i) => !!noms[i], prend, image: (i, X_, Y_, W_, H_, la) => onde_(X_ + 26, Y_ + 5, W_ - 34, H_ - 24, i, la ? K.cerne : K.fil, 70) + T(X_ + 26, Y_ + H_ - 6, noms[i], 11.5, la ? K.txt : DIM), menu: (i) => ["Open a file…", "Copy", "Paste", "Export as WAV…", "Clear", ...(noms[i] ? ["Initialize"] : [])], fait: (i, k) => { prend(i); if (k == 5) k = 4; fait("PATTERN/" + ["Open a file…", "Copy", "Paste", "Export as WAV…", "Clear"][k]); }, h: (i) => noms[i] + ": click to open it. Right click: file, copy, export, Initialize.", vide: "Empty: open it then RECORD HERE, or right click for a file" });
},
dessins: { miettes(x, y, w, h) { const n = Math.round((1 + 7 * V("Density")) * 5), g = ms[V("Size")], mi = y + h / 2; if (!g) return onde_(x + 8, y + 10, w - 16, h - 20, sl, K.cerne, 90) ; let o = L(`M${x + 8} ${mi}H${x + w - 8}`, K.fil, 1, 0.6); for (let k = 0; k < n; k++) { const u = (k + 0.5) / n + (tirage(k, 3) - 0.5) * V("Spray"), l = 6 + g / 9; o += `<ellipse cx="${f1(x + 12 + lim(u, 0, 1) * (w - 24))}" cy="${f1(mi + (tirage(k, 6) - 0.5) * h * 0.5)}" rx="${f1(l / 2)}" ry="${f1(5 + 9 * amp(sl, lim(u, 0, 1)))}" fill="${K.cerne}" opacity=".7"/>`; } return o; } },
cas: { grains() { S["grain.Size"].v = 3; S["grain.Spray"].v = 0.4; S["grain.Density"].v = 0.6; S["grain.Start"].v = 0.18; S["grain.Length"].v = 0.42; vaA("GRAINS"); joue = 5; S["grain.D2"].v = 1; } },
};
}
