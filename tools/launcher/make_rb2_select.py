#!/usr/bin/env python3
"""Red Ball 2's own level select (the main timeline's "selectLevelMenu" frame), for the launcher:
make_rb2_select.py <Red Ball 2 swf> <rb2 _work dir (Render.class)> <out dir>

rb2_select.png: the map (background, stars, pictures, the dotted path) drawn as the stage on a 1280x720
screen (550x400 scaled 1.8, centred), the sides filled with the background's own texture, mirrored.
rb2_btn1..4.png: LevelButton's frames (1 locked, 2 locked and pointed at, 3 open, 4 open and pointed at),
without its number (nor its hit area, 918, drawn with alpha 0); rb2_flag.png: the flag on the level to play; rb2_crown.png: the crown once all are won.
The small pictures are centred on their registration point (what the game places)."""
import math, os, subprocess, sys
from PIL import Image, ImageFilter, ImageOps

swf, work, out = sys.argv[1], sys.argv[2], sys.argv[3]
Z = 1.8  # the stage on the screen (ui::kStageScale)
JPEXS = os.environ.get('JPEXS_DIR', '/tmp/claude-0/jpexs/dist')
tmp = os.path.join(work, 'select'); os.makedirs(tmp, exist_ok=True)
os.makedirs(out, exist_ok=True)

def render(jobs):
    jf, of = os.path.join(tmp, 'jobs.txt'), os.path.join(tmp, 'out.txt')
    open(jf, 'w').write('\n'.join('%d %d %s %g' % (c, f, os.path.join(tmp, '%d_%d.png' % (c, f)), z) for c, f, z in jobs) + '\n')
    subprocess.run(['java', '-cp', os.path.join(JPEXS, 'lib', '*') + ':' + os.path.join(work, 'java'), 'Render', swf, str(Z), jf, of],
                   check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    res = {}
    for l, (c, f, z) in zip(open(of), jobs):
        p = l.split()
        assert p[0] != 'ERR', l
        res[c] = (Image.open(p[0]).convert('RGBA'), int(p[1]) / 20 * z, int(p[2]) / 20 * z)   # image, its top left in px
    return res

r = render([(1, 0, Z), (896, 0, Z), (899, 0, Z), (914, 0, Z), (917, 0, Z), (919, 0, Z), (921, 0, Z), (922, 0, Z),
            (923, 0, Z), (231, 9, Z), (713, 0, Z * 0.0322836)])

def put(canvas, c, x, y, sx=1.0, sy=1.0, alpha=1.0):
    im, ox, oy = r[c]
    if alpha != 1: im = im.copy(); im.putalpha(im.getchannel('A').point(lambda v: round(v * alpha)))
    if sx != 1 or sy != 1: im = im.resize((round(im.width * sx), round(im.height * sy)), Image.LANCZOS); ox *= sx; oy *= sy
    canvas.alpha_composite(im, (round(x + ox), round(y + oy)))

# the map: the main timeline's depths 1 (a fill, scaled to the stage), 2 (914: texture, stars, pictures), 113 (917: the path)
X0 = round((1280 - 550 * Z) / 2)
stage = Image.new('RGBA', (round(550 * Z), 720), (0, 0, 0, 255))
put(stage, 1, 0, 0, 6.179779, 2.3528748)
put(stage, 896, 0, 0)   # 914's own background (a fill and its texture, 899) alone: the sides, mirrored
put(stage, 899, 0.45 * Z, 0.45 * Z, alpha=31 / 256)   # placed at alpha 31/256
bg = Image.new('RGBA', (1280, 720), (0, 0, 0, 255))
bg.alpha_composite(ImageOps.mirror(stage.crop((0, 0, X0, 720))), (0, 0))
bg.alpha_composite(ImageOps.mirror(stage.crop((stage.width - X0, 0, stage.width, 720))), (1280 - X0, 0))
put(stage, 914, 0, 0)
put(stage, 917, 268.2 * Z, 215.75 * Z)
bg.alpha_composite(stage, (X0, 0))
bg.convert('RGB').save(os.path.join(out, 'rb2_select.png'), optimize=True)

def centred(parts, size):
    c = Image.new('RGBA', (size, size), (0, 0, 0, 0))
    for p in parts: put(c, p, size / 2, size / 2)
    return c

# LevelButton.Init gives each button a DropShadowFilter(0.5, 45, 0x333333, 1, 1, 1): a thin dark edge all round
for i, shape in enumerate((919, 921, 922, 923)):
    b = centred((shape,), 72)
    edge = b.getchannel('A').filter(ImageFilter.MaxFilter(3)).filter(ImageFilter.GaussianBlur(0.6))
    shadow = Image.new('RGBA', b.size, (0x33, 0x33, 0x33, 0)); shadow.putalpha(edge)
    shadow = shadow.transform(b.size, Image.AFFINE, (1, 0, -0.6, 0, 1, -0.6), Image.BILINEAR)
    shadow.alpha_composite(b)
    shadow.save(os.path.join(out, 'rb2_btn%d.png' % (i + 1)), optimize=True)
centred((231,), 96).save(os.path.join(out, 'rb2_flag.png'), optimize=True)
# the crown: turned as it is placed (a = 0.0313, b = -0.0078: 14 degrees anticlockwise)
crown = centred((713,), 96).rotate(math.degrees(math.atan2(0.007843018, 0.031311035)), Image.BICUBIC)
crown.save(os.path.join(out, 'rb2_crown.png'), optimize=True)
print('ok')
