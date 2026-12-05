#!/usr/bin/env python3
"""The launcher's Red Ball 2 card in each language: card_rb2.png (English, the comic's own words) with its speech
balloon emptied and the comic's text 851 written over it in Portuguese and Spanish, in the comics' font
(data/rb2/textfont, from tools/assets/make_comic_font.py). Writes card_rb2_pt.png and card_rb2_es.png.

usage: make_rb2_card.py <data dir>"""
import os, sys
from PIL import Image, ImageDraw

data = sys.argv[1]
card = Image.open(os.path.join(data, 'launcher/card_rb2.png')).convert('RGBA')
LINES = {'pt': ['Ei! Que dia', 'incrível!'], 'es': ['¡Eh! ¡Qué día', 'tan genial!']}
BOX = (232, 92, 410, 190)  # around the balloon

# the font
atlas = Image.open(os.path.join(data, 'rb2/textfont.png')).convert('RGBA')
glyphs = {}
for l in open(os.path.join(data, 'rb2/textfont.txt'), encoding='utf-8'):
    f = l.split()
    if f[0] == 'F': fsize = int(f[1])
    if f[0] == 'G':
        c, x, y, w, h, bx, by = map(int, f[1:8])
        glyphs[c] = (atlas.crop((x, y, x + w, y + h)), bx, by, float(f[8]))

# the balloon's inside: the yellow, and what it encloses (the old text)
W, H = card.size
px = card.load()
yellow = lambda p: p[0] > 200 and p[1] > 190 and p[2] < 120
mask = Image.new('L', (W, H), 0)
mp = mask.load()
for y in range(BOX[1], BOX[3]):
    for x in range(BOX[0], BOX[2]):
        if yellow(px[x, y]): mp[x, y] = 255
outside = mask.copy()
ImageDraw.floodfill(outside, (BOX[0], BOX[1]), 128)  # everything not yellow reachable from the box's corner
op = outside.load()
inside = [(x, y) for y in range(BOX[1], BOX[3]) for x in range(BOX[0], BOX[2]) if op[x, y] != 128]
cx = sum(x for x, _ in inside) / len(inside)
cy = sum(y for _, y in inside) / len(inside)
fill = max(((px[x, y], 1) for x, y in inside if yellow(px[x, y])), key=lambda t: t[0][0] + t[0][1])[0]

for lang, lines in LINES.items():
    out = card.copy()
    o = out.load()
    for x, y in inside: o[x, y] = fill
    size = 19.0
    k = size / fsize
    lh = size * 1.05
    top = cy - lh * len(lines) / 2 - 1
    for i, line in enumerate(lines):
        width = sum(glyphs[ord(ch)][3] for ch in line) * k
        pen = cx - width / 2
        for ch in line:
            g, bx, by, adv = glyphs[ord(ch)]
            if g.width > 1 and g.height > 1:
                gs = g.resize((max(1, round(g.width * k)), max(1, round(g.height * k))), Image.LANCZOS)
                ink = Image.new('RGBA', gs.size, (0, 0, 0, 255))
                ink.putalpha(gs.getchannel('A'))
                out.alpha_composite(ink, (round(pen + bx * k), round(top + i * lh + by * k)))
            pen += adv * k
    out.save(os.path.join(data, 'launcher/card_rb2_%s.png' % lang), optimize=True)
print('cards pt es')
