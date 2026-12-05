#!/usr/bin/env python3
"""Bakes a comic font (GROBOLD, as the SWF embeds it) into a bitmap font like make_font.py, composing the accented
letters the embedded subset lacks (á, ç, ã, ¡, ¿...) from its own glyphs: the base letter with the font's `, ^, ~,
. or , as the mark (an acute is the grave mirrored), ¡ and ¿ as ! and ? upside down.
usage: make_comic_font.py font.ttf size out"""
import sys, unicodedata
from PIL import Image, ImageDraw, ImageFont, ImageOps
from fontTools.ttLib import TTFont

path, size, out = sys.argv[1], int(sys.argv[2]), sys.argv[3]
cmap = TTFont(path).getBestCmap()
f = ImageFont.truetype(path, size)
fm = ImageFont.truetype(path, int(size * 0.8))
asc, desc = f.getmetrics()
chars = list(range(32, 127)) + list(range(160, 256))
MARK = {'̀': '`', '́': '`', '̂': '^', '̃': '~', '̈': '..', '̧': ','}


def glyph(ch, font=f):
    """the glyph alone, cropped, and its left bearing, top and advance"""
    bb = font.getbbox(ch)
    w, h = max(1, bb[2] - bb[0]), max(1, bb[3] - bb[1])
    im = Image.new('L', (w, h), 0)
    ImageDraw.Draw(im).text((-bb[0], -bb[1]), ch, font=font, fill=255)
    return im, bb[0], bb[1], font.getlength(ch)


def mark_image(mark):
    """the marks are drawn: the subset embedded keeps outlines only for the characters the game shows (its ` ^ ~
    are empty)"""
    S = size
    t = max(2, int(S * 0.12))  # stroke, about GROBOLD's
    if mark in ('\u0301', '\u0300'):
        w, h = int(S * 0.30), int(S * 0.24)
        im = Image.new('L', (w, h), 0)
        ImageDraw.Draw(im).polygon([(0, h), (t * 1.3, h), (w, 0), (w - t * 1.3, 0)], fill=255)
        return ImageOps.mirror(im) if mark == '\u0300' else im
    if mark == '\u0302':
        w, h = int(S * 0.42), int(S * 0.22)
        im = Image.new('L', (w, h), 0)
        ImageDraw.Draw(im).line([(t / 2, h - t / 2), (w / 2, t / 2), (w - t / 2, h - t / 2)], fill=255, width=t, joint='curve')
        return im
    if mark == '\u0303':
        import math
        w, h = int(S * 0.46), int(S * 0.20)
        im = Image.new('L', (w, h), 0)
        pts = [(t / 2 + (w - t) * i / 20, h / 2 - (h / 2 - t / 2) * math.sin(math.pi * 2 * i / 20)) for i in range(21)]
        ImageDraw.Draw(im).line(pts, fill=255, width=t, joint='curve')
        return im
    if mark == '\u0308':
        r = int(S * 0.075) + 1
        im = Image.new('L', (r * 6, r * 2), 0)
        d = ImageDraw.Draw(im)
        d.ellipse((0, 0, r * 2 - 1, r * 2 - 1), fill=255); d.ellipse((r * 4, 0, r * 6 - 1, r * 2 - 1), fill=255)
        return im
    # the cedilla: a hook under the letter
    w, h = int(S * 0.22), int(S * 0.24)
    im = Image.new('L', (w, h), 0)
    d = ImageDraw.Draw(im)
    d.line([(w * 0.45, 0), (w * 0.45, h * 0.35)], fill=255, width=t)
    d.arc((0, h * 0.2, w - 1, h - 1), -90, 160, fill=255, width=t)
    return im


def compose(c):
    ch = chr(c)
    if c in (0xA1, 0xBF):  # ¡ ¿: ! ? turned over, on the line like the others
        im, bx, by, adv = glyph('!' if c == 0xA1 else '?')
        im = im.rotate(180)
        top = f.getbbox('x')[1] - (im.height - (f.getbbox('x')[3] - f.getbbox('x')[1]))
        return im, bx, f.getbbox('x')[3] - im.height + (im.height // 4), adv
    d = unicodedata.decomposition(ch).split()
    if len(d) != 2 or d[1] not in ['%04X' % ord(k) for k in MARK]:
        return None
    base, mark = chr(int(d[0], 16)), chr(int(d[1], 16))
    if ord(base) not in cmap:
        return None
    im, bx, by, adv = glyph(base)
    if base == 'i' and mark != '\u0327':  # the mark takes the dot's place (a dotless i)
        cut = f.getbbox('x')[1] - by
        im = im.crop((0, cut, im.width, im.height)); by += cut
    m = mark_image(mark)
    gap = max(1, size // 16)
    if mark == '̧':  # the cedilla hangs under the letter
        W, H = max(im.width, m.width), im.height + m.height // 2
        g = Image.new('L', (W, H), 0)
        g.paste(im, ((W - im.width) // 2, 0))
        g.paste(m, ((W - m.width) // 2, im.height - m.height // 2), m)
        return g, bx - (W - im.width) // 2, by, adv
    # capitals: the mark squeezes the letter a little rather than rising past the line above
    if base.isupper():
        sq = 0.82
        im = im.resize((im.width, max(1, int(im.height * sq))), Image.LANCZOS)
        by += int(im.height / sq - im.height)
    W, H = max(im.width, m.width), im.height + m.height + gap
    g = Image.new('L', (W, H), 0)
    g.paste(m, ((W - m.width) // 2 + (1 if mark == '́' else 0), 0))
    g.paste(im, ((W - im.width) // 2, m.height + gap))
    return g, bx - (W - im.width) // 2, by - m.height - gap, adv


W, pad = 1024, 2
img = Image.new('L', (W, 1024), 0)
x = y = pad
rowh = 0
lines = []
for c in chars:
    ch = chr(c)
    if c in cmap or c == 32:
        g, bx, by, adv = glyph(ch)
    else:
        r = compose(c)
        if r is None:
            continue
        g, bx, by, adv = r
    if x + g.width + pad > W:
        x = pad; y += rowh + pad; rowh = 0
    img.paste(g, (x, y))
    lines.append('G %d %d %d %d %d %d %d %.2f' % (c, x, y, g.width, g.height, bx, by, adv))
    x += g.width + pad
    rowh = max(rowh, g.height)
H = 1
while H < y + rowh + pad:
    H *= 2
img = img.crop((0, 0, W, H))
Image.merge('RGBA', (img, img, img, img)).save(out + '.png')
open(out + '.txt', 'w').write('F %d %d %d %d %d\n' % (size, asc, desc, W, H) + '\n'.join(lines) + '\n')
print(len(lines), 'glyphs')
