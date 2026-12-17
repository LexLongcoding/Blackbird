#!/usr/bin/env python3
# Blackbird - Copyright (C) 2026 LexLongcoding
# SPDX-License-Identifier: AGPL-3.0-or-later
"""
Builds docs/Blackbird-User-Manual.pdf.

Control ranges and defaults are read straight from Source/core/Params.cpp and the factory
preset list from Source/FactoryPresets.cpp, so the manual stays in step with the plugin.
Re-run after changing parameters.   Requires: pip install reportlab pillow
Run from anywhere:  python3 docs/manual/make_manual.py
"""
import os, re
from reportlab.lib.pagesizes import letter
from reportlab.lib.units import inch
from reportlab.lib import colors
from reportlab.lib.styles import ParagraphStyle
from reportlab.lib.enums import TA_CENTER
from reportlab.lib.utils import ImageReader
from reportlab.platypus import (BaseDocTemplate, PageTemplate, Frame, Paragraph, Spacer, Table, TableStyle,
                                Image, PageBreak, KeepTogether, NextPageTemplate, CondPageBreak)

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
OUT = os.path.join(ROOT, "docs", "Blackbird-User-Manual.pdf")
IMG = os.path.join(ROOT, "docs", "images")
VERSION = re.search(r"project\(Blackbird VERSION ([0-9.]+)", open(os.path.join(ROOT, "CMakeLists.txt")).read()).group(1)

# ---------------------------------------------------------------- palette (from the plugin's Theme.h)
NIGHT  = colors.HexColor("#050506")
NAVY   = colors.HexColor("#0B1440")
SCREEN = colors.HexColor("#040820")
CYAN   = colors.HexColor("#2AD6FF")
MAGENTA= colors.HexColor("#FF4FA6")
AMBER  = colors.HexColor("#FFB648")
GREEN  = colors.HexColor("#3DF28F")
VIOLET = colors.HexColor("#8F6DFF")
ORANGE = colors.HexColor("#FF8A24")
RED    = colors.HexColor("#FF4A3C")
GOLD   = colors.HexColor("#FFD97E")
INK    = colors.HexColor("#11131C")
SOFT   = colors.HexColor("#F2F4FA")
RULE   = colors.HexColor("#D5DAE8")
MUTED  = colors.HexColor("#5F6880")
ELEM = [CYAN, MAGENTA, AMBER, GREEN]

S = {
    "h1":   ParagraphStyle("h1", fontName="Helvetica-Bold", fontSize=21, leading=25, textColor=INK, spaceBefore=2, spaceAfter=10),
    "h2":   ParagraphStyle("h2", fontName="Helvetica-Bold", fontSize=13, leading=17, textColor=colors.HexColor("#0E8FB5"), spaceBefore=12, spaceAfter=5),
    "h3":   ParagraphStyle("h3", fontName="Helvetica-Bold", fontSize=10.5, leading=14, textColor=INK, spaceBefore=8, spaceAfter=3),
    "body": ParagraphStyle("body", fontName="Helvetica", fontSize=9.6, leading=13.6, textColor=INK, spaceAfter=6),
    "bul":  ParagraphStyle("bul", fontName="Helvetica", fontSize=9.6, leading=13.4, textColor=INK, leftIndent=14, bulletIndent=3, spaceAfter=2.5),
    "cell": ParagraphStyle("cell", fontName="Helvetica", fontSize=8.5, leading=10.8, textColor=INK),
    "head": ParagraphStyle("head", fontName="Courier-Bold", fontSize=8.4, leading=10.5, textColor=colors.white),
    "cap":  ParagraphStyle("cap", fontName="Helvetica-Oblique", fontSize=8.4, leading=11, textColor=MUTED, alignment=TA_CENTER, spaceBefore=3, spaceAfter=10),
    "note": ParagraphStyle("note", fontName="Helvetica", fontSize=9, leading=12.6, textColor=INK),
    "toc":  ParagraphStyle("toc", fontName="Helvetica", fontSize=10.5, leading=18, textColor=INK),
}

def P(t, s="body"): return Paragraph(t, S[s])
def bullets(items): return [Paragraph(i, S["bul"], bulletText="\u2022") for i in items]

def note(text, colour=CYAN):
    t = Table([[Paragraph(text, S["note"])]], colWidths=[6.5 * inch])
    t.setStyle(TableStyle([("BACKGROUND", (0, 0), (-1, -1), SOFT), ("LINEBEFORE", (0, 0), (0, -1), 3, colour),
                           ("LEFTPADDING", (0, 0), (-1, -1), 10), ("RIGHTPADDING", (0, 0), (-1, -1), 10),
                           ("TOPPADDING", (0, 0), (-1, -1), 7), ("BOTTOMPADDING", (0, 0), (-1, -1), 7)]))
    return t

def table(rows, widths, header=True, accent=NAVY):
    data = []
    for r, row in enumerate(rows):
        style = "head" if (header and r == 0) else "cell"
        data.append([c if not isinstance(c, str) else Paragraph(c, S[style]) for c in row])
    t = Table(data, colWidths=widths, repeatRows=1 if header else 0)
    st = [("VALIGN", (0, 0), (-1, -1), "TOP"), ("LINEBELOW", (0, 0), (-1, -1), 0.4, RULE),
          ("TOPPADDING", (0, 0), (-1, -1), 4), ("BOTTOMPADDING", (0, 0), (-1, -1), 4),
          ("LEFTPADDING", (0, 0), (-1, -1), 5), ("RIGHTPADDING", (0, 0), (-1, -1), 5)]
    if header: st += [("BACKGROUND", (0, 0), (-1, 0), accent)]
    for r in range(1 if header else 0, len(rows)):
        if r % 2 == 0: st.append(("BACKGROUND", (0, r), (-1, r), SOFT))
    t.setStyle(TableStyle(st))
    return t

def shot(name, width=6.5 * inch, caption=None):
    path = os.path.join(IMG, name)
    iw, ih = ImageReader(path).getSize()
    out = [Image(path, width=width, height=width * ih / iw)]
    if caption: out.append(P(caption, "cap"))
    return KeepTogether(out)

# ---------------------------------------------------------------- parameters from source
SRC = open(os.path.join(ROOT, "Source", "core", "Params.cpp")).read()
NUM = r"(-?[0-9.]+)f?"
SPECS = {}   # key -> dict(name, kind, lo, hi, default, unit, skew, choices)
ELEM_SPECS = {}

def parse_choices(txt): return re.findall(r'"([^"]*)"', txt)

# enum constants used as choice defaults (LD_PITCH, MW_LFO1, ...)
ENUMS = {}
for body in re.findall(r"enum\s+\w+\s*\{([^}]*)\}", open(os.path.join(ROOT, "Source", "core", "Params.h")).read()):
    names = [n.strip().split("=")[0].strip() for n in body.split(",") if n.strip()]
    if all("=" not in n for n in body.split(",")):
        for i, n in enumerate(names): ENUMS[n] = i

# Global params: F (P_X, "id", "Name", lo, hi, def[, skew[, "unit"]]);
for m in re.finditer(r'\b([FICB])\s*\(\s*(P_\w+(?:\s*\+\s*i)?)\s*,\s*(\w+\[i\]|"[^"]*")\s*,\s*(\w+\[i\]|"[^"]*")\s*,(.*?)\);', SRC):
    kind, key, pid, name, rest = m.groups()
    if "[i]" in pid: continue   # vector-env / time loops are described by hand
    pid, name = pid.strip('"'), name.strip('"')
    if kind == "C":
        ch = parse_choices(rest[:rest.rindex("}")]) if "{" in rest else []
        if not ch:  # choices passed by variable
            var = rest.split(",")[0].strip()
            vm = re.search(r"std::vector<std::string>\s+" + var + r"\s*\{(.*?)\};", SRC, re.S)
            ch = parse_choices(vm.group(1)) if vm else []
        last = re.findall(r"(\w+)\s*$", rest.strip())[0]
        dflt = int(last) if last.isdigit() else ENUMS.get(last, 0)
        SPECS[key] = dict(name=name, kind="choice", choices=ch, default=ch[dflt] if ch and dflt < len(ch) else "")
    elif kind == "B":
        SPECS[key] = dict(name=name, kind="bool", default="On" if "true" in rest else "Off")
    else:
        nums = re.findall(r'(-?[0-9]+(?:\.[0-9]+)?)f?', rest)
        unit = re.findall(r'"([^"]*)"', rest)
        lo, hi, df = float(nums[0]), float(nums[1]), float(nums[2])
        SPECS[key] = dict(name=name, kind="int" if kind == "I" else "float", lo=lo, hi=hi, default=df, unit=unit[0] if unit else "")

# Element params: F (ep (e, E_LEVEL), id (E_LEVEL), nm (E_LEVEL), lo, hi, def[, skew, "unit"]);
for m in re.finditer(r'\b([FIC])\s*\(\s*ep\s*\(e,\s*(E_\w+)\)\s*,\s*id\s*\(\w+\)\s*,\s*nm\s*\(\w+\)\s*,(.*?)\);', SRC):
    kind, field, rest = m.groups()
    if kind == "C": continue
    nums = re.findall(r'(-?[0-9]+(?:\.[0-9]+)?)f?', rest)
    unit = re.findall(r'"([^"]*)"', rest)
    ELEM_SPECS[field] = dict(kind="int" if kind == "I" else "float", lo=float(nums[0]), hi=float(nums[1]),
                             default=float(nums[2]), unit=unit[0] if unit else "")
VENV_T = re.search(r'F \(P_VENV_T1 \+ i, tid\[i\], tnm\[i\],\s*' + NUM + r',\s*' + NUM + r',\s*' + NUM, SRC)
ENGINES = parse_choices(re.search(r'kEngineNames\[ENG_COUNT\]\s*=\s*\{(.*?)\};', SRC, re.S).group(1))
BANKS = parse_choices(re.search(r'kBankNames\[\]\s*=\s*\{(.*?)\};', SRC, re.S).group(1))
RATIOS = re.findall(r'([0-9.]+)f', re.search(r'kFmRatios\[\]\s*=\s*\{(.*?)\};', SRC, re.S).group(1))

def fmt(v, unit, kind="float", lo=0.0, hi=1.0):
    if unit == "Hz":  return f"{v/1000:.1f} kHz" if v >= 1000 else (f"{v:.2f} Hz" if v < 1 else f"{v:g} Hz")
    if unit == "s":   return f"{round(v*1000)} ms" if v < 1 else f"{v:g} s"
    if unit == "ms":  return f"{v:g} ms"
    if unit == "dB":  return f"{v:g} dB"
    if unit in ("st", "ct", "bpm"): return f"{'+' if v > 0 and unit != 'bpm' else ''}{v:g} {unit}"
    if kind == "int": return f"{v:g}"
    if lo < 0: return f"{'+' if v > 0 else ''}{round(v*100)}%"
    return f"{round((v-lo)/(hi-lo)*100) if hi != lo else 0}%"

def rng(s):
    if s["kind"] == "choice": return " / ".join(s["choices"])
    if s["kind"] == "bool": return "Off / On"
    if s["unit"] == "" and s["kind"] == "float" and s["lo"] >= 0 and s["hi"] > 1.0:   # e.g. delay feedback 0..110%
        return f"{round(s['lo']*100)}% to {round(s['hi']*100)}%"
    return f"{fmt(s['lo'], s['unit'], s['kind'], s['lo'], s['hi'])} to {fmt(s['hi'], s['unit'], s['kind'], s['lo'], s['hi'])}"

def dflt(s):
    if s["kind"] in ("choice", "bool"): return s["default"]
    if s["unit"] == "" and s["kind"] == "float" and s["lo"] >= 0 and s["hi"] > 1.0: return f"{round(s['default']*100)}%"
    return fmt(s["default"], s["unit"], s["kind"], s["lo"], s["hi"])

def controls(pids, desc, accent=NAVY, label=None):
    rows = [["CONTROL", "WHAT IT DOES", "RANGE", "DEFAULT"]]
    for pid in pids:
        s = SPECS[pid]
        rows.append([f"<b>{(label or {}).get(pid, s['name'])}</b>", desc.get(pid, ""), rng(s), dflt(s)])
    return table(rows, [1.15 * inch, 3.15 * inch, 1.4 * inch, 0.8 * inch], accent=accent)

# ---------------------------------------------------------------- factory presets from source
PSRC = open(os.path.join(ROOT, "Source", "FactoryPresets.cpp")).read()
PRESETS = re.findall(r'p\.push_back \(\{\s*"([^"]+)",\s*"([^"]+)"', PSRC)

# ---------------------------------------------------------------- page furniture
def cover(c, doc):
    w, h = letter
    c.saveState()
    c.setFillColor(NIGHT); c.rect(0, 0, w, h, fill=1, stroke=0)
    # river-reflection streaks
    import random
    rnd = random.Random(1984)
    x = 0
    cols = [AMBER, MAGENTA, CYAN, GOLD, RED, GREEN, AMBER, VIOLET, CYAN, ORANGE, MAGENTA, AMBER]
    i = 0
    while x < w:
        sw = 2 + rnd.random() * 9
        c.setFillColor(cols[i % 12]); c.setFillAlpha(0.25 + rnd.random() * 0.55)
        c.rect(x, h * 0.43 - rnd.random() * 30, sw, 6 + rnd.random() * 60, fill=1, stroke=0)
        x += sw + rnd.random() * 6; i += 1
    c.setFillAlpha(1)
    c.setFont("Helvetica-Bold", 52); c.setFillColor(CYAN)
    c.drawString(0.8 * inch, h - 2.0 * inch, "BLACKBIRD")
    c.setFont("Helvetica-Bold", 13); c.setFillColor(colors.HexColor("#9AA3B8"))
    c.drawString(0.82 * inch, h - 2.38 * inch, "V E C T O R   S Y N T H E S I Z E R")
    c.setFont("Courier", 11); c.setFillColor(MAGENTA)
    c.drawString(0.82 * inch, h - 2.75 * inch, f"USER MANUAL  \u00b7  VERSION {VERSION}  \u00b7  VST3 / STANDALONE")
    img = os.path.join(IMG, "full_pad.png")
    iw, ih = ImageReader(img).getSize()
    dw = w - 1.6 * inch; dh = dw * ih / iw
    c.drawImage(img, 0.8 * inch, 1.15 * inch, dw, dh)
    c.setStrokeColor(colors.HexColor("#1A2A6A")); c.setLineWidth(1)
    c.rect(0.8 * inch, 1.15 * inch, dw, dh, fill=0, stroke=1)
    c.setFont("Helvetica", 9); c.setFillColor(colors.HexColor("#7D879A"))
    c.drawCentredString(w / 2, 0.82 * inch, "Four-element vector synthesis  \u00b7  JP-style supersaw  \u00b7  FM  \u00b7  wavetable  \u00b7  vocal  \u00b7  samples")
    c.setFillColor(CYAN)
    c.drawCentredString(w / 2, 0.6 * inch, "github.com/LexLongcoding/Blackbird")
    c.restoreState()

def page(c, doc):
    w, h = letter
    c.saveState()
    c.setFillColor(NIGHT); c.rect(0, h - 0.55 * inch, w, 0.55 * inch, fill=1, stroke=0)
    for k, col in enumerate([CYAN, MAGENTA, AMBER, GREEN]):
        c.setFillColor(col); c.rect(k * w / 4, h - 0.58 * inch, w / 4, 0.03 * inch, fill=1, stroke=0)
    c.setFont("Helvetica-Bold", 10.5); c.setFillColor(CYAN)
    c.drawString(0.75 * inch, h - 0.36 * inch, "BLACKBIRD")
    c.setFont("Courier", 8.5); c.setFillColor(colors.HexColor("#9AA3B8"))
    c.drawRightString(w - 0.75 * inch, h - 0.36 * inch, f"USER MANUAL  v{VERSION}")
    c.setFont("Helvetica", 8.5); c.setFillColor(MUTED)
    c.drawCentredString(w / 2, 0.45 * inch, str(doc.page))
    c.restoreState()

# ---------------------------------------------------------------- content
story = [NextPageTemplate("body"), PageBreak()]

story += [P("Contents", "h1")]
toc = ["1. Welcome", "2. Installing", "3. A tour of the panel", "4. Elements and engines", "5. The vector",
       "6. Samples", "7. Filter, amp and voice", "8. LFOs and the mod wheel", "9. Arpeggiator", "10. Effects",
       "11. MIDI learn", "12. Presets", "13. Making great pads", "14. Parameter reference", "15. Credits and license"]
story += [P(t, "toc") for t in toc] + [PageBreak()]

# 1
story += [P("1. Welcome", "h1"),
    P("Blackbird is a four-element <b>vector synthesizer</b>. Like the Sequential Prophet VS, the Yamaha SY22/TG33 "
      "and the Korg Wavestation, it plays four sound sources at once and lets you <i>move between them</i> with a "
      "joystick, an envelope or an LFO. The point where you sit between the four sources is the sound."),
    P("Each source, called an <b>element</b>, can be any of six engines: a JP-8000-style <b>Supersaw</b>, a "
      "<b>VA Classic</b> oscillator, two-operator <b>FM</b>, morphing <b>Wavetables</b>, a formant <b>Vocal</b> engine, "
      "or a <b>Sample</b> you load yourself. Blackbird is voiced first and foremost for pads: wide, slow-moving, "
      "evolving sounds that sit well in a mix."),
    note("<b>Quick start.</b> Load the <b>Blackbird Pad</b> preset, hold a chord, and drag the diamond on the "
         "vector pad around. Then switch on <b>Vector Env</b> and watch the sound travel by itself."),
]
story += [Spacer(1, 8)] + bullets([
    "Four elements, six engines each, with their own envelope, tuning, level and pan.",
    "Prophet VS / Wavestation vector diamond with a 5-point looping vector envelope.",
    "JP-8000-voiced supersaw and a JP-style multimode filter (LP24, LP12, BP, HP).",
    "16-voice poly or mono with legato and glide; a 5-mode arpeggiator.",
    "Chorus, a tape/BBD-style analog delay and a lush modulated reverb.",
    "MIDI learn for every control, and user presets you can save, load and share.",
])

# 2
story += [PageBreak(), P("2. Installing", "h1"),
    P("Download the zip for your system from the Releases page on GitHub. Each download contains the VST3 plugin, "
      "the Standalone app, this manual and the license."),
    P("Windows (64-bit)", "h2")] + bullets([
    "Copy the whole <b>Blackbird.vst3</b> folder to <font face='Courier'>C:\\Program Files\\Common Files\\VST3\\</font>, then rescan plugins in your DAW.",
    "Or double-click <b>Blackbird.exe</b> to run the Standalone. Use <b>Options \u2192 Audio/MIDI Settings</b> to pick your audio output and MIDI keyboard.",
    "Windows may show <i>Windows protected your PC</i> the first time, because the app isn't signed with a paid certificate. Click <b>More info \u2192 Run anyway</b>.",
]) + [P("Linux (x86-64)", "h2")] + bullets([
    "Copy <b>Blackbird.vst3</b> to <font face='Courier'>~/.vst3/</font> and rescan in your DAW.",
    "Run the <b>Blackbird</b> Standalone directly (you may need <font face='Courier'>chmod +x Blackbird</font>).",
]) + [P("Building it yourself", "h2"),
    P("Blackbird builds on GitHub's machines through the <b>Build Blackbird</b> workflow. To build locally you need "
      "CMake 3.22+ and a C++17 compiler; JUCE is downloaded automatically:"),
    P("<font face='Courier'>cmake -B build -DCMAKE_BUILD_TYPE=Release<br/>cmake --build build --config Release</font>", "note"),
]

# 3
story += [PageBreak(), P("3. A tour of the panel", "h1"),
    shot("full_pad.png", caption="The whole instrument, playing the Wavestation Drift preset."),
    table([["AREA", "WHAT'S THERE"],
           ["Top bar", "Preset screen (click to browse), \u2039 \u203a to step through presets, SAVE, LEARN (MIDI learn mode), "
                       "16 voice lights, MONO switch, Master volume and the output meter."],
           ["Elements A-D", "One panel per element: engine dropdown, four engine controls, Level, Pan, Coarse, Fine and its own envelope. "
                            "A and B sit on the left, C and D on the right; each has its own colour."],
           ["Vector", "The joystick pad with the A/B/C/D diamond, the Vector Env switch, loop mode and the four segment times."],
           ["Filter / Amp / LFO / Arp", "The voice section: filter and its envelope, the amp envelope and voice options, two LFOs, the arpeggiator."],
           ["Effects", "Chorus, Analog Delay, Reverb and the mod wheel routing."],
           ["Keyboard", "An on-screen keyboard, handy in the Standalone."]],
          [1.5 * inch, 5.0 * inch]),
    Spacer(1, 6),
    P("Every knob shows its name; hover or drag it to see the value. <b>Double-click</b> a knob to return it to its "
      "default. <b>Right-click</b> any control for MIDI learn and reset. The window can be resized from the bottom-right "
      "corner and keeps its proportions."),
]

# 4
story += [PageBreak(), P("4. Elements and engines", "h1"),
    shot("element_a.png", width=4.6 * inch, caption="Element A set to the Supersaw engine."),
    P("Each element has an <b>engine dropdown</b> at the top. The four controls on the left of the top row change "
      "meaning with the engine (their labels follow along); the rest are the same for every engine."),
    table([["ENGINE", "P1", "P2", "P3", "P4"],
           ["<b>Supersaw</b>", "Detune", "Mix", "Spread", "Sub"],
           ["<b>VA Classic</b>", "Shape", "PW", "Sub", "Dual"],
           ["<b>FM</b>", "Ratio", "Index", "Feedback", "Bite"],
           ["<b>Wavetable</b>", "Bank", "Position", "Warp", "Unison"],
           ["<b>Vocal</b>", "Vowel", "Formant", "Breath", "Ensemble"],
           ["<b>Sample</b>", "Start", "Loop St", "Loop End", "Mode"]],
          [1.3 * inch, 1.3 * inch, 1.3 * inch, 1.3 * inch, 1.3 * inch]),
    P("Supersaw", "h2"),
    P("Seven detuned saws, modelled on the Roland JP-8000's famous oscillator: the detune follows the JP's uneven curve "
      "(gentle at first, then wide), <b>Mix</b> balances the centre saw against the six side saws, and each note starts "
      "with free-running random phases so chords never sound static. <b>Spread</b> fans the saws across the stereo field "
      "and <b>Sub</b> adds a square wave an octave below. As on the JP, the lowest frequencies are trimmed so the stack stays clean."),
    P("VA Classic", "h2"),
    P("A single analog-style oscillator. <b>Shape</b> sweeps saw \u2192 pulse \u2192 triangle. <b>PW</b> narrows the pulse "
      "(route an LFO to <i>Elem P2</i> for PWM). <b>Sub</b> adds a square an octave down, and <b>Dual</b> brings in a "
      "second, slightly detuned oscillator panned against the first, for instant width."),
    P("FM", "h2"),
    P("Two-operator FM in the spirit of the SY22/TG33's FM elements. <b>Ratio</b> picks the modulator ratio from "
      f"{', '.join(RATIOS[:-1])} and \u221a2 ({RATIOS[-1]}). <b>Index</b> sets the brightness, <b>Feedback</b> roughens "
      "the modulator, and <b>Bite</b> adds a burst of extra index at the start of each note that dies away in about a "
      "fifth of a second: the classic electric-piano and bell attack."),
    P("Wavetable", "h2"),
    P(f"Eight band-limited morphing banks: {', '.join(BANKS)}. <b>Position</b> scans through the bank's 32 waves "
      "(another good LFO target), <b>Warp</b> bends the wave's phase for a brighter, more vocal edge, and <b>Unison</b> "
      "adds two detuned copies left and right."),
    P("Vocal", "h2"),
    P("A glottal source through a bank of four formant filters. <b>Vowel</b> morphs smoothly through A-E-I-O-U, "
      "<b>Formant</b> shifts the vocal tract (smaller to larger), <b>Breath</b> mixes in air, and <b>Ensemble</b> turns "
      "one voice into a small, gently drifting choir."),
    P("Sample", "h2"),
    P("Plays a sample you load (see section 6). <b>Start</b> sets where playback begins, <b>Loop St</b> and <b>Loop End</b> "
      "set the loop, and <b>Mode</b> chooses One-shot, Loop (with a smooth crossfade) or PingPong."),
    P("Common element controls", "h2"),
    table([["CONTROL", "WHAT IT DOES", "RANGE", "DEFAULT"]] + [
        [f"<b>{lbl}</b>", d, rng(dict(ELEM_SPECS[f], kind=ELEM_SPECS[f]['kind'])), dflt(dict(ELEM_SPECS[f]))]
        for f, lbl, d in [("E_LEVEL", "Level", "How loud this element is before the vector mix."),
                          ("E_PAN", "Pan", "Places the element left or right."),
                          ("E_COARSE", "Coarse", "Tuning in semitones (\u00b12 octaves)."),
                          ("E_FINE", "Fine", "Fine tuning in cents. Detune elements against each other for width."),
                          ("E_ATT", "Attack", "The element's own envelope, which multiplies with the main amp envelope."),
                          ("E_DEC", "Decay", "Lets an element fade in or out while others carry on, as on the SY/TG."),
                          ("E_SUS", "Sustain", "Level held while the key is down."),
                          ("E_REL", "Release", "Fade after key-up (the amp envelope's release also applies).")]],
        [1.0 * inch, 3.3 * inch, 1.4 * inch, 0.8 * inch]),
]

# 5
story += [PageBreak(), P("5. The vector", "h1"),
    shot("vector.png", width=4.0 * inch, caption="The vector pad. The glowing diamond is what you're hearing."),
    P("The four elements sit on the points of a diamond: <font color='#0E8FB5'><b>A</b></font> left, "
      "<font color='#D6338A'><b>B</b></font> top, <font color='#C98516'><b>C</b></font> right and "
      "<font color='#1E9E5A'><b>D</b></font> bottom, the layout of the Prophet VS and the Wavestation. In the centre all "
      "four play equally; at a corner you hear only that element; along an edge you hear the two elements it joins. "
      "The mix uses equal-power crossfades, so moving around doesn't change the loudness."),
    P("Using the pad", "h2")] + bullets([
    "<b>Drag</b> anywhere on the pad to move the joystick (the ring and crosshair). <b>Double-click</b> to recentre.",
    "The <b>glowing diamond</b> shows the live position: joystick + vector envelope + LFO movement. Its trail takes on the colours of the current mix.",
    "The readout shows the live X/Y position and each element's share of the mix (A15 B59 C21 D05 means B is loudest).",
    "<b>Right-click</b> the pad to MIDI-learn the X or Y axis separately, so a joystick or two knobs can play it.",
]) + [CondPageBreak(4.2 * inch), P("Vector envelope", "h2"),
    shot("vector_env.png", width=3.6 * inch, caption="Wave Sequence Dawn: the envelope looping around the diamond."),
    P("Switch on <b>Vector Env</b> and each note follows its own path through the diamond, Prophet VS-style. The path "
      "has five numbered points (0-4) and four segment times. Drag the numbered points right on the pad to reshape it. "
      "The path is <i>added</i> to the joystick, so you can still push the whole path around while it plays."),
    table([["LOOP MODE", "WHAT HAPPENS"],
           ["Off", "The path runs 0 \u2192 1 \u2192 2 \u2192 3 \u2192 4 once, then stays at point 4."],
           ["Loop", "After reaching 4 it returns to 1 and keeps cycling 1 \u2192 4."],
           ["Back+Forth", "It runs 0 \u2192 4, then back 4 \u2192 0, and so on."]],
          [1.5 * inch, 5.0 * inch]),
    Spacer(1, 4),
    P(f"Each segment time runs from {fmt(float(VENV_T.group(1)), 's')} to {fmt(float(VENV_T.group(2)), 's')}. "
      "Every voice runs its own copy of the envelope, so notes played at different times sit at different places in the "
      "path: a big part of what makes vector pads shimmer."),
    note("LFOs can also move the vector (destinations <b>Vector X</b> and <b>Vector Y</b>), and so can the mod wheel. "
         "The <b>Drift</b> LFO shape is especially good here: a slow, wandering movement that never repeats exactly.", GOLD),
]

# 6
story += [P("6. Samples", "h1"),
    P("Any element can play a sample. Either set its engine to <b>Sample</b> and click <b>LOAD</b>, or simply "
      "<b>drag an audio file onto the element's panel</b>; the engine switches to Sample automatically. WAV, AIFF, FLAC "
      "and the other formats JUCE can read are supported, up to two minutes long."),
] + bullets([
    "Samples are normalised when they load and play back with <b>C4 (MIDI note 60)</b> as the root. Use Coarse and Fine to retune.",
    "For pads, use <b>Mode: Loop</b> and pick a steady part of the sound with Loop St / Loop End. The loop is crossfaded so it doesn't click.",
    "The <b>X</b> button next to the sample name unloads it.",
    "Presets and DAW projects remember the sample's <i>file path</i>, not the audio, so keep your samples where they are.",
]) + [note("Try the <b>Sample Morph (load D)</b> preset: drop a sample on element D and the vector LFO sweeps between "
           "it and three synth elements.", GREEN)]

# 7
story += [PageBreak(), P("7. Filter, amp and voice", "h1"), shot("filter_amp_lfo_arp.png"),
    P("After the vector mix, each voice goes through one filter and one amp, like the Prophet VS."),
    P("Filter", "h2"),
    P("A JP-style multimode filter: a 4-pole ladder for <b>LP24</b> and a state-variable filter for <b>LP12</b>, "
      "<b>BP</b> and <b>HP</b>. Drive pushes the input into gentle saturation; resonance can be taken right up to "
      "self-oscillation on LP24."),
    controls(["P_FLT_TYPE", "P_CUTOFF", "P_RESO", "P_FLT_DRIVE", "P_FLT_ENV", "P_FLT_KEY", "P_FLT_VEL",
              "P_FATT", "P_FDEC", "P_FSUS", "P_FREL"],
             {"P_FLT_TYPE": "LP24 (ladder), LP12, BP or HP.", "P_CUTOFF": "Filter frequency.",
              "P_RESO": "Emphasis at the cutoff; LP24 self-oscillates near the top.",
              "P_FLT_DRIVE": "Saturates the filter input for a thicker, warmer sound.",
              "P_FLT_ENV": "How far the filter envelope moves the cutoff (up to \u00b17 octaves). Negative sweeps down.",
              "P_FLT_KEY": "Higher notes open the filter more. 100% follows the keyboard exactly.",
              "P_FLT_VEL": "Harder playing opens the filter.",
              "P_FATT": "Filter envelope attack.", "P_FDEC": "Filter envelope decay.",
              "P_FSUS": "Filter envelope sustain level.", "P_FREL": "Filter envelope release."}, accent=colors.HexColor("#8A5A10")),
    P("Amp and voice", "h2"),
    controls(["P_AATT", "P_ADEC", "P_ASUS", "P_AREL", "P_VEL_SENS", "P_GLIDE", "P_PB_RANGE", "P_LEGATO", "P_MONO", "P_MASTER"],
             {"P_AATT": "Amp envelope attack. Slow attacks are the heart of a pad.", "P_ADEC": "Amp envelope decay.",
              "P_ASUS": "Amp envelope sustain level.", "P_AREL": "Amp envelope release.",
              "P_VEL_SENS": "How much velocity changes the loudness.",
              "P_GLIDE": "Portamento time. Works in mono and as polyphonic glide in poly mode.",
              "P_PB_RANGE": "Pitch-bend range in semitones.",
              "P_LEGATO": "In mono mode, overlapping notes glide without restarting the envelopes.",
              "P_MONO": "Mono (one voice, last-note priority) or Poly (16 voices).",
              "P_MASTER": "Output level. A soft safety limiter sits after it."}, accent=colors.HexColor("#8A7420"),
             label={"P_MONO": "Mono", "P_MASTER": "Master"}),
    Spacer(1, 4),
    note("Holding the <b>sustain pedal</b> (CC 64) works as you'd expect. In poly mode, playing a note that's already "
         "sounding reuses its voice, so repeated notes don't pile up.", AMBER),
]

# 8
story += [P("8. LFOs and the mod wheel", "h1"),
    P("Two LFOs, each with a shape, a destination, a rate and an amount. Each one runs free in Hz or locks to the tempo."),
    shot("lfo_sync.png", width=3.6 * inch, caption="LFO 1 synced to 1/4 notes, LFO 2 running free."),
    P("<b>SYNC</b> sits above each LFO's Rate knob. With SYNC on, the LFO follows the DAW tempo (the Arp Tempo knob in the "
      "standalone app) and the Rate knob turns into a note-value menu, from 4 bars down to 1/32, with dotted (D) and "
      "triplet (T) values. While the DAW plays, a synced LFO follows the song position, so a wobble or a gate stays locked to "
      "the bar however you start playback. With SYNC off, the free Rate knob sets the speed in Hz."),
    table([["SHAPE", "USE IT FOR"], ["Sine / Triangle", "Smooth vibrato, tremolo, gentle sweeps."],
           ["Saw / Square", "Rhythmic ramps and trills."], ["S&amp;H", "Random steps, one per cycle."],
           ["Drift", "A smoothed random walk: slow, organic movement. The best choice for vector and filter drift on pads."]],
          [1.5 * inch, 5.0 * inch], accent=colors.HexColor("#5A3FB0")),
    Spacer(1, 6),
    table([["DESTINATION", "WHAT IT MOVES"], ["Pitch", "Vibrato. Small amounts go a long way (the amount is squared)."],
           ["Cutoff", "Filter sweeps, up to \u00b14 octaves."], ["Vector X / Vector Y", "Moves the vector position, for automatic morphing."],
           ["Elem P2", "The second engine control on every element: pulse width, wavetable position, FM index, formant, loop start."],
           ["Amp", "Tremolo."], ["Pan", "Auto-pan."]],
          [1.5 * inch, 5.0 * inch], accent=colors.HexColor("#5A3FB0")),
    Spacer(1, 6),
    controls(["P_L1_SYNC", "P_L1_DIV", "P_L1_RATE", "P_L1_AMT", "P_MW_DEST", "P_MW_AMT"],
             {"P_L1_SYNC": "Locks the LFO to the tempo (LFO 2 has its own switch).",
              "P_L1_DIV": "With SYNC on: one LFO cycle per note value.",
              "P_L1_RATE": "With SYNC off: LFO speed in Hz (LFO 2 has the same range).", "P_L1_AMT": "How much the LFO moves its destination.",
              "P_MW_DEST": "What the mod wheel controls: Vector X, Vector Y, Cutoff or LFO 1 depth (wheel-controlled vibrato).",
              "P_MW_AMT": "How far the wheel goes."}, accent=colors.HexColor("#5A3FB0"),
             label={"P_L1_SYNC": "Sync", "P_L1_DIV": "Sync rate", "P_L1_RATE": "Rate", "P_L1_AMT": "Amount"}),
]

# 9
story += [PageBreak(), P("9. Arpeggiator", "h1"),
    P("Switch the arpeggiator on with its <b>ON</b> switch, then hold a chord. It follows your DAW's tempo and stays "
      "in time with the bar while the transport runs; in the Standalone (or when the DAW is stopped) it uses its own "
      "<b>Tempo</b> knob. Turning it off hands the notes you're holding straight back to the synth."),
    controls(["P_ARP_ON", "P_ARP_MODE", "P_ARP_RATE", "P_ARP_OCT", "P_ARP_GATE", "P_ARP_HOLD", "P_ARP_BPM"],
             {"P_ARP_ON": "Turns the arpeggiator on and off.",
              "P_ARP_MODE": "Up, Down, Up/Down (ends aren't repeated), Random, or As Played (the order you pressed the keys).",
              "P_ARP_RATE": "Note length, from quarter notes to 32nds, including triplets.",
              "P_ARP_OCT": "How many octaves the pattern climbs.",
              "P_ARP_GATE": "How long each note sounds, as a share of the step.",
              "P_ARP_HOLD": "Latches the chord after you let go. Play a new chord to replace it.",
              "P_ARP_BPM": "Internal tempo, used when no host tempo is available."}, accent=colors.HexColor("#A8302A")),
    Spacer(1, 6),
    note("The arpeggiator works in mono and poly. In poly mode, long release times let arpeggiated notes ring into each "
         "other: try <b>Crystal Arp</b>.", RED),
]

# 10
story += [P("10. Effects", "h1"), shot("fx.png"),
    P("The effects run in series: <b>Chorus \u2192 Analog Delay \u2192 Reverb</b>. Chorus, Delay and Reverb each have their own ON switch."),
    P("Chorus", "h2"),
    P("A JP-style stereo ensemble with a triangle LFO, two delays moving in opposite directions. It's what gives "
      "supersaw strings their classic shimmer."),
    controls(["P_CHO_ON", "P_CHO_MIX", "P_CHO_RATE", "P_CHO_DEPTH"], {"P_CHO_ON": "Switches the chorus in or out (with a short fade, so no click).",
             "P_CHO_MIX": "Amount of chorus added to the dry sound.",
             "P_CHO_RATE": "Speed of the movement.", "P_CHO_DEPTH": "Width of the movement."}, accent=colors.HexColor("#A02E6A")),
    CondPageBreak(2.5 * inch), P("Analog Delay", "h2"),
    P("A tape / bucket-brigade style delay, inspired by the analog (orange) delay mode of the <i>Parasites</i> firmware "
      "for Mutable Instruments Warps:"),
] + bullets([
    "<b>Changing the time glides the pitch</b>, like changing a tape machine's speed, instead of jumping.",
    "<b>Longer times sound darker</b>, as a slower tape or a longer bucket chain would.",
    "The repeats are <b>filtered and gently saturated</b>, with a little hiss; <b>Wow</b> adds wow and flutter.",
    "<b>Feedback above 100%</b> makes the delay sing on its own (self-oscillation), but the saturation keeps it from running away.",
]) + [
    controls(["P_DLY_ON", "P_DLY_MODE", "P_DLY_SYNC", "P_DLY_TIME", "P_DLY_MS", "P_DLY_FB", "P_DLY_TONE", "P_DLY_DRIVE", "P_DLY_WOW", "P_DLY_MIX"],
             {"P_DLY_ON": "Turns the delay on and off.",
              "P_DLY_MODE": "Analog (stereo), Analog Ping-Pong (repeats bounce left-right), or Digital (clean, no wow, no saturation).",
              "P_DLY_SYNC": "The button above the time control. On: time follows the DAW tempo (Arp Tempo in standalone) via the note-value menu. Off: the free Time knob appears; sweep it for tape-speed pitch warping.",
              "P_DLY_TIME": "Delay time when synced (D = dotted, T = triplet).",
              "P_DLY_MS": "Delay time when not synced (10 ms to 2 s). Turning it while repeats ring glides the tape speed and bends their pitch.",
              "P_DLY_FB": "Amount of each repeat fed back. Above 100% the delay self-oscillates.",
              "P_DLY_TONE": "Left of centre: darker repeats. Right of centre: thinner repeats (less bass).",
              "P_DLY_DRIVE": "Saturation in the feedback path (and a touch more hiss).",
              "P_DLY_WOW": "Tape wow and flutter.", "P_DLY_MIX": "Amount of delay added to the dry sound."},
             accent=colors.HexColor("#B05A10")),
    P("Reverb", "h2"),
    P("An eight-line modulated feedback-delay-network reverb, voiced for long, smooth tails that don't ring or flutter."),
    controls(["P_REV_ON", "P_REV_SIZE", "P_REV_DAMP", "P_REV_PREDELAY", "P_REV_MOD", "P_REV_WIDTH", "P_REV_MIX"],
             {"P_REV_ON": "Turns the reverb on and off.", "P_REV_SIZE": "Decay time, from about half a second to about 16 seconds (shown on the panel).",
              "P_REV_DAMP": "Darkens the tail over time.", "P_REV_PREDELAY": "Gap before the reverb starts. Keeps attacks clear.",
              "P_REV_MOD": "Slow movement inside the reverb for a smoother, more chorused tail.",
              "P_REV_WIDTH": "Stereo width of the tail.", "P_REV_MIX": "Wet/dry balance."}, accent=colors.HexColor("#0E7FA5")),
]

# 11
story += [PageBreak(), P("11. MIDI learn", "h1"),
    shot("learn_mode.png", caption="Learning a controller for Cutoff: the control is outlined and the screen prompts you."),
    P("Every knob, switch, dropdown and both vector axes can be played from a MIDI controller. There are two ways:"),
] + bullets([
    "<b>Right-click</b> the control and choose <b>MIDI Learn</b>, then move a knob or fader on your controller.",
    "Turn on <b>LEARN</b> in the top bar, click any control, then move a controller. While LEARN is on, every assigned control shows its CC number in a magenta badge. Turn LEARN off when you're done.",
]) + [P("Right-click a control and choose <b>Clear MIDI</b> to remove its assignment. Each controller number drives one "
        "control; learning a new control on the same CC moves it. For the vector pad, right-click and choose "
        "<b>MIDI Learn X</b> or <b>MIDI Learn Y</b>."),
    P("Assignments are <b>global</b>: they stay the same when you change presets, and are shared by the plugin and the "
      "Standalone. They're stored in <font face='Courier'>Blackbird/MidiMap.xml</font> in your user settings folder "
      "(<font face='Courier'>%APPDATA%</font> on Windows, <font face='Courier'>~/.config</font> on Linux)."),
    note("The mod wheel (CC 1), sustain pedal (CC 64) and pitch bend always work, whether or not they're learned.", MAGENTA),
]

# 12
story += [P("12. Presets", "h1"),
    P("Click the <b>preset screen</b> to open the browser: factory presets are grouped by category, and your own "
      "presets appear under <b>User</b>. The \u2039 \u203a buttons step through the whole list. <b>Init</b> resets every control."),
    P(f"There are {len(PRESETS)} factory presets. Version 1.2 added ten to every category (Pad, Vector, Texture, Keys, "
      "Lead, Bass and Arp), voiced for synthwave, retrowave, house, trance, techno, dubstep, drum &amp; bass and witch house, "
      "including three Reese basses (Classic, Neuro and Liquid). Version 1.4 added the <b>Dreamscapes</b> bank: 50 airy, dreamy, dark and lush pads, keys, basses and leads. All of them are level-matched, and none of them needs a "
      "sample; only <b>Sample Morph (load D)</b> waits for you to load one. The wobble, growl, gate, pump and screech presets "
      "use tempo-synced LFOs, so they follow your song's tempo. On the wobble and growl presets the mod wheel adds depth."),
    P("To save, click <b>SAVE</b> and give the preset a name. User presets are plain XML files "
      "(<font face='Courier'>.bbpreset</font>) in <font face='Courier'>Documents/Blackbird/Presets</font>, so you can back them "
      "up and share them. <b>Open presets folder</b> in the browser takes you there. Your DAW also saves Blackbird's "
      "full state with each project."),
    P("The factory presets are also your DAW's program list. Picking a factory preset in Blackbird moves the DAW's "
      "preset box to it, and the choice is saved with the project, so the two always agree and a reopened project loads "
      "the patch you saved. With one of your own presets (or Init) loaded, the DAW box keeps showing the last factory preset."),
    CondPageBreak(4.5 * inch), P("Factory presets", "h2"),
    table([["PRESET", "CATEGORY"]] + [[f"<b>{n}</b>", c] for n, c in PRESETS], [4.0 * inch, 2.5 * inch]),
]

# 13
story += [PageBreak(), P("13. Making great pads", "h1")] + bullets([
    "<b>Start slow.</b> Amp attack 0.8-2 s and release 3-6 s is the classic pad envelope. Give the filter envelope a slightly slower attack than the amp, so the sound blooms after it fades in.",
    "<b>Put different engines on the corners.</b> Supersaw against Vocal, or a Wavetable against FM, makes the vector's movement obvious. Four similar sounds make it subtle.",
    "<b>Detune across elements</b> with Fine (a few cents each way) and spread them with Pan. Width comes almost for free.",
    "<b>Let the vector drift.</b> An LFO with the Drift shape at 0.05-0.15 Hz on Vector X (and another on Vector Y) keeps a held chord changing without ever sounding like a loop.",
    "<b>Use the element envelopes.</b> Give one element a long attack and another a short decay: the sound changes character over the first few seconds of every note, as on the SY22.",
    "<b>Keep the low end tidy.</b> Key Track around 50% and a touch of LP24 resonance keeps big chords from getting muddy.",
    "<b>Chorus, then space.</b> Chorus 30-50%, delay mix 15-25% with Tone a little dark, then reverb with plenty of Mod. Raise Pre-delay to keep the attack clear.",
    "<b>Self-oscillating delay</b> (Feedback just over 100%, Drive up, a long synced time) turns a pad into an evolving drone. Ride the delay Time for tape-style pitch bends.",
])

# 14
story += [PageBreak(), P("14. Parameter reference", "h1"),
    P("Every automatable parameter, as the DAW sees it. Ranges and defaults are read from the source code."),
    P("Global, voice and vector", "h2"),
    controls(["P_MASTER", "P_MONO", "P_LEGATO", "P_GLIDE", "P_PB_RANGE", "P_MW_DEST", "P_MW_AMT", "P_VEL_SENS",
              "P_VEC_X", "P_VEC_Y", "P_VENV_ON", "P_VENV_LOOP"], {
              "P_VEC_X": "Joystick left (A) to right (C).", "P_VEC_Y": "Joystick bottom (D) to top (B).",
              "P_VENV_ON": "Vector envelope on/off.", "P_VENV_LOOP": "Vector envelope loop mode."}),
    Spacer(1, 4),
    P("The vector envelope's five points (<i>VEnv X0-X4, Y0-Y4</i>) each range from -1 to +1, and its four segment "
      f"times (<i>VEnv T1-T4</i>) from {fmt(float(VENV_T.group(1)), 's')} to {fmt(float(VENV_T.group(2)), 's')} "
      f"(default {fmt(float(VENV_T.group(3)), 's')})."),
    P("Elements (each of A, B, C, D)", "h2"),
    table([["CONTROL", "RANGE", "DEFAULT"], ["<b>Engine</b>", " / ".join(ENGINES), "A Supersaw, B Wavetable, C FM, D Vocal"]] +
          [[f"<b>{lbl}</b>", rng(ELEM_SPECS[f]), dflt(ELEM_SPECS[f])] for f, lbl in
           [("E_LEVEL", "Level"), ("E_COARSE", "Coarse"), ("E_FINE", "Fine"), ("E_PAN", "Pan"), ("E_P1", "P1"), ("E_P2", "P2"),
            ("E_P3", "P3"), ("E_P4", "P4"), ("E_ATT", "Attack"), ("E_DEC", "Decay"), ("E_SUS", "Sustain"), ("E_REL", "Release")]],
          [1.3 * inch, 3.4 * inch, 1.8 * inch]),
    P("LFO 2", "h2"),
    controls(["P_L2_RATE", "P_L2_SYNC", "P_L2_DIV", "P_L2_SHAPE", "P_L2_DEST", "P_L2_AMT", "P_L1_SHAPE", "P_L1_DEST"], {}),
]

# 15
story += [CondPageBreak(3 * inch), P("15. Credits and license", "h1"),
    P("Blackbird is free, open-source software by LexLongcoding, licensed under the <b>GNU Affero General Public License "
      "v3.0 or later</b> (see LICENSE). Source code: <font face='Courier'>github.com/LexLongcoding/Blackbird</font>."),
    P("It is built with JUCE 8 (used under the AGPLv3) and the VST 3 SDK bundled with JUCE. The supersaw follows Adam "
      "Szabo's published analysis of the JP-8000 oscillator. Prophet VS, SY22, TG33, Wavestation, JP-8000, Warps and "
      "Parasites are named only to describe the instruments that inspired Blackbird; it is not affiliated with their "
      "makers. VST is a trademark of Steinberg Media Technologies GmbH."),
]

# ---------------------------------------------------------------- build
def build():
    doc = BaseDocTemplate(OUT, pagesize=letter, leftMargin=0.95 * inch, rightMargin=0.95 * inch,
                          topMargin=0.9 * inch, bottomMargin=0.8 * inch,
                          title=f"Blackbird User Manual v{VERSION}", author="LexLongcoding", subject="Blackbird vector synthesizer")
    frame = Frame(doc.leftMargin, doc.bottomMargin, doc.width, doc.height, id="f")
    doc.addPageTemplates([PageTemplate(id="cover", frames=[frame], onPage=cover),
                          PageTemplate(id="body", frames=[frame], onPage=page)])
    doc.build(story)
    print("wrote", OUT)

if __name__ == "__main__":
    build()
