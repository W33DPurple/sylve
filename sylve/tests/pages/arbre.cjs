// A page's JavaScript, read once and for all: the tree the window walks (app/ui/Js.cpp). Every name has its place, found here.
// node --expose-internals tests/pages/arbre.cjs <from> <to> [english.json]   each <from>/*.js -> <to>/*.arb
const acorn = require("internal/deps/acorn/acorn/dist/acorn"), fs = require("fs"), path = require("path");
const OPS = [...fs.readFileSync(path.join(__dirname, "../../app/ui/JsOps.inl"), "utf8").matchAll(/^OP\((\w+), "(\w*)"\)/gm)].map((a) => [a[1], a[2]]);
const O = Object.fromEntries(OPS.map(([n], i) => [n, i])), SIG = OPS.map((q) => q[1]);
const BIN = { "+": "ADD", "-": "SUB", "*": "MUL", "/": "DIV", "%": "MOD", "**": "POW", "==": "EQ", "!=": "NE", "===": "SAME", "!==": "DIFF", "<": "LT", ">": "GT", "<=": "LE", ">=": "GE", "&": "BAND", "|": "BOR", "^": "BXOR", "<<": "SHL", ">>": "SHR", ">>>": "USHR", in: "IN", "&&": "AND", "||": "OR", "??": "ELSE" };

function arbre(src, name) {
  const strs = [], strAt = new Map(), nums = [], numAt = new Map(), funs = [];
  const str = (s) => (strAt.has(s) || (strAt.set(s, strs.length), strs.push(s)), strAt.get(s)), num = (v) => { const k = Object.is(v, -0) ? "-0" : v; return numAt.has(k) || (numAt.set(k, nums.length), nums.push(v)), numAt.get(k); };
  const no = (n, why) => { const l = acorn.getLineInfo(src, n.start); throw new Error(`${name}:${l.line}:${l.column} ${why} : ${src.slice(n.start, n.start + 80)}`); };
  const line = (n) => acorn.getLineInfo(src, n.start).line;

  // ---- first walk: the scopes, who is seen from an inner function
  // scope: { fn, up, vars: Map name -> { fn, held, slot }, top }   held: an inner function keeps it, it lives in an Env
  const names = (p, f) => {
    if (!p) return;
    if (p.type == "Identifier") f(p.name); else if (p.type == "ArrayPattern") p.elements.forEach((q) => names(q, f)); else if (p.type == "ObjectPattern") p.properties.forEach((q) => names(q.type == "RestElement" ? q.argument : q.value, f));
    else if (p.type == "AssignmentPattern") names(p.left, f); else if (p.type == "RestElement") names(p.argument, f); else no(p, "motif");
  };
  const scope = (up, fn) => ({ up, fn, vars: new Map() }), put = (s, n) => { if (!s.vars.has(n)) s.vars.set(n, { fn: s.fn, held: false, slot: -1, top: !!s.top }); return s.vars.get(n); };
  const hoist = (body, s) => { for (const d of body) if (d.type == "VariableDeclaration") { if (d.kind == "var") no(d, "var"); d.declarations.forEach((q) => names(q.id, (n) => put(s, n))); } else if (d.type == "FunctionDeclaration") put(s, d.id.name); else if (d.type == "ClassDeclaration") no(d, "class"); };
  const look = (s, n) => { for (; s; s = s.up) if (s.vars.has(n)) return s.vars.get(n); return null; };
  const use = (s, n) => { const v = look(s, n); if (v && !v.top && v.fn != s.fn) v.held = true; };
  const kids = (n, f) => { for (const k in n) { if (k == "type" || k == "start" || k == "end" || k[0] == "_") continue; const v = n[k]; if (Array.isArray(v)) v.forEach((q) => q && q.type && f(q)); else if (v && v.type) f(v); } };
  const see = (n, s) => {
    const go = (q) => q && see(q, s);
    switch (n.type) {
      case "Identifier": return use(s, n.name);
      case "ThisExpression": { let f = s.fn; while (f && f.arrow) f = f.up; if (!f) return; f.self = true; put(f.scope, "this"); return use(s, "this"); }
      case "MemberExpression": go(n.object); return n.computed ? go(n.property) : undefined;
      case "Property": if (n.computed) go(n.key); return go(n.value);
      case "FunctionDeclaration": case "FunctionExpression": case "ArrowFunctionExpression": {
        if (n.async || n.generator) no(n, "async");
        const fn = (n._fn = { arrow: n.type[0] == "A", up: s.fn, locals: 0 }), q = (fn.scope = scope(s, fn));
        if (n.type == "FunctionExpression" && n.id) put(q, n.id.name);
        n.params.forEach((p) => names(p, (x) => put(q, x)));
        if (n.body.type == "BlockStatement") hoist(n.body.body, q);
        n.params.forEach((p) => see(p, q));
        return n.body.type == "BlockStatement" ? n.body.body.forEach((x) => see(x, q)) : see(n.body, q);
      }
      case "BlockStatement": { const q = (n._s = scope(s, s.fn)); hoist(n.body, q); return n.body.forEach((x) => see(x, q)); }
      case "SwitchStatement": { go(n.discriminant); const q = (n._s = scope(s, s.fn)); n.cases.forEach((c) => hoist(c.consequent, q)); return n.cases.forEach((c) => { if (c.test) see(c.test, q); c.consequent.forEach((x) => see(x, q)); }); }
      case "ForStatement": { const q = (n._s = scope(s, s.fn)); if (n.init && n.init.type == "VariableDeclaration") hoist([n.init], q); return [n.init, n.test, n.update, n.body].forEach((x) => x && see(x, q)); }
      case "ForOfStatement": case "ForInStatement": { const q = (n._s = scope(s, s.fn)); if (n.left.type == "VariableDeclaration") hoist([n.left], q); see(n.right, s); see(n.left, q); return see(n.body, q); }
      case "CatchClause": { const q = (n._s = scope(s, s.fn)); if (n.param) names(n.param, (x) => put(q, x)), see(n.param, q); return see(n.body, q); }
      case "ClassDeclaration": case "ClassExpression": case "LabeledStatement": case "TaggedTemplateExpression": case "YieldExpression": case "AwaitExpression": case "ChainExpression": return no(n, "pas prévu");
      default: return kids(n, go);
    }
  };

  // ---- second walk: the tree
  // a scope that keeps something for an inner function makes an Env when it is entered
  const held = (s) => { let k = 0; for (const v of s.vars.values()) if (v.held && !v.top) v.slot = k++; s.env = k; return k; };
  const place = (s, n) => {
    let far = 0;
    for (let q = s; q; q = q.up) { const v = q.vars.get(n); if (v) { if (v.top) return ["GLO", str(n)]; if (v.held) return ["ENV", far, v.slot]; if (v.slot < 0) v.slot = v.fn.locals++; return ["LOC", v.slot]; } if (q.env) far++; }
    return ["GLO", str(n)];
  };
  const set = (s, n, val, first) => { const p = place(s, n); return p[0] == "GLO" ? [first ? "DEFGLO" : "SETGLO", p[1], val] : ["SET" + p[0], ...p.slice(1), val]; };
  const temp = (s) => s.fn.locals++;
  /// Gives `val` to a pattern: the nodes to run.
  const give = (p, val, s, first, out) => {
    switch (p.type) {
      case "Identifier": return void out.push(set(s, p.name, val, first));
      case "MemberExpression": return void out.push(p.computed ? ["PUTAT", ex(p.object, s), ex(p.property, s), val] : ["PUT", str(p.property.name), ex(p.object, s), val]);
      case "AssignmentPattern": return give(p.left, ["DEFV", val, ex(p.right, s)], s, first, out);
      case "ArrayPattern": { const t = temp(s); out.push(["SETLOC", t, ["ITER", val]]); return p.elements.forEach((q, i) => q && (q.type == "RestElement" ? give(q.argument, ["TAIL", i, ["LOC", t]], s, first, out) : give(q, ["AT", ["LOC", t], ["NUM", num(i)]], s, first, out))); }
      case "ObjectPattern": {
        const t = temp(s), took = []; out.push(["SETLOC", t, val]);
        return p.properties.forEach((q) => {
          if (q.type == "RestElement") return give(q.argument, ["OTHERS", ["LOC", t], took], s, first, out);
          if (q.computed) return give(q.value, ["AT", ["LOC", t], ex(q.key, s)], s, first, out);
          const k = str(String(q.key.type == "Identifier" ? q.key.name : q.key.value)); took.push(["STR", k]); give(q.value, ["GET", k, ["LOC", t]], s, first, out);
        });
      }
      default: no(p, "motif");
    }
  };
  const list = (a, s) => a.map((q) => (q == null ? ["UNDEF"] : q.type == "SpreadElement" ? ["SPREAD", ex(q.argument, s)] : ex(q, s))), spread = (a) => +a.some((q) => q && q.type == "SpreadElement");
  const fun = (n, s, called) => {
    const fn = n._fn, q = fn.scope, np = n.params.length, pro = [];
    fn.locals = np; // the arguments come in the first places
    held(q);
    if (n.type == "FunctionExpression" && n.id) pro.push(set(q, n.id.name, ["CALLEE"]));
    if (fn.self) pro.push(set(q, "this", ["SELF"]));
    n.params.forEach((p, i) => {
      if (p.type == "Identifier" && !q.vars.get(p.name).held && q.vars.get(p.name).slot < 0) q.vars.get(p.name).slot = i;
      else if (p.type == "RestElement") { fn.rest = i; give(p.argument, ["LOC", i], q, false, pro); }
      else give(p, ["LOC", i], q, false, pro);
    });
    const body = n.body.type == "BlockStatement" ? [...first(n.body.body, q), ...n.body.body.map((x) => st(x, q))] : [["RET", ex(n.body, q)]];
    const at = funs.length; funs.push(null);
    funs[at] = { np, rest: fn.rest ?? -1, locals: fn.locals, env: q.env, name: str((n.id && n.id.name) || called || ""), line: line(n), body: ["BLOCK", [...pro, ...body].filter((x) => x[0] != "NONE")] };
    return ["FUN", at];
  };
  const first = (body, s) => body.filter((d) => d.type == "FunctionDeclaration").map((d) => set(s, d.id.name, fun(d, s), s.top));
  const named = (n, s, called) => (n && /Function/.test(n.type) ? fun(n, s, called) : ex(n, s));
  const ex = (n, s) => {
    switch (n.type) {
      case "Literal": if (n.regex) { regle(n); return ["REGEX", str(n.regex.pattern), str(n.regex.flags)]; } return typeof n.value == "number" ? ["NUM", num(n.value)] : typeof n.value == "string" ? ["STR", str(n.value)] : n.value === null ? ["NIL"] : [n.value ? "YES" : "NO"];
      case "Identifier": return n.name == "undefined" && !look(s, n.name) ? ["UNDEF"] : place(s, n.name);
      case "ThisExpression": { let f = s.fn; while (f && f.arrow) f = f.up; return f ? place(s, "this") : ["UNDEF"]; }
      case "TemplateLiteral": { const l = []; n.quasis.forEach((q, i) => { if (q.value.cooked) l.push(["STR", str(q.value.cooked)]); if (i < n.expressions.length) l.push(ex(n.expressions[i], s)); }); return l.length == 1 && l[0][0] == "STR" ? l[0] : ["TEXT", l]; }
      case "ArrayExpression": return ["LIST", list(n.elements, s)];
      case "ObjectExpression": return ["OBJ", n.properties.map((p) => {
        if (p.type == "SpreadElement") return ["SPREAD", ex(p.argument, s)];
        if (p.computed) return ["PROPAT", ex(p.key, s), ex(p.value, s)];
        const k = String(p.key.type == "Identifier" ? p.key.name : p.key.value);
        return [p.kind == "get" ? "GETTER" : p.kind == "set" ? "SETTER" : "PROP", str(k), named(p.value, s, k)];
      })];
      case "FunctionExpression": case "ArrowFunctionExpression": return fun(n, s);
      case "MemberExpression": return n.computed ? (n.property.type == "Literal" && typeof n.property.value == "string" ? ["GET", str(n.property.value), ex(n.object, s)] : ["AT", ex(n.object, s), ex(n.property, s)]) : ["GET", str(n.property.name), ex(n.object, s)];
      case "CallExpression": {
        const c = n.callee, a = list(n.arguments, s), h = spread(n.arguments);
        if (c.type == "MemberExpression") return c.computed ? ["METHAT", h, ex(c.object, s), ex(c.property, s), a] : ["METH", h, str(c.property.name), ex(c.object, s), a];
        return ["CALL", h, ex(c, s), a];
      }
      case "NewExpression": return ["NEW", spread(n.arguments), ex(n.callee, s), list(n.arguments, s)];
      case "UnaryExpression":
        if (n.operator == "delete") return n.argument.computed ? ["DELAT", ex(n.argument.object, s), ex(n.argument.property, s)] : ["DEL", str(n.argument.property.name), ex(n.argument.object, s)];
        if (n.operator == "typeof" && n.argument.type == "Identifier") { const p = place(s, n.argument.name); return p[0] == "GLO" ? ["TYPEOFGLO", p[1]] : ["TYPEOF", p]; }
        if (n.operator == "-" && n.argument.type == "Literal" && typeof n.argument.value == "number") return ["NUM", num(-n.argument.value)];
        return [{ "!": "NOT", "-": "NEG", "+": "POS", "~": "BNOT", typeof: "TYPEOF", void: "VOID" }[n.operator], ex(n.argument, s)];
      case "UpdateExpression": return ["UPD", O.SUB, n.prefix ? 0 : 1, ex(n.argument, s), ["NUM", num(n.operator == "++" ? -1 : 1)]];
      case "BinaryExpression": case "LogicalExpression": return [BIN[n.operator] || no(n, "signe"), ex(n.left, s), ex(n.right, s)];
      case "AssignmentExpression": {
        if (n.operator != "=") { const o = BIN[n.operator.slice(0, -1)]; if (!o || /^(AND|OR|ELSE)$/.test(o)) no(n, "signe"); return ["UPD", O[o], 0, ex(n.left, s), ex(n.right, s)]; }
        if (n.left.type == "Identifier") return set(s, n.left.name, named(n.right, s, n.left.name));
        if (n.left.type == "MemberExpression") { const o = []; give(n.left, named(n.right, s, n.left.property.name), s, false, o); return o[0]; }
        const t = temp(s), o = [["SETLOC", t, ex(n.right, s)]]; give(n.left, ["LOC", t], s, false, o); o.push(["LOC", t]); return ["SEQ", o];
      }
      case "ConditionalExpression": return ["COND", ex(n.test, s), ex(n.consequent, s), ex(n.alternate, s)];
      case "SequenceExpression": return ["SEQ", n.expressions.map((q) => ex(q, s))];
      default: no(n, "pas prévu " + n.type);
    }
  };
  const inside = (s, node) => (s.env ? ["SCOPE", s.env, node] : node);
  const decl = (n, s) => { const o = []; n.declarations.forEach((d) => (d.init || d.id.type == "Identifier") && give(d.id, d.init ? named(d.init, s, d.id.name) : ["UNDEF"], s, s.top, o)); return o.length == 1 ? o[0] : ["SEQ", o]; };
  const st = (n, s) => {
    switch (n.type) {
      case "ExpressionStatement": return ex(n.expression, s);
      case "VariableDeclaration": return decl(n, s);
      case "FunctionDeclaration": case "EmptyStatement": return ["NONE"];
      case "BlockStatement": { held(n._s); const l = [...first(n.body, n._s), ...n.body.map((x) => st(x, n._s))].filter((x) => x[0] != "NONE"); return inside(n._s, l.length == 1 ? l[0] : ["BLOCK", l]); }
      case "IfStatement": return ["IF", ex(n.test, s), st(n.consequent, s), n.alternate ? st(n.alternate, s) : ["NONE"]];
      case "ReturnStatement": return ["RET", n.argument ? ex(n.argument, s) : ["UNDEF"]];
      case "BreakStatement": if (n.label) no(n, "label"); return ["BRK"];
      case "ContinueStatement": if (n.label) no(n, "label"); return ["CONT"];
      case "ThrowStatement": return ["THROW", ex(n.argument, s)];
      case "WhileStatement": return ["FOR", 0, ex(n.test, s), ["NONE"], st(n.body, s)];
      case "DoWhileStatement": return ["DO", st(n.body, s), ex(n.test, s)];
      case "ForStatement": {
        const q = n._s; held(q);
        const i = !n.init ? ["NONE"] : n.init.type == "VariableDeclaration" ? decl(n.init, q) : ex(n.init, q), f = ["FOR", q.env ? 1 : 0, n.test ? ex(n.test, q) : ["NONE"], n.update ? ex(n.update, q) : ["NONE"], st(n.body, q)];
        return inside(q, i[0] == "NONE" ? f : ["BLOCK", [i, f]]);
      }
      case "ForOfStatement": case "ForInStatement": {
        const q = n._s, t = temp(s), o = [], from = ex(n.right, s); held(q);
        if (n.left.type == "VariableDeclaration") give(n.left.declarations[0].id, ["LOC", t], q, false, o); else give(n.left, ["LOC", t], q, false, o);
        return [n.type == "ForOfStatement" ? "FOROF" : "FORIN", t, from, inside(q, ["BLOCK", [...o, st(n.body, q)]])];
      }
      case "TryStatement": {
        const t = temp(s), h = n.handler; let c = ["NONE"];
        if (h) { held(h._s); const o = []; if (h.param) give(h.param, ["LOC", t], h._s, false, o); c = inside(h._s, ["BLOCK", [...o, st(h.body, h._s)]]); }
        return ["TRY", t, st(n.block, s), c, n.finalizer ? st(n.finalizer, s) : ["NONE"]];
      }
      case "SwitchStatement": { const q = n._s; if (n.cases.some((c) => c.consequent.some((x) => x.type == "FunctionDeclaration"))) no(n, "fonction dans un cas"); held(q); const d = ex(n.discriminant, s); return inside(q, ["SWITCH", d, n.cases.map((c) => ["CASE", c.test ? ex(c.test, q) : ["NONE"], c.consequent.map((x) => st(x, q))])]); }
      default: no(n, "pas prévu " + n.type);
    }
  };
  /// The patterns our own matcher knows (Js.cpp).
  const regle = (n) => { if (/\(\?<|\\[pPkuxc]|\\[1-9]/.test(n.regex.pattern) || /[^gi]/.test(n.regex.flags)) no(n, "motif de texte"); };

  const t = acorn.parse(src, { ecmaVersion: 2022, sourceType: "script" }), fn = { arrow: true, up: null, locals: 0 }, top = scope(null, fn); top.top = true; fn.scope = top;
  hoist(t.body, top); t.body.forEach((x) => see(x, top)); top.env = 0;
  const body = ["BLOCK", [...first(t.body, top), ...t.body.map((x) => st(x, top))].filter((x) => x[0] != "NONE")];
  funs.push({ np: 0, rest: -1, locals: fn.locals, env: 0, name: str(name), line: 1, body });

  // ---- on paper: the texts, the numbers, the functions; the page itself is the last one
  const flat = [], w = (n) => {
    const o = O[n[0]]; if (o === undefined) throw new Error("op " + n[0]); flat.push(o);
    let k = 1; for (const c of SIG[o]) { const v = n[k++]; if (c == "i") { if (!Number.isInteger(v)) throw new Error(n[0] + " " + JSON.stringify(n).slice(0, 80)); flat.push(v); } else if (c == "e") w(v); else flat.push(v.length), v.forEach(w); }
    if (k != n.length) throw new Error("trop dans " + n[0]);
  };
  for (const f of funs) flat.push(f.np, f.rest, f.locals, f.env, f.name, f.line), w(f.body);
  const b = strs.map((s) => `${Buffer.byteLength(s)} ${s}\n`).join("");
  return `SYLVE-PAGE 1 ${OPS.length} ${strs.length} ${nums.length} ${funs.length} ${flat.length}\n${b}${nums.map((v) => (Object.is(v, -0) ? "-0" : String(v))).join(" ")}\n${flat.join(" ")}\n`;
}
module.exports = { arbre, OPS, acorn };
if (require.main === module) {
  const [from, to] = process.argv.slice(2); let n = 0, o = 0;
  for (const f of fs.readdirSync(from).filter((f) => f.endsWith(".js"))) { const t = arbre(fs.readFileSync(path.join(from, f), "utf8"), f); fs.writeFileSync(path.join(to, f.replace(/\.js$/, ".arb")), t); n++, o += t.length; }
  console.log(n, "pages,", (o / 1024) | 0, "Ko");
}
