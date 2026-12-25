#!/usr/bin/env python3
"""Draws the page background into assets/."""
import os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "..", "tools"))
import skin_art as A
OUT = os.path.join(HERE, "assets"); os.makedirs(OUT, exist_ok=True)
c = A.Canvas(A.PAGE_W, A.PAGE_H)
c.gradient("ff241409", "ff0d0907"); c.glow(640, 700, 520, "ff6b3a14", .45)
for row in (0, 1, 2):
    c.panel(A.row_rect(row), radius=14, fill="66140a04", outline="30ffb060")
c.text("PORTER", 1255, 575, 46, "ffd9a05b", "Bold", anchor="rm")
c.text("bass cabinet", 1255, 612, 24, "ffbfa98c", anchor="rm")
c.save(os.path.join(OUT, "p0.png"))
