#!/usr/bin/env python3
"""The opening screen's ball (splash_ball.png): Red Ball 3's red ball of its title (Main_384's last frame, 1850),
drawn big. usage: make_splash.py <Red Ball 3 swf> <rb3 _work dir (Render.class)> <out dir>"""
import os, subprocess, sys
from PIL import Image

swf, work, out = sys.argv[1], sys.argv[2], sys.argv[3]
JPEXS = os.environ.get('JPEXS_DIR', '/tmp/claude-0/jpexs/dist')
tmp = os.path.join(work, 'splash'); os.makedirs(tmp, exist_ok=True)
jf, of = os.path.join(tmp, 'jobs.txt'), os.path.join(tmp, 'out.txt')
open(jf, 'w').write('1850 0 %s 4\n' % os.path.join(tmp, 'ball.png'))
subprocess.run(['java', '-cp', os.path.join(JPEXS, 'lib', '*') + ':' + os.path.join(work, 'java'), 'Render', swf, '1', jf, of],
               check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
p = open(of).read().split(); assert p[0] != 'ERR', p
im = Image.open(p[0]).convert('RGBA')
im = im.crop(im.getbbox())
s = 256 / max(im.size)
im.resize((round(im.width * s), round(im.height * s)), Image.LANCZOS).save(os.path.join(out, 'splash_ball.png'), optimize=True)
print('ok', im.size)
