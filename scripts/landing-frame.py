#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 The OpenLumiere Authors
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Draws the still behind the website screenshots (a coast at dusk) as SVG.
# The land and the lighthouse follow scripts/landing-reference.json, made by
# scripts/landing-scene.py in Blender.
# Usage: landing-frame.py out.svg [seed], then rsvg-convert -w 1280 -h 720.
import json
import math
import os
import random
import sys

W, H = 1280, 720
random.seed(int(sys.argv[2]) if len(sys.argv) > 2 else 7)


def ridge(base, rough, octaves=7, x0=-20, x1=W + 80, step=6):
    """Midpoint-like ridge from summed sines with random phases."""
    phases = [(random.uniform(0, 6.28), random.uniform(0.6, 1.4)) for _ in range(octaves)]
    pts = []
    x = x0
    while x <= x1:
        y = base
        amp = rough
        freq = 1.0 / 260
        for ph, k in phases:
            y -= amp * (0.5 + 0.5 * math.sin(x * freq * k + ph))
            amp *= 0.5
            freq *= 2.05
        pts.append((x, y))
        x += step
    return pts


def path(pts, bottom=H + 20):
    d = f"M{pts[0][0]:.1f},{bottom} " + " ".join(f"L{x:.1f},{y:.1f}" for x, y in pts)
    return d + f" L{pts[-1][0]:.1f},{bottom} Z"


horizon = 452
sun_x, sun_y = 820, horizon - 62

layers = [
    # (base, roughness, fill, opacity)
    (horizon - 2, 46, "#6e6a74", 1),
    (horizon + 3, 26, "#34404f", 1),
]
# The land and the lighthouse's size come from a real-scale Blender scene
# (scripts/landing-scene.py): a 26 m tower 960 m away through a 135 mm lens.
ref = json.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "landing-reference.json")))
m = ref["px_per_metre"]
cliff = [(x, top) for x, top, _ in ref["land"]]
cliff_bottom = [(x, min(low, H + 20)) for x, _, low in ref["land"]]

svg = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}" viewBox="0 0 {W} {H}">',
       "<defs>",
       '<linearGradient id="sky" x1="0" y1="0" x2="0" y2="1">'
       '<stop offset="0" stop-color="#0d1b2a"/>'
       '<stop offset="0.38" stop-color="#1f3b4d"/>'
       '<stop offset="0.5" stop-color="#58707a"/>'
       '<stop offset="0.58" stop-color="#c98a55"/>'
       '<stop offset="0.63" stop-color="#e7a65f"/>'
       "</linearGradient>",
       '<linearGradient id="sea" x1="0" y1="0" x2="0" y2="1">'
       '<stop offset="0" stop-color="#6d6a5e"/>'
       '<stop offset="0.25" stop-color="#2c3d47"/>'
       '<stop offset="1" stop-color="#0b1720"/>'
       "</linearGradient>",
       f'<radialGradient id="glow" cx="{sun_x}" cy="{sun_y}" r="520" gradientUnits="userSpaceOnUse">'
       '<stop offset="0" stop-color="#ffd9a0" stop-opacity="0.95"/>'
       '<stop offset="0.08" stop-color="#ffb870" stop-opacity="0.7"/>'
       '<stop offset="0.35" stop-color="#e08a4a" stop-opacity="0.22"/>'
       '<stop offset="1" stop-color="#e08a4a" stop-opacity="0"/>'
       "</radialGradient>",
       f'<linearGradient id="streak" x1="0" y1="{horizon}" x2="0" y2="{H}" gradientUnits="userSpaceOnUse">'
       '<stop offset="0" stop-color="#ffcf8f" stop-opacity="0.85"/>'
       '<stop offset="1" stop-color="#ffcf8f" stop-opacity="0"/>'
       "</linearGradient>",
       '<radialGradient id="vignette" cx="0.5" cy="0.5" r="0.75">'
       '<stop offset="0.55" stop-color="#000" stop-opacity="0"/>'
       '<stop offset="1" stop-color="#000" stop-opacity="0.6"/>'
       "</radialGradient>",
       '<filter id="soft" x="-50%" y="-50%" width="200%" height="200%"><feGaussianBlur stdDeviation="14"/></filter>',
       '<filter id="grain"><feTurbulence type="fractalNoise" baseFrequency="0.9" numOctaves="2" seed="3"/>'
       '<feColorMatrix values="0 0 0 0 0.5  0 0 0 0 0.5  0 0 0 0 0.5  0 0 0 0.09 0"/></filter>',
       f'<radialGradient id="rim" cx="{sun_x}" cy="{sun_y}" r="260" gradientUnits="userSpaceOnUse">'
       '<stop offset="0" stop-color="#ffe6b8" stop-opacity="1"/>'
       '<stop offset="0.45" stop-color="#ffc27a" stop-opacity="0.55"/>'
       '<stop offset="1" stop-color="#ffc27a" stop-opacity="0"/>'
       "</radialGradient>",
       '<radialGradient id="ghost"><stop offset="0" stop-color="#fff" stop-opacity="0.05"/>'
       '<stop offset="0.8" stop-color="#fff" stop-opacity="0.12"/>'
       '<stop offset="1" stop-color="#fff" stop-opacity="0"/></radialGradient>',
       '<filter id="glow" x="-50%" y="-50%" width="200%" height="200%"><feGaussianBlur stdDeviation="2.5"/></filter>',
       '<filter id="lens" x="-50%" y="-50%" width="200%" height="200%"><feGaussianBlur stdDeviation="4"/></filter>',
       f'<linearGradient id="halofade" x1="{sun_x - 190}" y1="{sun_y + 120}" x2="{sun_x + 190}" y2="{sun_y - 120}" gradientUnits="userSpaceOnUse">'
       '<stop offset="0" stop-color="#fff"/><stop offset="0.55" stop-color="#fff" stop-opacity="0.35"/>'
       '<stop offset="1" stop-color="#fff" stop-opacity="0.08"/></linearGradient>',
       '<filter id="ghostblur" x="-50%" y="-50%" width="200%" height="200%"><feGaussianBlur stdDeviation="2.4"/></filter>',
       "</defs>",
       f'<rect width="{W}" height="{H}" fill="url(#sky)"/>',
       f'<rect width="{W}" height="{H}" fill="url(#glow)"/>',
       f'<circle cx="{sun_x}" cy="{sun_y}" r="26" fill="#fff1d6"/>',
       f'<circle cx="{sun_x}" cy="{sun_y}" r="40" fill="#ffd9a0" opacity="0.5" filter="url(#soft)"/>',
       ]

for i, (base, rough, fill, op) in enumerate(layers):
    rim = 1.0 if i == 0 else 0.45
    pts = ridge(base, rough)
    svg.append(f'<path d="{path(pts, bottom=horizon + 4)}" fill="{fill}" opacity="{op}"/>')
    # Rim light: the ridge catches the sun, brightest right next to it.
    line = " ".join(f"{x:.1f},{y + 1.2:.1f}" for x, y in pts)
    svg.append(f'<polyline points="{line}" fill="none" stroke="url(#rim)" stroke-width="5" opacity="{0.6 * rim}" filter="url(#glow)"/>')
    svg.append(f'<polyline points="{line}" fill="none" stroke="url(#rim)" stroke-width="1.6" opacity="{rim}"/>')

svg.append(f'<rect y="{horizon}" width="{W}" height="{H - horizon}" fill="url(#sea)"/>')
# Sun reflection: broken horizontal strokes, narrower near the horizon.
for i in range(110):
    t = i / 110
    y = horizon + 3 + t * t * (H - horizon)
    half = random.uniform(6, 22) + t * 120 * random.uniform(0.2, 1.0)
    x = sun_x + random.uniform(-14, 14) * (1 + t * 3)
    h = 0.8 + t * 2.5
    op = (1 - t) ** 1.6 * random.uniform(0.35, 0.9)
    svg.append(f'<rect x="{x - half:.1f}" y="{y:.1f}" width="{2 * half:.1f}" height="{h:.1f}" rx="{h / 2:.1f}" '
               f'fill="#ffcf8f" opacity="{op:.2f}"/>')
svg.append(f'<rect x="{sun_x - 220}" y="{horizon}" width="440" height="6" fill="#ffe2b0" opacity="0.35" filter="url(#soft)"/>')

# Foreground cliff with a lighthouse and the keeper's house on top.
def ground_at(x):
    return min(cliff, key=lambda p: abs(p[0] - x))[1]


land = " ".join(f"L{x:.1f},{y:.1f}" for x, y in cliff + cliff_bottom[::-1])
svg.append(f'<path d="M{cliff[0][0] - 40},{cliff[0][1]} {land} L{cliff[0][0] - 40},{H + 20} Z" fill="#071016"/>')
lx = ref["lighthouse"]["x"]
ly = ground_at(lx) + 1.5
ink = "#071016"
rim_c = "#ffc27a"
# Real proportions in metres: tower 26 m, 3 m radius at the base and 2 m at the top;
# gallery 2.9 m; lantern 1.5 m wide and 3 m tall; dome 1.7 m.
bw, tw, top = 3.0 * m, 2.0 * m, ly - 25 * m
lamp_y = top - 2.0 * m
# Beams: the main one swept toward the sea, a faint one behind; they fade with distance.
svg.append(f'<linearGradient id="beam" x1="{lx}" y1="{lamp_y}" x2="{lx + 620}" y2="{lamp_y}" gradientUnits="userSpaceOnUse">'
           '<stop offset="0" stop-color="#fff0cc" stop-opacity="0.34"/><stop offset="0.35" stop-color="#ffe2a8" stop-opacity="0.12"/>'
           '<stop offset="1" stop-color="#ffe2a8" stop-opacity="0"/></linearGradient>')
svg.append(f'<linearGradient id="beamback" x1="{lx}" y1="{lamp_y}" x2="{lx - 260}" y2="{lamp_y}" gradientUnits="userSpaceOnUse">'
           '<stop offset="0" stop-color="#fff0cc" stop-opacity="0.2"/><stop offset="1" stop-color="#ffe2a8" stop-opacity="0"/></linearGradient>')
svg.append(f'<radialGradient id="lampglow" cx="{lx}" cy="{lamp_y}" r="{18 * m}" gradientUnits="userSpaceOnUse">'
           '<stop offset="0" stop-color="#fff6de" stop-opacity="0.85"/><stop offset="0.1" stop-color="#ffd9a0" stop-opacity="0.4"/>'
           '<stop offset="0.4" stop-color="#ffc98a" stop-opacity="0.1"/>'
           '<stop offset="1" stop-color="#ffb870" stop-opacity="0"/></radialGradient>')
svg.append(f'<path d="M{lx},{lamp_y - 3} L{lx + 620},{lamp_y - 90} L{lx + 620},{lamp_y + 50} L{lx},{lamp_y + 3} Z" fill="url(#beam)" filter="url(#ghostblur)"/>')
svg.append(f'<path d="M{lx},{lamp_y - 3} L{lx - 260},{lamp_y - 40} L{lx - 260},{lamp_y + 22} L{lx},{lamp_y + 3} Z" fill="url(#beamback)" filter="url(#ghostblur)"/>')

# Keeper's house, 12 m to the side: 9 m wide, 4 m walls, roof ridge at 6.5 m.
hx = lx + 12 * m
hw = 4.5 * m
ground = [y for x, y in cliff if hx - hw - 2 <= x <= hx + hw + 2]
hy, base = min(ground) + 1, max(ground) + 3
svg.append(f'<path d="M{hx - hw},{base} L{hx - hw},{hy - 4 * m} L{hx - hw + 3 * m},{hy - 6.5 * m} '
           f'L{hx + hw},{hy - 4 * m} L{hx + hw},{base} Z" fill="{ink}"/>')
svg.append(f'<rect x="{hx - hw + 1.6 * m}" y="{hy - 2.8 * m}" width="{1.1 * m}" height="{1.2 * m}" fill="#ffcf8a" opacity="0.85"/>')
svg.append(f'<rect x="{hx + 1.2 * m}" y="{hy - 2.8 * m}" width="{1.1 * m}" height="{1.2 * m}" fill="#ffcf8a" opacity="0.6"/>')
svg.append(f'<rect x="{hx - hw + 1 * m}" y="{hy - 7.6 * m}" width="{0.8 * m}" height="{3.8 * m}" fill="{ink}"/>')
svg.append(f'<path d="M{hx - hw + 3 * m},{hy - 6.5 * m} L{hx + hw},{hy - 4 * m} L{hx + hw},{hy - 1}" fill="none" '
           f'stroke="{rim_c}" stroke-width="1" opacity="0.45"/>')

# Tower: tapered, lit on the sun side, with a door and two small windows.
svg.append(f'<path d="M{lx - bw},{ly + 6} L{lx - tw},{top} L{lx + tw},{top} L{lx + bw},{ly + 6} Z" fill="{ink}"/>')
svg.append(f'<path d="M{lx + bw - 0.6},{ly} L{lx + tw - 0.6},{top + 1}" stroke="{rim_c}" stroke-width="1.4" opacity="0.6"/>')
svg.append(f'<path d="M{lx + bw - 0.6},{ly} L{lx + tw - 0.6},{top + 1}" stroke="{rim_c}" stroke-width="5" opacity="0.2" filter="url(#ghostblur)"/>')
for wy in (ly - 9 * m, ly - 17 * m):
    svg.append(f'<rect x="{lx - 0.4 * m}" y="{wy}" width="{0.8 * m}" height="{1.3 * m}" rx="{0.4 * m}" fill="#ffcf8a" opacity="0.7"/>')
svg.append(f'<path d="M{lx - 0.8 * m},{ly + 1} L{lx - 0.8 * m},{ly - 1.6 * m} Q{lx},{ly - 2.4 * m} {lx + 0.8 * m},{ly - 1.6 * m} L{lx + 0.8 * m},{ly + 1} Z" fill="#03080c"/>')

# Gallery: a platform wider than the tower, with a railing.
gw = 2.9 * m
svg.append(f'<rect x="{lx - gw}" y="{top - 0.6 * m}" width="{2 * gw}" height="{0.6 * m}" fill="{ink}"/>')
svg.append(f'<path d="M{lx - tw},{top} L{lx - gw + 1},{top - 0.6 * m} M{lx + tw},{top} L{lx + gw - 1},{top - 0.6 * m}" stroke="{ink}" stroke-width="2"/>')
rail = top - 1.7 * m
svg.append(f'<line x1="{lx - gw + 1}" y1="{rail}" x2="{lx + gw - 1}" y2="{rail}" stroke="{ink}" stroke-width="1.3"/>')
for k in range(9):
    x = lx - gw + 1 + k * (2 * gw - 2) / 8
    svg.append(f'<line x1="{x:.1f}" y1="{rail}" x2="{x:.1f}" y2="{top - 0.5 * m}" stroke="{ink}" stroke-width="0.9"/>')
svg.append(f'<line x1="{lx + gw - 1}" y1="{rail}" x2="{lx + gw - 1}" y2="{top - 0.6 * m}" stroke="{rim_c}" stroke-width="0.8" opacity="0.5"/>')

# Lantern room: lit glass between mullions, then the dome, vent and lightning rod.
lw, lt = 1.5 * m, top - 0.6 * m
svg.append(f'<rect x="{lx - lw}" y="{lt - 3 * m}" width="{2 * lw}" height="{3 * m}" fill="{ink}"/>')
svg.append(f'<rect x="{lx - lw + 1.2}" y="{lt - 3 * m + 1.5}" width="{2 * lw - 2.4}" height="{3 * m - 3}" fill="#fff1d0"/>')
for k in (-0.5, 0, 0.5):
    x = lx + k * lw
    svg.append(f'<line x1="{x}" y1="{lt - 3 * m}" x2="{x}" y2="{lt}" stroke="{ink}" stroke-width="0.9" opacity="0.85"/>')
svg.append(f'<line x1="{lx - lw}" y1="{lt - 1.6 * m}" x2="{lx + lw}" y2="{lt - 1.6 * m}" stroke="{ink}" stroke-width="0.7" opacity="0.6"/>')
dt = lt - 3 * m
dw = 1.7 * m
svg.append(f'<path d="M{lx - dw},{dt + 1} Q{lx - dw},{dt - 1.6 * m} {lx},{dt - 1.8 * m} Q{lx + dw},{dt - 1.6 * m} {lx + dw},{dt + 1} Z" fill="{ink}"/>')
svg.append(f'<path d="M{lx + 0.4 * m},{dt - 1.75 * m} Q{lx + dw},{dt - 1.5 * m} {lx + dw},{dt}" fill="none" stroke="{rim_c}" stroke-width="1.1" opacity="0.55"/>')
svg.append(f'<rect x="{lx - 0.35 * m}" y="{dt - 2.6 * m}" width="{0.7 * m}" height="{0.9 * m}" fill="{ink}"/>')
svg.append(f'<circle cx="{lx}" cy="{dt - 2.7 * m}" r="{0.45 * m}" fill="{ink}"/>')
svg.append(f'<line x1="{lx}" y1="{dt - 2.7 * m}" x2="{lx}" y2="{dt - 4.2 * m}" stroke="{ink}" stroke-width="1"/>')

# Bloom round the lamp.
svg.append(f'<circle cx="{lx}" cy="{lamp_y}" r="{18 * m}" fill="url(#lampglow)" style="mix-blend-mode:screen"/>')

# Lens: a halo with chromatic fringes (blue inside, red outside), uneven like a
# real coated lens, and aperture-shaped ghosts along the line through the centre.
cx, cy = W / 2, H / 2
svg.append(f'<mask id="halomask"><rect width="{W}" height="{H}" fill="url(#halofade)"/></mask>')
svg.append('<g mask="url(#halomask)" style="mix-blend-mode:screen">')
for dr, colour, op in [(-7, "#4f7dff", 0.10), (-3, "#5fd0c0", 0.09), (0, "#f6e7b0", 0.12),
                       (4, "#ffa050", 0.10), (8, "#ff4f3a", 0.07)]:
    svg.append(f'<circle cx="{sun_x}" cy="{sun_y}" r="{185 + dr}" fill="none" stroke="{colour}" '
               f'stroke-width="5" opacity="{op}" filter="url(#lens)"/>')
svg.append(f'<circle cx="{sun_x}" cy="{sun_y}" r="185" fill="none" stroke="#fff3d8" stroke-width="40" '
           f'opacity="0.035" filter="url(#lens)"/>')
svg.append("</g>")


def hexagon(x, y, r, turn=0.26):
    return " ".join(f"{x + r * math.cos(turn + k * math.pi / 3):.1f},{y + r * math.sin(turn + k * math.pi / 3):.1f}"
                    for k in range(6))


for t, r, tint, op in [(0.62, 9, "#ffd9a0", 0.55), (1.35, 26, "#7fd6c8", 0.32), (1.9, 6, "#fff0d0", 0.5),
                       (2.6, 48, "#ffb36b", 0.16), (2.25, 14, "#8fb4ff", 0.22)]:
    gx, gy = sun_x + (cx - sun_x) * t, sun_y + (cy - sun_y) * t
    svg.append(f'<g filter="url(#ghostblur)" style="mix-blend-mode:screen">'
               f'<polygon points="{hexagon(gx, gy, r)}" fill="{tint}" opacity="{op * 0.35:.3f}"/>'
               f'<polygon points="{hexagon(gx, gy, r)}" fill="none" stroke="{tint}" stroke-width="1.5" opacity="{op * 0.6:.2f}"/>'
               f'<polygon points="{hexagon(gx + 1.5, gy + 0.5, r + 1)}" fill="none" stroke="#ff5a40" stroke-width="1" opacity="{op * 0.4:.2f}"/>'
               "</g>")

svg.append(f'<rect width="{W}" height="{H}" fill="url(#vignette)"/>')
svg.append(f'<rect width="{W}" height="{H}" filter="url(#grain)"/>')
svg.append("</svg>")

with open(sys.argv[1], "w") as f:
    f.write("\n".join(svg))
