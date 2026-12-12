#!/usr/bin/env python3
"""The launcher's Red Ball 4 card (data/launcher/card_rb4.png), from the game's menu art: its logo, the ball and a
box over a sky and Volume 1's ground.

usage: make_card.py <apk dir> <Il2CppDumper output> <data dir>
"""
import os, sys
from PIL import Image, ImageDraw

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from rb4data import Data

W, H = 568, 420


def part(img, box):
    im = img.crop(box)
    bb = im.getchannel('A').getbbox()
    return im.crop(bb) if bb else im


def fit(im, w=None, h=None):
    k = min(w / im.width if w else 1e9, h / im.height if h else 1e9)
    return im.resize((max(1, int(im.width * k)), max(1, int(im.height * k))), Image.LANCZOS)


def main():
    apk, dump, data = sys.argv[1:4]
    D = Data(apk, dump)
    menu = None
    land = None
    for pid, o in D.files['sharedassets0.assets'].objects.items():
        if o.type.name == 'Texture2D' and o.read().m_Name == 'Menu':
            menu = o.read().image.convert('RGBA')
    for pid, o in D.files['sharedassets1.assets'].objects.items():
        if o.type.name == 'Sprite' and o.read().m_Name == 'land1a':
            land = o.read().image.convert('RGBA')
    card = Image.new('RGBA', (W, H))
    d = ImageDraw.Draw(card)
    for y in range(H):
        t = y / H
        d.line([(0, y), (W, y)], fill=(int(120 + 90 * t), int(196 + 40 * t), int(240 + 10 * t), 255))
    if land:
        g = fit(land, w=W * 1.15)
        card.alpha_composite(g, (-30, H - g.height + 70))
    logo = fit(part(menu, (0, 0, 1700, 380)), w=W - 60)
    ball = fit(part(menu, (0, 360, 920, 1225)), h=190)
    box = fit(part(menu, (0, 1245, 800, 1940)), h=150)
    card.alpha_composite(box, (W - box.width - 50, 150))
    card.alpha_composite(ball, (60, 120))
    card.alpha_composite(logo, ((W - logo.width) // 2, 20))
    out = os.path.join(data, 'launcher', 'card_rb4.png')
    card.convert('RGB').save(out, optimize=True)
    print(out)


main()
