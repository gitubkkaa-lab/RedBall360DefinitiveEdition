#!/usr/bin/env python3
"""Red Ball 4 Volume 2's own level select (the Flash game's main timeline, frame "SelectLevel"), for the launcher:
make_rb4_select2.py <Red Ball 4 Vol.2 swf> <rb4f2 _work dir (swf.xml, Render.class)> <out dir>

As make_rb4_select.py does for Volume 1 (the same layout: the buttons where Volume 1 put them), with Volume 2's art:
rb4v2_select.png: the frame's scenery (98, the trees, as the frame scales and tints it; 1332, the orange ribbon without
its "SELECT LEVEL", which the launcher writes translated) as the stage (640x480) on a 1280x720 screen (1.5 times,
centred), the sides its edges mirrored, blurred and darker.
rb4v2_btn1..3.png: the level button without its number: 1 red (1328, open), 2 green (rb4_level_btn_1_302, the one
pointed at: its rollover), 3 grey (1330, locked). rb4v2_medal1..3.png: the cup a level won shows (Medal: gold, silver,
bronze) where the game put it on the button (43, 5.4). Each is 160x150 with the button's registration point at (80, 75)."""
import os, subprocess, sys
from PIL import Image, ImageFilter, ImageOps

swf, work, out = sys.argv[1], sys.argv[2], sys.argv[3]
Z = 1.5
JPEXS = os.environ.get('JPEXS_DIR', '/tmp/claude-0/jpexs/dist')
tmp = os.path.join(work, 'select'); os.makedirs(tmp, exist_ok=True)
os.makedirs(out, exist_ok=True)

def render(jobs):
    jf, of = os.path.join(tmp, 'jobs.txt'), os.path.join(tmp, 'out.txt')
    open(jf, 'w').write('\n'.join('%d %d %s %g' % (c, f, os.path.join(tmp, '%d_%d_%g.png' % (c, f, z)), z) for c, f, z in jobs) + '\n')
    subprocess.run(['java', '-cp', os.path.join(JPEXS, 'lib', '*') + ':' + os.path.join(work, 'java'), 'Render', swf, '1', jf, of],
                   check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    res = {}
    for l, k in zip(open(of), jobs):
        p = l.split(); assert p[0] != 'ERR', l
        res[k[:2]] = (Image.open(p[0]).convert('RGBA'), int(p[1]) / 20 * k[2], int(p[2]) / 20 * k[2])
    return res

K = 1.2091064 # the trees' scale in the frame
jobs = [(98, 0, Z * K), (1332, 0, Z), (1328, 0, Z), (1326, 19, Z), (1330, 0, Z), (899, 0, Z), (899, 1, Z), (899, 2, Z)]
r = render(jobs)

def put(canvas, key, x, y):
    im, ox, oy = r[key]
    canvas.alpha_composite(im, (round(x + ox), round(y + oy)))

X0 = 160
stage = Image.new('RGBA', (960, 720), (0, 0, 0, 255))
put(stage, (98, 0), -151.45 * Z, 583.65 * Z)
# its tint: 230/256 of each colour, and 26, 26, 15 added
px = stage.load()
for y in range(stage.height):
    for x in range(stage.width):
        R, G, B, A = px[x, y]
        px[x, y] = (min(255, R * 230 // 256 + 26), min(255, G * 230 // 256 + 26), min(255, B * 230 // 256 + 15), A)
put(stage, (1332, 0), 0, 0)
bg = Image.new('RGBA', (1280, 720), (0, 0, 0, 255))
bg.alpha_composite(ImageOps.mirror(stage.crop((0, 0, X0, 720))), (0, 0))
bg.alpha_composite(ImageOps.mirror(stage.crop((960 - X0, 0, 960, 720))), (1280 - X0, 0))
bg = bg.filter(ImageFilter.GaussianBlur(10))
bg = Image.blend(bg, Image.new('RGBA', bg.size, (0, 0, 0, 255)), 0.35)
bg.alpha_composite(stage, (X0, 0))
bg.convert('RGB').save(os.path.join(out, 'rb4v2_select.png'), optimize=True)

O = (80, 75)
def button(key, x=0.0, y=0.0):
    c = Image.new('RGBA', (160, 150), (0, 0, 0, 0))
    put(c, key, O[0] + x * Z, O[1] + y * Z)
    return c
for i, k in enumerate(((1328, 0), (1326, 19), (1330, 0))): button(k).save(os.path.join(out, 'rb4v2_btn%d.png' % (i + 1)), optimize=True)
for i in range(3): button((899, i), 43, 5.4).save(os.path.join(out, 'rb4v2_medal%d.png' % (i + 1)), optimize=True)
