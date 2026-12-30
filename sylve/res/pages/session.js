const LM = {"roles": ["INTRO", "GROOVE", "BUILD", "DROP", "BREAK", "PEAK", "OUTRO", "AMBI"], "mesures": ["4/4", "3/4", "6/8", "12/8", "5/4", "7/8"], "gammes": ["Bright", "Warm", "Dreamy", "Floating", "Sad", "Dark", "Tense", "Old", "Locrian", "Mel Min", "Dor b2", "Lyd Aug", "Lyd Dom", "Mixo b6", "Loc n2", "SupLocr", "Harm Maj", "Dbl Harm", "Phry Dom", "Ukr Dor", "Hung Min", "Hung Maj", "Neap Min", "Neap Maj", "Min Pent", "Egyptian", "Man Gong", "Min Blue", "Maj Blue", "Bop Dom", "Bop Maj", "Bop Min", "Hirajosh", "In-Sen", "Iwato", "Kumoi", "Yo", "Pelog", "Persian", "Spanish", "Chromat", "Whole", "Dim H-W", "Dim W-H", "Augment", "Tritone", "Prometh", "Enigma"]};
{
// What the machine says (etat_): the machines `CO`, what each has and plays, the 32 scenes `SCE`, what the eight of the page shown ask of each machine `veut`, the macros. A gesture shows at
// once and asks the machine.
const B = (l) => l.join("|"), N8 = [0, 1, 2, 3, 4, 5, 6, 7], RO = LM.roles, GRAND = 14, TAGS = Array.from({ length: 32 }, (_, i) => "ABCD"[i >> 3] + ((i % 8) + 1));
let CO = [], SCE = [], veut = N8.map(() => []), joueS = -1, attS = -1, pageS = 0, de = 0, garde = null, xf = 0, versXf = 1, tireXf = false, tous = null;
const vue_ = () => CO.map((_, c) => c).slice(de, de + GRAND), num = (s) => pageS * 8 + s, SR = (s, k) => S["session" + (s ? s + 1 : "") + "." + k], memeRang = (c, s) => (CO[c].paged ? num(s) : s), dicte = (c, p) => (p < 0 ? "" : CO[c].paged ? TAGS[p] : String(p + 1));
const plein = (c, p) => p >= 0 && p < CO[c].n && ((CO[c].used >>> p) & 1) == 1, mot = (s, c) => { const v = veut[s][c]; return CO[c].n < 1 || v == -2 ? -1 : v == -1 || v == null ? memeRang(c, s) : v; }, nomS = (s) => (SCE[num(s)] || [""])[0], avec = (c) => CO.map((_, k) => k).filter((k) => k != c && CO[c].ch >= 0 && CO[k].ch == CO[c].ch);
const va_ = (c, p) => { CO[c].next = p; if (p < 0) CO[c].cur = -1; demande("pattern", p, String(c)); }, lance = (s) => { e().ed = s; attS = num(s); demande("launch", num(s)); }, donne = (s, c, v) => { veut[s][c] = v; demande("cell", v, c + " " + num(s)); };
const bpmDe = (s) => { const z = SCE[num(s)]; return z && z[3] ? (z[3] / 10).toFixed(z[3] % 10 ? 1 : 0) : ""; }, cleDe = (s) => { const z = SCE[num(s)]; return z && z[1] >= 0 ? NOTES_[z[1]] + " " + LM.gammes[z[2]] : ""; }, NOTES_ = ["C", "C♯", "D", "E♭", "E", "F", "F♯", "G", "A♭", "A", "B♭", "B"];
const mene = (s) => { const z = SCE[num(s)]; if (!z || z[7] < 0) return ""; return `x${z[10]} → ${z[8] ? "ANY" : TAGS[z[7]]}` + (z[9] >= 0 && z[11] < 100 ? ` ${z[11]}% / ${TAGS[z[9]]}` : ""); };
const ouvreM = (c) => demande("machine", 0, String(c)), vide = (c, p) => { if (p >= 0) demande("clearit", p, String(c)); }, colle = (c, s) => { if (garde && garde[0] == c && garde[1] >= 0 && CO[c].copie && garde[1] != memeRang(c, s)) { demande("copyto", memeRang(c, s), c + " " + garde[1]); donne(s, c, -1); } };
const autres = (c, s) => { const p = mot(s, c), l = []; for (let k = 0; k < CO[c].n; k++) if (plein(c, k) && k != p) l.push(k); return l; };
function menuCase(c, s, X, Y) {
const p = mot(s, c), l = autres(c, s).slice(0, 8), n = l.length; return () => { menu = { x: X + 30, y: Y + 10, w: 214, o: ["Play it now", "Keep quiet in this scene", "Same row as the scene", "Copy", "Paste", ...l.map((k) => `Play pattern ${dicte(c, k)} here`), "Clear this pattern", "Open " + CO[c].nom, ...(plein(c, p) ? ["Initialize"] : [])], i: -1, f: (i) => { if (!i) va_(c, p); if (i == 1) donne(s, c, -2); if (i == 2) donne(s, c, -1); if (i == 3) garde = [c, p]; if (i == 4) colle(c, s); if (i > 4 && i < 5 + n) donne(s, c, l[i - 5]); if (i == 5 + n || i == 7 + n) vide(c, p); if (i == 6 + n) ouvreM(c); } }; };
}
const mesures = (w) => ({ xg: 176, xd: 150, ht: 54, pw: (w - 326) / Math.max(6, vue_().length) }), macros = N8.map((i) => "Macro " + (i + 1));
// the settings of a scene, in the order of the machine (SceneTell, from TELL_ROLE): its number, what it is there, from a place of the page and back
const role = (n) => { const i = RO.findIndex((r) => n == r || (n.indexOf(r) == 0 && /^\s?\d+$/.test(n.slice(r.length)))); return n == "" ? 0 : i >= 0 ? i + 1 : RO.length + 1; }, id_ = (v) => v;
const DIT = { Role: [0, (z) => role(z[0]), id_, id_, (v) => v - 1], Root: [1, (z) => z[1] + 1, id_, id_, (v) => v - 1], Mood: [2, (z) => z[2], id_, id_, id_], Ramp: [3, (z) => z[4], id_, id_, id_], Bpm: [4, (z) => (z[3] ? z[3] : undefined), (v) => Math.round(200 + 2800 * v), (x) => (x - 200) / 2800, id_], Meter: [5, (z) => z[5] + 1, id_, id_, (v) => v - 1], KeepMute: [7, (z) => z[6], id_, id_, id_],
Next: [8, (z) => (z[8] ? 33 : z[7] + 1), id_, id_, (v) => v - 1], Times: [9, (z) => z[10], (v) => 1 + Math.round(15 * v), (x) => (x - 1) / 15, id_], Else: [10, (z) => z[9] + 1, id_, id_, (v) => v - 1], Chance: [11, (z) => z[11], (v) => Math.round(100 * v), (x) => x / 100, id_] };
const CASE_ = { Role: 0, Root: 1, Mood: 2, Ramp: 4, Bpm: 3, Meter: 5, KeepMute: 6, Next: 7, Times: 10, Else: 9, Chance: 11 };
function accorde() {
NEUVES.session.ong.FOLLOWS["WHAT COMES NEXT"][0][0] = "AFTER " + TAGS[num(e().ed)];
if (!SCE.length) return;
for (const s of N8) {
const z = SCE[num(s)], q = String(num(s)), a = SR(s, "Role"); a.o = ["NO NAME", ...RO, ...(role(z[0]) > RO.length ? [z[0]] : [])];
for (const k in DIT) { const [n, vaut, lit, mis, dit_] = DIT[k]; tiens("session" + (s ? s + 1 : "") + "." + k, q, vaut(z), lit, mis, (x) => { const v = dit_(x); if (k == "Role") { if (v >= RO.length) return; z[0] = v < 0 ? "" : RO[v]; } else if (k == "Next") { z[8] = v == 32 ? 1 : 0; z[7] = v == 32 ? Math.max(0, z[7]) : v; } else z[CASE_[k]] = v; demande("setting", v, num(s) + " " + n); }); }
tiens("session" + (s ? s + 1 : "") + ".KeepBpm", q, z[3] ? 1 : 0, id_, id_, (v) => { z[3] = v ? Math.round(200 + 2800 * SR(s, "Bpm").v) : 0; if (v) demande("setting", 0, num(s) + " 6"); else demande("setting", 0, num(s) + " 4"); });
}
["OnBar", "SceneMut", "KeepFx", "Soft"].forEach((k, i) => tiens("session." + k, "", tous.all[i], id_, id_, (v) => { tous.all[i] = v; demande("switch", v, String(i)); }));
tiens("session.PassBars", "", tous.pass, (v) => 1 + Math.round(15 * v), (x) => (x - 1) / 15, (v) => { tous.pass = v; demande("setting", v, "0 12"); });
N8.forEach((i) => { S["session.Mac" + (i + 1)].n = tous.macros[i][0]; tiens("session.Mac" + (i + 1), "", tous.macros[i][1], (v) => Math.round(100 * v), (x) => x / 100, (v) => { tous.macros[i][1] = v; demande("macro", v, String(i)); }); });
}
NEUVES.session = {
nom: "SESSION", teinte: "#EDE3CC", n: 8, son: N8.map((s) => "SCENE " + (s + 1)), vues: ["SCENES"], sansJeu: 1, sansScene: 1, ditVues: {},
huit: N8.map((i) => `Mac${i + 1}~${macros[i]}`),
aide: { SCENE: "what the open scene keeps", FOLLOWS: "what comes after it, on its own", MAKE: "make another scene out of this one", ALL: "what counts for every scene" },
gestes: { motif: ["SCENE ▾", ["Copy", "Paste", "Double all its patterns", "Everything on the same row", "Empty it"], null, "The open scene: copy it, put it back on one row, empty it"], gen: null, qui: ["Scenes land on the bar", ["Scenes wait for each pattern", "Scenes land on the bar"], "When a launched scene is heard", "OnBar"], sons: ["SETS ▾", ["Keep the whole rack as a set", "My sets..."], () => {}, "Keep the whole rack in one gesture, or play one of your sets"] },
ong: {
SCENE: {
"WHO PLAYS": "quiJoue",
"NAME + KEY": [["ITS NAME", null, ["Role~Name=NO NAME|" + B(RO), "SuCalled~Type It^"]], ["THE KEY IT BRINGS", null, ["Root~Key=KEEP|C|C♯|D|E♭|E|F|F♯|G|A♭|A|B♭|B", "Mood~Scale=" + B(LM.gammes)]], ["THE TEMPO IT BRINGS", null, ["KeepBpm~Changes It!0", "Ramp~Gets There=AT ONCE|IN 1 BAR|IN 2 BARS|IN 4 BARS|IN 8 BARS|IN 16 BARS|IN 32 BARS", "Meter~Meter=KEEP|" + B(LM.mesures), "Bpm~Tempo:.3571", "BpmNow~The Tempo Now^"]], ["ALL OF IT", null, ["AllKeep~Bring Nothing^"]], ["ITS MUTES", null, ["KeepMute~Brings Its Mutes!0"]]],
},
FOLLOWS: { "WHAT COMES NEXT": [["AFTER A1", "suite", ["Next~Then=" + B(["NOTHING", ...TAGS, "ANY OF THEM"]), "Else~Or Else=" + B(["NOTHING", ...TAGS]), "Times~How Many Times:0", "Chance~Chance Of The First:1"]], ["ONE PASS (for every scene)", "duration", ["PassBars*~Bars:.2"]]] },
MAKE: { "ANOTHER FROM IT": [["COPY THIS SCENE INTO THE NEXT EMPTY ONE, AS A", null, RO.map((r) => `Do${r}~${r}^`)], ["OR", null, ["Snap~What Plays Now^"]]] },
ALL: { "HOW THEY LAND": [["TOGETHER OR NOT", null, ["OnBar*~All On The Bar!1", "SceneMut*~Bring Mutes Back!1", "KeepFx*~Keep The Effects Too!0"]], ["RACK MACROS", null, ["Soft*~Take Over Softly!1"]]], MACROS: [["EIGHT MACROS: ONE KNOB, SEVERAL MACHINES", null, N8.map((i) => `Mac${i + 1}*~${macros[i]}:0`)]] },
},
sansDefil: () => true, enRangs: () => false, ligne: () => SEQ.A, scene: () => joueS + 1, choisi: () => num(e().ed),
valeur: (k, v) => ({ Times: () => "x" + (1 + Math.round(v * 15)), PassBars: () => 1 + Math.round(v * 15) + " bars", Bpm: () => (20 + 280 * v).toFixed(1).replace(".0", "") }[k] || (() => null))(),
visibles(ks) { const s = e().ed; return ks.filter((k) => !((k == "Mood" && !SR(s, "Root").v) || (/^(Bpm|Ramp)$/.test(k) && !SR(s, "KeepBpm").v) || ((k == "Else" || k == "Times") && !SR(s, "Next").v) || (k == "Chance" && !(SR(s, "Next").v && SR(s, "Else").v)))); },
etat_(j) {
CO = j.cols.map((l) => { const c = connue(l[0]); return { nom: c[0], co: c[1], ch: l[1], muet: l[2], bruit: l[3], n: l[4], used: l[5], cur: l[6], next: l[7], stop: l[8], copie: l[9], paged: l[10], loops: l[11] }; });
SCE = j.scenes; veut = j.cells; joueS = j.plays; attS = j.waits; if (pageS != j.page) { pageS = j.page; } tous = j; if (!tireXf) xf = j.to >= 0 ? j.fade / 100 : 0; if (j.to >= 0) versXf = j.to; de = lim(de, 0, Math.max(0, CO.length - GRAND));
},
barre(q) {
accorde();
const { x, y } = q; let o = N8.slice(0, 4).map((p) => bouton(x + p * 46, y, 42, 28, "ABCD"[p], pageS == p, () => { pageS = p; demande("page", p); }, { s: 14, h: "Page " + "ABCD"[p] + ": eight more scenes" })).join(""); const n = CO.filter((c) => c.cur >= 0).length, nj = joueS >= 0 && SCE[joueS] ? SCE[joueS][0] : ""; o += T(x + 204, y + 19, joueS < 0 ? "NO SCENE YET" : "SCENE " + TAGS[joueS] + (nj ? "  " + nj : ""), 14, K.txt) + T(x + 360, y + 19, n + (n == 1 ? " machine plays" : " machines play"), 13, DIM);
o += bouton(x + 484, y, 172, 28, "KEEP WHAT PLAYS NOW", 0, () => demande("keepnew", -1), { s: 12.5, h: "Make a scene of what you hear, in the first empty one" }) + bouton(x + 662, y, 126, 28, "BACK AS STORED", 0, () => demande("stored", num(e().ed)), { s: 12.5, h: "The open scene, its patterns as they were kept" }) + bouton(x + 794, y, 84, 28, "STOP ALL", 0, () => demande("stopall"), { s: 12.5, h: "Every machine that can be silent goes silent" });
const X = x + 930, w = 460; o += T(X, y + 19, "NOW", 12.5, DIM) + zone({ h: "Move by hand from the present sound to that of another scene. All the way: it is launched.", v0: () => xf, tire: (dy, dx, z) => { tireXf = true; xf = lim(z.v0 + dx / (w - 24), 0, 1); demande("fade", Math.round(1000 * xf), String(versXf)); }, fin: () => { if (!tireXf) return; tireXf = false; demande("fade", 0, "end"); if (xf > 0.9 || xf < 0.1) xf = 0; } }, R(X + 40, y + 2, w, 24, 12, K.noir) + (xf > 0.01 ? R(X + 42, y + 4, 20 + (w - 24) * xf, 20, 10, K.acc, 'opacity=".55"') : "") + R(X + 42 + (w - 24) * xf, y + 1, 20, 26, 7, INK), "ew");
const noms = TAGS.map((t, i) => t + "  " + ((SCE[i] || [""])[0] || "SCENE")); return o + liste(X + 52 + w, y, 156, 28, noms[versXf], MENU(X + 52 + w, y, 156, noms, (i) => { versXf = i; }, versXf), { s: 13, h: "Towards which scene" });
},
tete(q) { const l = (q.w - 7 * 6) / 8; return N8.map((s) => { const X = q.x + s * (l + 6), on = e().ed == s; return zone({ clic: () => { e().ed = s; }, h: "Set up scene " + TAGS[num(s)] }, R(X, q.y, l, 32, 8, on ? K.sel : "url(#tch)", on ? `stroke="${K.acc}" stroke-width="1.6"` : "") + T(X + 12, q.y + 21, TAGS[num(s)], 14.5, joueS == num(s) ? "#8CD870" : on ? K.txt : INK) + T(X + 40, q.y + 21, nomS(s) || "no name", 13.5, nomS(s) ? INK : FAINT) + T(X + l - 12, q.y + 21, bpmDe(s) || cleDe(s), 12, DIM, "end")); }).join(""); },
seq(q) {
accorde();
const { x, y, w, h } = q, { xg, xd, ht, pw } = mesures(w), ph = (h - ht) / 8, V_ = vue_(); let o = "";
if (!CO.length) return T(x + w / 2, y + h / 2, "No machine yet: add one, it gets a column here", 15, DIM, "middle");
if (CO.length > GRAND) o += bouton(x + 5, y + 10, 78, 28, "◂", 0, () => { de = Math.max(0, de - GRAND); }, { s: 13, h: "The machines before", dim: de < 1 }) + bouton(x + 88, y + 10, 78, 28, "▸", 0, () => { de = Math.min(CO.length - GRAND, de + GRAND); }, { s: 13, h: "The machines after", dim: de >= CO.length - GRAND });
V_.forEach((c, i) => {
const z = CO[c], n = z.nom, co = z.co, X = x + xg + i * pw, sonne = z.bruit && !z.muet, av = avec(c); o += zone({ clic: () => ouvreM(c), h: "Open " + n }, R(X + 2, y, pw - 4, ht - 5, 9, "url(#tir)") + R(X + 10, y + 3, pw - 20, 3, 1.5, co) + T(X + 11, y + 21, n, n.length > 7 ? 12 : 13.5, z.muet ? FAINT : co) + (sonne ? C(X + pw - 13, y + 16, 4, co, joue >= 0 && joue % 4 == 0 ? "" : 'opacity=".45"') : ""));
o += zone({ clic: () => demande("channel", 0, String(c)), h: z.ch < 0 ? n + " has no channel of the mixer" : `${n} goes out on channel ${z.ch + 1}` + (av.length ? ", with " + av.map((k) => CO[k].nom).join(" and ") + ": the scene chooses which one plays" : "") + ". Click: another channel; a channel already taken puts them together." }, R(X + 8, y + 26, pw - 42, 19, 5, av.length ? mel(K.noir, CO[Math.min(c, ...av)].co, 0.45) : K.noir) + T(X + 14, y + 40, z.ch < 0 ? "-" : "CH " + (z.ch + 1), 11.5, av.length ? INK : DIM) + T(X + pw - 40, y + 39, "▾", 9, DIM, "end")) + bouton(X + pw - 31, y + 26, 24, 19, "M", z.muet, () => { z.muet = z.muet ? 0 : 1; demande("mute", 0, String(c)); }, { s: 11, h: "Mute " + n });
});
N8.forEach((s) => {
const Y = y + ht + s * ph, on = e().ed == s, la = joueS == num(s), vient = attS == num(s) && !la, co = la ? "#8CD870" : K.acc; o += zone({ clic: () => { e().ed = s; }, h: "Set up this scene" }, R(x, Y, w, ph - 3, 9, on ? K.c1 : s % 2 ? "transparent" : K.c2, on ? `stroke="${K.acc}" stroke-width="1.3" stroke-opacity=".7"` : ""), "b");
o += zone({ clic: () => lance(s), h: "Launch scene " + TAGS[num(s)] + " on every machine" }, R(x + 5, Y + 4, xg - 12, ph - 11, 8, la ? "#8CD870" : "url(#tch)", vient && joue % 4 < 2 ? 'stroke="#8CD870" stroke-width="2"' : "") + `<path d="M${x + 17} ${f1(Y + ph / 2 - 8)}l11 6.5l-11 6.5z" fill="${la ? "#14200A" : co}"/>` + T(x + 42, Y + ph / 2 + 4, TAGS[num(s)], 15, la ? "#14200A" : INK) + T(x + 76, Y + ph / 2 + 4, nomS(s), 13.5, la ? "#14200A" : DIM));
V_.forEach((c, i) => {
const z = CO[c], n = z.nom, co_ = z.co, X = x + xg + i * pw, p = mot(s, c), pl = plein(c, p), jo = p >= 0 && z.cur == p && (la || veut[s][c] == -1), at = p >= 0 && z.next == p && !jo, au = p >= 0 && p != memeRang(c, s), live = !pl && p >= 0 && z.bruit && !z.muet && /^(BRUME|FRICHE)/.test(n) && (jo || (z.cur < 0 && (la || (joueS < 0 && on))));
o += zone({ glisse: pl ? { quoi: { c, p }, nom: `${n} ${dicte(c, p)}` } : null, recoit: (g) => { if (g.c != c || g.p == memeRang(c, s)) return; if (!plein(c, memeRang(c, s)) && z.copie) { garde = [c, g.p]; colle(c, s); } else donne(s, c, g.p); }, clic: () => { e().ed = s; if (p < 0 || p >= z.n) return; va_(c, jo && pl && z.stop ? -1 : p); }, menu: menuCase(c, s, X, Y), h: live ? "Playing live. Store the scene to keep it." : !z.n ? `${n} has no patterns: a scene leaves it as it is.` : p < 0 ? `${n} is silent in this scene. Right click: let it play.` : pl ? `${n} plays its pattern ${dicte(c, p)}. Click: play it, stop it; drag: into another scene; right click: Initialize and more.` : `${n} has nothing in its pattern ${dicte(c, p)}. Click to open it empty, or drop a pattern here.` }, R(X + 3, Y + 4, pw - 6, ph - 11, 7, jo ? mel(K.noir, co_, 0.42) : pl ? mel(K.noir, co_, 0.16) : K.noir, jo ? `stroke="${co_}" stroke-width="1.8"` : at && joue % 4 < 2 ? 'stroke="#FFF" stroke-width="1.8"' : "") + (live ? T(X + pw / 2, Y + ph / 2 + 5, "LIVE", 12, co_, "middle") : pl ? T(X + pw / 2, Y + ph / 2 + 5, dicte(c, p), 15, z.muet ? FAINT : jo ? INK : au ? K.txt : co_, "middle") : "") + (z.n && veut[s][c] == -2 ? R(X + pw / 2 - 5, Y + ph / 2 - 7, 10, 10, 2, FAINT) : ""), "n");
});
const XD = x + w - xd + 8, a = mene(s), c = cleDe(s), b = bpmDe(s); o += T(XD, Y + ph / 2 + (ph > 40 ? -4 : 4), a || "stays", 13, a ? INK : FAINT) + (b || c ? T(x + w - 10, Y + ph / 2 + (ph > 40 ? 13 : 4), [c, b].filter(Boolean).join("  "), 12, K.txt, "end") : "");
});
return o;
},
quiJoue(x, y, w, h) { // by machine: its row, another pattern, or silence; the machines of one channel are side by side
const s = e().ed, ordre = CO.map((_, c) => c).filter((c) => CO[c].n > 0).sort((a, b) => (CO[a].ch < 0 ? 99 : CO[a].ch) - (CO[b].ch < 0 ? 99 : CO[b].ch) || a - b).slice(0, 18), n = ordre.length > 12 ? 9 : 6, pw = w / n, ph = h / 2; let o = "";
ordre.forEach((c, i) => {
const X = x + (i % n) * pw, Y = y + Math.floor(i / n) * ph, { nom: nn, co } = CO[c], p = mot(s, c), v = veut[s][c], pl = plein(c, p), l = [...new Set([...autres(c, s), ...(v >= 0 ? [v] : [])])].sort((a, b) => a - b), av = avec(c), hb = Math.min(26, (ph - 32) / 2 - 4);
const dit_ = v == -2 ? "QUIET" : v == -1 ? (pl ? "ITS ROW, " + dicte(c, p) : "NOTHING HERE") : "PATTERN " + dicte(c, p), choix = ["QUIET", "ITS OWN ROW", ...l.map((k) => "PATTERN " + dicte(c, k)), "Play it now", "Copy", "Paste", "Clear this pattern", "Open " + nn], fais = (i) => { if (!i) va_(c, p); if (i == 1) garde = [c, p]; if (i == 2) colle(c, s); if (i == 3) vide(c, p); if (i == 4) ouvreM(c); };
o += R(X + 2, Y + 2, pw - 6, ph - 5, 9, "url(#tir)", pl ? `stroke="${co}" stroke-width="1.2" stroke-opacity=".7"` : "") + C(X + 16, Y + 17, 5.5, pl ? co : "none", `stroke="${co}" stroke-width="2"`) + T(X + 29, Y + 22, nn, 13.5, pl ? INK : DIM) + T(X + pw - 14, Y + 22, CO[c].ch < 0 ? "" : "CH " + (CO[c].ch + 1), 11.5, av.length ? CO[Math.min(c, ...av)].co : FAINT, "end");
o += bouton(X + 9, Y + 31, 62, hb, v == -2 ? "QUIET" : "PLAYS", v != -2, () => donne(s, c, v == -2 ? -1 : -2), { s: 11.5, h: nn + (v != -2 ? " plays in this scene: silence it" : " is silent in this scene: let it play") }) + liste(X + 76, Y + 31, pw - 90, hb, dit_, MENU(X + 76, Y + 31, 150, choix, (z) => { if (z > 1 + l.length) return fais(z - 2 - l.length); donne(s, c, !z ? -2 : z == 1 ? -1 : l[z - 2]); }, v == -2 ? 0 : v == -1 ? 1 : 2 + l.indexOf(v)), { s: 11.5, h: "What " + nn + " plays in scene " + TAGS[num(s)] });
});
return o;
},
dessins: {
duration(x, y, w, h) {
const t = 1 + Math.round(15 * SR(e().ed, "Times").v), b = 1 + Math.round(15 * S["session.PassBars"].v);
return T(x + w / 2, y + h / 2 + 5, t + " x " + b + " = " + t * b + (t * b == 1 ? " bar" : " bars"), 15, INK, "middle");
},
suite(x, y, w, h) { const s = e().ed, z = SCE[num(s)] || ["", -1, 0, 0, 0, -1, 0, -1, 0, -1, 1, 100], n = z[7] >= 0, a = z[9] >= 0 && !z[8], t = z[10], ch = a ? z[11] / 100 : 1, cy = y + h / 2, rond = (X, Y, t_, c, r = 17) => C(X, Y, r, c == INK ? "none" : c, `stroke="${c}" stroke-width="2"`) + T(X, Y + 5, t_, 14, c == INK ? INK : "#14100B", "middle"), X2 = x + w - 26; let o = rond(x + 28, cy, TAGS[num(s)], K.acc, 20); for (let k = 1; k < Math.min(t, 6); k++) o += `<circle cx="${x + 28}" cy="${cy}" r="${20 + k * 4}" fill="none" stroke="${K.acc}" stroke-width="1" opacity="${0.6 - k * 0.09}"/>`; if (!n) return o + T(x + w / 2 + 20, cy + 5, "stays on this one", 13, DIM, "middle"); const y1 = a ? y + h * 0.27 : cy; o += L(`M${x + 54} ${cy}C${x + w / 2} ${cy} ${x + w / 2} ${y1} ${X2 - 22} ${y1}`, K.acc, 1.5 + 3 * ch) + rond(X2, y1, z[8] ? "?" : TAGS[z[7]], INK, 17); if (a) o += L(`M${x + 54} ${cy}C${x + w / 2} ${cy} ${x + w / 2} ${y + h * 0.73} ${X2 - 22} ${y + h * 0.73}`, K.fil, 1.5 + 3 * (1 - ch)) + rond(X2, y + h * 0.73, TAGS[z[9]], INK, 17); return o; } },
tag: () => TAGS[num(e().ed)],
remets() { CO = []; SCE = []; veut = N8.map(() => []); joueS = attS = -1; de = 0; garde = null; xf = 0; tous = null; },
};
}
