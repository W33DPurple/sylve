// What the pages ask of a browser, and no more: they were drawn and tried in one, they run here unchanged.
// `sylve` is the window's side (app/ui/Page.cpp): draw(text), part(name, text), hit(x, y), hint(text), now().
const listeners = {}, timers = new Map(), CTM = { inverse: () => CTM };
let timer_ = 0, text_ = "", vifs_ = null; // vifs_: the groups that move, found once a drawing
const listen = (t, f) => (listeners[t] = listeners[t] || []).push(f);
const zoneOf = (z) => ({ dataset: { z: String(z) }, closest: (s) => (s == "[data-z]" ? zoneOf(z) : null), parentElement: null, dispatchEvent: (e) => fire(e.type, e) });
const nothing = { dataset: {}, closest: () => null, parentElement: null };
// a call, a property, a number: whatever is asked of it, it is there and does nothing (a canvas, a sound of the try)
const hollow = () => new Proxy(function () {}, { get: (o, k) => (k == Symbol.toPrimitive ? () => 0 : k == "then" ? undefined : k in o && k != "name" && k != "length" ? o[k] : (o[k] = hollow())), set: (o, k, v) => ((o[k] = v), true), apply: () => hollow(), construct: () => hollow() });
const element = {
  "#neuf": { addEventListener: listen, setPointerCapture() {}, set innerHTML(t) { vifs_ = null; sylve.draw((text_ = t)); }, get innerHTML() { return text_; } },
  "#mach": { getScreenCTM: () => CTM, get innerHTML() { return text_; } },
  "#dit": { set textContent(t) { sylve.hint(t); } },
  "#d": { textContent: "[]" },
};
// a group with an id, drawn again by itself (a life, a cloud): only if the page shows it now
const part = (q) => (text_.includes(`id="${q.slice(1)}"`) ? { set innerHTML(t) { sylve.part(q.slice(1), t); }, getAttribute: () => null, setAttribute() {} } : null);
const document = {
  hidden: false, addEventListener: listen,
  querySelector: (q) => element[q] || part(q),
  getElementById: (q) => element["#" + q] || part("#" + q),
  querySelectorAll: (q) => (q == ".vif" ? (vifs_ = vifs_ || [...text_.matchAll(/<g class="vif" data-k="([^"]*)" data-c="([^"]*)"/g)].map((a) => ({ dataset: { k: a[1], c: a[2] }, set innerHTML(t) { sylve.part("vif " + a[1], t); } }))) : []),
  elementsFromPoint: (x, y) => sylve.hit(x, y).map(zoneOf),
  elementFromPoint: (x, y) => { const z = sylve.hit(x, y); return z.length ? zoneOf(z[0]) : null; },
  createElement: () => hollow(),
};
const defsDe = (o, d) => { for (const k in d) Object.defineProperty(o, k, d[k]); return o; }; // Object.defineProperties
const addEventListener = listen, performance = { now: () => sylve.now() };
function DOMPoint(x, y) { const p = { x, y, matrixTransform: () => p }; return p; }
const setInterval = (f, ms) => (timers.set(++timer_, { f, ms, at: sylve.now() + ms, again: true }), timer_), setTimeout = (f, ms = 0) => (timers.set(++timer_, { f, at: sylve.now() + ms }), timer_), clearInterval = (n) => timers.delete(n), clearTimeout = clearInterval;
function fire(type, e = {}) { let stop = false; e.stopImmediatePropagation = () => { stop = true; }; for (const f of listeners[type] || []) { f(e); if (stop) return; } }
// --- called by the window
/// The mouse, a key: `z` the zones under it, the one on top first.
function pageEvent(type, x, y, z, o) {
  fire(type, { type, clientX: x, clientY: y, target: z.length ? zoneOf(z[0]) : nothing, button: 0, pointerId: 1, deltaY: 0, deltaX: 0, deltaMode: 0, preventDefault() {}, ...o });
}
/// Before each picture of the window.
function pageTick() {
  const t = sylve.now();
  for (const [n, q] of [...timers]) if (t >= q.at) { if (q.again) q.at = t + q.ms; else timers.delete(n); q.f(); }
}
/// The same, as the window gives them: the zones "12 3", the keys held (1 Shift, 2 Ctrl, 4 Alt), the wheel.
function pageMouse(type, x, y, list, held, d) {
  pageEvent(type, x, y, list ? list.split(" ").map(Number) : [], { button: type == "contextmenu" ? 2 : 0, shiftKey: !!(held & 1), ctrlKey: !!(held & 2), altKey: !!(held & 4), deltaY: d });
}
function pageKey(key, held) { fire("keydown", { key, code: "", repeat: false, shiftKey: !!(held & 1), ctrlKey: !!(held & 2), altKey: !!(held & 4), preventDefault() {} }); }
