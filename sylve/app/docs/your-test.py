"""The sheet of questions for the testers, Sylve-your-test.pdf: three A4 pages with fields to type in, by the Edge of this PC,
without a window and in a profile of its own (as quick-guide.sh). It needs pymupdf.
    python -X utf8 app/docs/your-test.py              the PDF, beside this file
    python -X utf8 app/docs/your-test.py page.html    the page only, nothing printed"""
import os, re, subprocess, sys, tempfile
HERE = os.path.dirname(os.path.abspath(__file__))
FONTS = os.path.abspath(os.path.join(HERE, "../../res/fonts"))
EDGE = "C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe"
CSS = """
@font-face{font-family:B;src:url('%F/BarlowSemiCondensed-Medium.ttf')}
@font-face{font-family:B;font-weight:700;src:url('%F/BarlowSemiCondensed-SemiBold.ttf')}
@page{size:A4;margin:0}*{box-sizing:border-box;margin:0;padding:0}
body{font:12.6px/1.36 B,sans-serif;color:#221c15;-webkit-print-color-adjust:exact;print-color-adjust:exact}
.p{width:210mm;height:297mm;padding:13mm 14mm 10mm;page-break-after:always;position:relative;overflow:hidden}.p:last-child{page-break-after:auto}
h1{font-size:33px;line-height:1.05;letter-spacing:-.2px}h2{font-size:19px;margin:15px 0 6px}
.lead{font-size:14.6px;color:#5c5143;margin:5px 0 11px;max-width:170mm}
ol{padding-left:19px}ol li,ul li{margin:3px 0}ul{padding-left:16px}
.two{display:grid;grid-template-columns:1fr 1fr;gap:0 26px}
table{border-collapse:collapse;width:100%}td{padding:4.1px 8px 4.1px 0;vertical-align:top;border-top:1px solid #e4dccd}tr:first-child td{border-top:0}
.f{position:absolute;left:14mm;right:14mm;bottom:7mm;font-size:11px;color:#8a7d69;display:flex;justify-content:space-between}
h2{margin:13px 0 5px}.q{margin:8px 0 3px;font-size:13.4px}.q b{color:#c65a06;margin-right:5px}.s{color:#6f6352}
a.t{display:block;height:var(--h);border:1px solid #cfc4b0;border-radius:5px;background:#fbf8f2;text-decoration:none;color:transparent;overflow:hidden}
a.c{display:inline-block;width:13px;height:13px;border:1px solid #a99c86;border-radius:3px;background:#fbf8f2;text-decoration:none;color:transparent;overflow:hidden;vertical-align:-2px}
.r{display:grid;gap:4px 14px}.x td{padding:2.6px 6px 2.6px 0}.x td+td,.x th+th{text-align:center;width:27mm}.x th{font-size:11.4px;line-height:1.15;text-align:left;vertical-align:bottom;padding-bottom:3px}
.x td:first-child{font-weight:700}.x.w4 td+td,.x.w4 th+th{width:14mm}.o{margin-bottom:5px}.o span{margin-right:15px;white-space:nowrap}
.f{bottom:7mm}
"""
n = 0
def field(kind, h=0):
    global n
    n += 1
    return f'<a class="{kind}" style="--h:{h}px" href="https://field/{kind}/{n}">{"." if kind == "t" else "x"}</a>'
def text(h): return field("t", h)
def tick(): return field("c")
q = 0
def ask(what, h, more=""):
    global q
    q += 1
    return f'<p class="q"><b>{q}</b>{what}{f" <span class=s>{more}</span>" if more else ""}</p>' + (text(h) if h else "")
def ticks(items): return '<p class="o">' + "".join(f"<span>{tick()} {i}</span>" for i in items) + "</p>"
def grid(cols, cells): return f'<div class="r" style="grid-template-columns:{cols}">' + "".join(f"<div>{c}</div>" for c in cells) + "</div>"
def page(k, body): return f'<div class="p">{body}<div class="f"><span>Sylve 1.6, your test</span><span>{k} / 3</span></div></div>'
small = lambda t, h=24: f'<p class="s">{t}</p>' + text(h)

one = ('<h1>Your test of Sylve</h1><p class="lead">A few words an answer are enough. Leave empty what you do not know. What went wrong is more useful to me than what went well.</p>'
       + "<h2>You</h2>" + grid("1fr 1fr 1fr", [small("Name"), small("Computer and system version"), small("Sound card, controller"), small("The DAW you use most"), small("The music you make"), small("Date, how long you tried")])
       + "<h2>The first ten minutes</h2>"
       + ask("Did it open without trouble? If not, what stopped you?", 58)
       + ask("After how many minutes did you hear something you liked, and what was it?", 48)
       + ask("In one sentence, to a friend: what is Sylve?", 48)
       + ask("Where did you get stuck first?", 0, "What you did, what you expected, what happened instead.") + grid("1fr 1fr 1fr", [small("I clicked, or I looked for", 92), small("I expected", 92), small("What happened", 92)])
       + ask("A word or a button you did not understand, and on the page of which machine:", 48)
       + ask("Did you make a loop you would keep? What was missing to turn it into a track?", 72)
       + ask("Did it crackle, freeze or crash?", 72, "When, and what you had just clicked. The CPU figure is at the top right."))

WORDS = ["Tried it", "I would use it", "Sounds cheap", "Did not understand"]
names = "FORÊT ROSÉE LIANE ÉPINE RACINE SPORE CANOPÉE CHANT SOURCE POLLEN BRUME FRICHE ATELIER LISIÈRE GRAINE RÉCOLTE ORAGE ÉCORCE SÈVE SENTIER LUCIOLE CONFLUENCE".split()
def machines(part): return '<table class="x w4"><tr><th></th>' + "".join(f"<th>{w}</th>" for w in WORDS) + "</tr>" + "".join(f"<tr><td>{m}</td>" + "".join(f"<td>{tick()}</td>" for _ in WORDS) + "</tr>" for m in part) + "</table>"
two = ("<h1>The machines and their sound</h1>" + '<p class="lead">Tick only the ones you opened. Nobody tries all 22 in an hour.</p>'
       + '<div class="two">' + machines(names[:11]) + machines(names[11:]) + "</div>"
       + ask("The best sound you heard, and in which machine:", 52)
       + ask("The worst sound you heard, and in which machine:", 52)
       + ask("Against a track you know well, on the same speakers:", 0) + ticks(["too much bass", "not enough bass", "harsh", "dull", "too loud", "too quiet", "about right"]) + text(56)
       + ask("GEN writes something new at each click. Did you keep what it wrote?", 0) + ticks(["at the first click", "after a few", "after many", "never"]) + small("What would make it more useful to you?", 56)
       + ask("Is there a machine you would remove? Two that seem to do the same thing?", 66))

FIND = ["Choose another sound", "Draw or move notes", "Change the key or the scale", "Volumes, mute, solo", "Make the bass duck under the kick", "Move a knob by itself (LFO, automation)",
        "Bring in your own sample", "Build a song from parts", "Record what you play", "Export a WAV", "Take back a mistake", "Save, and find it again"]
three = ("<h1>What is missing</h1>" + '<table class="x" style="margin-top:8px"><tr><th>Did you need to…</th><th>Found it alone</th><th>Found it with help</th><th>Looked, did not find it</th><th>Did not need it</th></tr>'
         + "".join(f"<tr><td>{f}</td>" + "".join(f"<td>{tick()}</td>" for _ in range(4)) + "</tr>" for f in FIND) + "</table>"
         + ask("Three things your usual DAW does that you missed here, the most important first:", 0) + grid("1fr 1fr 1fr", [text(82), text(82), text(82)])
         + ask("Sylve does not load VST plug-ins. For you, that is:", 0) + ticks(["no problem", "a pity", "a reason not to use it"])
         + ask("Would you open it again? What for?", 0) + ticks(["ideas", "whole tracks", "playing live", "making sounds", "teaching", "no"]) + text(56)
         + ask("The one thing I should fix or add first:", 66)
         + '<div class="two"><div><h2>Only on a Mac</h2>' + small("How it opened, what macOS asked", 46) + small("Clean sound? With which sound card?", 46)
         + "</div><div><h2>Only with a Push 2 or 3</h2>" + small("The line in SETTINGS, Push 2 and 3 (trial)", 46) + small("Colours, display, buttons: what is wrong?", 46) + "</div></div>")
doc = '<!doctype html><html lang="en"><meta charset="utf-8"><title>Sylve, your test</title><style>' + CSS.replace("%F", "file:///" + FONTS.replace("\\", "/")) + "</style><body>" + page(1, one) + page(2, two) + page(3, three)
assert len(names) == 22
if len(sys.argv) > 1:
    open(sys.argv[1], "w", encoding="utf-8").write(doc)
    print(n, "fields, nothing printed")
    sys.exit()
import pymupdf
out = os.path.join(HERE, "Sylve-your-test.pdf")
with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as d:
    path, raw = os.path.join(d, "test.html"), os.path.join(d, "test.pdf")
    open(path, "w", encoding="utf-8").write(doc)
    subprocess.run([EDGE, "--headless=new", "--disable-gpu", "--no-first-run", "--user-data-dir=" + os.path.join(d, "edge"), "--no-pdf-header-footer", "--allow-file-access-from-files", "--print-to-pdf=" + raw, "file:///" + path.replace("\\", "/")], timeout=60, capture_output=True)
    pdf, made = pymupdf.open(raw), 0
    for p in pdf:
        seen = {}
        for l in p.get_links():
            m = re.match(r"https://field/(\w)/(\d+)", l.get("uri", ""))
            if m:
                r = pymupdf.Rect(l["from"]); k = (m[1], int(m[2]))
                seen[k] = seen[k] | r if k in seen else r
                p.delete_link(l)
        for (kind, number), r in sorted(seen.items(), key=lambda x: x[0][1]):
            w = pymupdf.Widget()
            w.rect, w.field_name = r, f"{kind}{number}"
            if kind == "t":
                w.field_type, w.text_fontsize, w.text_font = pymupdf.PDF_WIDGET_TYPE_TEXT, 9, "Helv"
                if r.height > 24: w.field_flags = pymupdf.PDF_TX_FIELD_IS_MULTILINE
            else:
                w.field_type, w.field_value = pymupdf.PDF_WIDGET_TYPE_CHECKBOX, False
            p.add_widget(w); made += 1
    pdf.set_metadata({"title": "Sylve, your test"})
    pdf.save(out, garbage=3, deflate=True)
    print(len(pdf), "pages,", made, "fields of", n, os.path.getsize(out))
    assert made == n and len(pdf) == 3
    pdf.close()
