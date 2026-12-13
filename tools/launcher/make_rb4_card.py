#!/usr/bin/env python3
"""The launcher's Red Ball 4 card (card_rb4.png, 480x300) from the Flash game's main menu (the main timeline's
"MainMenu" frame): its sky, hills and windmill, the "Red Ball 4" logo whole (without its "vol.1": the card shows
every volume), the red ball and the black square, both whole and clear of the card's labels (the number and the
level count and the volume hint at the top right, the name along the bottom).
usage: make_rb4_card.py <Red Ball 4 Vol.1 swf> <rb4f _work dir (swf.xml, Render.class)> <out dir>"""
import os, subprocess, sys
from PIL import Image

swf, work, out = sys.argv[1], sys.argv[2], sys.argv[3]
JPEXS = os.environ.get('JPEXS_DIR', '/tmp/claude-0/jpexs/dist')
tmp = os.path.join(work, 'card'); os.makedirs(tmp, exist_ok=True)

def render(jobs):
    jf, of = os.path.join(tmp, 'jobs.txt'), os.path.join(tmp, 'out.txt')
    open(jf, 'w').write('\n'.join('%d 0 %s %g' % (c, os.path.join(tmp, '%d_%g.png' % (c, z)), z) for c, z in jobs) + '\n')
    subprocess.run(['java', '-cp', os.path.join(JPEXS, 'lib', '*') + ':' + os.path.join(work, 'java'), 'Render', swf, '1', jf, of],
                   check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    res = []
    for l, (c, z) in zip(open(of), jobs):
        p = l.split(); assert p[0] != 'ERR', l
        res.append((Image.open(p[0]).convert('RGBA'), int(p[1]) / 20 * z, int(p[2]) / 20 * z))
    return res

Z = 1.5  # the stage (640x480) at 960x720; the card drawn at 960x600, then halved
# MainMenu: 2 (sky) at 0,0; 9 (clouds, windmill) at (-51.8, 135.95); 18 (hills) at (-306, 586.05); 36 (the logo) at
# (68.35, 49.85); 983 (the ball); 985 (the square, a small symbol the menu scales 6 times)
sky, clouds, hills, logo, ball, square = render([(2, Z), (9, Z), (18, Z), (36, 2.0), (983, 1.5), (985, 9.0)])
stage = Image.new('RGBA', (960, 720), (0, 0, 0, 255))
for (im, ox, oy), (x, y) in zip((sky, clouds, hills), ((0, 0), (-51.8, 135.95), (-306, 586.05))):
    stage.alpha_composite(im, (round(x * Z + ox), round(y * Z + oy)))
card = stage.crop((0, 120, 960, 720)).copy()          # less of the sky: the hills higher on the card

def put(im, x, y, h=None, w=None):
    """im's box (its visible pixels) scaled to height h or width w, its top left at x, y"""
    im = im.crop(im.getbbox())
    k = h / im.height if h else w / im.width
    im = im.resize((round(im.width * k), round(im.height * k)), Image.LANCZOS)
    card.alpha_composite(im, (round(x), round(y)))
    return im.size

# the logo without "vol.1" (under the "4", right of the "L"): its pixels there cleared
lg = logo[0].copy()
W, H = lg.size
lg.paste((0, 0, 0, 0), (round(W * 0.885), round(H * 0.79), W, H))
lg = lg.crop(lg.getbbox())
k = 400 / lg.width
lg = lg.resize((400, round(lg.height * k)), Image.LANCZOS)
card.alpha_composite(lg, (140, 40))                      # top left, right of the card's number; the right side is
                                                         # the level count's and the volume hint's
put(ball[0], 70, 228, h=252)                             # left, on the grass, over the name's bar a little
sq = square[0].crop(square[0].getbbox()).rotate(12.9, resample=Image.BICUBIC, expand=True)
put(sq, 480, 262, h=218)                                 # left of the windmill
card.convert('RGB').resize((480, 300), Image.LANCZOS).save(os.path.join(out, 'card_rb4.png'), optimize=True)
print('ok')
