#!/usr/bin/env python3
"""Converts a Flash game (SWF) into data the native engine loads.

Steps: SWF -> XML (JPEXS) -> display tree; symbols that are small enough are "baked"
(rendered by JPEXS's own renderer, filters and text included) into images, the rest
stay containers whose children are placed at run time. Images are packed into
2048x2048 atlas pages. Output: <out>/atlasN.png, <out>/scene.txt, <out>/sounds/*.wav

usage: build_assets.py <game.swf> <outdir> [--roots Class1,Class2,...]
"""
import os, sys, subprocess, pickle, argparse, glob, shutil
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import swfparse

ap = argparse.ArgumentParser()
ap.add_argument('swf'); ap.add_argument('out')
ap.add_argument('--roots', default='')
ap.add_argument('--extra', default='', help='more character ids to include')
ap.add_argument('--classes', default='PlayerBox,PlayerDiePart,Shipik,Ships10,BackGround',
                help='classes the game creates at run time (included as their size and animation decide)')
ap.add_argument('--zoom', type=float, default=2.0)
ap.add_argument('--jpexs', default=os.environ.get('JPEXS_DIR', '/tmp/claude-0/jpexs/dist'))
ap.add_argument('--maxbake', type=float, default=1000.0, help='max size in stage px of a baked symbol')
ap.add_argument('--page', type=int, default=2048)
ap.add_argument('--containers', default='', help='character ids to keep as containers (their children are named in code)')
ap.add_argument('--drop', default='', help='character ids never placed in a container (art left out on purpose)')
ap.add_argument('--stream', default='', help='sounds to keep mono at their own rate, for streaming (music)')
ap.add_argument('--zoom-min', default='',
                help='cid=zoom,... or @file (lines cid=zoom): symbols the game draws bigger than placed (scaled in code) baked at this zoom at least')
ap.add_argument('--zoom-of', default='', help='cid=zoom,...: a lower zoom for symbols seldom seen (comic pages)')
ap.add_argument('--split-text', default='',
                help='sprite ids (one frame) baked without their text fields, which are placed over them on their own '
                     '(a comic page whose balloons the engine draws translated)')
ap.add_argument('--big', default='', help='PX=Z: symbols bigger than PX stage px baked at zoom Z at most (big level art)')
ap.add_argument('--upscale', type=float, default=1.0,
                help='with --placed-scale, symbols placed bigger than 1 are baked bigger too, up to this many times --zoom')
ap.add_argument('--fit-page', action='store_true', help='bake every image small enough to fit a page')
ap.add_argument('--morph-max', type=int, default=0, help='at most N images of a morph shape (the nearest is drawn)')
ap.add_argument('--no-levels', action='store_true', help="leave out the Levels.* classes (a comic's own library)")
ap.add_argument('--no-sounds', action='store_true')
ap.add_argument('--placed-scale', action='store_true',
                help='bake each symbol at the largest scale it is placed at (a symbol drawn small is stored small)')
args = ap.parse_args()

out = os.path.abspath(args.out); os.makedirs(out, exist_ok=True)
work = os.path.join(out, '_work'); os.makedirs(work, exist_ok=True)
CP = os.path.join(args.jpexs, 'lib', '*')
FFDEC = os.path.join(args.jpexs, 'ffdec-cli.jar')
# JPEXS reads JPEG bitmaps (CMYK ones too) through the JDK's own reader, which a module must be told to open:
# without it those bitmaps fail to render and are left out of the art
JPEG_EXPORT = '--add-exports=java.desktop/com.sun.imageio.plugins.jpeg=ALL-UNNAMED'

def run(cmd):
    r = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    if r.returncode: print(r.stdout); raise SystemExit('failed: %s' % cmd)
    return r.stdout

# --- 1. parse
xml = os.path.join(work, 'swf.xml')
if not os.path.exists(xml):
    run(['java', '-jar', FFDEC, '-swf2xml', args.swf, xml])
chars, symbols, main = swfparse.load(xml)
classes = {v: k for k, v in symbols.items()}

jdir = os.path.join(work, 'java'); os.makedirs(jdir, exist_ok=True)
for j in ('Render.java', 'Rects.java'):
    shutil.copy(os.path.join(HERE, j), jdir)
if not os.path.exists(os.path.join(jdir, 'Render.class')) or \
        os.path.getmtime(os.path.join(jdir, 'Render.class')) < os.path.getmtime(os.path.join(jdir, 'Render.java')):
    run(['javac', '-cp', CP, '-d', jdir, os.path.join(jdir, 'Render.java'), os.path.join(jdir, 'Rects.java')])

def jrender(jobs):
    jf = os.path.join(work, 'jobs.txt'); of = os.path.join(work, 'jobs.out')
    open(jf, 'w').write('\n'.join(jobs) + '\n')
    run(['java', JPEG_EXPORT, '-cp', CP + ':' + jdir, 'Render', args.swf, str(args.zoom), jf, of])
    res = []
    for l in open(of):
        if l.startswith('ERR'): print(l.strip()); res.append(None); continue
        res.append(l.split())
    return res

# --- 2. bounds (with filters: display rects; plain: hit-test bounds)
rects = {}
for l in run(['java', '-cp', CP + ':' + jdir, 'Rects', args.swf]).splitlines():
    p = l.split()
    if p and p[0] == 'sprite': rects[int(p[1])] = [int(x) / 20 for x in p[2:6]]
for cid, ch in chars.items():
    if 'bounds' in ch and cid not in rects: rects[cid] = ch['bounds']
plain = {}
bjobs = ['bounds %d' % cid for cid, ch in chars.items() if ch['kind'] in ('sprite', 'shape', 'text', 'stext', 'morph', 'button')]
for r in jrender(bjobs):
    if r and r[0] == 'bounds': plain[int(r[1])] = [int(x) / 20 for x in r[2:6]]

# --- 3. decide baked vs container
animated_memo = {}
def animated(cid):
    if cid in animated_memo: return animated_memo[cid]
    ch = chars.get(cid, {})
    res = False
    if ch.get('kind') == 'sprite':
        if len(ch['frames']) > 1: res = True
        else:
            for e in ch['frames'][0]['dl'].values():
                if 'char' in e and animated(e['char']): res = True
    animated_memo[cid] = res
    return res

def size(cid):
    r = rects.get(cid)
    if not r: return 0
    return max(r[2] - r[0], r[3] - r[1])

roots = set()
for name, cid in symbols.items():
    if (name.startswith('Levels.') and not args.no_levels) or name in args.roots.split(','): roots.add(cid)
roots |= {int(r[1:]) for r in args.roots.split(',') if r[1:].isdigit() and r[0] == '#'} # #cid: a root by its id (a name with a comma)
FORCE_CONTAINER = set(roots) | {int(c) for c in args.containers.split(',') if c}

baked = {}      # cid -> [ (frame, ratio) ]
containers = set()
def visit(cid, depth=0):
    ch = chars.get(cid)
    if ch is None: return
    k = ch['kind']
    if k == 'sprite':
        nf = len(ch['frames'])
        if cid in containers or cid in baked: return
        single_with_anim = nf == 1 and animated(cid)
        # the engine draws no masks: a masked sprite (every platform: a ground texture clipped to its outline) is
        # baked whole, however big, at a lower zoom where it must fit a page
        masked = any('clip' in e for f in ch['frames'] for e in f['dl'].values())
        too_big = size(cid) > args.maxbake and not masked
        if cid in FORCE_CONTAINER or too_big or single_with_anim:
            containers.add(cid)
            for f in ch['frames']:
                for e in f['dl'].values():
                    if 'char' in e:
                        visit(e['char'], depth + 1)
                        if chars.get(e['char'], {}).get('kind') == 'morph':
                            baked.setdefault(e['char'], set()).add(e.get('ratio', 0))
        else:
            baked[cid] = set(range(nf))
    elif k in ('shape', 'text', 'stext', 'button'):
        baked.setdefault(cid, set()).add(0)
    elif k == 'morph':
        baked.setdefault(cid, set()).add(0)

SPLIT = {int(c) for c in args.split_text.split(',') if c}
split_texts = {}   # sprite -> [(depth, entry)] of its text fields
for cid in SPLIT:
    split_texts[cid] = [(d, e) for d, e in sorted(chars[cid]['frames'][0]['dl'].items())
                        if 'char' in e and chars.get(e['char'], {}).get('kind') in ('text', 'stext')]
    for d, e in split_texts[cid]: baked.setdefault(e['char'], set()).add(0)
for r in sorted(roots): visit(r)
for e in args.extra.split(','):
    if e: visit(int(e))
for name in args.classes.split(','):
    if name in symbols: visit(symbols[name])
    elif name: print('warning: no class %s' % name)
if args.morph_max:
    for cid, rs in list(baked.items()):
        if chars.get(cid, {}).get('kind') == 'morph' and len(rs) > args.morph_max:
            rs = sorted(rs)
            n = args.morph_max
            baked[cid] = {rs[round(i * (len(rs) - 1) / (n - 1))] for i in range(n)}
for cid in sorted(containers):
    if any('clip' in e for f in chars[cid]['frames'] for e in f['dl'].values()):
        print('warning: masked container %d (size %.0f): its mask is not drawn' % (cid, size(cid)))
print('containers', len(containers), 'baked', len(baked), 'images', sum(len(v) for v in baked.values()))

# the largest scale each symbol is drawn at: roots and run-time classes at 1, children by their placements
eff = {}
if args.placed_scale:
    def mscale(m):
        if not m: return 1.0
        return max((m[0] ** 2 + m[1] ** 2) ** 0.5, (m[2] ** 2 + m[3] ** 2) ** 0.5)
    stack = [(c, 1.0) for c in roots] + [(symbols[n], 1.0) for n in args.classes.split(',') if n in symbols]
    stack += [(int(e), 1.0) for e in args.extra.split(',') if e]
    while stack:
        cid, sc = stack.pop()
        if eff.get(cid, 0) >= sc - 1e-6: continue
        eff[cid] = sc
        if cid in containers:
            for f in chars[cid]['frames']:
                for e in f['dl'].values():
                    if 'char' in e: stack.append((e['char'], sc * mscale(e.get('m'))))

# --- 4. render baked images
imgdir = os.path.join(work, 'img'); os.makedirs(imgdir, exist_ok=True)
zoom_of = {int(k): float(v) for k, v in (e.split('=') for e in args.zoom_of.split(',') if e)}
zm = [l.split('#')[0].strip() for l in open(args.zoom_min[1:])] if args.zoom_min.startswith('@') else args.zoom_min.split(',')
zoom_min = {int(k): float(v) for k, v in (e.split('=') for e in zm if e)}
jobs = []; keys = []
for cid in sorted(baked):
    s = size(cid) or 1
    z = args.zoom
    if cid in eff: z = args.zoom * max(min(eff[cid], args.upscale), 0.05)
    if cid in zoom_min: z = max(z, zoom_min[cid])
    z = min(z, 8000.0 / s)  # up to 8000 px (the Xbox's textures go to 8192): those past a page get a page of their own
    if cid in zoom_of: z = min(z, zoom_of[cid])
    if args.big:
        bpx, bz = (float(v) for v in args.big.split('='))
        if s > bpx: z = min(z, bz)
    if args.fit_page: z = min(z, (args.page - 8) / s)
    for f in sorted(baked[cid]):
        fn = os.path.join(imgdir, '%d_%d.png' % (cid, f))
        jobs.append('%d %d %s %g' % (cid, f, fn, z)); keys.append((cid, f, z))
notext = ['notext %d' % c for c in sorted(SPLIT)]
res = jrender(notext + jobs)[len(notext):]
images = []   # (cid, frame, path, ox, oy, zoom, w, h)
for (cid, f, z), r in zip(keys, res):
    if r is None: continue
    images.append([cid, f, r[0], int(r[1]) / 20, int(r[2]) / 20, z, int(r[3]), int(r[4])])

# blur filters on a baked child's placement in a container (Player's shine, the background clouds): JPEXS renders
# the child alone, so the blur is applied here. Flash blurs in stage pixels, a box blurX wide; in the child's own
# units that is blurX over the scale it is drawn at (the mean over its placements).
blur_of = {}
for cid in containers:
    for fr in chars[cid]['frames']:
        for e in fr['dl'].values():
            if 'blur' in e and e.get('char') in baked:
                m = e.get('m') or [1, 0, 0, 1, 0, 0]
                sx = (m[0] ** 2 + m[1] ** 2) ** 0.5 * eff.get(cid, 1.0); sy = (m[2] ** 2 + m[3] ** 2) ** 0.5 * eff.get(cid, 1.0)
                blur_of.setdefault(e['char'], []).append((e['blur'][0] / max(sx, 1e-3), e['blur'][1] / max(sy, 1e-3)))
if blur_of:
    import numpy as np
    from PIL import ImageFilter
    for im in images:
        bl = blur_of.get(im[0])
        if not bl: continue
        z = im[5]
        bx = sum(b[0] for b in bl) / len(bl) * z; by = sum(b[1] for b in bl) / len(bl) * z
        sig = max(bx, by) / 12 ** 0.5   # a box blur's spread, as a gaussian
        pad = int(3 * sig) + 2
        pic = Image.open(im[2]).convert('RGBA')
        big = Image.new('RGBA', (pic.size[0] + 2 * pad, pic.size[1] + 2 * pad), (0, 0, 0, 0)); big.paste(pic, (pad, pad))
        a = np.asarray(big).astype(np.float32); a[..., :3] *= a[..., 3:4] / 255   # blur premultiplied
        chans = [np.asarray(Image.fromarray(np.clip(a[..., c] + 0.5, 0, 255).astype(np.uint8), 'L').filter(ImageFilter.GaussianBlur(sig))) for c in range(4)]
        a = np.stack(chans, -1).astype(np.float32); al = np.maximum(a[..., 3:4], 1e-3)
        a[..., :3] = np.where(a[..., 3:4] > 0.5, a[..., :3] * 255 / al, 0)
        Image.fromarray(np.clip(a + 0.5, 0, 255).astype(np.uint8), 'RGBA').save(im[2])
        im[3] -= pad / z; im[4] -= pad / z
        print('blurred %d_%d: %.1f px' % (im[0], im[1], sig))

# masks the engine can't draw, baked into what they mask: in a container, a mask shape that never moves over shapes
# (or morphs) that never move either (the waters: their waves morph inside a still rectangle). Each masked image is
# cut to the mask's outline, so nothing shows outside it; the mask itself is not drawn (its placement is left out).
placed_in = {}   # char -> number of placements, anywhere
for cid in containers:
    for fr in chars[cid]['frames']:
        for e in fr['dl'].values():
            if 'char' in e: placed_in.setdefault(e['char'], set()).add((cid, e.get('clip') is not None))
mask_of = {}     # masked char -> (mask char, the masked char's matrix, the mask's matrix)
for cid in containers:
    groups = {}  # mask depth -> {'mask': {(char, m)}, 'kids': {char: {m}}}
    bad = set()
    for fr in chars[cid]['frames']:
        for d, e in fr['dl'].items():
            if 'clip' not in e: continue
            g = groups.setdefault(d, {'mask': set(), 'kids': {}})
            g['mask'].add((e.get('char'), tuple(e.get('m') or [1, 0, 0, 1, 0, 0])))
            for d2, e2 in fr['dl'].items():
                if d < d2 <= e['clip'] and 'char' in e2:
                    g['kids'].setdefault(e2['char'], set()).add(tuple(e2.get('m') or [1, 0, 0, 1, 0, 0]))
    for d, g in groups.items():
        if len(g['mask']) != 1: continue
        mc, mm = next(iter(g['mask']))
        if chars.get(mc, {}).get('kind') != 'shape': continue
        for kid, ms in g['kids'].items():
            if len(ms) != 1 or chars.get(kid, {}).get('kind') not in ('shape', 'morph'): continue
            if placed_in.get(kid) != {(cid, False)}: continue   # drawn elsewhere too, unmasked
            mask_of[kid] = (mc, next(iter(ms)), mm)
if mask_of:
    import numpy as np
    need = sorted({(mc, im[5]) for im in images if im[0] in mask_of for mc in [mask_of[im[0]][0]]})
    mres = jrender(['%d 0 %s %g' % (mc, os.path.join(imgdir, 'mask%d_%g.png' % (mc, z)), z) for mc, z in need])
    mimg = {k: r for k, r in zip(need, mres) if r is not None}
    def inv(m):
        a, b, c, d, tx, ty = m; det = a * d - b * c
        return [d / det, -b / det, -c / det, a / det, (c * ty - d * tx) / det, (b * tx - a * ty) / det]
    def mul(p, q):   # p after q
        a1, b1, c1, d1, x1, y1 = p; a2, b2, c2, d2, x2, y2 = q
        return [a1 * a2 + c1 * b2, b1 * a2 + d1 * b2, a1 * c2 + c1 * d2, b1 * c2 + d1 * d2, a1 * x2 + c1 * y2 + x1, b1 * x2 + d1 * y2 + y1]
    nmask = 0
    for im in images:
        if im[0] not in mask_of: continue
        mc, kid_m, mask_m = mask_of[im[0]]
        r = mimg.get((mc, im[5]))
        if not r: continue
        z = im[5]
        pic = Image.open(im[2]).convert('RGBA')
        mpic = Image.open(r[0]).convert('RGBA')
        mox, moy = int(r[1]) / 20, int(r[2]) / 20
        # a pixel of the masked image -> its local point -> the stage -> the mask's local point -> a mask pixel
        to_local = [1 / z, 0, 0, 1 / z, im[3], im[4]]
        to_mpx = [z, 0, 0, z, -mox * z, -moy * z]
        t = mul(to_mpx, mul(inv(list(mask_m)), mul(list(kid_m), to_local)))
        ma = mpic.split()[3]
        # a mask's outline only: Flash ignores its fill's alpha (the waters' masks are 30% opaque)
        top = max(ma.getextrema()[1], 1)
        ma = ma.point(lambda v: min(255, v * 255 // top))
        cov = ma.transform(pic.size, Image.AFFINE, (t[0], t[2], t[4], t[1], t[3], t[5]), resample=Image.BILINEAR)
        a = np.asarray(pic).copy()
        a[..., 3] = (a[..., 3].astype(np.uint32) * np.asarray(cov).astype(np.uint32) // 255).astype(np.uint8)
        Image.fromarray(a, 'RGBA').save(im[2])
        nmask += 1
    print('masks baked into %d images (%d symbols)' % (nmask, len(mask_of)))

# --- 5. trim transparent borders and pack into atlas pages (shelf packer, tallest first)
P = args.page; PAD = 2
order = []
for im in images:
    pic = Image.open(im[2]).convert('RGBA')
    bb = pic.getbbox()
    if bb is None: bb = (0, 0, 1, 1)
    pic = pic.crop(bb)
    im[3] += bb[0] / im[5]; im[4] += bb[1] / im[5]
    im[6], im[7] = pic.size
    order.append((im, pic))
class Skyline:
    """Skyline bottom-left packer for one page."""
    def __init__(self, w, h): self.w, self.h, self.sky = w, h, [(0, 0, w)]   # (x, y, width)
    def fit(self, i, w, h):
        x, y = self.sky[i][0], self.sky[i][1]
        if x + w > self.w: return None
        rem, j = w, i
        while rem > 0:
            if j >= len(self.sky): return None
            y = max(y, self.sky[j][1])
            if y + h > self.h: return None
            rem -= self.sky[j][2]; j += 1
        return y
    def insert(self, w, h):
        best = None
        for i in range(len(self.sky)):
            y = self.fit(i, w, h)
            if y is not None and (best is None or y + h < best[0] + best[2] or (y + h == best[0] + best[2] and self.sky[i][0] < best[1])):
                best = (y, self.sky[i][0], h, i)
        if best is None: return None
        y, x, _, i = best
        new = [(x, y + h, w)]
        rest = []
        for (sx, sy, sw) in self.sky:
            if sx + sw <= x or sx >= x + w: rest.append((sx, sy, sw)); continue
            if sx < x: rest.append((sx, sy, x - sx))
            if sx + sw > x + w: rest.append((x + w, sy, sx + sw - x - w))
        sky = sorted(rest + new)
        merged = []
        for seg in sky:
            if merged and merged[-1][1] == seg[1] and merged[-1][0] + merged[-1][2] == seg[0]:
                merged[-1] = (merged[-1][0], seg[1], merged[-1][2] + seg[2])
            else: merged.append(seg)
        self.sky = merged
        return x, y
def extrude(page, pic, x, y):
    # each image's edge pixels copied one pixel out, into its padding: bilinear filtering at an edge then reads the
    # image's own colour, not the transparent gap (the seams between pieces laid side by side: the ground, the sky)
    w, h = pic.size
    page.paste(pic.crop((0, 0, w, 1)), (x, y - 1)); page.paste(pic.crop((0, h - 1, w, h)), (x, y + h))
    page.paste(pic.crop((0, 0, 1, h)), (x - 1, y)); page.paste(pic.crop((w - 1, 0, w, h)), (x + w, y))
    for cx, cy, px, py in ((0, 0, x - 1, y - 1), (w - 1, 0, x + w, y - 1), (0, h - 1, x - 1, y + h), (w - 1, h - 1, x + w, y + h)):
        page.putpixel((px, py), pic.getpixel((cx, cy)))
order.sort(key=lambda t: -(t[1].size[1] * 4096 + t[1].size[0]))
pages = []; packers = []
placed = {}
for im, pic in order:
    w, h = pic.size[0] + PAD, pic.size[1] + PAD
    if w > P - PAD or h > P - PAD:
        # a page of its own, as big as the image (the engine reads each page's size from its png)
        pw, ph = (pic.size[0] + 2 * PAD + 3) // 4 * 4, (pic.size[1] + 2 * PAD + 3) // 4 * 4
        packers.append(None); pages.append(Image.new('RGBA', (pw, ph), (0, 0, 0, 0)))
        pi = len(pages) - 1
        pages[pi].paste(pic, (PAD, PAD))
        extrude(pages[pi], pic, PAD, PAD)
        placed[(im[0], im[1])] = (pi, PAD, PAD, pic.size[0], pic.size[1], im[3], im[4], im[5])
        continue
    pos = None
    for pi, pk in enumerate(packers):
        if pk is None: continue
        pos = pk.insert(w, h)
        if pos: break
    if not pos:
        packers.append(Skyline(P - PAD, P - PAD)); pages.append(Image.new('RGBA', (P, P), (0, 0, 0, 0)))
        pi = len(packers) - 1; pos = packers[pi].insert(w, h)
    x, y = pos
    pages[pi].paste(pic, (x + PAD, y + PAD))
    extrude(pages[pi], pic, x + PAD, y + PAD)
    placed[(im[0], im[1])] = (pi, x + PAD, y + PAD, pic.size[0], pic.size[1], im[3], im[4], im[5])
assert len(placed) == len(order), 'not every image packed'
for f in glob.glob(os.path.join(out, 'atlas*.png')): os.remove(f)
for i, p in enumerate(pages):
    # premultiplied alpha, so bilinear filtering doesn't bleed dark fringes
    px = p.load()
    for yy in range(p.size[1]):
        for xx in range(p.size[0]):
            r, g, b, a = px[xx, yy]
            if a == 0: px[xx, yy] = (0, 0, 0, 0)
            elif a < 255: px[xx, yy] = (r * a // 255, g * a // 255, b * a // 255, a)
    p.save(os.path.join(out, 'atlas%d.png' % i), optimize=True)
print('atlas pages', len(pages))

# --- 6. scene description
L = []
L.append('PAGES %d %d' % (len(pages), P))
for (cid, f), (pg, x, y, w, h, ox, oy, z) in sorted(placed.items()):
    L.append('IMG %d %d %d %d %d %d %d %.3f %.3f %.4f' % (cid, f, pg, x, y, w, h, ox, oy, z))
def nm(n): return n.replace(' ', '_') # (a scene line is split at its spaces: an obfuscated name may have one)
def fmt_m(m): return ' '.join('%.5f' % v for v in (m or [1, 0, 0, 1, 0, 0]))
for cid in sorted(set(list(containers) + list(baked))):
    ch = chars[cid]
    b = plain.get(cid, rects.get(cid, [0, 0, 0, 0]))
    nf = len(ch['frames']) if ch['kind'] == 'sprite' else 1
    kind = 'C' if cid in containers else 'B'
    L.append('SYM %d %s %d %.2f %.2f %.2f %.2f %s' % (cid, kind, nf, b[0], b[1], b[2], b[3], nm(classes.get(cid, '-'))))
    if cid not in containers and ch['kind'] == 'sprite' and any(fr['label'] for fr in ch['frames']):
        for fi, fr in enumerate(ch['frames']):
            if fr['label']: L.append('FRAME %d %s' % (fi, fr['label']))
    if cid in containers:
        for fi, fr in enumerate(ch['frames']):
            L.append('FRAME %d %s' % (fi, fr['label'] or '-'))
            for d in sorted(fr['dl']):
                e = fr['dl'][d]
                if 'char' not in e or 'clip' in e or str(e['char']) in args.drop.split(','): continue
                cx = e.get('cx')
                cxs = '-'
                if cx:
                    mul = [cx.get(k, 256) if cx['hasMult'] else 256 for k in ('redMultTerm', 'greenMultTerm', 'blueMultTerm', 'alphaMultTerm')]
                    add = [cx.get(k, 0) if cx['hasAdd'] else 0 for k in ('redAddTerm', 'greenAddTerm', 'blueAddTerm', 'alphaAddTerm')]
                    cxs = ','.join(str(v) for v in mul + add)
                L.append('CHILD %d %d %d %s %s %s' % (d, e['char'], e.get('ratio', 0), fmt_m(e.get('m')), nm(e.get('name') or '-'), cxs))
# a split page: its image (without the texts) as a symbol of its own, under the texts
for cid in sorted(SPLIT):
    S = 100000 + cid
    L = [l.replace('IMG %d ' % cid, 'IMG %d ' % S, 1) if l.startswith('IMG %d ' % cid) else l for l in L]
    i = next(k for k, l in enumerate(L) if l.startswith('SYM %d ' % cid))
    f = L[i].split()
    f[2] = 'C'
    L[i] = ' '.join(f)
    L.insert(i, ' '.join(['SYM', str(S), 'B'] + f[3:8] + ['-']))
    j = i + 2
    while j < len(L) and L[j].startswith('FRAME'): del L[j]   # (labels of a baked symbol)
    kids = ['FRAME 0 -', 'CHILD 0 %d 0 %s - -' % (S, fmt_m(None))]
    for d, e in split_texts[cid]:
        kids.append('CHILD %d %d 0 %s %s -' % (d + 1, e['char'], fmt_m(e.get('m')), nm(e.get('name') or '-')))
    L[j:j] = kids
# the masks no image could take (their children move under them: the flowing water), drawn as boxes: a still
# shape mask's bounds, in the container's space
for cid in sorted(containers):
    seen = {}
    for fr in chars[cid]['frames']:
        for d, e in fr['dl'].items():
            if 'clip' in e: seen.setdefault((d, e['clip']), set()).add((e.get('char'), tuple(e.get('m') or [1, 0, 0, 1, 0, 0])))
    for (d, cd), ms in sorted(seen.items()):
        if len(ms) != 1: continue
        mc, m = next(iter(ms))
        if chars.get(mc, {}).get('kind') != 'shape': continue
        b = plain.get(mc, rects.get(mc))
        if not b: continue
        xs = [m[0] * x + m[2] * y + m[4] for x in (b[0], b[2]) for y in (b[1], b[3])]
        ys = [m[1] * x + m[3] * y + m[5] for x in (b[0], b[2]) for y in (b[1], b[3])]
        L.append('MASK %d %d %d %.2f %.2f %.2f %.2f' % (cid, d, cd, min(xs), min(ys), max(xs), max(ys)))
for name, cid in sorted(symbols.items()):
    L.append('CLASS %s %d' % (nm(name), cid))
open(os.path.join(out, 'scene.txt'), 'w').write('\n'.join(L) + '\n')

# --- 7. sounds -> 16-bit PCM wav (mono for effects, keeps native rate)
if args.no_sounds: raise SystemExit(0)
sdir = os.path.join(out, 'sounds'); os.makedirs(sdir, exist_ok=True)
sw = os.path.join(work, 'sounds')
if not os.path.isdir(sw):
    run(['java', '-jar', FFDEC, '-export', 'sound', sw, args.swf])
# JPEXS writes them into the folder itself (older versions into a sounds/ under it)
found = [f for d in (sw, os.path.join(sw, 'sounds')) for e in ('*.mp3', '*.wav') for f in glob.glob(os.path.join(d, e))]
if not found: raise SystemExit('no sounds exported from ' + args.swf)
for f in found:
    base = os.path.splitext(os.path.basename(f))[0]
    if '_' not in base: continue
    name = base.split('_', 1)[1]
    if name in args.stream.split(','):
        run(['ffmpeg', '-y', '-loglevel', 'error', '-i', f, '-ac', '1', '-sample_fmt', 's16', os.path.join(sdir, name + '.wav')])
        continue
    run(['ffmpeg', '-y', '-loglevel', 'error', '-i', f, '-ac', '2', '-ar', '48000', '-sample_fmt', 's16', os.path.join(sdir, name + '.wav')])
print('done')
