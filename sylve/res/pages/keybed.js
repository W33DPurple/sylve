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
let ins = N8_.map(() => null), la = 0, tenues = {}, notes = [], clicA = -1e9; const o_ = () => ({ rangs: 1 + Math.round(S["keybed.Rows"].v * 7), tr: Math.round(S["keybed.Transp"].v * 14 - 7), oct: 3 + Math.round(S["keybed.Octave"].v * 6 - 3) });
// the pads, the slots, the notes that sound are the machine's: a click asks it, what it has is read before a drawing
const joueC = (r, c, d) => { sylve.act("pad", "", r * 8 + c); clicA = sylve.now(); tenues = { [r * 8 + c]: { d } }; plume = deg(d); }, prend = (i) => { sylve.act("slot", "", i); clicA = sylve.now(); la = i; };
const lit_ = () => {
if (sylve.now() - clicA < 60) return;
const s = String(sylve.act("slots", "", 0)), t = String(sylve.act("held", "", 0)); if (s[1] != "{") return;
const j = JSON.parse(s.slice(1)), o = o_(), [p, h] = (t.slice(1) + ";").split(";"); la = j.on; ins = j.slots; tenues = {};
if (p) for (const z of p.split(",")) tenues[z] = { d: degres(Math.floor(+z / 8), +z % 8, o) };
notes = h ? h.split(",").map(Number) : [];
}, ouvre = (i, k) => { prend(i); sylve.line("Slot " + (i + 1) + " > " + ["Load SFZ", "Load a folder of WAVs", "Clear"][k], 0); };
NEUVES.keybed = {
choisi: () => la,
nom: "KEYBED", teinte: "#DDAA70", n: 1, son: ["KEYBED"], vues: ["KEYS"], sansJeu: 1, huit: ["Attack", "Release", "Tone", "Vel~Velocity", "Octave", "Rows", "Transp~Transpose", "Space"],
aide: { SOUND: "the length and the tone", KEYS: "where the notes are" },
gestes: { motif: ["SOUND ▾", ["Open SFZ, DecentSampler or WAV…", "Open a folder of WAV…", "All notes off", "Clear"], null, "The instrument of the open slot"], gen: null, qui: ["A layer of CANOPÉE", ["Its own keys", "A layer of CANOPÉE", "CHANT", "STEPS", "The keys (MIDI)"], "Who plays its notes; as a layer of CANOPÉE, every note CANOPÉE plays sounds here too"], sons: ["FIND ▾", ["Find an instrument…", "My folder"], () => {}, "Look for an instrument and hear it before you take it"] },
setup: { sons: [["AN INSTRUMENT FROM THE DISK", null, ["SuInstr*~Open SFZ, DS Or WAV>A file window opens", "SuDirK*~Open A Folder Of WAV>A folder window opens", "SuFindI*~Find An Instrument>The search opens", "SuVide*~Clear It>Empty"]]] },
ong: {
SOUND: { SOUND: [["HOW LONG", "vie", ["Attack:.05", "Release:.35"]], ["HOW BRIGHT", null, ["Tone:1", "Vel~Velocity:.6", "Energy:.7"]], ["IN THE ROOM", null, ["Space:.2"]]] },
KEYS: { KEYS: [["WHERE THE NOTES ARE", null, ["Octave:.5", "Rows:.2857", "Transp~Transpose:.5"]]] },
},
sansDefil: () => true, sansScene: 1, enRangs: () => false, ligne: () => SEQ.A, scene: () => la + 1, vaScene: (i) => prend(i - 1), pleine: (i) => !!ins[i - 1],
valeur: (k, v) => ({ Octave: () => { const n = Math.round(v * 6 - 3); return (n > 0 ? "+" : "") + n; }, Rows: () => "+" + (1 + Math.round(v * 7)) + " notes", Transp: () => { const n = Math.round(v * 14 - 7); return (n > 0 ? "+" : "") + n + " notes"; } }[k] || (() => null))(),
joueNote: (d) => { const o = o_(); for (let r = 0; r < 8; r++) for (let c = 0; c < 8; c++) if (degres(r, c, o) == d) return joueC(r, c, d); },
barre: (q) => (lit_(), barreI(q, [[106, (x, y) => liste(x, y, 100, 28, TON.nom, () => sylve.key(), { s: 13, h: "The scale of every machine" })], [14], mot_(110, "EACH ROW GOES"), [124, (x, y) => { const a = S["keybed.Rows"], n = 1 + Math.round(a.v * 7); return liste(x, y, 104, 28, "+" + n + " notes", MENU(x, y, 110, N8_.map((i) => "+" + (i + 1) + " notes"), (i) => { a.v = i / 7; }, n - 1), { s: 13, h: "How far each row goes up" }); }], bout_(116, "ALL NOTES OFF", 0, () => { tenues = {}; sylve.act("off", "", 0); }, "Everything stops")])),
tete(q) { return N8_.map((i) => { const l = (q.w - 35) / 8, X = q.x + i * (l + 5), on = la == i, z = ins[i]; return zone({ clic: () => prend(i), menu: () => { menu = { x: X, y: q.y - 150, w: 220, o: ["Open SFZ, DecentSampler or WAV…", "Open a folder of WAV…", "Clear"], i: -1, f: (k) => ouvre(i, k) }; }, h: z ? z[0] + ": click to play it. Right click: another one." : "Empty. Right click: open an instrument." }, R(X, q.y, l, 32, 8, on ? K.sel : "url(#tch)", on ? `stroke="${K.acc}" stroke-width="1.6"` : "") + T(X + 13, q.y + 21, i + 1, 13.5, on ? K.txt : DIM) + T(X + 32, q.y + 21, z ? z[0] : "empty", 14, z ? INK : FAINT)); }).join(""); },
seq(q) {
const { x, y, w, h } = q, o = o_(), wg = 1040, z = ins[la]; let s = carre(x, y, wg, h, { ...o, force: (r, c) => (tenues[r * 8 + c] ? 0.8 : 0), clic: joueC, h: (t) => t + ": click to play it" });
const X = x + wg + 14, W_ = w - wg - 14; s += R(X, y, W_, h, 13, K.c2); if (!z) return s + zone({ clic: () => ouvre(la, 0), h: "Open an instrument, or drop a folder here" }, R(X, y, W_, h, 13, "transparent") + T(X + W_ / 2, y + h / 2, "DROP AN INSTRUMENT HERE", 17, DIM, "middle", 'letter-spacing="1.6"') + T(X + W_ / 2, y + h / 2 + 24, "SFZ, DecentSampler, or a folder of WAV", 13.5, FAINT, "middle"));
const [n_, ty, nb, co, tous_, bas, haut] = z, xc = X + 18, wc = W_ - 36, yc = y + 58, hc = h - 58 - 62, nt = notes.length ? lim((notes[0] - 24) / 84, 0, 0.999) : null, ni = notes.length ? lim((notes[0] - bas) / Math.max(1, haut - bas + 1), 0, 0.999) : null; s += T(X + 18, y + 28, n_, 20, K.txt) + T(X + W_ - 18, y + 27, `${ty}   ·   ${tous_} sounds`, 13.5, DIM, "end");
for (let i = 0; i < nb; i++) for (let j = 0; j < co; j++) { const on = ni != null && Math.floor(ni * nb) == i && j == Math.min(co - 1, 2); s += R(f1(xc + (i * wc) / nb + 1), f1(yc + ((co - 1 - j) * hc) / co + 1), f1(wc / nb - 2), f1(hc / co - 2), 3, on ? "#FFF1DC" : K.cerne, `opacity="${on ? 1 : f1(0.28 + (0.5 * (j + 1)) / co + 0.12 * (i % 2))}"`); }
const bw = wc / 49, bl = [0, 2, 4, 5, 7, 9, 11]; for (const no of [0, 1]) for (let i = 0; i < 84; i++) { const p = i % 12; if (bl.includes(p) == !!no) continue; const c = Math.floor(i / 12) * 7 + bl.indexOf(no ? p - 1 : p), on = nt != null && Math.floor(nt * 84) == i; s += no ? R(f1(xc + c * bw + bw * 0.66), y + h - 52, f1(bw * 0.66), 22, 1.5, on ? K.hi : "#15110D") : R(f1(xc + c * bw + 0.5), y + h - 52, f1(bw - 1), 36, 2, on ? K.hi : "#CFC6B2", 'opacity=".85"'); }
return s;
},
dessins: { vie(x, y, w, h) { const a = 0.02 + V("Attack") * 0.4, r = 0.03 + V("Release") * 0.5, t = 0.55; const d = trace(120, (u) => x + 10 + (w - 20) * u, (u) => y + h - 10 - (h - 24) * (u < a ? u / a : u < t ? 1 : Math.exp((-4 * (u - t)) / r))); return nappe(d, y + h - 10, x + 10) + L(d, K.cerne, 2.8) + L(`M${x + 10 + (w - 20) * t} ${y + 8}V${y + h - 8}`, K.fil, 1.2, 0.8) + T(x + 14 + (w - 20) * t, y + 18, "let go", 11, DIM); } },
remets() { tenues = {}; },
essai({ dit, clic, droit, sur, sons }) { const q = plan().seq, n = sons(); clic(q.x + 1.5 * 130, q.y + 6.5 * (q.h / 8)); dit("une touche joue", sons() > n); sur("Tanpura"); dit("changer d'instrument", la == 2); const t = plan().tete; droit(t.x + 3.5 * (t.w / 8), t.y + 16); sur("Open a folder of WAV…"); dit("ouvrir un dossier", ins[3] && ins[3][1] == "folder of WAV"); },
cas: { joue() { joueC(3, 2, 11); }, vide() { la = 4; } },
};
}
