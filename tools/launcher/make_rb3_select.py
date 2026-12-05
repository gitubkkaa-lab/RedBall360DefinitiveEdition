#!/usr/bin/env python3
"""Red Ball 3's own level select (selectlevel_415, the main timeline's "SelectLevel" frame), for the launcher:
make_rb3_select.py <Red Ball 3 swf> <rb3 _work dir (Render.class)> <out dir>

rb3_select.png: its second frame (the one the game shows until all levels are won) drawn as the stage on a
1280x720 screen (630x420 scaled 720/420, centred), the sides its own edges mirrored; without what only a mouse
or the web used (the back arrow, the highscore loader, its close button, the total score and its submit button),
without its title (the launcher writes it, translated) and without the LevelNum buttons, which the launcher draws.
rb3_btn1..4.png: LevelNum's frames without their number (1 open, 2 pointed at, 3 pressed, 4 locked, padlock
and all); rb3_btn_cur.png: frame 1 with the GlowFilter(0xFF0000, 1, 6, 6, 3, inner) of the level to play.
Each button image is 128x128 with LevelNum's registration point at (32, 32) (on the 1280x720 screen)."""
import os, subprocess, sys
from PIL import Image, ImageChops, ImageFilter, ImageOps

swf, work, out = sys.argv[1], sys.argv[2], sys.argv[3]
Z = 720 / 420
JPEXS = os.environ.get('JPEXS_DIR', '/tmp/claude-0/jpexs/dist')
tmp = os.path.join(work, 'select'); os.makedirs(tmp, exist_ok=True)
os.makedirs(out, exist_ok=True)

def render(jobs):
    jf, of = os.path.join(tmp, 'jobs.txt'), os.path.join(tmp, 'out.txt')
    open(jf, 'w').write('\n'.join('%d %d %s %g' % (c, f, os.path.join(tmp, '%d_%d_%g.png' % (c, f, z)), z) for c, f, z in jobs) + '\n')
    subprocess.run(['java', '-cp', os.path.join(JPEXS, 'lib', '*') + ':' + os.path.join(work, 'java'), 'Render', swf, '1', jf, of],
                   check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    res = {}
    for l, (c, f, z) in zip(open(of), jobs):
        p = l.split()
        assert p[0] != 'ERR', l
        res[(c, f, z)] = (Image.open(p[0]).convert('RGBA'), int(p[1]) / 20 * z, int(p[2]) / 20 * z)
    return res

# selectlevel's frame 2: 2092 (sky, hills, ground) at 0,0; 2093 (the acorn creature) 0.9 at (142.9, 288.4);
# 2094 (the red ball) at (484.3, 272.4); itself at (-0.8, -7.8) on the stage
jobs = [(2092, 0, Z), (2093, 0, Z * 0.9), (2094, 0, Z), (2077, 0, Z * 1.12), (2077, 0, Z * 1.24), (2082, 0, Z * 0.86)]
r = render(jobs)

def put(canvas, key, x, y):
    im, ox, oy = r[key]
    canvas.alpha_composite(im, (round(x + ox), round(y + oy)))

X0 = round((1280 - 630 * Z) / 2)
stage = Image.new('RGBA', (round(630 * Z), 720), (0, 0, 0, 255))
sx, sy = -0.8 * Z, -7.8 * Z
put(stage, jobs[0], sx, sy)
bg = Image.new('RGBA', (1280, 720), (0, 0, 0, 255))   # the sides: the scenery alone, mirrored
bg.alpha_composite(ImageOps.mirror(stage.crop((0, 0, X0, 720))), (0, 0))
bg.alpha_composite(ImageOps.mirror(stage.crop((stage.width - X0, 0, stage.width, 720))), (1280 - X0, 0))
put(stage, jobs[1], sx + 142.9 * Z, sy + 288.4 * Z)
put(stage, jobs[2], sx + 484.3 * Z, sy + 272.4 * Z)
bg.alpha_composite(stage, (X0, 0))
bg.convert('RGB').save(os.path.join(out, 'rb3_select.png'), optimize=True)

O = 32  # LevelNum's origin in the button images
def button(body, mx, my, lock=False):
    c = Image.new('RGBA', (128, 128), (0, 0, 0, 0))
    put(c, body, O + mx * Z, O + my * Z)
    if lock: put(c, jobs[5], O + 12.6 * Z, O + 9.55 * Z)
    return c
b1 = button(jobs[3], -6.75, -11.5)
frames = [b1, button(jobs[4], -9.65, -15.05), b1, button(jobs[3], -6.75, -11.5, True)]
for i, b in enumerate(frames): b.save(os.path.join(out, 'rb3_btn%d.png' % (i + 1)), optimize=True)
# the inner red glow: red where the button is, fading in from its edge (blur 6, strength 3)
a = b1.getchannel('A')
inner = ImageChops.invert(a).filter(ImageFilter.GaussianBlur(6 * Z / 2.5)).point(lambda v: min(255, v * 3))
inner = ImageChops.multiply(inner, a)
glow = Image.new('RGBA', b1.size, (255, 0, 0, 0)); glow.putalpha(inner)
cur = b1.copy(); cur.alpha_composite(glow)
cur.save(os.path.join(out, 'rb3_btn_cur.png'), optimize=True)
print('button box', a.getbbox(), 'origin', O)
