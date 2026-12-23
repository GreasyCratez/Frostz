#!/usr/bin/env python3
"""Frostz skin: only the page's SPEC; the Lab set's shared kit (tools/lab_*.py) paints, bakes and writes everything.

    XY pad:                  |  Position     Detune       Fade         Wander
    Position across,         |  Width        Rand Pitch   Reverse      Glide
    Width up and down        |  Loops        Rand Dur     Scatter      Mix
                             |  Pitch        Stereo       Freeze       Level

Usage:  make_skin.py <build/params.json> <out skins dir> [--preview <dir>]
"""
import math
import random

from PIL import ImageDraw

import lab_skin


def pad_art(im, colours):
    """The memory as a waveform (across = where), with loop brackets that grow longer upwards (up = how long)."""
    d = ImageDraw.Draw(im, "RGBA")
    rng = random.Random(11)
    w, h = im.size
    x0, x1 = 96, w - 36
    mid = h * 0.50
    for x in range(x0, x1 - 8, 17):
        t = (x - x0) / (x1 - x0)
        env = 0.25 + 0.75 * abs(math.sin(t * 9.0 + 0.3) * math.sin(t * 3.1 + 0.7))
        a = 20 + 150 * env * rng.uniform(0.6, 1.0)
        d.rounded_rectangle([x, mid - a, x + 10, mid + a], 5, fill=colours[0] + (150,))
    for y, length, col in ((90, 500, 1), (165, 370, 1), (240, 250, 1), (h - 250, 170, 2), (h - 185, 100, 2), (h - 120, 46, 2)):
        a = (x0 + x1 - length) / 2
        d.rounded_rectangle([a, y - 5, a + length, y + 5], 5, fill=colours[col] + (190,))
        for x in (a, a + length):
            d.rounded_rectangle([x - 5, y - 20, x + 5, y + 20], 5, fill=colours[col] + (190,))


def icon(d, colours):
    """a snowflake"""
    a, b, c = colours
    for k in range(6):
        q = math.radians(60 * k - 90)
        ux, uy = math.cos(q), math.sin(q)
        tip = (240 + 158 * ux, 210 + 158 * uy)
        d.line([(240, 210), tip], fill=a, width=28)
        for s in (-1, 1):
            w = q + s * math.radians(48)
            root = (240 + 88 * ux, 210 + 88 * uy)
            d.line([root, (root[0] + 62 * math.cos(w), root[1] + 62 * math.sin(w))], fill=b, width=22)
        d.ellipse([tip[0] - 16, tip[1] - 16, tip[0] + 16, tip[1] + 16], fill=a)
    d.ellipse([240 - 34, 210 - 34, 240 + 34, 210 + 34], fill=c)


SPEC = {
    "name": "Frostz",
    "type": "Grain",
    "colours": [(150, 206, 226), (172, 146, 226), (236, 140, 172)],
    "tagline": "freeze loops",
    "columns": [["Position", "Width", "Loops", "Pitch"],
                ["Detune", "Rand Pitch", "Rand Dur", "Stereo"],
                ["Fade", "Reverse", "Scatter", "Freeze"]],
    "bipolar": set(),   # Pitch runs -48 .. +24: not centred
    "tabs": ["Loops", "Spread", "Grain"],
    "pad_title": "Position / Width",
    "pad": {"x": "Position", "y": "Width", "x_label": "Position", "y_label": "Width"},
    "pad_art": pad_art,
    "icon": icon,
}

if __name__ == "__main__":
    lab_skin.run(SPEC)
