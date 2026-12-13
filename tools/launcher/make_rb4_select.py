#!/usr/bin/env python3
"""Red Ball 4 Volume 1's own level select (the Flash game's main timeline, frame "SelectLevel"), for the launcher:
make_rb4_select.py <Red Ball 4 Vol.1 swf> <rb4f _work dir (swf.xml, Render.class)> <out dir>

rb4_select.png: the frame's scenery drawn as the stage (640x480) on a 1280x720 screen (1.5 times, centred), the sides its
edges mirrored, blurred and darker, and its orange ribbon without its "SELECT LEVEL" (the launcher writes it, translated); without
what only a mouse or the web used (back, scores, achievements, the highscore loader, the sound button) and without
the level buttons, which the launcher draws.
rb4_btn1..3.png: the level button (rb4_level_btn_1_352) without its number: 1 red (open), 2 green (the one pointed
at: its rollover), 3 grey (locked). rb4_medal1..3.png: the cup a level won shows (§_-9l§: gold, silver, bronze),
where the game put it on the button (43, 5.4). Each is 160x150 with the button's registration point at (80, 75)."""
import os, subprocess, sys
from PIL import Image, ImageFilter, ImageOps

swf, work, out = sys.argv[1], sys.argv[2], sys.argv[3]
Z = 1.5
JPEXS = os.environ.get('JPEXS_DIR', '/tmp/claude-0/jpexs/dist')
tmp = os.path.join(work, 'select'); os.makedirs(tmp, exist_ok=True)
os.makedirs(out, exist_ok=True)

def render(jobs):
    jf, of = os.path.join(tmp, 'jobs.txt'), os.path.join(tmp, 'out.txt')
    open(jf, 'w').write('\n'.join('%d %d %s %g' % (c, f, os.path.join(tmp, '%d_%d.png' % (c, f)), Z) for c, f in jobs) + '\n')
    subprocess.run(['java', '-cp', os.path.join(JPEXS, 'lib', '*') + ':' + os.path.join(work, 'java'), 'Render', swf, '1', jf, of],
                   check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    res = {}
    for l, k in zip(open(of), jobs):
        p = l.split(); assert p[0] != 'ERR', l
        res[k] = (Image.open(p[0]).convert('RGBA'), int(p[1]) / 20 * Z, int(p[2]) / 20 * Z)
    return res

# the frame: 1271 (the sky) at 0,0 (over 2, black); 9 (clouds, windmill) and 18 (hills), both mirrored;
# 1284 (the ribbon)
jobs = [(1271, 0), (9, 0), (18, 0), (1284, 0), (1280, 0), (1278, 19), (847, 0), (847, 1), (847, 2)]
r = render(jobs)

def put(canvas, key, x, y, flip=False):
    im, ox, oy = r[key]
    if flip: im = ImageOps.mirror(im); ox = -ox - im.width
    canvas.alpha_composite(im, (round(x + ox), round(y + oy)))

X0 = 160
stage = Image.new('RGBA', (960, 720), (0, 0, 0, 255))
put(stage, (1271, 0), 0, 0)
put(stage, (9, 0), 664.2 * Z, 79.95 * Z, True)
put(stage, (18, 0), 829.95 * Z, 617.05 * Z, True)
put(stage, (1284, 0), 0, 0)
# the sides: the stage's edges mirrored, blurred and darker (a backdrop, not more of the scene)
bg = Image.new('RGBA', (1280, 720), (0, 0, 0, 255))
bg.alpha_composite(ImageOps.mirror(stage.crop((0, 0, X0, 720))), (0, 0))
bg.alpha_composite(ImageOps.mirror(stage.crop((960 - X0, 0, 960, 720))), (1280 - X0, 0))
bg = bg.filter(ImageFilter.GaussianBlur(10))
bg = Image.blend(bg, Image.new('RGBA', bg.size, (0, 0, 0, 255)), 0.35)
bg.alpha_composite(stage, (X0, 0))
bg.convert('RGB').save(os.path.join(out, 'rb4_select.png'), optimize=True)

O = (80, 75)
def button(key, x=0.0, y=0.0):
    c = Image.new('RGBA', (160, 150), (0, 0, 0, 0))
    put(c, key, O[0] + x * Z, O[1] + y * Z)
    return c
red, green = button((1280, 0)), button((1278, 19))
grey = red.copy()
a = grey.getchannel('A')
grey = ImageOps.colorize(ImageOps.grayscale(grey.convert('RGB')), (60, 60, 60), (235, 235, 235)).convert('RGBA')
grey.putalpha(a)
for i, b in enumerate((red, green, grey)): b.save(os.path.join(out, 'rb4_btn%d.png' % (i + 1)), optimize=True)
for i in range(3): button((847, i), 43, 5.4).save(os.path.join(out, 'rb4_medal%d.png' % (i + 1)), optimize=True)
print('button box', red.getbbox(), 'origin', O)
