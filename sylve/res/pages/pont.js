// Between a page and its machine. The page keeps its own picture of the machine (S: the settings, SEQ and ACC: the
// steps); this fills it from the real one, and sends back what a gesture changed. In place of the sound of the try.
const ac = hollow(), SP = 0.125, hz = (s) => 32.703 * 2 ** (s / 12), lignes = {}, sortie = ac;
let marche = false, sale = true;
const moteur = () => {}, notePoly = () => {}, coupBasse = () => {}, mouv = () => 0;
const secours = (k) => S[k] || { v: 0.4, mv: [] }, reg = (k, n) => (n && n.k && k in n.k ? n.k[k] : secours(k).v);
const nomLigne = () => (lignesPage().find((q) => q[1] == ligneOuverte()) || ["A"])[0];
const essaie = (n) => (comme("foret") ? sylve.hear("T", e().ed, n.v || 96) : sylve.hear(nomLigne(), n.s, n.v || 96));
const essaieA = (a) => a.n.forEach((s) => sylve.hear("C", s, a.v || 96));
const coup = (t, n) => sylve.hear("T", t, (n && n.v) || 96);
const lecture = () => {};

// --- the settings. LIENS (liens.js): machine -> id on the page -> key in the machine's own table (core/Editor.hpp).
let bruitB = null, cells = [], geste = 0, roue_ = 0, dernierK_ = "", neuf_ = false, enMain = null, enMain_ = false;
let enVue = 0, vueEcrit = ""; // the page draws, or asks what this sound has: nothing goes to the machine; what tried to (tests/pages/pages.mjs)
let elPlus = 0, elVu = -1, elDit = -1, elNb = 1; // the elements of its panel: one more where the first is the machine itself (LIANE)
const MV_ = [{ s: "LINK", a: 0.2 }], RIEN_ = [];
const cleDe = (q) => q.key + "/" + q.el;
/// An id of the page, "racine2.Cutoff": its element (1), its name.
let parCle = {}; // the cells of the machine by key/element
const coupe = (k) => { const a = /^([a-z]+)(\d*)\.(.+)$/.exec(k); return a ? [a[1], a[2] ? +a[2] - 1 : 0, a[3]] : null; };
/// The lists whose lines are the 16 places of the machines: each says the one that is there (its words: "5 Liane", "slot8 -"), read
/// again once a second at most. The other lines keep the words of the page.
const NOMMEES_ = { recolte: "Source", graine: "ResSrc", brume: "AbsFrom", friche: "AbsFrom" };
const nommePlaces = (a) => {
  let base = a.o, l = base, t = -1e9;
  Object.defineProperty(a, "o", { configurable: true, enumerable: true, set: (z) => { base = l = z; t = -1e9; }, get: () => {
    const x = sylve.now(), c = a.lien; if (!c || x - t < 1000) return l; t = x; const vus = {};
    return (l = base.map((w, i) => {
      const p = /^(slot)?(\d+) (.+)$/i.exec(String(sylve.words(c.n, c.min + i))); if (!p) return w; if (p[3] == "-" || p[1]) return "NO MACHINE " + p[2];
      const n = propreT(connue(p[3])[0]).toUpperCase(); vus[n] = (vus[n] || 0) + 1; return vus[n] > 1 ? n + " " + vus[n] : n;
    }));
  } });
};
/// The page reads and writes S[k].v as it always did, 0..1 for a knob, the position for a list; behind it, the machine.
let motsAutres = [];
/// `k`, the Filter of a sound of RACINE or SPORE, is not the one heard: the sound goes through its own (FltOwn).
const horsListe = (k) => { const a = S[k], f = a && a.lien && /^[AB]_FILTER$/.test(a.lien.key) && S[k.replace(/\w+$/, "FltOwn")]; return !!f && !!f.lien && !f.v && !sansEffet(k.replace(/\w+$/, "FltOwn")); };
function relie(k, c) {
  const a = S[k], id = coupe(k)[2], n = c.n, l = Math.round(c.max - c.min) + 1, N = () => (a.t == ":" ? 0 : a.t == "=" && a.o ? a.o.length : 2);
  const vers = (v, q) => { const r = rangDe(m, id, a, q); return r ? (a.rl ? Math.max(0, a.rl.indexOf(rangVers(r, v, q, N()))) : rangVers(r, v, q, N())) : a.t != ":" ? Math.round(v - q.min) : q.max > q.min ? (v - q.min) / (q.max - q.min) : 0; };
  const de = (v, q) => { const r = rangDe(m, id, a, q); return r ? rangDonne(r, a.rl ? a.rl[v] : v, q, N(), sylve.value(q.n)) : a.t == ":" ? q.min + v * (q.max - q.min) : q.min + v; };
  if (!a.pose && !coupe(k)[1] && a.t == "=" && a.o && a.o.length == l && (RANGS[m] || {})[id] !== 0 && !rangDe(m, id, a, c)) { // the page keeps its own words: the log says those that are not the machine's
    const w = a.o.map((_, i) => String(sylve.words(n, c.min + i))), nu = (t) => String(t).replace(/&amp;/g, "&").toLowerCase().replace(/[^a-z0-9+&]/g, ""), d = w.map((t, i) => (nu(t) == nu(a.o[i]) ? "" : a.o[i] + "=" + t)).filter(Boolean);
    if (d.length) motsAutres.push(id + " (" + d.join(", ") + ")");
  }
  if (a.f) a.f = a.rl = null; // a setting of the sound's own (visibles, N1 to N6): another table, its words are read again
  a.lien = c; a.n = a.n || c.name;
  if (m == "epine" && (id == "Folder" || id == "File")) {
    a.o = [""];
    a.shelf = (x, y) => M().shelf(k, x, y);
  } else if (a.t == "=" && (!a.o || (RANGS[m] || {})[id] === 0 || (!rangDe(m, id, a, c) && a.o.length != l))) a.o = Array.from({ length: Math.min(128, l) }, (_, i) => sylve.words(n, c.min + i));
  if (NOMMEES_[m] == id && !a.places) { a.places = 1; nommePlaces(a); }
  a.d = vers(c.def, c);
  Object.defineProperty(a, "mv", { configurable: true, get: () => MVS[k] || (a.lien && sylve.marks(a.lien.n) & 2 ? MV_ : RIEN_) }); // something moves it: a link, a lane, a step
  if (a.pose) return; // tied already: the table was made again
  a.pose = 1;
  Object.defineProperty(a, "v", { configurable: true, enumerable: true,
    get: () => { const q = a.lien; return !q ? a.d : enMain && enMain.k == k ? enMain.v : vers(sylve.value(q.n), q); },
    set: (v) => { if (!enVue && horsListe(k) && Math.abs(a.v - v) < 1e-7) { S[k.replace(/\w+$/, "FltOwn")].v = 1; return; } // the filter it stands on, on a voice that goes through its own: the machine opens by itself for any other
      if (!a.lien || typeof v != "number" || v !== v) return;
      const level = /^rosee[2-8]?\.(BodyKind|BType|DropKind)$/.test(k) && S[k.replace(/\w+$/, /DropKind$/.test(k) ? "Drop" : "Body")];
      const lift = level && level.lien && level.v == 0;
      if (!lift && Math.abs(a.v - v) < 1e-7) return;
      if (enVue) { vueEcrit += k + " "; return; }
      if (!enMain_ && dernierK_ != k) sylve.end(), neuf_ = true;
      dernierK_ = k; enMain = { k, v, t: sylve.now() };
      if (lift) { sylve.set(level.lien.n, level.de(0.65), neuf_ ? 1 : 0); neuf_ = false; }
      sylve.set(a.lien.n, de(v, a.lien), neuf_ ? 1 : 0); neuf_ = false; } });
  Object.defineProperty(a, "vers", { value: (v) => vers(v, a.lien) });
  Object.defineProperty(a, "de", { value: (v) => de(v, a.lien) });
}
/// The sound of a track of FORET as the machine has it: `f` the place of its family, `v` its voice, `l` the voices of the family.
const VOIX_ = {}, motDe = (t) => String(t).toLowerCase().replace(/(^|[ .\-\/+])([a-z])/g, (_, a, b) => a + b.toUpperCase());
const voixDe = (f) => {
  if (!VOIX_[f]) {
    const r = String(sylve.act("findVoices", "", f));
    if (r[0] == "1" && r.length > 1) VOIX_[f] = JSON.parse(r.slice(1));
    else { const v = String(sylve.act("voices", "", f)); VOIX_[f] = [-1, v.length > 1 && v[0] == "1" ? JSON.parse(v.slice(1)) : []]; }
  }
  return VOIX_[f];
};
laVoix = (t) => {
  const cf = parCle[(t + 1) + "_family/" + t], cv = parCle[(t + 1) + "_voice/" + t]; if (!cf || !cv) return null;
  const f = Math.round(sylve.value(cf.n)), v = Math.round(sylve.value(cv.n));
  return { f, fam: String(sylve.words(cf.n, f)), v, nom: String(sylve.words(cv.n, v)), l: voixDe(f)[1], sample: voixDe(f)[0],
    familles: () => Array.from({ length: Math.round(cf.max - cf.min) + 1 }, (_, i) => String(sylve.words(cf.n, i))),
    famille: (i) => { sylve.set(cf.n, i, 1); sylve.end(); entendre(t); }, voix: (i) => { sylve.set(cv.n, i, 1); sylve.end(); entendre(t); } };
};
const entendre = (t) => setTimeout(() => coup(t, { v: 100 }), 60); // the machine takes the sound first
/// A list of the sound's own (N1 to N6 of RACINE and SPORE): the machine turns it as a knob, `rl` is the place of each word on
/// its travel. A list that grew has its last ones before the first.
motsNatifs = (a) => {
  a.rl = null; const c = a.lien, n = a.o.length; if (!c || a.t != "=" || n < 2) return;
  const la = a.o.map((_, i) => propreT(sylve.words(c.n, c.min + (i / (n - 1)) * (c.max - c.min)))), rl = a.o.map((w) => la.indexOf(w)); if (la.some((w) => !w)) return;
  if (rl.some((i, j) => i < 0 || rl.indexOf(i) != j)) a.o = la; else a.rl = rl;
};
/// The machine says it (its facade's `idle`): what this sound does not read now.
sansEffet = (k) => { const c = S[k] && S[k].lien; return !!c && (!!(sylve.marks(c.n) & 4) || (m == "foret" && attendForet(k))); }; // FORET, AMP: no envelope, its Decay waits
/// The machine's table, new or made again. Gives back the ids of the page tied to nothing.
function pageCells(texte_) {
  cells = JSON.parse(texte_).map((q, n) => ({ n, key: q[0], name: q[1], page: q[2], enc: q[3], el: q[4], min: q[5], max: q[6], def: q[7], pas: q[8], common: q[9] }));
  const par = {}, sans = []; let plus = 0, nb = 1;
  for (const c of cells) if (!(cleDe(c) in par)) par[cleDe(c)] = c;
  parCle = par;
  for (const k in S) {
    const a = coupe(k); if (!a || a[0] != m) continue;
    nb = Math.max(nb, a[1] + 1);
    const c = typeof LIENS == "undefined" ? null : lieA(par, m, a[2], a[1]);
    if (m == "foret" && /^X\d+$/.test(a[2])) S[k].voixF = "", S[k].t = ":", S[k].rang = null, S[k].n = c ? motDe(c.name) : ""; // the controls of a voice wear its own names; those it has not are not shown
    if (c) { relie(k, c); if (a[1]) plus = Math.max(plus, c.el - a[1]); } else { S[k].lien = null; sans.push(k); } // another engine: the id must not write in the cell of another one
  }
  // a button held (^): the machine hears it go down and up, however short the click
  for (const k in S) if (S[k].t == "^" && S[k].lien && !S[k].tient) { S[k].tient = 1; let v = 0; Object.defineProperty(tenus, k, { configurable: true, enumerable: true, get: () => v, set: (z) => { z = z ? 1 : 0; if (z == v) return; v = z; if (S[k].lien) sylve.set(S[k].lien.n, z, 1); } }); }
  elPlus = plus; elNb = nb; tables_++; rangeLiens();
  sale = true; return sans.join(" ");
}
function pageWords() { const t = motsAutres.join("; "); motsAutres = []; return t; }
// --- what moves what: the sources this machine can follow (its own, SEVE, the others), its links. Read again ten times a second.
const MVS = {}; // id of the page -> its links: s the source, a how much, n one for each note, c the setting, i the source by number
let SOURCES = [], sourcesVues = "", sourcesA = -1e9, liensVus = "[]", liensA = -1e9;
const TRACE_ = { s: "", v: [] }, CB_ = { n: 0, t: -1e9, v: null }, RG_ = { s: "", t: -1e9, v: [] };
const propreT = (t) => String(t).replace(/&/g, "&amp;").replace(/</g, "&lt;");
const laSource = (s) => SOURCES.findIndex((z) => z[0] == s);
function lisSources() {
  const t = sylve.sources(); if (t == sourcesVues) return false; sourcesVues = t;
  const noms = {}; // two macros of the same name stay two sources
  SOURCES = JSON.parse(t).map((z) => { const n = propreT(z[0]), deja = (noms[n] = (noms[n] || 0) + 1); return [deja > 1 ? n + " (" + deja + ")" : n, z[1], z[2], z[3]]; });
  for (const q of Object.keys(SRC)) delete SRC[q];
  for (const z of SOURCES) if (!z[2]) SRC[z[0]] = z[1];
  if (SOURCES.length && laSource(source) < 0) source = SOURCES[0][0];
  return true;
}
function rangeLiens() {
  const par = {}; for (const k of Object.keys(MVS)) delete MVS[k];
  for (const k in S) { const c = S[k].lien, a = coupe(k); if (c && a && a[0] == m) (par[c.n] = par[c.n] || []).push(k); }
  for (const [c, i, a, n, off] of JSON.parse(liensVus)) if (SOURCES[i]) for (const k of par[c] || []) (MVS[k] = MVS[k] || []).push({ s: SOURCES[i][0], a, n, off, c, i });
}
// The Xpander matrix reuses the same knobs for several pages. Keep the other fields in MOD too.
liensHorsPage = (s, vus) => {
  const l = [];
  for (const [c, i, a, n, off, pre, nom] of JSON.parse(liensVus)) {
    const src = SOURCES[i] && SOURCES[i][0];
    if (c < 0) {
      if (src == s || (src == "LFO 1" && (!pre || pre == "*" || +pre == e().ed + 1))) l.push({ titre: (pre ? pre + " " : "") + propreT(nom), o: { s: src, a, n, off, c, i } });
      continue;
    }
    const z = cells[c];
    if (!z || !z.key.includes("_OWN_XPM") || (src != s && !(src == "LFO 1" && z.el == e().ed)) || vus.some((v) => v.o.c == c && v.o.i == i)) continue;
    l.push({ titre: (z.el + 1) + " " + z.name, o: { s: src, a, n, off, c, i } });
  }
  return l;
};
let vifA = -1e9, regleA = -1e9, reglesVues = "", armeVue = "";
function lisLiens() {
  suitArme();
  const x = sylve.now(), ouverte = !!bulle && (bulle.q == "liens" || bulle.q == "mv") && SOURCES.length > 0;
  if (ouverte && !bulle.panel && !replie) { // the source shown: its movement goes in a group of its own, the page under it is not drawn again
    if (TRACE_.s != source) { TRACE_.s = source; TRACE_.v = []; } TRACE_.v.push(sylve.source(laSource(source))); if (TRACE_.v.length > 200) TRACE_.v.shift();
    if (x - vifA > 45) { vifA = x; const g = document.querySelector("#lienvif"); if (g) g.innerHTML = vifLien(); }
  }
  if (enMain_) return;
  if (ouverte && !bulle.panel && !replie && x - regleA > 300) { regleA = x; const n = numSeve(source), t = sylve.sets(laSource(source)) + (n ? sylve.seve(n - 1) + lusPas(n) : ""); if (t != reglesVues) { reglesVues = t; RG_.t = CB_.t = -1e9; sale = true; } } // set elsewhere: on the page of SEVE, on the Push
  if (x - liensA < 90) return; liensA = x; let neufs = false;
  if (!SOURCES.length || x - sourcesA > (ouverte ? 600 : 4000)) { sourcesA = x; neufs = lisSources(); }
  const t = sylve.links(); if (t == liensVus && !neufs) return; liensVus = t; rangeLiens(); sale = true;
}
srcCol = (s) => { const z = SOURCES[laSource(s)]; return z ? z[1] : "#C8BCAA"; };
seveLa = () => SOURCES.some((z) => z[2] == 1); noteDe = (s) => { const z = SOURCES[laSource(s)]; return !!z && !!z[3]; }; autresSources = () => SOURCES.filter((z) => z[2] == 2).map((z) => z[0]);
liable = (k) => !!S[k].lien && !!sylve.linkable(S[k].lien.n);
const demandeLien = (c, i, a, n) => { sylve.link(c, i, a, +n || 0, neuf_ ? 1 : 0); neuf_ = false; liensA = -1e9; };
poseLien = (k, s) => { if (S[k].lien && laSource(s) >= 0) demandeLien(S[k].lien.n, laSource(s), 0.25, bulle && bulle.note ? 1 : 0); };
oteLien = (k, q) => demandeLien(q.c, q.i, 0, q.n);
const coupe_ = (q) => (q.off ? 4 : 0); // 4: off, and kept
doseLien = (k, q, a) => { q.a = a; demandeLien(q.c, q.i, a || 0.001, (q.n ? 1 : 0) + coupe_(q)); }; // through the middle, it is not cut
parNote = (k, q) => demandeLien(q.c, q.i, q.a, (q.n ? 2 : 3) + coupe_(q)); // 2: in the place of the other, kept when it cannot be
coupeLien = (k, q) => { q.off = q.off ? 0 : 1; demandeLien(q.c, q.i, q.a, (q.n ? 1 : 0) + coupe_(q)); };
tireLien = (k, s, a) => { let q = lienBouton(k, s); if (!q) { const i = laSource(s), c = S[k].lien; if (!c || i < 0) return; (MVS[k] = MVS[k] || []).push((q = { s, a, n: bulle && bulle.note ? 1 : 0, off: 0, c: c.n, i })); } doseLien(k, q, a); }; // the first move of the knob makes the link
sansSource = () => !SOURCES.length;
// a curve of SEVE from here: its steps when it has some (STEPS, GRID), new dice; asked of SEVE as its own page does
const PAS_ = { n: 0, t: -1e9, v: null, dit: "" };
const lusPas = (n) => { if (!sylve.seveAct) return ""; const x = sylve.now(); if (PAS_.n != n || x - PAS_.t > 200) { const g = reglesDe(source), t = g[0] ? Math.round(g[0][3]) : 0; PAS_.n = n; PAS_.t = x; PAS_.v = null; PAS_.dit = ""; if (t == 5 || t == 14) { const l = String(sylve.seveAct("curve", "", n - 1)); if (l[1] == "{") { PAS_.dit = l; PAS_.v = { n: t == 5 ? Math.max(1, Math.min(64, Math.round(g[3][3]) + 1)) : 16, v: JSON.parse(l.slice(1)).pas }; } } } return PAS_.dit; };
pasSeve = (n) => { if (!enMain_ || PAS_.n != n) lusPas(n); return PAS_.v; };
posePas = (n, k, v) => { sylve.seveAct("step", v.toFixed(4), (n - 1) * 64 + k); PAS_.t = sylve.now() + 200; };
desSeve = (n) => { if (sylve.seveAct) sylve.seveAct("dice", "", n - 1); RG_.t = CB_.t = PAS_.t = -1e9; };
/// "+ LINK A SETTING" of SEVE, "Link on the knobs" of LINKS: the machine opened next shows its own window on that source, and so does
/// the one after it, until the window is closed or another source is taken.
function suitArme() {
  if (!sylve.armed) return; const i = sylve.armed(), s = i >= 0 && SOURCES[i] ? SOURCES[i][0] : "";
  if (s && s != armeVue) { armeVue = s; source = s; replie = 0; bulle = { q: "liens" }; sale = true; }
  else if (s && !(bulle && bulle.q == "liens" && source == s)) { sylve.disarm(); armeVue = ""; }
  else if (!s) armeVue = "";
}
traceDe = () => TRACE_.v;
courbeDe = (n) => { const x = sylve.now(); if (CB_.n != n || x - CB_.t > 200) { const t = sylve.seve(n - 1); CB_.n = n; CB_.t = x; CB_.v = t ? t.split(",").map(Number) : null; } return CB_.v; };
dessineCourbe = (n, v) => { sylve.seveDraw(n - 1, v.map((z) => z.toFixed(3)).join(",")); CB_.t = sylve.now() + 200; CB_.n = n; CB_.v = v.slice(); };
reglesDe = (s) => { const x = sylve.now(); if (RG_.s != s || x - RG_.t > 150) { RG_.s = s; RG_.t = x; RG_.v = JSON.parse(sylve.sets(laSource(s))).map((g) => [propreT(g[0]), g[1], g[2], g[3], g[4].map(propreT), propreT(g[5] || "")]); } return RG_.v; };
poseRegle = (s, i, v) => { sylve.sourceSet(laSource(s), i, v, neuf_ ? 1 : 0); neuf_ = false; RG_.t = -1e9; };
ouvreSeve = (n) => { bulle = null; sylve.seveOpen(n - 1); };
// --- what the engine chosen has of its own and the page no place for: the pages of the 34 of CANOPEE (POLLEN, SOURCE), all of
// ONDE and the matrix of the Xpander (RACINE, SPORE, BRUME, FRICHE). The page "ITS OWN" takes its places from the machine's table.
const PROPRE = /_OWN_|^[UL]_[A-Za-z0-9]+_\d+$/, MOTEUR_ = /^[UL]_[A-Za-z0-9]+_/;
let tables_ = 0, propreVu = "", propreReste = false;
{ const n_ = nomPropre; nomPropre = () => (propreReste ? "MORE OF IT" : n_()); }
/// [{ t: "OSC 1, OSC 1 UNI", b: [["OSC 1", [cell, ...]], ...] }]: as many of its pages at a time as sixteen settings make.
function pagesPropres(el) {
  const pris = {}, dessine_ = {}, P = [], ou = {}, G = []; propreReste = false;
  for (const k in S) { const a = coupe(k), c = S[k].lien; if (!a || a[0] != m || !c || /^Own/.test(a[2])) continue; pris[cleDe(c)] = 1; const z = MOTEUR_.exec(c.key); if (z && c.el == el) dessine_[z[0]] = 1; }
  for (const c of cells) {
    if (c.el != el || !PROPRE.test(c.key) || pris[cleDe(c)]) continue;
    const z = MOTEUR_.exec(c.key);
    if (z && c.common >= 0 && pris[c.key.slice(0, 2) + "C" + c.common + "/" + el]) continue;
    if (z && dessine_[z[0]]) propreReste = true; // the page draws this engine itself: what is left of it
    pris[cleDe(c)] = 1; const t = c.page.replace(/^\+\d+\/\d+ /, "").replace(/^[^:]*:/, "");
    if (!ou[t]) P.push((ou[t] = [t, []])); ou[t][1].push(c);
  }
  for (const p of P) { const n = p[1].length, d = G[G.length - 1]; if (d && d.n + n <= 16 && d.b.length < 3) { d.n += n; d.b.push(p); d.t += ", " + p[0]; } else G.push({ n, b: [p], t: p[0] }); }
  return G;
}
function rangePropres() {
  const B = (M().ong.SOURCE || {})["ITS OWN"], p = S[id("OwnPage")]; if (!B || !p) return;
  const el = (M().choisi ? M().choisi() : e().ed || 0) + elPlus, cle = () => m + el + "/" + tables_ + "/" + p.v; if (cle() == propreVu) return;
  const G = pagesPropres(el), B_ = [[nomPropre(), null, ["OwnPage"]]]; let i = 0;
  if (p.v >= G.length) p.v = 0;
  p.o = G.length ? G.map((g) => g.t) : ["-"]; p.n = G.length > 1 ? "Page" : "";
  for (const b of G.length ? G[p.v].b : []) {
    const ks = [];
    for (const c of b[1]) {
      if (i > 23) break;
      const k = "Own" + ++i, a = S[id(k)], l = Math.round(c.max - c.min) + 1, w = c.pas && l <= 128 ? Array.from({ length: l }, (_, j) => String(sylve.words(c.n, c.min + j))) : [];
      a.n = c.name; a.o = w; a.t = !w.length || (l > 3 && w.every((t) => /^[-+]?\d+$/.test(t))) ? ":" : l == 2 && /^(on|yes)$/i.test(w[1]) ? "!" : "="; // a number is turned, a word is listed
      relie(id(k), c); ks.push(k);
    }
    B_.push([b[0], null, ks]);
  }
  while (i < 24) { const a = S[id("Own" + ++i)]; a.n = ""; a.lien = null; }
  B.splice(0, B.length, ...B_); propreVu = cle();
  if (m == "brume" || m == "friche") { rangeLiens(); LB_.t = -1e9; }
}
{ const pagesDe_ = pagesDe; pagesDe = () => { rangePropres(); return pagesDe_(); }; }
{ // what the page says of a value: the machine's own words; where the thing that moves it holds it now
  const texte_ = texte, vu_ = vu, longDe_ = longDe, poseLong_ = poseLong, reel = (P) => { const a = S[cleLong(P)]; return a && a.lien; };
  // a length: the steps the machine says, 1 to its own most (FORET 64, RACINE 128), not the page's 128
  longDe = (P) => { const c = reel(P); return c ? Math.max(1, c.min + Math.round(S[cleLong(P)].v * (c.max - c.min))) : longDe_(P); };
  poseLong = (P, n) => { const c = reel(P); if (c) S[cleLong(P)].v = (lim(n, c.min, c.max) - c.min) / (c.max - c.min); else poseLong_(P, n); };
  texte = (k, v) => { const a = S[k]; if (m == "foret" && a && a.lien && a.t == ":" && /^foret\d*\.(Hold|X[1-4])$/.test(k)) { const s = texteForet(k, v); if (s) return s; } return a && a.lien ? (a.t == "=" && (horsListe(k) || (/_FILTER$/.test(a.lien.key) && sansEffet(k)) ? "ITS OWN" : a.o[v])) || (a.t == "!" ? (v ? "on" : "off") : sylve.words(a.lien.n, a.de(v))) : texte_(k, v); };
  vu = (k) => { const a = S[k]; return a && a.lien ? a.vers(sylve.played(a.lien.n)) : vu_(k); };
  // the dots of what moves: where the machine holds it
  for (const q of timers.values()) if (q.ms == 50) q.f = () => {
    if (!marche) return;
    for (const g of document.querySelectorAll(".vif")) { const [x, y, r] = g.dataset.c.split(",").map(Number), w = ((-135 + 270 * lim(vu(g.dataset.k), 0, 1)) * Math.PI) / 180; g.innerHTML = C(x + (r + 5) * Math.sin(w), y - (r + 5) * Math.cos(w), 4.5, "#FFFFFF"); }
  };
  // a gesture of the mouse = one entry of Undo; the notches of the wheel within a second of each other are one
  listen("pointerdown", () => { neuf_ = true; enMain_ = true; }); listen("pointerup", () => { sylve.end(); enMain = null; neuf_ = true; rends(); enMain_ = false; });
  for (const t of ["keydown", "contextmenu", "dblclick"]) listen(t, () => { sylve.end(); enMain = null; neuf_ = true; rends(); });
  listen("wheel", () => { enMain = null; rends(); clearTimeout(roue_); roue_ = setTimeout(() => { if (!enMain_) sylve.end(), neuf_ = true; }, 1000); });
  // before the page hears of it: a length (its two buttons, Alt + click, the wheel) goes out at once, and joined the gesture before
  for (const t of ["pointerdown", "wheel", "keydown", "contextmenu", "dblclick"]) (listeners[t] = listeners[t] || []).unshift(() => { const x = sylve.now(); if (t != "wheel" || x - tour_ > 1000) neufPas = true; tour_ = t == "wheel" ? x : -1e9; });
}

// --- the key of the rack: its root, its scale
const NOMS_ = [...NOM];
function pageTone(root, name, list) {
  const g = list.split(",").map(Number), haut = (d, k) => g[(d + k) % g.length] + 12 * Math.floor((d + k) / g.length) - g[d % g.length];
  TON.r = root; TON.nom = name.toUpperCase(); GAM.splice(0, GAM.length, ...g); NOM.splice(0, 12, ...NOMS_.slice(root), ...NOMS_.slice(0, root));
  if (g.length == 7) for (let d = 0; d < 7; d++) { const t = haut(d, 2), q = haut(d, 4), R_ = ["I", "II", "III", "IV", "V", "VI", "VII"][d]; ROMAIN[d] = (t < 4 ? R_.toLowerCase() : R_) + (q == 6 ? "°" : q == 8 ? "+" : ""); }
  connus = null;
  sale = true;
}
nom = (s, oct = 1) => NOM[mod(s, 12)] + (oct + Math.floor((s + TON.r) / 12)); // NOM begins at the root
deg = (d) => GAM[mod(d, GAM.length)] + 12 * Math.floor(d / GAM.length);

// --- its scenes, the thirty-two of the machine
const SCN = { ici: -1, veut: null, used: 0, chain: [], la: null, copie: null };
function pageScenes(now, next, used, chain) { SCN.ici = now; SCN.veut = next < 0 ? null : next; SCN.used = used; SCN.chain = chain.split(",").map(Number); if (SCN.la == null && now >= 0) SCN.la = now; sale = true; }
laScene = () => SCN; sceneIci = () => SCN.ici; pleineS = (z) => Math.floor(SCN.used / 2 ** z) % 2 == 1; suitS = (z) => SCN.chain[z] >= 0; suitScene = () => {};
vaS = (z, vite) => { SCN.la = z; sylve.scene(vite ? "now" : "go", z, 0); };
menuScene = (x, y, z) => {
  if (!(z >= 0 && z < 32)) z = 0;
  const n = nomScene(z), c = SCN.chain[z], suivante = (z + 1) % 32, cp = SCN.copie; SCN.la = z;
  const L_ = [["Go to " + n + " now", () => vaS(z, true)], ["Store what plays in " + n, () => sylve.scene("keep", z, 0)], ["Copy " + n, () => { SCN.copie = z; }], [cp == null ? "Paste (nothing copied)" : "Paste " + nomScene(cp) + " on " + n, () => { if (cp != null && cp != z) sylve.scene("copyTo", cp, z); }],
    ["Initialize " + n + " (empty)", () => sylve.scene("clear", z, 0)], ...(M().sansChaine ? [] : [["Chain " + n + " to " + nomScene(c >= 0 ? c : suivante), () => sylve.scene("chain", z, c >= 0 ? -1 : suivante)], ["Chain it to another one...", () => { menu = { x: x + 40, y, w: 120, i: c, o: Array.from({ length: 32 }, (_, k) => nomScene(k)), f: (k) => sylve.scene("chain", z, k == z ? -1 : k) }; }]]), ...(comme("canopee") ? [["A scene as you stored it...", () => genere("RELOAD")]] : []), ...(M().plusScene ? M().plusScene(z) : [])];
  menu = { x, y, w: 200, i: c >= 0 ? 5 : -1, o: L_.map((l) => l[0]), f: (i) => L_[i][1]() };
};

// --- MIDI: LEARN is the window's (the tab MIDI, at the bottom), the controller of the page was a demo and learnt nothing. A
// click on a setting opens the menu it has on the panel, where "Learn a MIDI knob" is; what is learnt is listed in the tab.
midiClic = (k) => { const c = S[k] && S[k].lien; if (!c) return; bulle = null; sale = true; sylve.menu(c.n, 0); };
fenMidi = (r) => cadreB(r.x, r.y, r.w, 72, "MIDI", T(r.x + 88, r.y + 29, "Click a knob or a list below, then Learn a MIDI knob in its menu, and move one on your controller.", 14.5, K.txt) +
  T(r.x + 88, r.y + 53, "What is learnt is in the tab MIDI, at the bottom of the window: its reach, forget it.", 13, INK));

// --- what a button does: the panel's own (press:GEN), a line of the machine's menu (line:Sound > Keep), the head of the
// sequence (seq:duo). ACTES (liens.js): machine -> button of the page -> one of these.
const acte = (code) => { const a = /^(\w+):(.*)$/.exec(code || ""); if (!a) return false; const [, q, w] = a; return !!(q == "press" ? sylve.press(w) : q == "line" ? sylve.line(w, 0) : q == "seq" ? sylve.seq(w, -1) : q == "pattern" ? sylve.pattern(w, -1, -1) : 0); };
const acteDe = (nom_) => { const t = typeof ACTES == "undefined" ? {} : ACTES; return (t[m] || {})[nom_] || (t.all || {})[nom_]; };
const fait = (nom_) => agis(acteDe(nom_));
/// The lists the window knows (Page.cpp, choices): who plays it, whom it plays, the machine a guest sits beside, the MIDI
/// keyboard heard. Asked again when the page or the pattern changed, once a second at most: drawn from what is kept, it is drawn
/// again a second later (after an Undo, the dots of WHO PLAYS IT stayed as they were).
const VRAIES_ = {}, vraieListe = (q) => { const x = sylve.now(), z = VRAIES_[q]; if (z && x - z.t < 1000) { if (!z.r) { z.r = 1; setTimeout(() => { sale = true; }, 1020 - (x - z.t)); } return z.l; } const l = JSON.parse(sylve.list(q)); VRAIES_[q] = { t: x, l }; return l; };
const prendListe = (q, i) => { sylve.pick(q, i); VRAIES_[q] = null; setTimeout(() => { VRAIES_[q] = null; sale = true; }, 300); };
/// A setting of the page that is one of them.
const estListe = (a, q) => {
  if (!a) return;
  Object.defineProperty(a, "o", { configurable: true, get: () => vraieListe(q).map((z) => z[0]), set() {} });
  Object.defineProperty(a, "v", { configurable: true, enumerable: true, get: () => Math.max(0, vraieListe(q).findIndex((z) => z[1])), set: (i) => prendListe(q, i) });
};
/// Whose notes: machine -> its list, and the phrase of the button.
const JOUE_ = {
  ...Object.fromEntries("foret racine spore canopee pollen source rosee brume friche liane epine graine recolte atelier lisiere".split(" ").map((q) => [q, ["who", "Who plays its notes: another machine, or nobody but its own sequence"]])),
  chant: ["whom", "Who plays its notes: a click on one, it plays them too; another click, it stops"],
  ...Object.fromEntries("chords keys steps turing".split(" ").map((q) => [q, ["host", "The machine it plays: it goes beside that one", "It plays nobody"]])),
  grain: ["host", "The machine it can record: it goes beside that one", "It sits alone"],
  keybed: ["host", "The machine it goes beside. Beside CANOPÉE, it plays every note CANOPÉE plays", "It sits alone"],
};
genere = function (quoi) { fait(quoi) || acte("press:" + quoi); };
copieVers = (x, y) => { // the line shown, over the phrase of another machine
  const z = lignesPage().find((l) => l[1] == ligneOuverte()), q = "tunes:" + (z ? z[0] : "A"), l = vraieListe(q);
  menu = { x, y, w: 190, i: -1, o: l.length ? l.map((v) => "Into " + v[0]) : ["No other machine to take it"], f: (i) => { if (l.length) prendListe(q, i); } };
};
gardeJoue = () => { fait("Keep what I just played"); }; ecritHasard = () => { fait("Write down what chance chose"); };
motif = function (i) { const c = ["copy", "paste", "double", null, null, "clear"][i]; if (c) sylve.pattern(c, -1, -1); else if (!fait(["Quantize", "Copy one track to..."][i - 3])) acte(i == 3 ? "press:QUANT" : "press:COPY TO"); };
{ // UNDO, REDO and every button whose name is one of the panel's, when the page gives it nothing to do
  const bouton_ = bouton; bouton = (x, y, w, h, t, on, clic, o) => bouton_(x, y, w, h, t, on, clic || (() => fait(t) || acte("press:" + t)), o);
  for (const q in MACH) { // the lists of the head: what the machine has under that name, else what the page did
    const g = (MACH[q].gestes = MACH[q].gestes || {}), pris = (nom_, L_, f) => (i) => { if (!fait(nom_ + "/" + L_[i])) f && f(i); };
    if (g.sons !== null) { const s = g.sons || [q == "foret" ? "KITS ▾" : "SOUNDS ▾", ["Browse", "Keep this one", "Mine", "Start again"], null, "Choose a sound, keep one, find it again"]; g.sons = [s[0], s[1], pris("SOUNDS", s[1], s[2]), s[3]]; }
    if (["foret", "epine", "liane", "graine", "grain", "recolte", "brume", "friche", "rosee", "racine", "spore", "canopee", "pollen", "source", "atelier", "lisiere", "chant", "orage", "ecorce"].includes(q)) {
      g.again = true;
      const s = g.sons || ["SOUNDS \u25be", [], null, "Start again"], a = s[1].filter((t) => t != "Start again" && t != "Init: one saw, nothing else");
      g.sons = [s[0], [...a, "Start this one again", "Start again"], (i) => { if (i >= a.length) sylve.again(i == a.length ? 1 : 0); else if (s[2]) s[2](s[1].indexOf(a[i])); }, s[3]];
    }
    if (g.motif) g.motif = [g.motif[0], g.motif[1], pris("PATTERN", g.motif[1], g.motif[2]), g.motif[3]];
    if (q in JOUE_) { // who plays whom: said by the machines themselves
      const [k, h, seul] = JOUE_[q];
      Object.defineProperty(g, "qui", { configurable: true, get: () => { const l = vraieListe(k), on = l.filter((z, i) => z[1] && z[0] != "Nobody").map((z) => z[0]); if (k == "who" && !l.length) return null; return [on.length ? (k == "who" ? on.join(" + ") + (on.length > 1 ? " play it" : " plays it") : k == "whom" ? "It plays " + on.join(" + ") : "It plays with " + on[0]) : k == "who" ? "Nobody else plays it" : k == "whom" ? "It plays nobody" : seul, l.map((z) => (k == "who" || !z[1] || z[0] == "Nobody" ? z[0] : "✔ " + z[0] + (z[2] ? ": " + z[2] : ""))), h]; } });
      const c = q + ".SuWho", a = (S[c] = S[c] || { n: "", d: 0, t: "=", mv: [] }); estListe(a, k); Object.defineProperty(a, "bouge", { get: () => 0, set() {} });
    } else if (g.qui && !g.qui[3]) { // where it sits on the mixer: the line of its menu
      const L_ = g.qui[1], a = { n: "", d: 0, t: "=", mv: [], o: L_, bouge: 1 }; let v = Math.max(0, L_.indexOf(g.qui[0]));
      a.lis = () => { // the line with the check; a line that is only "not there" counts when no other has it
        const vu = (sorte) => L_.findIndex((t) => (acteDe("WHO/" + t) || "").split(" || ").some((c) => { const j = c.indexOf(":"), s = c.slice(0, j); if ((s == "off") != sorte || (!sorte && s != "on" && s != "line")) return false; const l = actesLigne(actesMots(c.slice(j + 1))); return !!l && (l[1].indexOf("✔") >= 0) != sorte; }));
        const i = vu(false), k = i >= 0 ? i : vu(true); if (k >= 0 && k != v) { v = k; sale = true; }
      };
      Object.defineProperty(a, "v", { configurable: true, enumerable: true, get: () => v, set: (i) => { if (fait("WHO/" + L_[i])) { v = i; relisEtats(); } } }); S[q + ".SuWho"] = a;
    }
    const geste_ = MACH[q].geste; MACH[q].geste = (k) => { if (!fait(k.split(".").pop()) && geste_) geste_.call(MACH[q], k); };
    estListe(S[q + ".SuKeys"], "keys"); estListe(S[q + ".SuKeyHow"], "keyhow");
  }
}
{ // the buttons and the settings of SETUP: what they do is the machine's
  const agit_ = agit, SEULS_ = { SuEight: 1, SuLockV: 1, SuFreeV: 1, SuNextV: 1, SuSlCopy: 1, SuSlPaste: 1, SuDupL: 1 }; // those that are the page's own
  agit = (k, x, y, w) => {
    const c = actesCle(k)[1], code = acteDe(c);
    if (!code || SEULS_[c]) return SEULS_[c] ? agit_(k, x, y, w) : repond(k, "Not here yet");
    const avant_ = menu; if (!agis(code)) return repond(k, actesDit || actesPale(c) || "Nothing to do here");
    if (menu === avant_ && (actesDit || (S[k].o && S[k].o[0]))) repond(k, actesDit || S[k].o[0]);
    relisEtats();
  };
  const ecrire_ = ecrire;
  ecrire = (k, v) => { const a = S[k]; if (!a || a.lien || !connuEtat(k)) return ecrire_(k, v); dernier = k; if (poseEtat(k, v)) relisEtats(); sale = true; };
}
/// The state of the settings the open page shows, when they are in a menu: read when the page opens, and after a click.
const connuEtat = (k) => { const [q, c] = actesCle(k); return !!((ETATS[q] || {})[c] || (/^Su/.test(c) && (ETATS.all[c] || (ACTES[q] || {})[c] || ACTES.all[c]))); };
let etatsVus = "", paleA = 0;
palit = (l) => actesPales(l);
const relisEtats = () => { setTimeout(() => { etatsVus = ""; }, 250); };
function litEtats() {
  const o = e().ong, p = pageDe(), q = [m, o, p, e().ed].join(">");
  if (q != etatsVus || sylve.now() - paleA > 2000) { // the buttons that can do nothing now: a file may have come, a loop been recorded
    paleA = sylve.now(); const P_ = PALES[m], B = P_ && (M().ong[o] || {})[p];
    if (Array.isArray(B)) for (const b of B) for (const c_ of b[2] || []) { const k = id(c_), a = S[k]; if (!a || a.t != ">") continue; const z = actesPale(actesCle(k)[1]); if (z != (a.pale || "")) { a.pale = z; sale = true; } }
  }
  if (q == etatsVus) return; etatsVus = q;
  const w = S[m + ".SuWho"]; if (w && w.lis) w.lis();
  const B_ = (M().ong[o] || {})[p]; if (!Array.isArray(B_)) return;
  for (const b of B_) for (const c of b[2] || []) { const k = id(c); if (S[k] && !S[k].lien && litEtat(k)) sale = true; }
}
/// The element shown is the one its panel edits, both ways: a button of the panel acts on it, the Push may change it.
function suitElement() {
  const n = M().choisi ? M().choisi() : e().ed || 0, la = sylve.element(-1);
  if (elVu >= 0 && n != elVu) { elVu = n; elDit = sylve.element(n + elPlus); return; }
  if (elVu >= 0 && la == elDit) return;
  elDit = la; const z = la - elPlus;
  if (M().choisi || z < 0 || z >= elNb) { elVu = n; return; }
  elVu = e().ed = z; bulle = null; sale = true;
}
/// What a page draws that is no setting: its machine says it in a word, "state" (and "curves", while M().courbes_() is true), in
/// JSON; read some fifteen times a second, given to the page when it changed. demande: a gesture asks the machine a word
/// (appcore::Does); the page shows at once what it does, and hears the machine again a moment later.
const CONNUES_ = Object.fromEntries(`FORET=FORÊT E89A3C d|RACINE= D0704A b|SPORE= C6E04A b|CANOPEE=CANOPÉE 5CCFA6|CHANT= E88AA8|ROSEE=ROSÉE 8CC8E8|BRUME= A8B0D0|LISIERE=LISIÈRE B4E070|GRAINE= 9ED85A|POLLEN= E8C83A|SOURCE= F0806A|LIANE= 78C890|ATELIER= C8A0E0|FRICHE= C8602E|EPINE=ÉPINE D07A6A|RECOLTE=RÉCOLTE D8C080|SEVE=SÈVE E89AD0|CHORDS= 7FA6FF|STEPS= F0DC5A|TURING= DE86E8|KEYS= 5FD8D0|KEYBED= DDAA70|GRAIN= F090C4|ORAGE= B088F8|ECORCE=ÉCORCE C8885A|LUCIOLE= F0E070|SENTIER= D8B482|CHANCE= F0708E`.split("|").map((l) => { const [q, r] = l.split("="), [nom, t, s] = r.split(" "); return [q, [nom || q, "#" + t, s || ""]]; }));
/// A machine by the name it says: the one it has here, its colour, "d" its kick, "b" its bass (what SENTIER takes out).
// By the name the Push has for it: whole, cut ("Canope"), CHANT by what it plays ("CT>CNPE"), the loops of a machine ("Canop LP").
const connue = (nom) => {
  const n = String(nom).toUpperCase(), lp = n.length > 5 && n.slice(-3) == " LP", b = lp ? n.slice(0, -3) : n;
  let c = CONNUES_[b] || (b.slice(0, 3) == "CT>" ? CONNUES_.CHANT : null);
  if (!c && b.length > 4) { const k = Object.keys(CONNUES_).find((q) => q.slice(0, b.length) == b); if (k) c = CONNUES_[k]; }
  return c ? (lp ? [c[0] + " LOOPS", c[1], c[2]] : c) : [nom, "#C8BCAA", ""];
};
/// A setting of a page that is no parameter of the module: `vaut` is what the machine has, `lit` and `mis` go from a place of the
/// page to it and back. The hand moved it: `ecris`, which tells the machine and keeps it for the page. `quoi`: what it is of (a scene).
const TENUS_ = {}, tiens = (k, quoi, vaut, lit, mis, ecris) => { const a = S[k], t = TENUS_[k]; if (!a || vaut === undefined) return; a.initializable = typeof a.d == "number"; const x = lit(a.v); if (x !== vaut) { if (t && t.q === quoi && a.v !== t.v) ecris(x); else a.v = mis(vaut); } TENUS_[k] = { q: quoi, v: a.v }; };
const ETAT_ = { t: 0, sourd: 0, state: "", curves: "" };
const demande = (verbe, n = 0, mots = "") => { ETAT_.sourd = sylve.now() + 150; ETAT_.state = ETAT_.curves = ""; sale = true; return sylve.act(verbe, mots, n); };
function ecoute() {
  const o = M(), t = sylve.now(); if (!o.etat_ || t < ETAT_.t || t < ETAT_.sourd) return; ETAT_.t = t + 60;
  const lis = (q, f) => { const r = String(sylve.act(q, "", o.nEtat_ ? o.nEtat_() : 0)); if (r[0] != "1" || r.length < 3 || r == ETAT_[q]) return; ETAT_[q] = r; f(JSON.parse(r.slice(1))); sale = true; };
  lis("state", o.etat_); if (o.courbes_ && o.courbes_()) lis("curves", o.courbes_);
}
// the anchor of MUTATE, the loop played back (Bounce), the sequence that plays or not
geleIci = () => sylve.freeze(-1) == 1; geler = (oui) => { sylve.freeze(oui ? 4 : 0); relisEtats(); };
ancre = () => { fait("PATTERN/Back to the anchor") || fait("PATTERN/Back to the last GEN") || acte("press:ANCHOR") || acte("line:Back to the anchor") || repond(m + ".MUTATE", "No anchor here: UNDO takes MUTATE back"); };
/// The channel of the mixer, as the menu of the machine has it: AUTO, then the sixteen, each with who is there.
let voies_ = { q: "", t: 0, l: [] };
const lisVoies = () => { const t = sylve.now(); if (voies_.q != m || t > voies_.t) voies_ = { q: m, t: t + 700, l: actesLignes("app:Its channel").filter((z) => z[2] == 1) }; return voies_.l; };
DESSINS.voie = (x, y, w, h) => {
  const l = lisVoies(), p = w / 16, hb = h - 26, coche = (z) => !!z && z[1].indexOf("✔") >= 0, gens = (z) => { const i = z[0].indexOf(" "); return i < 0 ? [] : z[0].slice(i).trim().split(", ").filter(Boolean); }; let o = "", ici = 0;
  if (l.length < 17) return T(x + w / 2, y + h / 2, "It has no channel of the mixer: PUSH CORE does not hear it", 14, DIM, "middle");
  for (let i = 1; i <= 16; i++) {
    const la = coche(l[i]), q = gens(l[i]), X = x + (i - 1) * p, plein_ = l[i][1].indexOf("full") >= 0; if (la) ici = i;
    o += zone({ clic: () => { if (plein_) return repond(m + ".SuChan", "Four machines at most"); ecrire(m + ".SuChan", la ? 0 : i); voies_.t = sylve.now() + 250; }, h: la ? "Its channel. One more click: AUTO, a channel of its own" : "Put " + M().nom + " on channel " + i + (q.length ? ", with " + q.join(" and ") + ": one fader for all" : "") },
      R(X + 1.5, y, p - 3, hb, 6, la ? K.sel : K.c1, la ? `stroke="${K.acc}" stroke-width="1.6"` : "") + T(X + p / 2, y + 17, i, 13, la ? K.txt : q.length ? INK : FAINT, "middle") + q.slice(0, 4).map((z, j) => R(X + 7, y + hb - 9 - j * 10, p - 14, 6, 3, z == "an audio track" ? DIM : connue(z)[1])).join(""));
  }
  const av = ici ? gens(l[ici]).filter((z) => connue(z)[0] != M().nom) : [];
  return o + T(x + 2, y + h - 5, (coche(l[0]) ? "AUTO: " : "") + (ici ? "channel " + ici : "no channel yet") + (av.length ? ", shared with " + av.join(" and ") + ": one fader for all" : ici ? ", alone on it" : ""), 13, av.length ? K.txt : DIM);
};
/// What a macro of PUSH CORE turns: the lines of its menu, "RACINE Cutoff +60%".
let macros_ = { n: -1, t: 0, l: [] };
const lisMacro = () => { const n = Math.round(S["pushcore.SuMac"].v) + 1, t = sylve.now(); if (macros_.n != n || t > macros_.t) macros_ = { n, t: t + 700, l: actesLignes("Rack macros > " + n + "  ").filter((z) => z[2] == 2 && z[0] != "Value" && z[0] != "Rename").map((z) => z[0]) }; return macros_; };
DESSINS.macro = (x, y, w, h) => {
  const { n, l } = lisMacro(), pw = w / 4, ph = h / 2, voie = (t) => "Rack macros > " + n + "   > " + t, fais = (t, quoi) => { sylve.line(voie(t) + " > " + quoi, 0); macros_.t = sylve.now() + 120; }; let o = "";
  for (let i = 0; i < 8; i++) {
    const X = x + (i % 4) * pw, Y = y + Math.floor(i / 4) * ph, t = l[i], L_ = pw - 58, c = X + 10 + L_ / 2, yb = Y + ph - 15; o += R(X + 2, Y + 2, pw - 5, ph - 5, 7, K.c1);
    if (!t) { o += T(X + pw / 2, Y + ph / 2 + 4, i == l.length ? "ADD, then turn a knob" : "–", 12, FAINT, "middle"); continue; }
    const j = t.lastIndexOf(" "), v = (parseFloat(t.slice(j + 1)) || 0) / 100, nom_ = t.slice(0, j), D = [100, 50, 25, -25, -50, -100];
    o += zone({ clic: () => { menu = { x: X + 10, y: Y + 10, w: 150, o: D.map((d) => (d > 0 ? "+" : "") + d + " %"), i: D.indexOf(Math.round(v * 100)), f: (k) => fais(t, "Range " + (D[k] > 0 ? "+" : "") + D[k] + " %") }; }, h: "How far this macro moves " + nom_ + ": click to choose" }, R(X + 4, Y + 4, pw - 10, ph - 9, 5, "transparent") + T(X + 10, Y + 18, nom_, 12.5, INK) + R(X + 10, yb - 3, L_, 6, 3, K.noir) + R(f1(Math.min(c, c + (v * L_) / 2)), yb - 3, f1(Math.abs((v * L_) / 2)), 6, 3, K.acc) + T(X + pw - 10, yb + 4, t.slice(j + 1), 12, INK, "end"));
    o += bouton(X + pw - 27, Y + 5, 20, 18, "×", 0, () => fais(t, "Remove from the macro"), { s: 12, h: "This macro lets go of " + nom_ });
  }
  return o;
};
setInterval(() => { const o = e().ong, B_ = (M().ong[o] || {})[pageDe()]; if (Array.isArray(B_) && B_.some((b) => b[1] == "voie" || b[1] == "macro")) sale = true; }, 900); // the hand, the Push may change them
let seqVu = -1;
for (const q in MACH) { let v = false; Object.defineProperty(muet, q, { get: () => { const s = sylve.state("seq"); return s < 0 ? v : !s; }, set: (z) => { if (!sylve.seq("seq", z ? 0 : 1)) v = z; } }); }

// --- the steps: what a gesture changed goes out, what the machine changed comes in. Every step the machine gave has its
// name in it, "A:5" (`qi`): a gesture that moves steps about, or puts a copied one, takes the name along, and the machine
// copies its own step, with all the page does not know of it. A step with no name is one the page emptied.
let copie = {}, neufPas = true, tour_ = -1e9;
const LONGS = new Map(), TETES = new Map();
/// The lines of a page, by the names the machine gives them (its kAppLines): LIGNES_, else those the page lists, "A" alone, "T0" and on.
const couches_ = () => [...M().cellules_.map((P, v) => ["G" + v, P]), ["A", M().voyage_.p], ["PN", M().atmos_.N], ["PL", M().atmos_.L], ["PP", M().atmos_.P]];
const LIGNES_ = { brume: couches_, friche: couches_, chant: () => [["A", SEQ.C], ...M().phrases_.PH.map((P, k) => ["P" + k, P])], epine: () => [...M().lignes().map((P, t) => ["T" + t, P]), ["PADS", M().pads_.L]], lisiere: () => [...M().lignes().map((P, t) => ["T" + t, P]), ["PNAMES", M().noms_.L]], liane: () => M().lianes_().slice(0, 4).map((P, v) => ["T" + v, P]) };
const lignesPage = () => (LIGNES_[m] ? LIGNES_[m]() : comme("foret") ? SEQ.T.map((P, t) => ["T" + t, P]) : comme("racine") ? [["A", SEQ.A], ["B", SEQ.B]] : comme("canopee") ? [["C", ACC], ["M", SEQ.M]] : M().lignes ? M().lignes().map((P, t, l) => [l.length > 1 ? "T" + t : "A", P]) : M().ligne ? [["A", ligneOuverte()]] : []);
const pareil = (a, b) => a === b || (Array.isArray(a) && Array.isArray(b) && a.length == b.length && a.every((v, i) => v === b[i])) || (a === undefined && !b) || (b === undefined && !a); // null: the step says nothing of it
modelesPas_ = (n) => sylve.state(n.qi && n.qi[0] == "M" ? "modelsM" : "models");
const garde_ = (n) => { const o = { ...n }; if (Array.isArray(o.n)) o.n = [...o.n]; if (o.x) o.x = [...o.x]; delete o.k; return o; };
/// The notes of a step on a page that holds several ("s" the lowest, "x" the others), the machine's "n[]".
let plusieurs = false;
const notesPas = (n) => (n.on ? [n.s, ...(n.x || [])] : []);
const CHOIX_ = { d: 1, g: 1, inv: 1, sp: 1, ga: 1 }; // of a chord, the page's own words (`ga`: how long its last step sounds, the machine's "g")
const SANS_ = { s: null, b: null }; // a stage of BRUME's voyage taken away: its atmosphere is said again, the first one (0) too
function rends() {
  const L_ = lignesPage(); let av = null;
  for (const [nom_, P] of L_) {
    const c = copie[nom_]; if (!c || nom_[0] == "P") continue; // "P0": a line to look at
    for (let i = 0; i < P.length; i++) if (!P[i] && c[i].on) { // the chords taken away first: the others may last over their place
      av = av || Object.fromEntries(Object.entries(copie).map(([k, l]) => [k, [...l]])); sylve.step(nom_, i, '{"x":1}', neufPas ? 1 : 0); neufPas = false; c[i] = { on: 0, qi: nom_ + ":" + i };
    }
    for (let i = 0; i < P.length; i++) {
      const n = P[i], w = c[i], qi = nom_ + ":" + i; let o = null, base = w;
      if (!n) continue;
      if (P == ACC) n.on = 1;
      if (M().clesPas) motsK(n, w, +nom_.slice(1));
      if (n.qi !== qi) {
        av = av || Object.fromEntries(Object.entries(copie).map(([k, l]) => [k, [...l]])); // the lines before this gesture
        const [l, j] = (n.qi || "").split(":");
        if (l && av[l]) { o = { cp: L_.findIndex((z) => z[0] == l) * 128 + +j }; base = av[l][+j]; } else { o = { x: 1 }; base = M().voyage_ ? SANS_ : vide(); }
        // A pasted step can predate an effect change, or come from another track.
        // Restore its effect before the main locks, even when some words still match.
        if (o.cp != null && (n.ins || n.ins2)) for (const slot of deuxInserts_() ? [0, 1] : [0]) {
          const suffix = slot ? "2" : "", a = "ins" + suffix, b = "ef" + suffix, dose = "mix" + suffix;
          if (!n[a] || ((l == nom_ || !deuxInserts_()) && n[a] == base[a] && n[b] == base[b])) continue;
          o[a] = n[a]; o[b] = n[b] || 0; o[dose] = n[dose] ?? 1;
          for (const k of motsPas_(slot)) if (n[k]) o[k] = n[k];
        }
        n.qi = qi;
      }
      const N_ = M().notePas; // LIANE: a disc's number is called "n" there; its knobs all given back at once, its window closed
      if ((N_ || (M().voyage_ && nom_ == "A")) && !o && w.lk && qi != ouvertQ && n.k && !Object.keys(n.k).length) { o = { x: 1 }; base = N_ ? {} : SANS_; }
      for (const k in n) if (k != "qi" && k != "k" && !(P == ACC && k in CHOIX_) && !(plusieurs && (k == "s" || k == "x")) && !pareil(n[k], base[k])) (o = o || {})[k] = n[k];
      if (plusieurs && !pareil(notesPas(n), notesPas(base))) (o = o || {}).n = notesPas(n);
      if (o && n.on && !base.on && P != ACC) for (const k of plusieurs ? ["v"] : ["s", "v"]) o[k] = n[k]; // a new note says which one, whatever the empty step held
      if (o && N_) { o.s = o[N_]; delete o[N_]; }
      if (o) { sylve.step(nom_, i, JSON.stringify(o), neufPas ? 1 : 0); neufPas = false; c[i] = garde_(n); }
    }
  }
  verrous(); rendsVoies();
}
/// RÉCOLTE: what a step keeps of its loop is in its words ("lv", "fi": MACH's clesPas), on the page in n.k under the name of the setting.
const cleLoc = (t, q) => m + (t ? t + 1 : "") + "." + q;
function motsK(n, w, t) { const C_ = M().clesPas; for (const q in C_) { const k = Object.keys(n.k || {}).find((z) => z.endsWith("." + C_[q])), v = k ? n.k[k] : null; if (k && k != cleLoc(t, C_[q])) { delete n.k[k]; n.k[cleLoc(t, C_[q])] = v; } n[q] = v != null && w[q] != null && Math.abs(v - w[q]) < 0.0011 ? w[q] : v; } }
function kDesMots(v, t) { const C_ = M().clesPas, k = {}; for (const q in C_) if (v[q] != null) k[cleLoc(t, C_[q])] = v[q]; if (Object.keys(k).length) v.k = k; }
/// The lines that can be silent, or heard alone: where the page keeps it. What was clicked goes out.
const voies = () => (comme("foret") ? PISTES.map((p) => p[5]) : M().voies ? M().voies() : []), dites = [];
function rendsVoies() {
  const V = voies(), L_ = lignesPage(); V.forEach((q, t) => { const a = dites[t]; if (!a || !L_[t]) return; for (const [k, w] of [["mu", "mute"], ["so", "solo"]]) if (!!q[k] != a[k]) { a[k] = !!q[k]; sylve.step(L_[t][0], 0, `{"${w}":${q[k] ? 1 : 0}}`, 1); } });
}
/// A line from the machine: the steps that changed, how many of them play, the note of its "0" (-1: a drum), its name,
/// 1 silent, 2 heard alone.
function pageLine(nom_, texte_, n, note, titre, drap) {
  const q = lignesPage().find((z) => z[0] == nom_); if (!q) return;
  const P = q[1], c = (copie[nom_] = copie[nom_] || []);
  for (const [i, v] of JSON.parse(texte_)) {
    if (i >= P.length) continue;
    v.qi = nom_ + ":" + i;
    // A machine refresh replaces k with a marker. It is not a request to unlock the previous controls.
    if (v.qi == ouvertQ && v.ins != null) gardes_ = null;
    if (v.lk) v.k = { [m + "._"]: 1 }; if (M().clesPas) kDesMots(v, +nom_.slice(1)); if (M().voyage_ && nom_ == "A") v.k = Object.fromEntries(Array.from({ length: v.lk || 0 }, (_, j) => ["_" + j, 1]));
    if (P == ACC) {
      // Keep the object a slider or the step window holds throughout a chord edit.
      delete v.s; delete v.t; v.ga = v.g; if (v.on) reconnait(v);
      if (v.on) {
        const chord = P[i] || {};
        for (const k in chord) delete chord[k];
        P[i] = Object.assign(chord, vide(), v); delete chord.s;
      } else P[i] = null;
    }
    else { if (nom_ == "M") { delete v.n; delete v.l; } else if (v.n) { plusieurs = true; if (v.n.length) v.s = v.n[0]; if (v.n.length > 1) v.x = v.n.slice(1); delete v.n; } if (P[i]) for (const k in P[i]) delete P[i][k]; else P[i] = {}; Object.assign(P[i], vide(), v); if (M().notePas) { P[i][M().notePas] = P[i].s; delete P[i].s; P[i].k = P[i].k || {}; } }
    c[i] = P[i] ? garde_(P[i]) : v;
  }
  if (nom_ == "PADS") M().pads_.recoit(P);
  if (M().atmos_ && nom_[0] == "P") M().atmos_.recoit();
  if (nom_ == "PNAMES") M().noms_.recoit(P);
  if (M().octs_ && nom_[0] == "G") M().octs_[+nom_.slice(1)] = Math.round((note - TON.r) / 12) - 1;
  LONGS.set(P, n); TETES.set(P, note); sale = true; if (M().lons_) M().lons_[+nom_.slice(1)] = n;
  const v = voies()[lignesPage().findIndex((z) => z[0] == nom_)]; if (v) { const k = lignesPage().findIndex((z) => z[0] == nom_); v.mu = (drap & 1) == 1; v.so = (drap & 2) == 2; dites[k] = { mu: v.mu, so: v.so }; if (comme("foret")) TITRES[k] = titre; else if (M().nomme) M().nomme(k, titre); }
}
// A chord of the machine: which one it is for the page, its degree, its kind, how it is voiced. The notes stay the machine's.
let connus = null;
function reconnait(a) {
  const t = [...a.n].sort((x, y) => x - y), cle = (n) => mod(n[0], 12) + ":" + n.map((s) => s - n[0]).join(), classes = (n) => [...new Set(n.map((s) => mod(s, 12)))].sort((x, y) => x - y).join();
  if (!connus) { connus = {}; for (const sp of [0, 1]) for (const inv of [0, 1, 2, 3]) for (const g of [0, 1, 2, 3]) for (let d = 0; d < 7; d++) { const n = accord(d, g, inv, sp), q = [d, g, inv, sp]; for (const k of [cle(n), classes(n)]) if (!(k in connus)) connus[k] = q; } }
  const q = connus[cle(t)] || connus[classes(t)] || [mod(versDeg(t[0]), 7), 0, 0, 0]; a.n = t; a.d = q[0]; a.g = q[1]; a.inv = q[2]; a.sp = q[3];
}
// another chord keeps the voicing it had: every note goes up as many degrees; another kind stays in the octave it was in
changeAcc = (a, z) => {
  if (Object.keys(z).every((k) => a[k] == z[k])) return;
  const dd = z.d == null ? 0 : z.d - a.d, seul = dd && Object.keys(z).every((k) => k == "d" || a[k] == z[k]), moy = (n) => n.reduce((s, x) => s + x, 0) / n.length, o = 12 * Math.round((moy(a.n) - moy(accord(a.d, a.g, a.inv, a.sp))) / 12);
  Object.assign(a, z); a.n = seul ? a.n.map((s) => deg(versDeg(s) + dd)) : accord(a.d, a.g, a.inv, a.sp).map((s) => s + o); garde(a); pinceau.n = [...a.n]; essaieA(a);
};
{ // the chord of the next click: the notes themselves when the machine heard them played, until another one is chosen here
  let n = null; Object.defineProperty(pinceau, "n", { configurable: true, enumerable: true, get: () => n, set: (v) => { n = v; } });
  for (const k of ["d", "g", "inv", "sp"]) { let v = pinceau[k]; Object.defineProperty(pinceau, k, { configurable: true, enumerable: true, get: () => v, set: (x) => { if (x !== v) n = null; v = x; } }); }
}
/// The last notes played, on any keyboard: what a click writes.
function pagePen(texte_) {
  const L = texte_ ? texte_.split(",").map(Number) : []; if (!L.length) return;
  for (const [nom_, P] of lignesPage()) {
    const bas = TETES.get(P); if (bas == null || bas < 0) continue;
    if (P == ACC) { const a = { n: L.map((x) => x - bas) }; reconnait(a); Object.assign(pinceau, { d: a.d, g: a.g, inv: a.inv, sp: a.sp }); pinceau.n = a.n; } else if (!M().lignes || P == ligneOuverte()) plume = Math.min(...L) - bas;
  }
  sale = true;
}
{ // the length of a line is the machine's
  const longDe_ = longDe, poseLong_ = poseLong;
  longDe = (P) => LONGS.get(P) || longDe_(P);
  poseLong = (P, n) => { const q = LONGS.has(P) && lignesPage().find((z) => z[1] == P); if (!q) return poseLong_(P, n); const l = lim(Math.round(n), 1, P.length); LONGS.set(P, l); sylve.step(q[0], l - 1, '{"end":1}', neufPas ? 1 : 0); neufPas = false; };
}
// Where each line plays: the machine's own place in it, each its own length.
const PLACES_ = [];
function pagePlays(texte_) { PLACES_.splice(0, PLACES_.length, ...texte_.split(",").map(Number)); sale = true; }
ouJoue = (P) => { if (joue < 0) return -1; const t = PLACES_.length ? lignesPage().findIndex((z) => z[1] == P) : -1; return t >= 0 && t < PLACES_.length ? PLACES_[t] : joue % longDe(P); };
// The step whose window is open, or the one chosen while KNOBS SET THIS STEP ONLY is lit: the machine sets it, and the page
// reads what it keeps from the machine (`k`: id -> value).
let ouvertQ = "", gardes_ = null;
const lies = () => Object.keys(S).filter((k) => S[k].lien);
function verrous() {
  const n = pasOuvert(), q = (n && n.qi) || "";
  if (gardes_ && q == ouvertQ) for (const k in gardes_) if (!n.k || !(k in n.k)) sylve.unlock(S[k].lien.n);
  if (q != ouvertQ) { ouvertQ = q; const [l, i] = q.split(":"); sylve.lock(l, q ? +i : -1); }
  gardes_ = null;
}
function tient() { // before a drawing: what the open step keeps
  verrous(); if (!ouvertQ) return;
  const n = pasOuvert(); gardes_ = {};
  for (const k of lies()) if (sylve.marks(S[k].lien.n) & 1) gardes_[k] = S[k].v;
  n.k = { ...gardes_ };
}
{
  const ecrire_ = ecrire;
  ecrire = (k, v) => {
    const n = pasOuvert(), a = S[k]; if (!n || !a || !a.lien || !n.qi) return ecrire_(k, v);
    dernier = k;
    if (!settingStep(k, n)) { sylve.lock("", -1); ouvertQ = ""; a.v = v; return; } // no step keeps those
    verrous(); (n.k = n.k || {})[k] = v; if (gardes_) gardes_[k] = v; a.v = v;
  };
}
/// Once, when the machine of the page is known.
function pasOuvre() {
  S[m + "._"] = { n: "", v: 0, d: 0, t: ":", mv: [], o: [] };
  if (comme("foret")) { CONDS.push("if track before", "if not before"); euclide = () => {}; } // two of its own; its Euclid is written by the machine
  if (M().clesPas) M().ici = (P) => ouJoue(P);
  if (M().voyage_) { // the voyage: the stage it is at, a click goes there; the knob turned last, kept by a stage
    const V = M().voyage_; V.va = (i) => { sylve.seq("voy", i); }; V.part = () => Math.max(0, sylve.state("part")) / 100;
    V.bloque = (i, dit) => { // what is no part of an atmosphere (the engine of a layer...) the machine does not keep: `dit` says what it did
      const a = S[dernier]; if (!a || !a.lien) return "Turn a knob first"; if (!V.p[i]) return "No stage plays";
      const n = a.lien.n, v = sylve.value(n), nb = () => Object.keys(V.p[i].k || {}).length, la = nb(), fini = (ok) => dit && dit((ok ? "Kept: " : "Not one it keeps: ") + a.n);
      sylve.lock("A", i); sylve.set(n, v, 1); sylve.end(); sylve.lock("", -1); ouvertQ = "";
      setTimeout(() => { if (nb() > la || !la) return fini(nb() > la); if (ouvertQ) return; // it had some: is this one of them
        sylve.lock("A", i); setTimeout(() => { const ok = sylve.marks(n) & 1; if (!ouvertQ) sylve.lock("", -1); fini(ok); }, 150); }, 300);
      return "";
    };
    listen("cadre", () => { const s = sylve.state("voy"); if (s != V.i) { V.i = s; sale = true; } });
  }
  if (M().hor_) M().hor_.lit = () => { const t = sylve.state("tic"); return marche && t >= 0 ? t : null; };
  if (comme("canopee")) { // DUO, MELODY: the second line is the machine's; turned off elsewhere, the view goes
    let l2 = -1; const va = M().vaVue;
    listen("cadre", () => { const d = sylve.state("mel"); if (d == 0 && l2 == 1 && (e().vue == "DUO" || e().vue == "MELODY")) { e().vue = "CHORDS"; e().ed = 0; sale = true; } l2 = d; });
    M().vaVue = (t) => { if (va) va(t); else if (t != "DUO") e().ed = 0; if (t == "DUO") sylve.seq("duo", 1); else if (t == "MELODY") sylve.seq("mel", 1); };
  }
  if (!comme("canopee") && !comme("foret")) { // the notes are called what they are where the line plays
    const o = M(), de = o.oct; Object.defineProperty(o, "oct", { configurable: true, enumerable: true, set() {}, get: () => { const t = TETES.get(ligneOuverte()); return t == null || t < 0 ? de : Math.round((t - TON.r) / 12) - 1; } });
  }
  if (M().conds) { const C_ = M().conds, n_ = C_.length - 1; VAL.CONDITION = { u: (n) => n.c / n_, t: (n) => C_[n.c], p: (n, u) => (n.c = Math.round(lim(u, 0, 1) * n_)) }; } // the machine's own list of conditions
  if (M().gardes) { // the eight gestures of POLLEN and SOURCE: held under the mouse, or kept; the same for both sounds
    const G = M().gardes, clef = (i) => id("G" + (i + 1)), masque = (f) => { let n = 0; for (let i = 0; i < 8; i++) if (f(i)) n |= 1 << i; return n; }; let tenu = 0, dits = -1, vu = 0, t = -1e9;
    S[m + ".SuStay"].lien = 1; // the page's own way to click, nothing on the machine
    listen("cadre", () => {
      const h = masque((i) => tenus[clef(i)]); if (h != tenu) sylve.seq("hold", tenu = h);
      const s = sylve.state("kept"); if (s < 0) return; if (dits < 0) dits = s ? 0 : s;
      const g = masque((i) => G["" + e().ed + i]);
      if (g != dits && vu) { sylve.seq("kept", dits = g); t = sylve.now(); for (const j of [0, 1]) for (let i = 0; i < 8; i++) G["" + j + i] = (g >> i) & 1; return; }
      vu = 1; if (s != dits && sylve.now() - t > 500) { dits = s; for (const j of [0, 1]) for (let i = 0; i < 8; i++) G["" + j + i] = (s >> i) & 1; sale = true; }
    });
  }
  if (m == "chant") { // its phrases are its scenes, eight to a page; no chord is said to it
    const F = M().phrases_, base = () => Math.max(0, SCN.ici) & 24; let la = -1;
    SEQ.C = Object.assign(Array.from({ length: NP }, vide), { cle: "chant.Len" }); ACC.fill(null); for (const P of F.PH) P.forEach((n, i) => (P[i] = vide()));
    const JQ = M().joue_, partie = [0, 1, 2], bits = (q) => { const s = sylve.state(q); return partie.map((j) => (s > 0 ? (s >> j) & 1 : 0)); }, faits = {}; // who plays each part, which are heard
    JQ.liste = () => { const L_ = partie.map((j) => vraieListe("parts" + j)); return L_[0].map((z, i) => [z[0], ...partie.map((j) => { const f = faits[i + " " + j]; return f && sylve.now() - f[1] < 500 ? f[0] : L_[j][i] && L_[j][i][1] ? 1 : 0; })]); };
    JQ.clic = (i, j) => { faits[i + " " + j] = [JQ.liste()[i][1 + j] ? 0 : 1, sylve.now()]; prendListe("parts" + j, i); };
    JQ.muettes = () => bits("mu"); JQ.seules = () => bits("so"); JQ.muet = (j) => { sylve.seq("mu", j); }; JQ.solo = (j) => { sylve.seq("so", j); };
    { let vu = ""; listen("cadre", () => { const n = sylve.state("mu") + " " + sylve.state("so"); if (n != vu) { vu = n; sale = true; } }); }
    M().vaPhrase = (k) => vaS(base() + k); M().menuPhrase = (k, x, y) => menuScene(x, y, base() + k); M().suitPhrase = (k, z) => sylve.scene("chain", base() + k, z ? base() + z - 1 : -1);
    listen("cadre", () => { F.NX.forEach((_, q) => { const n = SCN.chain[base() + q] ?? -1; F.NX[q] = n >= base() && n < base() + 8 ? n - base() + 1 : 0; }); const k = Math.max(0, SCN.ici); if (k != la) { la = k; F.ouverte(k % 8); bulle = null; sale = true; } });
  }
  if (m == "epine") { // the pad chosen, of the machine and of the page: whoever changed it last
    const F = M().pads_; let la = -1, dit = -1, t = 0; const envoie = (p, vel) => { la = dit = p; t = sylve.now(); sylve.seq("pad", p * 128 + vel); };
    M().tape = (p, vel) => { F.ici = p; envoie(p, lim(Math.round(vel), 1, 127)); };
    listen("cadre", () => { const s = sylve.state("pad"); if (s < 0) return; if (dit >= 0 && s != dit && sylve.now() - t < 500) return; dit = -1; if (s != la) { la = s; if (F.ici != s) { F.ici = s; sale = true; } } else if (F.ici != la) envoie(F.ici, 0); if (sale) F.suit(); });
  }
  if (!comme("racine")) return;
  // DUO is the machine's: its view turns it on; turned off elsewhere, the view goes
  let duo = -1; const va = M().vaVue;
  listen("cadre", () => { const d = sylve.state("duo"); if (d == 0 && duo == 1 && e().vue == "DUO") { e().vue = "STEPS"; e().ed = 0; sale = true; } duo = d; });
  M().vaVue = (t) => { if (va) va(t); if (t == "DUO") sylve.seq("duo", 1); else if (!va) e().ed = 0; };
}

// --- asked for each cell of a drawing, the same all along it
const memo = new Map();
let enDessin = false;
{
  const une = (f) => (a) => { if (!enDessin) return f(a); const k = a === undefined ? f : a; if (!memo.has(k)) memo.set(k, f(a)); return memo.get(k); };
  pleins = une(pleins); pagesDe = une(pagesDe); pageDe = une(pageDe);
  const voit = visibles; visibles = (ks) => { enVue++; try { return voit(ks); } finally { enVue--; } };
}

// --- the page in its window: the machine alone, as high as there is room; the frame around it is the window's
let hauteur = 952;
basVu = () => hauteur - 6;
plan = function () {
  const fin = hauteur - 16, w = XF - X0, u = lim((fin - 744) / 192, -0.6, 1.6), sd = M().sansDefil && M().sansDefil(), hs = Math.round(322 + 148 * u), h8 = Math.round(lim(96 + 12 * u, 84, 112)), yt = 96 + hs + 8, y8 = yt + 38, ys = y8 + h8 + 6;
  return { barre: { x: X0, y: 60, w }, seq: { x: X0, y: 96, w, h: sd ? hs : hs - 26 }, defil: sd ? null : { x: X0, y: 96 + hs - 20, w, h: 20 }, tete: { x: X0, y: yt, w }, jeu: comme("foret") || M().sansJeu ? null : { x: M().xJeu || 760, y: yt, w: XF - (M().xJeu || 760) }, huit: { x: X0, y: y8, w, h: h8 }, son: { x: X0, y: ys, w, h: fin - ys } };
};
dessine = function () { sale = true; };
function peins() { // once a picture at most, whatever the number of gestures since the last
  tient(); sale = false; Z = []; memo.clear(); enDessin = true; enVue++;
  try {
    svg.innerHTML = defs() + `<defs>${PISTES.map((p, t) => `<radialGradient id="t${t}" cx=".36" cy=".28" r=".85"><stop offset="0" stop-color="${mel(p[4], "#FFFFFF", 0.45)}"/><stop offset=".58" stop-color="${p[4]}"/><stop offset="1" stop-color="${mel(p[4], "#000000", 0.35)}"/></radialGradient>`).join("")}</defs>` + machine() + emporte();
  } finally { enDessin = false; enVue--; }
}
/// Where a word is, for the help (Page.cpp, where): "SEQ tab", "SEQ>STEPS", "SEQ>STEPS>LENGTH", a name alone, the phrase of a
/// button. "1" and the zone: it is there; "0" and the zone: what leads to it; "t" and a word: the button that says it. `va`: go there.
const nomZone = (z) => { const h = z.h || ""; for (const s of [": drag up or down", ": drag sideways", ": while you hold it"]) { const i = h.indexOf(s); if (i > 0) return h.slice(0, i); } return h; };
const sansEt = (t) => t.split("&amp;").join("&").toUpperCase();
const zoneDite = (t) => {
  const q = sansEt(t);
  // A conditional hint can replace the drag instructions. Keep the knob's name searchable.
  return Z.findIndex((z) => z && ((z.h && sansEt(nomZone(z)) == q) ||
    (z.setting && S[z.setting] && sansEt(S[z.setting].n || "") == q)));
};
function pageSpot(mot, va) {
  const O = M().ong, P_ = mot.split(">").map((t) => t.trim()), seul = mot.slice(-4) == " tab" ? mot.slice(0, -4) : null, noms_ = Object.keys(O);
  const onglet = (t) => Z.findIndex((z) => z && z.h == t + ": " + ((M().aide || {})[t] || AIDE[t])), page = (p) => Z.findIndex((z) => z && z.h == "The page " + nomPage(p));
  if (mot.slice(0, 6) == "#step ") { // a step of the line shown, its number from 1 (robot)
    const k = +mot.slice(6) - 1, avant_ = lePas, ed = e().ed, i = Z.findIndex((z) => { if (!z || !z.lp) return false; lePas = null; choisitPas(z, { x: 0, y: 0 }); const la = lePas && lePas.i == k && e().ed == ed; e().ed = ed; return la; });
    lePas = avant_; return i < 0 ? "" : "1" + i;
  }
  if (seul) { const t = noms_.find((q) => q.toUpperCase() == seul.toUpperCase()); return t ? "1" + onglet(t) : ""; }
  let o = P_.length > 1 && O[P_[0]] ? P_[0] : null, p = o ? P_[1] : null, n = o ? P_.slice(2).join(">") : mot;
  // The quick controls can also say Amount. Use the actual DUCK knob.
  if (o == "FX" && p == "DUCK + GLUE" && o == e().ong && p == pageDe() && (n == "Amount" || n == "Release")) {
    const k = id(n == "Amount" ? "Duck" : "DuckRel"), i = Z.findIndex((z) => z && z.setting == k);
    return i < 0 ? "" : "1" + i;
  }
  if (n && (!o || (o == e().ong && p == pageDe()))) { const i = zoneDite(n); if (i >= 0) return "1" + i; }
  if (!o) { // a setting on another page
    for (const a of noms_) for (const b in O[a]) if (!o && Array.isArray(O[a][b]) && O[a][b].some((c) => (c[2] || []).some((k) => S[id(k)] && sansEt(S[id(k)].n || "") == sansEt(n)))) { o = a; p = b; }
    if (!o || (o == e().ong && p == pageDe())) return "t" + n;
  }
  if (!O[o][p]) return "";
  const ici_ = o == e().ong && p == pageDe();
  if (va) { if (!ici_) { vaA(o, p); bulle = menu = null; sale = true; } return ""; }
  if (ici_) return n ? "t" + n : "1" + page(p);
  const i = o == e().ong ? page(p) : onglet(o); return i < 0 ? "" : "0" + i;
}
/// The window opened this page on a machine, of this height.
function pageOpen(q, h) { SEULE = m = q; hauteur = h; tiroir = "MIXER"; K = TH[m]; rendHuit(); pasOuvre(); sale = true; }
/// The eight of the band, as the hand put them: kept in the session.
gardeHuit = () => { const t = HUIT[m].join("|"); sylve.band(t == HUIT0[m].join("|") ? "" : t); };
function rendHuit() { const l = String((sylve.band && sylve.band()) || "").split("|"); if (l.length == HUIT0[m].length) HUIT[m] = l.map((z, i) => (S[id(z.split("~")[0])] ? z : HUIT0[m][i])); }
/// Escape on SEVE, which it closes (Shell.cpp): a menu or a window of the page goes first. "1": one went.
/// A file let go on the page: which of the two places of its machine it fell on (a fraction of the width, as on the panel), "" = as it fell.
function pageDrop(x, y) { return typeof deposeOu == "function" ? String(deposeOu(x, y)) : ""; }
function pageTypes() { return saisie ? "1" : ""; } // a value is being typed: the keys are the page's
function pageTyped() { if (saisie) { finSaisie(true); dessine(); } }
function pageShut() { if (!menu && !bulle) return ""; pageKey("Escape", 0); return "1"; }
/// Before each picture: `o` = what the machine says now (it plays, where it is, what moved since).
function pagePicture(o) {
  pageTick();
  if (o.h && o.h != hauteur) { hauteur = o.h; sale = true; }
  if (o.play != marche) { marche = o.play; if (!marche) { joue = -1; passe = []; } sale = true; }
  if (marche && o.step != joue) { joue = o.step; sale = true; }
  if (o.moved) sale = true;
  { const s = sylve.state("seq"); if (s != seqVu) { seqVu = s; sale = true; } } // stopped from SESSION, back on the bar
  suitElement(); if (M().suitPage) M().suitPage(); litEtats(); lisLiens(); ecoute(); fire("cadre"); if (sale && enMain_) rends(); // heard while the hand still holds it
  // The session columns live above the page, in the same widget as L. Keep the knobs on its selected source.
  const panel = bulle && bulle.panel;
  if (sylve.linksPanel) {
    const choice = sylve.linksPanel(panel || 0, panel ? laSource(source) : -1, replie || menu ? 1 : 0);
    if (panel == 1 && choice != -2) {
      const row = choice >= 0 ? SOURCES[Math.floor(choice / 2)] : null, note = choice >= 0 && choice % 2 == 1;
      if (!!bulle.unavailable != !row || !!bulle.note != note || (row && source != row[0])) {
        if (row) source = row[0];
        bulle.unavailable = !row; bulle.note = note; sale = true;
      }
    }
  }
  if (sale) peins();
}
/// The same, in numbers, from the window. Gives back the drawing's own height when it wants more room than it has.
function pageFrame(h, play, step, moved) { pagePicture({ h: Math.round(h), play: !!play, step, moved: !!moved }); }
/// For the checks (the robot: "page pageAudit"): the buttons, the settings and the lines of this page that find nothing in the
/// machine now. Nothing is done to it. "dead" = its button does nothing, "still" = a setting that moves on the page only.
function pageAudit() {
  const peut = (q, codes) => { // a switch whose line changes its words is tried both ways
    const a = page(q); if (!a || a.t != "!" || codes.indexOf("{" + q + ":") < 0) return codes.split(" || ").some(actesPeut);
    const v = a.v; a.v = 0; const x = codes.split(" || ").some(actesPeut); a.v = 1; const y = codes.split(" || ").some(actesPeut); a.v = v; return x || y;
  };
  const dead = [], still = [], A = Object.assign({}, ACTES.all, ACTES[m] || {}), E_ = Object.assign({}, ETATS.all, ETATS[m] || {}), page = (q) => S[m + "." + q];
  const G_ = M().gestes || {}, la = { SOUNDS: G_.sons ? G_.sons[1] : [], PATTERN: G_.motif ? G_.motif[1] : ["Copy", "Paste", "Double", "Quantize", "Clear", "Copy one track to..."] }; // the lines this page shows under its two buttons
  const vue_ = (q) => { const i = q.indexOf("/"), l = la[q.slice(0, i)]; return i < 0 || !l || l.includes(q.slice(i + 1)); }, cite = JSON.stringify([A, E_]);
  const natif_ = {}; if (NATIFS[m]) for (const o of NATIFS[m].o) for (const i in o) natif_[i] = 1; // tied when its engine, or its slot, is the one shown
  const ailleurs = (k, c) => { return !!TENUS_[k] || !!natif_[c] || (M().ecrits || []).includes(c) || (natif_.E11a && /^E\d\d[a-l]$/.test(c)) || S[k].t == "x" || /^Su(Keys|KeyHow|Who)$/.test(c) || cite.includes("{" + c + "}") || cite.includes("{" + c + ":") || (!!M().gardes && /^(G\d|SuStay)$/.test(c)); }; // read from the machine another way, chosen for the line of a menu, or held (sylve.seq)
  for (const q in A) if ((!/^((Su|Op)[A-Z]|Player$)/.test(q) || page(q)) && vue_(q) && !peut(q, A[q]) && !actesPale(q)) dead.push(q + "=" + A[q]); // a pale line says why itself
  for (const q in E_) if (page(q) && !page(q).lien) { const t = E_[q], v = actesVoie(m + "." + q, t); if (page(q).t == "!" ? !actesLigne(v) : !actesLignes(v).length) dead.push(q + "=" + t); }
  for (const k in S) { const a = coupe(k); if (!a || a[0] != m || a[1] || S[k].lien || /^Own/.test(a[2]) || (LIENS[m] || {})[a[2]] || A[a[2]] || E_[a[2]] || (M().fait || {})[a[2]] || ailleurs(k, a[2])) continue; still.push(a[2]); }
  const loose = [], O_ = M().ong; // drawn, named in LIENS, and no such setting in the machine now: a knob that turns nothing
  for (const a in O_) for (const p in O_[a]) if (Array.isArray(O_[a][p])) for (const b of O_[a][p]) for (const c_ of visibles((b[2] || []).slice())) { // what the page hides is not loose: "hidden" below
    const k = id(c_), s = S[k], c = coupe(k) ? coupe(k)[2] : ""; if (s && !s.lien && (LIENS[m] || {})[c] && !natif_[c] && !loose.includes(a + "/" + p + "/" + c)) loose.push(a + "/" + p + "/" + c);
  }
  const caches = [], des = b => (b[2] || []).map(c_ => coupe(id(c_)) ? coupe(id(c_))[2] : ""); // a whole block of settings with one missing: its place in LIENS is wrong
  for (const a in O_) for (const p in O_[a]) if (Array.isArray(O_[a][p])) for (const b of O_[a][p]) { const l = des(b), non = l.filter((c) => c && S[m + "." + c] && S[m + "." + c].lien === null && (LIENS[m] || {})[c] && !natif_[c]); if (non.length) caches.push(...non.map((c) => p + "/" + c)); }
  return "dead: " + (dead.join(" ; ") || "none") + " | still: " + (still.join(" ") || "none") + " | loose: " + (loose.join(" ") || "none") + " | hidden: " + (caches.join(" ") || "none");
}
