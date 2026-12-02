#!/usr/bin/env python3
"""Bakes a TTF into a bitmap font: <out>.png (white glyphs, premultiplied alpha) and <out>.txt metrics.
usage: make_font.py font.ttf size out [fallback.ttf]"""
import sys
from PIL import Image, ImageDraw, ImageFont
from fontTools.ttLib import TTFont
path, size, out = sys.argv[1], int(sys.argv[2]), sys.argv[3]
fb = sys.argv[4] if len(sys.argv) > 4 else None
chars = [c for c in range(32, 127)] + [c for c in range(160, 256)]
def cmap(p):
    try: return TTFont(p).getBestCmap() or {}
    except Exception: return {}
main_cmap = cmap(path)
f = ImageFont.truetype(path, size)
f2 = ImageFont.truetype(fb, size) if fb else f
asc, desc = f.getmetrics()
W = 1024; pad = 2
img = Image.new('L', (W, 1024), 0); d = ImageDraw.Draw(img)
x = y = pad; rowh = 0; lines = []
for c in chars:
    ch = chr(c)
    font = f if (c in main_cmap or not fb) else f2
    bbox = font.getbbox(ch)
    adv = font.getlength(ch)
    w = max(1, bbox[2] - bbox[0]); h = max(1, bbox[3] - bbox[1])
    if x + w + pad > W: x = pad; y += rowh + pad; rowh = 0
    d.text((x - bbox[0], y - bbox[1]), ch, font=font, fill=255)
    lines.append('G %d %d %d %d %d %d %d %.2f' % (c, x, y, w, h, bbox[0], bbox[1], adv))
    x += w + pad; rowh = max(rowh, h)
H = 1
while H < y + rowh + pad: H *= 2
img = img.crop((0, 0, W, H))
rgba = Image.merge('RGBA', (img, img, img, img))
rgba.save(out + '.png')
open(out + '.txt', 'w').write('F %d %d %d %d %d\n' % (size, asc, desc, W, H) + '\n'.join(lines) + '\n')
