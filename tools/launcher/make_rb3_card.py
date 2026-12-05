#!/usr/bin/env python3
"""The launcher's Red Ball 3 card (card_rb3.png, 480x300): the game's title picture as the intro ends (animationstart
at its last frame, 1075): the scenery, the "Red Ball 3" title and the two balls of Main_384's last frame, without
its buttons nor the film around it; the title and the balls moved a little, clear of the card's labels.
usage: make_rb3_card.py <Red Ball 3 swf> <rb3 _work dir (Render.class)> <out dir>"""
import os, subprocess, sys
from PIL import Image, ImageOps

sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..', 'assets'))
import swfparse
swf, work, out = sys.argv[1], sys.argv[2], sys.argv[3]
JPEXS = os.environ.get('JPEXS_DIR', '/tmp/claude-0/jpexs/dist')
tmp = os.path.join(work, 'card'); os.makedirs(tmp, exist_ok=True)
chars, symbols, main = swfparse.load(os.path.join(work, 'swf.xml'))
Z = 2.0
comic, title = symbols['redball3_fla.animationstart_343'], symbols['redball3_fla.Main_384']

def placed(cid, frame, skip=()):
    """(char, a, b, c, d, tx, ty) of a container's frame, depth order"""
    return [(e['char'], *(e.get('m') or [1, 0, 0, 1, 0, 0])) for d, e in sorted(chars[cid]['frames'][frame]['dl'].items())
            if 'char' in e and e['char'] not in skip]

layers = []   # (char, sx, flip, x, y) in the comic's coordinates
for c, a, b, cc, d, tx, ty in placed(comic, 1074, skip={1356, 1358, 1887}):
    if c == title:
        for c2, a2, b2, c3, d2, tx2, ty2 in placed(title, 51):
            if c2 in (1849, 1850): layers.append((c2, abs(d2), a2 < 0, tx + tx2, ty + ty2))
    else: layers.append((c, abs(d), a < 0, tx, ty))
jobs = [(c, 0, Z * s) for c, s, _, _, _ in layers]
jf, of = os.path.join(tmp, 'jobs.txt'), os.path.join(tmp, 'out.txt')
open(jf, 'w').write('\n'.join('%d %d %s %g' % (c, f, os.path.join(tmp, '%d_%d.png' % (i, c)), z) for i, (c, f, z) in enumerate(jobs)) + '\n')
subprocess.run(['java', '-cp', os.path.join(JPEXS, 'lib', '*') + ':' + os.path.join(work, 'java'), 'Render', swf, '1', jf, of],
               check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
# the picture inside the film: the comic's centre is the stage's; 630x420 around it
W, H = round(630 * Z), round(420 * Z)
pic = Image.new('RGBA', (W, H), (0, 0, 0, 255))
for (c, s, flip, x, y), l in zip(layers, open(of)):
    p = l.split(); assert p[0] != 'ERR', l
    im = Image.open(p[0]).convert('RGBA'); ox, oy = int(p[1]) / 20 * Z * s, int(p[2]) / 20 * Z * s
    if flip: im = ImageOps.mirror(im); ox = -ox - im.width
    # on the launcher's card the level count sits top right and the name along the bottom: the title a little
    # lower and the balls higher than the game had them, so that neither is hidden
    if c == 1788: y += 34
    if c in (1849, 1850): y -= 70; x += 30 if c == 1850 else -30
    pic.alpha_composite(im, (round(W / 2 + x * Z + ox), round(H / 2 + y * Z + oy)))
# 480x300 (16:10): the whole width, a little of the sky cut, the balls whole
ch = round(W * 300 / 480); crop = pic.crop((0, H - ch - 8, W, H - 8))
crop.convert('RGB').resize((480, 300), Image.LANCZOS).save(os.path.join(out, 'card_rb3.png'), optimize=True)
print('ok', [l[0] for l in layers])
