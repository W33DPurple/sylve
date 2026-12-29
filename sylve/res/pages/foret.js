// The page walks the displayed rows. Saved VOICE numbers never include file positions.
function choixForet(q, t) {
  const c = parCle[(t + 1) + "_file/" + t], mot = (i) => c ? String(sylve.words(c.n, i)) : "";
  const fichier = q.v == q.sample, ici = c ? Math.round(sylve.value(c.n)) : -1;
  const n = q.l.length, autres = (fichier || mot(-1)) && ici < 0 ? 1 : 0, nb = Math.max(0, +mot(-3) || 0);
  const i = fichier ? n + (ici < 0 ? 0 : ici) : q.l.findIndex((z) => z[0] == q.v);
  const nom = (j) => j < n ? q.l[j][1] : propreT(mot(j - n - autres) || "SAMPLE");
  const va = (j) => {
    if (j < 0 || j >= n + autres + nb) return;
    if (j < n) q.voix(q.l[j][0]);
    else if (j == i) coup(t, { v: 100 });
    else if (c) { sylve.set(c.n, j - n - autres, 1); sylve.end(); }
  };
  return { i, va, nom, total: n + autres + nb, titre: fichier ? "SAMPLE" : q.l[i] ? q.l[i][2] : "", nomIci: fichier ? propreT(mot(-1) || "SAMPLE") : q.nom };
}
function menuForet(q, choix, x, y) {
  const cols = [], lignes = Math.max(2, Math.min(13, Math.floor((basVu() - 88) / 30)));
  const ajoute = (titre, debut, n) => {
    if (n) cols.push({ titre, debut, n, page: choix.i >= debut && choix.i < debut + n ? Math.floor((choix.i - debut) / lignes) : 0 });
  };
  let a = 0;
  while (a < q.l.length) {
    let b = a + 1;
    while (b < q.l.length && q.l[b][2] == q.l[a][2]) b++;
    ajoute(q.l[a][2], a, b - a); a = b;
  }
  ajoute("SAMPLES", a, choix.total - a);
  if (!cols.length) return;
  const largeur = (z) => z.titre == "SAMPLES" ? 244 : 158;
  let w = 12, h = 0;
  for (const z of cols) { w += largeur(z); h = Math.max(h, 44 + 30 * Math.min(lignes, z.n) + (z.n > lignes ? 32 : 0)); }
  menu = { grille: () => {
    const X = lim(x, 8, W - w - 8), Y = lim(y + 34, 6, basVu() - h - 6);
    let o = zone({ garde: 1 }, R(X, Y, w, h, 10, K.bulle, 'stroke="' + K.acc + '" stroke-width="1.6"')), dx = X + 6;
    for (const z of cols) {
      const l = largeur(z), debut = z.debut + z.page * lignes, fin = Math.min(z.debut + z.n, debut + lignes);
      o += T(dx + 10, Y + 24, z.titre, 13, K.txt);
      for (let j = debut; j < fin; j++) {
        const k = j, nom = choix.nom(j), haut = Y + 36 + (j - debut) * 30, on = j == choix.i;
        o += zone({ garde: 1, clic: () => { menu = null; choix.va(k); }, h: nom }, R(dx + 2, haut, l - 4, 29, 6, on ? K.sel : "transparent") + T(dx + 10, haut + 20, nom.length > 23 ? nom.slice(0, 22) + "..." : nom, 14, on ? K.txt : INK));
      }
      if (z.n > lignes) {
        const pages = Math.ceil(z.n / lignes), bas = Y + h - 34;
        o += T(dx + l / 2, bas + 19, (z.page + 1) + " / " + pages, 13, DIM, "middle");
        for (const d of [-1, 1]) {
          const xx = dx + (d < 0 ? 4 : l - 38);
          o += zone({ garde: 1, clic: () => { z.page = lim(z.page + d, 0, pages - 1); } }, R(xx, bas, 34, 27, 6, K.noir) + T(xx + 17, bas + 19, d < 0 ? "\u2039" : "\u203a", 16, INK, "middle"));
        }
      }
      dx += l;
    }
    return o;
  } };
}

// A switch keeps its continuous parameter and any step locks. Only the
// positions offered on this page change when the track takes another voice.
function nombresForet(nom, k, listeF) {
  // Integer counts read by the voices. Keep the original curve for locks.
  const compte = (n, debut, puissance) => {
    const mots = Array.from({ length: n }, (_, j) => String(j + debut));
    if (puissance) listeF(mots, (v) => Math.round((n - 1) * v ** puissance), (i) => (i / (n - 1)) ** (1 / puissance));
    else listeF(mots, (v) => Math.floor((n - 0.01) * v), (i) => (i + 0.5) / (n - 0.01));
  };
  if (k == "X7" && /^E12 /.test(nom)) compte(25, 0, 2);
  if (k == "X7" && /^DMX /.test(nom)) compte(12, 1, 1.5);
  if (k == "X4" && nom == "MP GUIRO") compte(3, 1, 0);
  if (k == "X4" && nom == "PK RATCH") compte(16, 1, 2);
  if (k == "X4" && (nom == "DRM CLAP" || nom == "AR CPCL")) compte(8, 1, 1);
  if (k == "X4" && nom == "EFM CP") compte(7, 1, 1);
  if (k == "X6" && nom == "ND CLAP") compte(8, 1, 1);
  if (k == "X4" && nom == "P23 CLAP") compte(5, 0, 0);
  if ((k == "X6" && nom == "GT CLAP") || (k == "X5" && nom == "GT TAMB")) compte(5, 1, 0);
  if (k == "X3" && nom == "MO RELAY") compte(6, 1, 0);
  if (k == "X4" && nom == "PP CARDS") compte(22, 3, 0);
  if (k == "X4" && /^PL /.test(nom)) compte(/^(PL HEEL|PL TOE|PL RUB)$/.test(nom) ? 4 : 7, 1, 0);
  if (k == "X4" && nom == "PH FRAME") compte(9, 1, 0);
  if (k == "X3" && nom == "PH DIAL") listeF(["1", "2", "3", "4", "5", "6", "7", "8", "9", "0"], (v) => Math.floor(9.99 * v), (i) => (i + 0.5) / 9.99);
  if (k == "X4" && nom == "PH COINS") compte(6, 1, 0);
  if (k == "X4" && nom == "RD DUGA") compte(8, 1, 0);
  if (k == "X4" && nom == "RD DAWN") compte(4, 1, 0);
  if (k == "X4" && nom == "RD KEY") listeF(["DOT", "I", "A", "D", "V"], (v) => Math.floor(4.99 * v), (i) => (i + 0.5) / 4.99);
  if (k == "X3" && nom == "FA GROUS") compte(9, 1, 0);
  if (k == "X3" && nom == "FA CRICK") compte(5, 1, 0);
  if (k == "X3" && nom == "FA PECKR") compte(18, 1, 0);
  if (k == "X4" && nom == "FA BIRD") compte(5, 1, 0);
  if (k == "X4" && nom == "FA CICAD") compte(4, 1, 0);
  if (k == "X4" && nom == "FA SNAKE") compte(8, 1, 0);
}
function propreForet(k, a) {
  const t = e().ed, q = laVoix(t);
  if (!q) return k != "SampleSync" && !!a.n;
  const fichier = q.v == q.sample, c = parCle[(t + 1) + "_file/" + t];
  const etat = fichier && c ? String(sylve.words(c.n, -2)).split(",") : [];
  if (k == "SampleSync") return fichier && (+etat[1] > 0 || a.v != 0);
  if (!a.lien) return !!a.n;
  const n = Math.min(64, +etat[0] || 0), cle = q.v + "/" + n;
  if (a.voixF != cle) {
    a.voixF = cle; a.t = ":"; a.o = []; a.rang = null;
    const listeF = (mots, lire, donner) => { a.t = "="; a.o = mots; a.rang = { lire, donner }; };
    if (fichier) {
      if (k == "X6") a.t = "!";
      if (k == "X7" && n > 1) listeF(["ALL", ...Array.from({ length: n }, (_, j) => "Slice " + (j + 1))], (v) => v >= 0.5 ? 0 : Math.min(n, 1 + Math.floor(v * 128)), (i) => i ? (i - 0.5) / 128 : 0.5);
      if (k == "X8") listeF(["DROP RAW", "SP RAW", "OFF", "SP FIX", "SP DYN", "DROP FIX", "DROP DYN"], (v) => v < 0.1 ? 0 : v < 0.4 ? 1 : v <= Math.fround(0.6) ? 2 : v <= Math.fround(0.8) ? 3 : v < Math.fround(0.95) ? 4 : v < Math.fround(0.98) ? 5 : 6, (i) => [0.05, 0.2, 0.5, 0.7, 0.9, 0.965, 1][i]);
    } else {
      const row = q.l.find((z) => z[0] == q.v);
      if (row) nombresForet(row[1], k, listeF);
      for (const z of (row && row[3]) || []) if ("X" + z[0] == k) {
        const N = z.length - 1;
        const arrondi = row[1] == "BYTEBEAT" && (k == "X3" || k == "X8");
        const pas = row[1] == "DFAM" || (row[1] == "BYTEBEAT" && (k == "X5" || k == "X7")) ? N - 0.01 : N;
        listeF(z.slice(1).map(propreT), (v) => arrondi ? Math.round(v * (N - 1)) : Math.min(N - 1, Math.floor(v * pas)), (i) => arrondi ? i / (N - 1) : (i + 0.5) / pas);
      }
    }
    a.d = a.vers(a.lien.def);
  }
  return !!a.n && !(fichier && k == "X7" && n < 2);
}
function texteForet(k, v) {
  const p = coupe(k), t = p[1], q = p[2], ref = pisteA(t), ms = (x) => Math.round(x) + " ms";
  if (q == "Hold") return v >= 0.995 ? "FREE" : S[ref + "HoldSync"].v ? ["1/16", "1/8", "1/4", "1/2", "1 bar", "2 bars"][Math.min(5, Math.floor(v * 6))] : ms(2000 * v * v);
  if (/^X[1-4]$/.test(q)) {
    const z = laVoix(t);
    if (z && z.v == z.sample) {
      if (q == "X1" && !S[ref + "InKey"].v) return (v < 0.5 ? -1 : 1) * Math.round(Math.abs(v - 0.5) * 48) + " st";
      if (q == "X2") return v >= 0.995 ? "FULL" : ms(20 * 2 ** (8 * v));
      if (q == "X3") return Math.round(90 * v) + "%";
      if (q == "X4") return v > 0 ? Math.round(400 * Math.log10(2 * v)) / 10 + " dB" : "MUTE";
    }
  }
  return "";
}
function attendForet(k) {
  const p = coupe(k); if (!p || p[0] != "foret") return false;
  const ref = pisteA(p[1]), q = p[2], val = (s) => S[ref + s].v;
  if (q == "InKey") {
    const z = laVoix(p[1]), r = z && z.l.find((row) => row[0] == z.v);
    return !!r && (r[4] == 0 || r[4] == 2);
  }
  if (q == "STune" || q == "SDecay") return !val("SLevel");
  if (q == "MTune" || q == "MDecay" || q == "MBright") return !val("MLevel");
  if (q == "Decay") return val("Hold") >= 0.995;
  if (/^X\d+$/.test(q) && val("Hold") < 0.995 && S[ref + q].v > 0.985 && /decay|length/i.test(S[ref + q].n)) return true; // wide open under the envelope of AMP: that one ends the sound
  if (q == "PTime") return val("PEnv") == 0.5;
  if (/^(Cutoff|Reso|Env|FAtt|FDecay|VelF|KeyTrk)$/.test(q)) return !val("Filter") || ((q == "FAtt" || q == "FDecay") && val("Env") == 0.5);
  if (q == "DType" || q == "DrvPos") return !val("Drive") && !S[ref + "Drive"].mv.length;
  if (q == "FoldT" || q == "FoldPl" || q == "Symm") return !val("Fold") && !val("FoldVel") && val("FoldEnv") == 0.5;
  if (q == "LRate") return !!val("LSync");
  if (q == "RLen") return !val("Retrig");
  return false;
}
