"""Generates the themed banner and architecture diagram for a project repo.

Usage:  python3 tools/make_assets.py            (reads docs/project.json, writes docs/assets/)
Edit docs/project.json, re-run, commit the SVGs. Same palette as github.com/fardin-pirjade.
"""
import json, pathlib, sys
from html import escape as e

ROOT = pathlib.Path(__file__).resolve().parent.parent
CFG = json.loads((ROOT / "docs" / "project.json").read_text(encoding="utf-8"))
OUT = ROOT / "docs" / "assets"
OUT.mkdir(parents=True, exist_ok=True)

CARD, BAND, SOFT, LINE = "#141c2b", "#1f3a5f", "#1b2538", "#2e3d58"
INK, GREY, ACCENT, CYAN = "#e6edf3", "#9aa7b8", "#f0883e", "#7cc4ff"
COPPER, HOT, GREEN = "#c7a27a", "#ffd8a8", "#3fb950"
SANS = '-apple-system, "Segoe UI", Helvetica, Arial, sans-serif'
MONO = 'ui-monospace, SFMono-Regular, Menlo, Consolas, monospace'
STATUS = {  # label -> colour; keep these four across every repo
    "Design Complete": "#bf8700", "Simulation Validated": "#0969da",
    "Prototype Working": "#2ea043", "Built & Tested": "#2ea043",
}

def frame(W, H, label, css=""):
    return [f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {W} {H}" width="{W}" height="{H}" role="img" aria-label="{e(label)}">',
            f'<style>.s{{font-family:{SANS}}} .m{{font-family:{MONO}}}{css}'
            '@media (prefers-reduced-motion: reduce){*{animation:none!important}}</style>',
            f'<rect x="1" y="1" width="{W-2}" height="{H-2}" rx="12" fill="{CARD}" stroke="{LINE}" stroke-width="2"/>']

def wrap(text, n):
    words, lines, cur = text.split(), [], ""
    for w in words:
        if len(cur) + len(w) + 1 > n:
            lines.append(cur); cur = w
        else:
            cur = (cur + " " + w).strip()
    return lines + [cur]

# ---------------------------------------------------------------- banner
def banner():
    """Simple, static project banner (no chip) so the profile page stays the showpiece."""
    W, H = 1200, 250
    s = frame(W, H, f"{CFG['name']}: {CFG['tagline']}")
    s += [f'<path d="M1 13 a12 12 0 0 1 12 -12 H{W-13} a12 12 0 0 1 12 12 V52 H1Z" fill="{BAND}"/>',
          f'<text x="36" y="34" class="s" font-size="14" font-weight="700" fill="#fff" letter-spacing="3">PROJECT · {e(CFG["category"].upper())}</text>',
          f'<text x="{W-36}" y="34" text-anchor="end" class="m" font-size="13" fill="#b9cbe4">{e(CFG["rev"])} · {e(CFG["date"].upper())}</text>',
          f'<text x="36" y="104" class="s" font-size="36" font-weight="800" fill="{INK}">{e(CFG["name"])}</text>',
          f'<text x="36" y="138" class="s" font-size="18" fill="{ACCENT}">{e(CFG["tagline"])}</text>']
    col = STATUS[CFG["status"]]
    sw = len(CFG["status"]) * 8.2 + 34
    s += [f'<rect x="36" y="166" width="{sw}" height="26" rx="13" fill="{col}" fill-opacity=".18" stroke="{col}"/>',
          f'<circle cx="52" cy="179" r="5" fill="{col}"/>',
          f'<text x="64" y="184" class="s" font-size="13" font-weight="700" fill="{INK}">{e(CFG["status"])}</text>']
    x = 36 + sw + 24
    for big, small in CFG["stats"][:3]:
        s += [f'<line x1="{x-12}" y1="166" x2="{x-12}" y2="192" stroke="{LINE}" stroke-width="1.5"/>',
              f'<text x="{x}" y="184" class="s" font-size="15" font-weight="700" fill="{ACCENT}">{e(big)}'
              f'<tspan fill="{GREY}" font-weight="400"> {e(small)}</tspan></text>']
        x += (len(big) + len(small) + 1) * 8.3 + 34
    s += [f'<text x="36" y="226" class="m" font-size="12" fill="{GREY}">{e(" · ".join(CFG.get("tech", [])))}</text>',
          "</svg>"]
    return "\n".join(s)

# ---------------------------------------------------------------- architecture
def architecture():
    A = CFG["architecture"]
    rows = max(len(A["sense"]), len(A["process"]), len(A["output"]))
    bh = 56 + rows * 34
    W, C = 1200, 6
    H = 62 + bh + 22 + 52 * len(A["bars"]) + 8
    css = (f".pk{{opacity:0;fill:{HOT};animation:pk {C}s linear infinite}}"
           f"@keyframes pk{{0%{{opacity:1;transform:translateX(0)}}8.3%{{opacity:1;transform:translateX(41px)}}9%,100%{{opacity:0;transform:translateX(41px)}}}}"
           f".bg{{animation:bg {C}s linear infinite}}@keyframes bg{{0%,15%{{fill:#3a6aa5}}20%,100%{{fill:{BAND}}}}}")
    s = frame(W, H, "System architecture: " + " → ".join(c for c in ("Sense", "Process", "Output")), css)
    s += ['<defs><marker id="ar" viewBox="0 0 10 10" refX="9" refY="5" markerWidth="8" markerHeight="8" orient="auto">'
          f'<path d="M0 0L10 5L0 10z" fill="{ACCENT}"/></marker></defs>',
          f'<text x="30" y="40" class="s" font-size="15" font-weight="700" fill="{CYAN}" letter-spacing="1">SYSTEM ARCHITECTURE</text>',
          f'<text x="{W-30}" y="40" text-anchor="end" class="s" font-size="13" fill="{GREY}">{e(A.get("note", ""))}</text>']
    top, bw = 62, 350
    for (title, x, items, glow) in (("SENSE", 30, A["sense"], 0.0), ("PROCESS", 425, A["process"], 1.9), ("OUTPUT", 820, A["output"], 3.4)):
        s += [f'<rect x="{x}" y="{top}" width="{bw}" height="{bh}" rx="8" fill="{SOFT}" stroke="{LINE}" stroke-width="1.5"/>',
              f'<path class="bg" style="animation-delay:{glow}s" d="M{x} {top+8} a8 8 0 0 1 8 -8 H{x+bw-8} a8 8 0 0 1 8 8 V{top+36} H{x}Z" fill="{BAND}"/>',
              f'<text x="{x+bw/2}" y="{top+24}" text-anchor="middle" class="s" font-size="15" font-weight="700" fill="#fff" letter-spacing="1">{title}</text>']
        for i, (main, sub) in enumerate(items):
            y = top + 64 + i * 34
            s += [f'<rect x="{x+18}" y="{y-11}" width="6" height="6" fill="{ACCENT}"/>',
                  f'<text x="{x+34}" y="{y-3}" class="s" font-size="15" fill="{INK}">{e(main)}'
                  f'<tspan fill="{GREY}" font-size="13">{("  " + e(sub)) if sub else ""}</tspan></text>']
    ay = top + bh / 2
    for (x1, x2), d in zip([(380, 425), (775, 820)], (1.4, 2.9)):
        s += [f'<line x1="{x1}" y1="{ay}" x2="{x2-2}" y2="{ay}" stroke="{ACCENT}" stroke-width="2.5" marker-end="url(#ar)"/>',
              f'<circle class="pk" style="animation-delay:{d}s" cx="{x1}" cy="{ay}" r="4.5"/>']
    y = top + bh + 22
    for label, text in A["bars"]:
        fill = "#2a2219" if label.upper() == "POWER" else SOFT
        s += [f'<rect x="30" y="{y}" width="{W-60}" height="40" rx="6" fill="{fill}" stroke="{LINE}" stroke-width="1.5"/>',
              f'<text x="48" y="{y+26}" class="s" font-size="13" font-weight="700" fill="{CYAN}" letter-spacing="1">{e(label.upper())}</text>',
              f'<text x="170" y="{y+26}" class="m" font-size="14" fill="{INK}">{e(text)}</text>']
        y += 52
    s.append("</svg>")
    return "\n".join(s)

def placeholder(label, w=640, h=360):
    return (f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {w} {h}" width="{w}" height="{h}">'
            f'<rect x="1" y="1" width="{w-2}" height="{h-2}" rx="8" fill="{SOFT}" stroke="{LINE}" stroke-width="2" stroke-dasharray="8 6"/>'
            f'<text x="{w/2}" y="{h/2+6}" text-anchor="middle" font-family="Helvetica, Arial, sans-serif" font-size="20" fill="{GREY}">{e(label)}</text></svg>')

(OUT / "banner.svg").write_text(banner(), encoding="utf-8")
(OUT / "architecture.svg").write_text(architecture(), encoding="utf-8")
if "--placeholders" in sys.argv:
    for name, label in CFG.get("placeholders", {}).items():
        (OUT / f"{name}.svg").write_text(placeholder(label), encoding="utf-8")
print("assets written to", OUT)
