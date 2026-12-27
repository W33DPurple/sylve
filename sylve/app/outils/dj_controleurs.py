#!/usr/bin/env python3
"""Les contrôleurs de DJ que CONFLUENCE reconnaît tout seule : res/dj/controllers.txt.

Tiré des descriptions de Mixxx (res/controllers/*.midi.xml, GPL v2 ou plus récente,
https://github.com/mixxxdj/mixxx) : quel message part de quel bouton. Rien de leurs scripts n'est repris ;
le nombre de crans d'un tour de plateau est lu dans leurs appels scratchEnable.

    python dj_controleurs.py DOSSIER_DES_XML [DOSSIER_DES_JS]
"""
import collections, os, re, sys
import xml.etree.ElementTree as ET

SKIP = re.compile(r"Launchpad|KeyLab|nanoPAD|Keyboard|MIDI Fighter|QuNeo|TEK2|BCR2000|DDM4000|Icon|KDJ500|MPD24|LPD8|HS5500", re.I)
SIZES = {"0.03125": 0, "0.0625": 1, "0.125": 2, "0.25": 3, "0.5": 4, "1": 5, "2": 6, "4": 7, "8": 8, "16": 9, "32": 10, "64": 11}

# what a name of a script means: the first that answers. (word, argument or None)
SCRIPT = [
    (r"shift(?!ed)|sampler|slicer|stem|fxassign|autodj|needle|toneplay|vumeter|brake|vinyl|scratchtoggle|wheeltoggle|mode|parameter|longpress|deckswitch|padfx|playlist|librarynavigation\.press|instantfx", None, None),
    (r"wheel(seek|bend)touch", None, None),
    (r"(wheel|jog|platter|scratch)_?touch|touch(wheel|jog)|(jog|wheel)\.inputtouch|jogtouchvinyl|wheelscratchtouch", "touch", ""),
    (r"(^|\.)(wheelturn|jogturn|jogwheel|jog_wheel|jog|scratchwheel|bendwheel|jogplattertick|jogringtick|jog_?move_?|wheelmove|wheel|scratch|jog_scratch|jog_bend|recvjogspin(vinyl)?|wheelscratch|wheelbend|wheelseek)$|jog(wheel)?\.input(wheel)?$", "jog", ""),
    (r"^play$|play_?(button|btn)$|playpressed|\.play$|playpause|handleplay", "play", ""),
    (r"hotcue(s|button|buttons)?\[(\d)\]", "hot", 2),
    (r"clearhotcue", "clear", "pad"),
    (r"hotcuenclear", "clear", "pad"),
    (r"hotcuenactivate|padscontainer\.pads|padsection\.padpressed|hotcuebuttons|hotcue_activate|padsection\.padpress|^padpressed$|padunit\.currentlayer\.pads|performancepad|^padbuttons$|\.pads\[", "hot", "pad"),
    (r"rollbuttons|looprollpad", "roll", "pad"),
    (r"beatjumppad", "jump", "jumppad"),
    (r"headphonecue|pfl|\.precue", "phones", ""),
    (r"^cue(default)?$|(^|\.)cue_?(button|btn)$|cuepressed|\.cue$", "cue", ""),
    (r"^(beat)?sync(enabled)?$|sync_?(button|btn)$|syncpressed|\.sync$|beatsync", "sync", ""),
    (r"loop_?in(button)?$|^recvloopin|loopinbuttoninput", "in", ""),
    (r"loop_?out(button)?$|^recvloopout|loopoutbuttoninput", "out", ""),
    (r"halve|loophalf|loopcutminus|beatloopdecrease", "half", ""),
    (r"loop_?double|looptwice|loopcutplus|beatloopincrease", "twice", ""),
    (r"autoloop|loopexit|reloop$|beatloopactivate|loop\.button|loop_toggle|beatloopbutton$", "loop", ""),
    (r"load(selected)?(track|button)?$|\.load(button)?$|load(left|right)|load(button|btn)|loadtrackintodeck|trackloading", "load", ""),
    (r"key_?lock", "keylock", ""),
    (r"slip", "slip", ""),
    (r"quanti[sz]e", "quant", ""),
    (r"censor|reverse", "reverse", ""),
    (r"(pitch|bend).*(minus|down)|quickjumpback$", "slower", ""),
    (r"(pitch|bend).*(plus|up)|quickjumpforward$", "faster", ""),
    (r"jumpback|jump_?backward", "jump", "-"),
    (r"jumpforward", "jump", "+"),
    (r"setbeatgrid|beatgrid", "grid", ""),
    (r"cross_?fader(msb|lsb)?$", "xfade", ""),
    (r"(rate|pitch|tempo)(slider|fader)?(msb|lsb)?$", "TEMPO", ""),
    (r"eq_?knobs?\[1\]|low_?eq|\.bass|filterlowknob|lowknob|eqs?_?low|\.low$|knoblow", "LOW", ""),
    (r"eq_?knobs?\[2\]|mid_?eq|\.mid(dle)?$|filtermidknob|midknob|eqs?_?mid|knobmid", "MID", ""),
    (r"eq_?knobs?\[3\]|hi(gh)?_?eq|\.treble|filterhighknob|highknob|eqs?_?high|\.high$|knobhi", "HIGH", ""),
    (r"filterknob|\.filter$|^filter$|superknob|quickeffect|knobfilter", "FILTER", ""),
    (r"gain_?knob|\.gain$|^gain$|pregain|\.trim|^trim", "TRIM", ""),
    (r"head_?mix|cuemix|phonesmix", "phonesmix", ""),
    (r"head(phone)?_?(gain|vol|level)|cuevol|phoneslevel", "phoneslevel", ""),
    (r"mastervol|master_?gain|maingain|mainlevel", "master", ""),
    (r"^(deck)?volume(slider|fader)?$|\.volume(slider|fader)?$|deckfader|channelfader|channel_?volume", "FADER", ""),
    (r"browse(\.|_)?(encoder|knob)(\.input)?$|browseencoder$|rotaryselector$|select_?track(_?knob)?$|select_?knob|librarynavigation\.turn|trackselectknob|scrolltrack|movevertical|^browseknob$|navigation\.encoder", "list", ""),
    (r"dry_?wet|wet_?dry|effectlevel|fxunit\.level", "fxmix", ""),
]
# what Mixxx itself calls it
DIRECT = {
    "play": ("play", ""), "start_stop": ("play", ""), "cue_default": ("cue", ""), "beatsync": ("sync", ""), "sync_enabled": ("sync", ""), "keylock": ("keylock", ""), "quantize": ("quant", ""),
    "slip_enabled": ("slip", ""), "pfl": ("phones", ""), "LoadSelectedTrack": ("load", ""), "loop_in": ("in", ""), "loop_out": ("out", ""), "loop_halve": ("half", ""), "loop_double": ("twice", ""),
    "reloop_exit": ("loop", ""), "reloop_toggle": ("loop", ""), "beatloop_activate": ("loop", ""), "reverse": ("reverse", ""), "reverseroll": ("reverse", ""), "eject": ("eject", ""),
    "rate_temp_up": ("faster", ""), "rate_temp_up_small": ("faster", ""), "rate_temp_down": ("slower", ""), "rate_temp_down_small": ("slower", ""), "fwd": ("jump", "+"), "back": ("jump", "-"),
    "beats_translate_curpos": ("grid", ""), "volume": ("FADER", ""), "pregain": ("TRIM", ""), "rate": ("TEMPO", ""), "filterLow": ("LOW", ""), "filterMid": ("MID", ""), "filterHigh": ("HIGH", ""),
    "filterLowKill": ("KLOW", ""), "filterMidKill": ("KMID", ""), "filterHighKill": ("KHIGH", ""), "start": ("start", ""), "start_play": ("start", ""), "beatjump_forward": ("jump", "+"), "beatjump_backward": ("jump", "-"),
    "jog": ("jog", ""), "wheel": ("jog", ""), "pitch": ("KEY", ""), "pitch_adjust": ("KEY", ""),
}
MASTER = {"crossfader": "xfade", "headMix": "phonesmix", "headVolume": "phoneslevel", "headGain": "phoneslevel", "volume": "master", "gain": "master"}
LIGHT = {"play_indicator": "play", "play": "play", "cue_indicator": "cue", "cue_default": "cue", "pfl": "phones", "sync_enabled": "sync", "beatsync": "sync", "keylock": "keylock", "quantize": "quant", "slip_enabled": "slip", "loop_enabled": "loop", "track_loaded": "loaded",
         "filterLowKill": "KLOW", "filterMidKill": "KMID", "filterHighKill": "KHIGH"}


def deck_of(group, path):
    m = re.search(r"\[Channel(\d)", group)
    if m: return int(m.group(1))
    if re.search(r"left|decka\b|\.left", path): return 1
    if re.search(r"right|deckb\b", path): return 2
    return 0


def number(t):
    t = (t or "").strip()
    try: return int(t, 16 if t.lower().startswith("0x") else 10)
    except ValueError: return -1


def direct(group, key):
    if group == "[Master]" and key in MASTER: return MASTER[key], ""
    if group in ("[Playlist]", "[Library]"):
        return {"SelectNextTrack": ("next", ""), "SelectPrevTrack": ("previous", ""), "MoveDown": ("next", ""), "MoveUp": ("previous", ""), "SelectTrackKnob": ("list", ""), "MoveVertical": ("list", ""), "LoadSelectedIntoFirstStopped": ("loadfree", ""), "GoToItem": ("loadfree", "")}.get(key, (None, ""))
    if group.startswith("[Sampler") or group.startswith("[Preview"): return None, ""
    if group.startswith("[QuickEffect") and key == "super1": return "FILTER", ""
    if group.startswith("[EqualizerRack"):
        return {"parameter1": ("LOW", ""), "parameter2": ("MID", ""), "parameter3": ("HIGH", ""), "button_parameter1": ("KLOW", ""), "button_parameter2": ("KMID", ""), "button_parameter3": ("KHIGH", "")}.get(key, (None, ""))
    m = re.match(r"\[EffectRack1_EffectUnit(\d)", group)
    if m: return ("fxmix", "") if key in ("super1", "mix") else (None, "")
    m = re.match(r"hotcue_(\d+)_(activate|clear)$", key)
    if m: return (("hot" if m.group(2) == "activate" else "clear"), m.group(1)) if int(m.group(1)) <= 8 else (None, "")
    m = re.match(r"beatloop(roll)?_([\d.]+)_(toggle|activate)$", key)
    if m and m.group(2) in SIZES: return ("roll" if m.group(1) else "loopof"), str(SIZES[m.group(2)] + 1)
    m = re.match(r"beatjump_([\d.]+)_(forward|backward)$", key)
    if m and m.group(1) in SIZES: return "jump", ("" if m.group(2) == "forward" else "-") + str(SIZES[m.group(1)] + 1)
    return DIRECT.get(key, (None, ""))


def script(path):
    for pattern, word, arg in SCRIPT:
        m = re.search(pattern, path)
        if m: return word, (m.group(arg) if isinstance(arg, int) else arg)
    return None, ""


def main(xml, js=None):
    out, lost, count = [], collections.Counter(), []
    for name in sorted(os.listdir(xml)):
        if not name.endswith(".midi.xml") or SKIP.search(name): continue
        root = ET.parse(os.path.join(xml, name)).getroot()
        model = name[:-9].replace("_", " ").strip()
        rows, pads = {}, collections.defaultdict(list)
        total = 0
        for c in root.iter("control"):
            group, key = (c.findtext("group") or "").strip(), (c.findtext("key") or "").strip()
            status, num = number(c.findtext("status")), number(c.findtext("midino"))
            if status < 0x80 or status > 0xEF: continue
            num = max(num, 0)
            options = [o.tag.lower() for o in (c.find("options") if c.find("options") is not None else [])]
            total += 1
            path = key.split(".", 1)[-1].lower()
            fine = "fourteen-bit-lsb" in options or path.endswith("lsb")
            path = re.sub(r"\.input(msb|lsb)?$|(msb|lsb)$", "", path)
            word, arg = script(path) if any(o.startswith("script") for o in options) else direct(group, key)
            deck = deck_of(group, path)
            if path == "eq" and "DDJ-200" in name: word, arg = {0x07: "HIGH", 0x0B: "MID", 0x0F: "LOW", 0x27: "HIGH", 0x2B: "MID", 0x2F: "LOW"}.get(num), ""
            if not word:
                lost[path] += 1
                continue
            if status >> 4 == 8: continue  # the end of a press: understood without being written
            knob = word.isupper() and not word.startswith("K") or word in ("KEY", "xfade", "phonesmix", "phoneslevel", "master", "fxmix", "jog", "list")
            if knob and status >> 4 == 9 or not knob and status >> 4 == 0xE: continue
            if word.isupper() and not deck: continue
            if word in ("play", "cue", "sync", "load", "phones", "hot", "clear", "roll", "jog", "touch", "in", "out", "loop", "half", "twice") and not deck: continue
            flags = ("i" if "invert" in options or word == "TEMPO" and any(o.startswith("script") for o in options) else "") + ("f" if fine else "")
            row = [status, num, word, deck, arg, flags]
            if arg in ("pad", "jumppad"): pads[(status, word, arg)].append(row)
            rows.setdefault((status, num), row)
        for (_, _, kind), l in pads.items():  # eight pads in the order of their numbers
            l.sort(key=lambda r: r[1])
            for n, r in enumerate(l): r[4] = str(n + 1) if kind == "pad" else ("" if n & 1 else "-") + str(5 + n // 2 + 1)
            for r in l[8:]:
                if rows.get((r[0], r[1])) is r: del rows[(r[0], r[1])]
        lights = {}
        for o in root.iter("output"):
            group, key = (o.findtext("group") or "").strip(), (o.findtext("key") or "").strip()
            status, num = number(o.findtext("status")), number(o.findtext("midino"))
            deck = deck_of(group, "")
            word, arg = LIGHT.get(key), ""
            m = re.match(r"hotcue_(\d)_enabled$|hotcue_(\d)_status$", key)
            if m: word, arg = "hot", m.group(1) or m.group(2)
            if not word or not deck or status < 0x80 or num < 0: continue
            on, off = number(o.findtext("on")), number(o.findtext("off"))
            lights[(status, num)] = [status, num, word, deck, arg, on if on >= 0 else 0x7F, off if off >= 0 else 0]
        words = {r[2] for r in rows.values()}
        if len(rows) < 6 or not words & {"play", "cue", "jog", "FADER"}: continue
        turn = 0
        if js:
            for f in root.iter("file"):
                p = os.path.join(js, f.get("filename") or "")
                if os.path.isfile(p):
                    t = open(p, encoding="utf-8", errors="replace").read()
                    m = re.search(r"scratchEnable\(\s*[^,]+,\s*([\d. *]+),|(?:intervalsPerRev|wheelResolution|jogResolution|ticksPerRev\w*)\s*[:=]\s*(\d+)", t)
                    if m and not turn: turn = int(eval(m.group(1) or m.group(2), {"__builtins__": {}}))
        out.append(f"= {model}" + (f" | {turn}" if 24 <= turn <= 8192 else ""))
        for r in sorted(rows.values()): out.append(f"{r[0]:02X} {r[1]:02X} {r[2]} {r[3]}" + (f" {r[4]}" if r[4] or r[5] else "") + (f" {r[5]}" if r[5] else "") if r[4] else f"{r[0]:02X} {r[1]:02X} {r[2]} {r[3]}" + (f" . {r[5]}" if r[5] else ""))
        for r in sorted(lights.values()): out.append(f"> {r[0]:02X} {r[1]:02X} {r[2]} {r[3]} {r[4] or '.'} {r[5]:02X} {r[6]:02X}")
        count.append((model, len(rows), total, len(lights), turn, words))
    head = ["# The DJ controllers CONFLUENCE knows: which message comes from which control.", "# Made by app/outils/dj_controleurs.py from the mappings of Mixxx (https://github.com/mixxxdj/mixxx),",
            "# (C) the Mixxx development team and the authors of each mapping, GNU GPL version 2 or later.", "# TEMPO: Mixxx counts it slower upwards; i: faster as the number grows, as nearly every deck (assumed where a script turns it).", "# status number word deck [argument] [i inverted, f the fine half]     > a light: status number word deck argument on off", ""]
    open("res/dj/controllers.txt", "w", encoding="utf-8", newline="\n").write("\n".join(head + out) + "\n")
    need = ["play", "cue", "sync", "jog", "FADER", "TEMPO", "LOW", "HIGH", "FILTER", "xfade", "phones", "load", "hot", "loop", "list"]
    for m, a, t, l, turn, w in count: print(f"{m[:42]:42s} {a:4d}/{t:4d} lights {l:3d} turn {turn:5d}  without: {' '.join(n for n in need if n not in w)}")
    print(len(count), "controllers;", "not understood:", ", ".join(f"{k} {n}" for k, n in lost.most_common(120)))


if __name__ == "__main__":
    main(*sys.argv[1:])
