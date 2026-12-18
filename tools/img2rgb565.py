#!/usr/bin/env python3
"""
img2rgb565 -- Convert images to RGB565 (16-bit) C arrays for embedded TFT displays.

Based on https://github.com/thaisonho/img2rgb565  (MIT License)
Copyright (c) 2025 thaisonho

RGB565 layout: R (5 bits) | G (6 bits) | B (5 bits)
  r = (R >> 3); g = (G >> 2); b = (B >> 3)
  rgb565 = (r << 11) | (g << 5) | b
"""
from PIL import Image


def pil_to_rgb565(img, bg=(255, 255, 255)):
    """Convert a PIL image to a flat list of RGB565 ints (row-major, top-left origin).

    Semi-transparent pixels are alpha-composited over a background color
    (default white, matching our white pet background).
    """
    img = img.convert("RGBA")
    w, h = img.size
    px = img.load()
    out = []
    br, bg_, bb = bg
    for y in range(h):
        for x in range(w):
            r, g, b, a = px[x, y]
            if a < 255:
                f = a / 255.0
                r = int(r * f + (1.0 - f) * br)
                g = int(g * f + (1.0 - f) * bg_)
                b = int(b * f + (1.0 - f) * bb)
            out.append(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3))
    return out, w, h


def file_to_rgb565(path):
    """Open an image file and convert it to a (pixels, w, h) triple."""
    with Image.open(path) as im:
        return pil_to_rgb565(im)
