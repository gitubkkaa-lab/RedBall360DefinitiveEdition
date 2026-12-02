#!/usr/bin/env python3
"""Launcher art from Red Ball 1's baked atlas: make_launcher_art.py <rb1 data dir> <out dir>.
card_rb1.png: the title-screen scene (symbol 685); card_locked.png: the same, grey and dark,
for games that aren't ported yet; sky.png: the game's sky (symbol 723)."""
import os, sys
from PIL import Image, ImageEnhance, ImageFilter, ImageOps

src, out = sys.argv[1], sys.argv[2]
os.makedirs(out, exist_ok=True)
imgs = {}
for l in open(os.path.join(src, 'scene.txt')):
    p = l.split()
    if p[0] == 'IMG' and p[2] == '0':
        imgs[int(p[1])] = [int(v) for v in p[3:8]]

def crop(cid):
    page, x, y, w, h = imgs[cid]
    im = Image.open(os.path.join(src, 'atlas%d.png' % page)).convert('RGBA').crop((x, y, x + w, y + h))
    # the atlas is premultiplied: undo it
    px = im.load()
    for j in range(h):
        for i in range(w):
            r, g, b, a = px[i, j]
            if 0 < a < 255:
                px[i, j] = (min(255, r * 255 // a), min(255, g * 255 // a), min(255, b * 255 // a), a)
    return im

def flat(im, colour=(70, 140, 225, 255)):
    bg = Image.new('RGBA', im.size, colour)
    bg.alpha_composite(im)
    return bg.convert('RGB')

scene = flat(crop(685))
# the ball on its hill, ground across the bottom
card = scene.crop((120, 330, 1400, 1130)).resize((480, 300), Image.LANCZOS)
card.save(os.path.join(out, 'card_rb1.png'))
grey = ImageOps.grayscale(card).filter(ImageFilter.GaussianBlur(2))
grey = ImageEnhance.Brightness(grey.convert('RGB')).enhance(0.45)
grey.save(os.path.join(out, 'card_locked.png'))
flat(crop(723)).resize((640, 360), Image.LANCZOS).save(os.path.join(out, 'sky.png'))
