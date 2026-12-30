const LM = {"grains": {"Position": [null, 0.3, 0.0, 1.0], "Spray": [null, 0.1, 0.0, 1.0], "Size": [null, 0.55, 0.0, 1.0], "Density": [null, 0.55, 0.0, 1.0], "Pitch": [null, 0.5, -24.0, 24.0], "Jitter": [null, 0.05, 0.0, 1.0], "Octave": [null, 0.0, 0.0, 1.0], "Reverse": [null, 0.0, 0.0, 1.0], "From": [["SEED", "FORET", "RACINE", "CANOPEE", "CHANT", "ROSEE", "BRUME", "ORAGE", "RECOLTE", "SPORE", "VOX IN", "FILE"], 0, 0.0, 11.0], "Seed": [["VOICE", "CHOIR", "BELLS", "STRINGS", "GLASS", "WIND", "METAL", "PLUCK", "BEATS"], 1, 0.0, 8.0], "Freeze": [["OFF", "ON"], 0, 0.0, 1.0], "In Gain": [null, 0.5, 0.0, 1.0], "Scan": [null, 0.5, -1.0, 1.0], "DriftRt": [null, 0.3, 0.0, 1.0], "Drift": [null, 0.0, 0.0, 1.0], "Sync": [["FREE", "1/8", "1/16", "1/32"], 0, 0.0, 3.0], "Shape": [null, 0.25, 0.0, 1.0], "Spread": [null, 0.6, 0.0, 1.0], "Cutoff": [null, 0.85, 0.0, 1.0], "Reso": [null, 0.1, 0.0, 1.0], "Tune": [null, 0.5, -1.0, 1.0], "Level": [null, 0.7, 0.0, 1.0], "Attack": [null, 0.3, 0.0, 1.0], "Decay": [null, 0.5, 0.0, 1.0], "Sustain": [null, 0.9, 0.0, 1.0], "Release": [null, 0.55, 0.0, 1.0], "Mode": [["GRAINS", "STRETCH"], 0, 0.0, 1.0], "Factor": [null, 0.5, 0.0, 1.0], "Window": [["43ms", "85ms", "171ms", "341ms"], 2, 0.0, 3.0], "Smear": [null, 0.8, 0.0, 1.0]}, "gestes": ["FREEZE", "SWARM", "DUST", "STRETCH", "REVERSE", "SHIMMER", "SCATTER", "STUTTER"]};
{
const G = LM.grains, CP = ONGLETS.canopee, B = (l) => l.join("|"), depart = {};
const r = (n, i = n, t = n) => { const [o, d] = G[n]; if (!o) return `${i}~${t}:${d}`; if (o[0] == "OFF" && o.length == 2) return `${i}~${t}!${d}`; if (d) for (const q of ["pollen", "pollen2"]) depart[q + "." + i] = o[d]; return `${i}~${t}=${B(o)}`; };
const hz = (v, a, b) => { const q = a * Math.pow(b, v); return q >= 1000 ? (q / 1000).toFixed(q < 10000 ? 1 : 0) + " kHz" : Math.round(q) + " Hz"; };
const bruit = (n) => { const q = Math.sin(n * 127.1 + 11.7) * 43758.5453; return q - Math.floor(q); };
const frappe = (u, n, c) => { const q = (u * n) % 1; return Math.exp(-q * c) * (0.55 + 0.45 * bruit(Math.floor(u * n))); };
const ALLURE = {
VOICE: (u) => Math.pow(Math.abs(Math.sin(u * 8 * Math.PI)), 0.6) * (0.4 + 0.6 * bruit(Math.floor(u * 8))) * (0.7 + 0.3 * Math.sin(u * 160)), CHOIR: (u) => 0.62 + 0.2 * Math.sin(u * 9) + 0.1 * Math.sin(u * 31), BELLS: (u) => frappe(u, 5, 3.4), STRINGS: (u) => 0.3 + 0.6 * Math.pow(Math.sin(((u * 2) % 1) * Math.PI), 1.4),
GLASS: (u) => frappe(u, 9, 6), WIND: (u) => 0.4 + 0.28 * Math.sin(u * 7 + 1) + 0.2 * Math.sin(u * 17), METAL: (u) => frappe(u, 3, 2) * (0.8 + 0.2 * Math.sin(u * 220)), PLUCK: (u) => frappe(u, 16, 5), BEATS: (u) => frappe(u, 16, Math.floor(u * 16) % 4 ? 9 : 4) * (Math.floor(u * 16) % 2 ? 0.55 : 1),
};
const source_ = () => { const f = S[id("From")], s = S[id("Seed")]; return f.v ? f.o[f.v] : s.o[s.v]; };
const allure = (u) => (ALLURE[source_()] || ((q) => 0.25 + 0.6 * frappe(q, 32, 4)))(u) * (0.55 + 0.45 * bruit(Math.floor(u * 420)));
const tenu_ = (i) => tenus[id("G" + (i + 1))] || garde_["" + e().ed + i];
const garde_ = {};
function grains(x, y, w, h, combien = 1) {
const [gel, essaim, poudre, etire, , brille, partout, begaie] = LM.gestes.map((_, i) => tenu_(i)), pos = V("Position"), spray = partout ? 0.5 : V("Spray") * 0.5, ms = etire ? 1 : poudre ? 0.012 : 0.005 * Math.pow(200, V("Size")), cad = essaim || poudre ? 180 : 1.5 * Math.pow(120, V("GDens")), n = Math.round(lim(cad * lim(ms, 0.08, 0.5) * 3, 5, 64) * combien), t = joue < 0 ? 0 : gel || begaie ? 3 : joue;
let o = ""; for (let i = 0; i < n; i++) {
const a = bruit(i * 3.1 + t * 0.7), b = bruit(i * 7.7 + t * 1.3 + 5), c = bruit(i * 1.9 + t * 0.4 + 9), haut_ = bruit(i * 5.3 + 2) < (brille ? 0.7 : V("GOct")), u = lim(pos + (a + b - 1) * spray, 0, 1), X = x + u * w, Y = y + h * (0.5 + (b - 0.5) * (0.16 + 0.7 * lim(V("Jitter") * 1.6 + V("Spread") * 0.45, 0, 1))) - (haut_ ? h * 0.24 : 0), ra = lim(3 + 15 * Math.pow(ms, 0.45), 3.5, 19) * (0.75 + 0.5 * c), rev = bruit(i * 9.1) < V("GRev") || tenu_(4), vie = joue < 0 ? 0.35 + 0.65 * c : Math.sin(Math.PI * ((c + t * 0.21) % 1)), lx = lim(ms * w / 8, 0, w * 0.2);
o += (vie > 0.8 ? C(X, Y, ra + 4, K.hi, 'filter="url(#lu)" opacity=".45"') : "") + (lx > ra * 2 ? R(X - lx / 2, Y - 1.5, lx, 3, 1.5, K.cerne, 'opacity=".3"') : "") + C(X, Y, ra, haut_ ? K.d[0] : "url(#disq)", `opacity="${f1(0.25 + 0.7 * vie)}" stroke="${K.enc}" stroke-width="1.2"`) + (ra > 7 ? C(X, Y, ra * 0.6, "none", `stroke="${rev ? "#2A1C06" : "#FFF7DC"}" stroke-width="1" opacity=".4"`) : "");
}
return o;
}
function nuage({ x, y, w, h }) {
const lg = 172, hg = 46, xo = x + lg + 12, wo = w - lg - 12, ho = h - hg - 10, mi = y + ho / 2, n = 300, p = wo / n, pos = V("Position"), spray = V("Spray") * 0.5, etir = V("Mode"); let o = "";
const li = (k, t, yy, aide_) => { const a = S[id(k)]; return T(x + 2, yy - 6, t, 12.5, DIM) + liste(x, yy, lg, 30, a.o[a.v], MENU(x, yy, 150, a.o, (i) => { a.v = i; essaie({ ...vide(), on: 1, s: plume }, 4); }, a.v), { h: aide_ }); };
o += T(x + 2, y + 16, "THE CLOUD EATS", 13, K.acc, "start", 'letter-spacing="1.2"') + li("From", "From", y + 46, "One of the nine built-in sounds, another machine of Sylve that plays, the microphone input, or a file") + (V("From") ? (S[id("From")].o[V("From")] == "FILE" ? bouton(x, y + 100, lg, 30, "LOAD A WAV...", 0, () => { suitElement(); fait("SuWav"); }, { s: 13, h: "Eight seconds at most" }) : bouton(x, y + 100, lg, 30, V("Freeze") ? "MEMORY STOPPED" : "LISTENING, 8 s", V("Freeze"), () => { S[id("Freeze")].v ^= 1; }, { s: 13, h: "It keeps the last eight seconds of this machine; click to stop its memory" })) : li("Seed", "Sound", y + 100, "The nine built-in sounds"));
o += T(x + 2, y + 156, "Plays them as", 12.5, DIM) + ["GRAINS", "STRETCH"].map((t, i) => bouton(x + i * (lg / 2 + 2), y + 162, lg / 2 - 2, 30, t, etir == i, () => { S[id("Mode")].v = i; }, { s: 13, h: i ? "No grains: the sound stretched 8 to 50 times, as a pad" : "A cloud of small pieces of the sound" })).join("");
o += R(xo, y, wo, ho, 12, K.noir); const a0 = xo + lim(pos - spray, 0, 1) * wo, a1 = xo + lim(pos + spray, 0, 1) * wo;
o += R(a0, y + 3, Math.max(3, a1 - a0), ho - 6, 8, K.sel, 'opacity=".75"'); for (let i = 0; i < n; i++) { const u = (i + 0.5) / n, q = Math.max(1.6, allure(u) * ho * 0.4), dans = Math.abs(u - pos) <= spray + 0.004; o += R(xo + i * p + 0.6, mi - q, p - 1.2, 2 * q, 1.2, dans ? K.haut : K.bas, `opacity="${dans ? 0.8 : 0.5}"`); }
for (let s = 1; s < 8; s++) o += T(xo + (s / 8) * wo, y + ho - 8, s + " s", 11, FAINT, "middle") + L(`M${f1(xo + (s / 8) * wo)} ${y + 4}v7`, K.fil, 1, 0.6);
const xp = xo + pos * wo;
if (etir) { const f = 8 * Math.pow(50 / 8, V("Factor")); for (let k = 0; k < 5; k++) o += L(trace(120, (u) => xo + 14 + (wo - 28) * u, (u) => mi + (k - 2) * 24 + Math.sin(u * (9 + 2 * k) + k * 1.7 + V("Smear") * 3) * (16 + 14 * Math.sin(u * 5 + k * 2))), k == 2 ? K.hi : K.cerne, k == 2 ? 3.4 : 2, k == 2 ? 0.95 : 0.5); o += T(xo + wo - 16, y + 24, "x" + Math.round(f), 17, K.txt, "end"); }
else o += grains(xo, y + 8, wo, ho - 26);
o += L(`M${f1(xp)} ${y + 4}V${y + ho - 4}`, "#FFF6D6", 2.4) + C(xp, y + 13, 7, "#FFF6D6", `stroke="${K.enc}" stroke-width="2"`) + T(xo + 14, y + 24, "POSITION " + Math.round(pos * 100) + " %", 13, K.txt) + T(xo + 150, y + 24, "SPRAY " + Math.round(V("Spray") * 100) + " %", 13, K.txt) + (etir ? "" : T(xo + 270, y + 24, "SIZE " + valeur("Size", V("Size")), 13, K.txt) + T(xo + 392, y + 24, valeur("GDens", V("GDens")).replace("/s", " grains a second"), 13, K.txt));
o += zone({ h: "Click or drag sideways: where the cloud reads the sound. Drag up: more scattered. Wheel: the size of the grains.", v0: (q) => { S[id("Position")].v = lim((q.x - xo) / wo, 0, 1); return V("Spray"); }, ...initAxes([id("Position"), id("Spray"), id("Size")]), tire: (dy, dx, d, q) => { S[id("Position")].v = lim((q.x - xo) / wo, 0, 1); if (Math.abs(dy) > 14) S[id("Spray")].v = lim(d.v0 + (dy - 14 * Math.sign(dy)) / 260, 0, 1); }, roule: (s) => { S[id("Size")].v = lim(V("Size") + s * 0.03, 0, 1); } }, R(xo, y, wo, ho, 12, "transparent", 'style="cursor:crosshair"'), "");
const pg = wo / 8, yg = y + h - hg, A = ["The cloud freezes", "As dense as it can be", "Tiny grains, in a crowd", "Long grains, the head hardly moves", "Every grain backwards", "One octave higher, wider", "All over the sound, out of tune", "The head stops, one grain on each 1/16"];
o += T(x + 2, yg + 20, "HOLD ONE", 13, K.acc, "start", 'letter-spacing="1.2"') + bouton(x + 2, yg + 25, 104, 19, "THEY STAY", S[m + ".SuStay"].v, () => { const a = S[m + ".SuStay"]; a.v = a.v ? 0 : 1; }, { s: 11, h: AIDE_SU.SuStay });
LM.gestes.forEach((t, i) => { const X = xo + i * pg, on = tenu_(i), k = id("G" + (i + 1)), g = "" + e().ed + i; o += zone({ h: t + ": " + A[i].toLowerCase() + ", while you hold it. Right click: it stays on.", v0: () => { if (M().reste(k)) return 0; tenus[k] = 1; M().geste(k); return 0; }, fin: () => { tenus[k] = 0; }, menu: () => { garde_[g] = !garde_[g]; } }, R(X + (i ? 4 : 0), yg, pg - (i ? 4 : 0), hg, 10, on ? "url(#tchOn)" : "url(#tch)") + T(X + pg / 2 + 2, yg + 29, t, 14.5, on ? K.enc : INK, "middle") + (garde_[g] ? C(X + pg - 13, yg + 12, 4, K.enc) : "")); });
return o;
}
const valeur = (k, v) => k == "Size" ? ((q) => (q >= 1000 ? "1 s" : Math.round(q) + " ms"))(5 * Math.pow(200, v)) : k == "GDens" ? Math.round(1.5 * Math.pow(120, v)) + "/s" : k == "Cutoff" ? hz(v, 40, 500) : k == "GPitch" ? ((q) => (q > 0 ? "+" : "") + q)(Math.round(v * 48 - 24)) : k == "Factor" ? "x" + Math.round(8 * Math.pow(50 / 8, v)) : k == "Scan" ? ((q) => (q > 0 ? "+" : "") + q + " %")(Math.round(v * 200 - 100)) : null;
NEUVES.pollen = {
nom: "POLLEN", teinte: "#E8C83A", comme: "canopee", son: ["CHOIR CLOUD", "GLASS CLOUD"], vues: ["CLOUD", "CHORDS", "LINE", "MELODY", "DUO"], valeur,
ditVues: { CLOUD: "The cloud: where it reads the sound, how it scatters, and its eight gestures" },
huit: ["Position", "Spray", "Size~Grain Size", "GDens", "GPitch~Pitch", "Scan", "Cutoff", "Reverb"],
mv: { Position: [{ s: "LFO 1", a: 0.2 }] },
aide: { SOURCE: "what the cloud eats, and how", MOD: "what moves on its own: the head that walks, the wheel" },
sansDefil: () => e().vue == "CLOUD", accordsLa: () => ["CHORDS", "LINE"].includes(e().vue) || (e().vue == "DUO" && !e().ed),
gardes: garde_,
reste(k) { if (!S[m + ".SuStay"].v) return 0; const g = "" + e().ed + (+k.slice(-1) - 1); garde_[g] = !garde_[g]; return 1; },
setup: { sons: [["THIS SOUND, 1 OR 2", null, [...BANQUE, ...DEUX_SONS]], ["WHAT THE GRAINS READ", null, ["SuWav*~Load A WAV>A file window opens", "SuFind*~Find A Sound>The search opens"]], SETUP.canopee.sons[1]] },
ong: {
SOURCE: {
CLOUD: [["WHERE IT READS", null, [r("Position"), r("Spray")]], ["THE GRAINS", "grain", [r("Sync", "Sync", "In Time"), r("Size"), r("Density", "GDens"), r("Shape")]], ["EACH GRAIN DIFFERENT", null, [r("Pitch", "GPitch"), r("Jitter"), r("Octave", "GOct", "Octave Up"), r("Reverse", "GRev"), r("Spread")]]],
"WHAT IT EATS": [["WHAT IT EATS", "mange", [r("From"), r("Seed", "Seed", "Sound"), r("Freeze"), r("In Gain", "InGain", "Input")]], ["STRETCHED INTO A PAD", null, [r("Mode"), r("Window"), r("Factor", "Factor", "How Long"), r("Smear")]]],
GESTURES: [["HOLD ONE", null, LM.gestes.map((t, i) => `G${i + 1}~${t}^`)], ["OR CLICK IT", null, ["SuStay*~They Stay!0"]]],
"SOUND + PITCH": [["SOUND", null, ["Engine=Grains|the 33 others of CANOPÉE", "Sound=Pollen Choir|Glass Cloud|Bell Dust|Stretch Str|Robot Swarm|Wind Haze|Metal Tide|Beat Chop", "On~Plays!1"]], ["PITCH", null, ["Octave=+0|-2|-1|+1|+2", "Semi=+0|+3|+5|+7", r("Tune"), "Detune:.5", "Fine:.5"]], CP.SOURCE.SOUND[2]],
"ITS OWN": PROPRE_(),
"TWO SOUNDS": CP.SOURCE["TWO SOUNDS"],
},
FILTER: { FILTER: [["FILTER", "filtre", [r("Cutoff"), r("Reso", "Reso", "Resonance")]], ["SECOND FILTER, ANY MODEL", null, CP.FILTER.FILTER[2][2]], ["SECOND FILTER ENVELOPE", null, ["F2Env~Amount:.5", "F2Att~Attack:0", "F2Dec~Decay:.4", "F2Sus~Sustain:0", "F2Rel~Release:.35"]]] },
AMP: { ENVELOPE: [["ENVELOPE OF EACH KEY", "env", [r("Attack"), r("Decay"), r("Sustain"), r("Release")]], ["LEVEL", null, [r("Level", "GLevel", "Cloud"), "Level~Sound:.7", "Pan:.5", "Master*:.8"]]], "DRIVE + FOLD": [["DRIVE", "sature", [`DrvType~Type=${B(LI.drive)}`, "DrvPos~Place=PRE|POST", "Drive:0"]], ["FOLD", null, ["FoldT~Type=TRIANGLE|SINE|HALF|WRAP|STAGES", "FoldPl~Place=PRE|POST", "Fold~Amount:0", "Symm~Symmetry:.5", "FoldEnv~Envelope:.5", "FoldVel~Velocity:0"]]] },
FX: CP.FX,
MOD: { MOVES: [["THE HEAD WALKS", "marche", [r("Scan"), r("Drift", "Drift", "Slow Wave"), r("DriftRt", "DriftRt", "Its Speed")]], ["WHEEL", null, ["Wheel~Amount:0"]]] },
SEQ: { ...CP.SEQ, PLAY: [CP.SEQ.PLAY[0], CP.SEQ.PLAY[1], ["CHORDS UNDER THE PADS", null, ["Layout*=CHORDS|KEYS|1 FINGER|KEYS + GESTURES", ...CP.SEQ.PLAY[2][2].slice(1)]], CP.SEQ.PLAY[3]] },
},
depart: Object.assign(depart, { "pollen2.Seed": "GLASS", "pollen2.Sound": "Glass Cloud", "pollen2.Size": 0.7, "pollen2.Spray": 0.4, "pollen2.GOct": 0.3, "pollen2.Spread": 0.9, "pollen2.Attack": 0.55, "pollen2.Release": 0.75, "pollen2.Position": 0.62, "pollen.Position": 0.4, "pollen.Spray": 0.15, "pollen.Size": 0.62, "pollen.GDens": 0.6, "pollen.Attack": 0.45, "pollen.Release": 0.65, "pollen.Rate": "NORMAL", "pollen.EchoTime": "3/16", "pollen.ArpRate": "1/16", "pollen.Step": "1/16" }),
dessins: {
grain(x, y, w, h) { // la fenêtre de chaque grain, et combien se recouvrent
const s = V("Shape"), n = lim(Math.round(1 + V("GDens") * 7), 1, 8), l = lim(0.12 + 0.6 * V("Size"), 0.12, 0.72), F = (t) => { const d = Math.sin(Math.PI * t), c = lim(d * 3.2, 0, 1), f = Math.min(1, t * 26) * Math.exp(-t * 4.6); return s < 0.5 ? d * d * (1 - 2 * s) + c * 2 * s : c * (2 - 2 * s) + f * (2 * s - 1); }; let o = "";
for (let k = 0; k < n; k++) { const a = (1 - l) * (n > 1 ? k / (n - 1) : 0.5), d = trace(60, (u) => x + 6 + (w - 12) * (a + l * u), (u) => y + h - 8 - (h - 22) * F(u)); o += `<path d="${d}Z" fill="${K.cerne}" opacity="${k == n >> 1 ? 0.34 : 0.13}" pointer-events="none"/>` + L(d, K.cerne, k == n >> 1 ? 2.6 : 1.2, k == n >> 1 ? 1 : 0.5); } return o;
},
mange(x, y, w, h) { const n = 90, p = (w - 8) / n, mi = y + h / 2 + 6; let o = T(x + 6, y + 15, source_(), 12, DIM); for (let i = 0; i < n; i++) { const u = (i + 0.5) / n, q = Math.max(1.2, allure(u) * h * 0.36); o += R(x + 4 + i * p, mi - q, p - 1, 2 * q, 1, Math.abs(u - V("Position")) < 0.02 + V("Spray") / 2 ? K.haut : K.bas); } return o; },
marche(x, y, w, h) { const sc = V("Scan") * 2 - 1, d = V("Drift"), f = 0.6 + 5 * V("DriftRt"); return T(x + 6, y + 15, "position, over 4 bars", 11.5, DIM) + L(trace(200, (u) => x + 6 + (w - 12) * u, (u) => { let q = V("Position") + sc * u * 1.6 + d * 0.3 * Math.sin(2 * Math.PI * f * u); q = ((q % 1) + 1) % 1; return y + h - 6 - (h - 26) * q; }), K.cerne, 2.6); },
},
geste() { essaie({ ...vide(), on: 1, s: plume }, 4); },
remets() { for (const k in garde_) delete garde_[k]; },
seq: (q, v) => (v == "CLOUD" ? nuage(q) : null),
essai({ dit, clic, droit, tire, sur, but, ou, cel, molette, sons, remets }) {
e().vue = "CLOUD"; dessine(); const r_ = plan().seq, xo = r_.x + 184, wo = r_.w - 184, y = r_.y + 120;
clic(xo + wo * 0.75, y); dit("clic sur l'onde = la tête lit là", Math.abs(V("Position") - 0.75) < 0.01);
{ const s = V("Spray"); tire(xo + wo * 0.75, y, xo + wo * 0.75, y - 90); dit("tirer vers le haut = plus éparpillé, sans bouger la tête", V("Spray") > s + 0.2 && Math.abs(V("Position") - 0.75) < 0.01); } { const s = V("Size"); molette(xo + 300, y, -1); dit("molette = des grains plus longs", V("Size") > s); }
{ const p = ou("SHIMMER"), n = sons(); clic(p.x, p.y - 5); dit("un geste se tient à la souris", sons() > n && !tenu_(5)); droit(p.x, p.y - 5); dit("clic droit = il reste", !!tenu_(5)); droit(p.x, p.y - 5); dit("encore = il s'en va", !tenu_(5)); }
sur("STRETCH"); dit("STRETCH remplace les grains", V("Mode") == 1 && !!ou("x20")); sur("GRAINS"); S["pollen.From"].v = 2; dessine(); dit("une autre machine : il l'écoute", !!ou("LISTENING, 8 s")); S["pollen.From"].v = 0;
e().ed = 1; dessine(); dit("le son 2 a son nuage à lui", source_() == "GLASS"); e().ed = 0; sur("CHORDS"); dit("CHORDS : les accords de CANOPÉE", !!ou(nomAccord(ACC[0].n)));
},
cas: { etire() { e().vue = "CLOUD"; S["pollen.Mode"].v = 1; vaA("SOURCE", "WHAT IT EATS"); }, machine() { e().vue = "CLOUD"; S["pollen.From"].v = 2; tenus["pollen.G6"] = 1; vaA("MOD"); } },
};
}
