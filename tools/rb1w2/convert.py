#!/usr/bin/env python3
"""Red Ball 1's World 2 (the Unity edition's 16 "World2" levels), converted for the engine.

Input: what extract.py took out of the Android build (source/rb1w2: scenes/*.json, colls/*.png, colls.json,
anims.json). Output, in data/rb1w2:
  atlasN.png, scene.txt  the sprites as the engine's Library symbols (each tk2d sprite one symbol; the checkpoint,
                         the flag and the saw's animations symbols of several frames)
  levelN.txt             each level's objects: their sprites, bodies, shapes, joints and scripts (see below)

Units: a Unity unit is S stage pixels. World 2 plays with World 1's ball and physics (Box2D 2.0 at 30 px a metre,
gravity 10), whose jump and air control are a little weaker for the ball's size than the Unity edition's: the
levels are drawn at WORLD (0.88) of the ball's scale (the Unity ball, radius 0.208, would be 10.5 px), so the
port's ball jumps as high and flies as far, measured in the levels, as the original one. y points down.

What World 1 already has is World 1's: a sprite whose picture is one of World 1's symbols (the ball, its burst
pieces, the checkpoints and flags, the spikes, and the shapes the Unity edition took from World 1's levels) is drawn
with World 1's image from data/rb1, fitted over the Unity one; what is new to World 2 keeps the Unity texture.

usage: convert.py <source/rb1w2> <data/rb1w2> [<data/rb1>]
"""
import json, math, os, sys
from PIL import Image

SRC, OUT = sys.argv[1], sys.argv[2]
W1 = sys.argv[3] if len(sys.argv) > 3 else os.path.join(os.path.dirname(os.path.abspath(OUT)), 'rb1')
WORLD = float(os.environ.get('RB1W2_WORLD', '0.88'))
S = 10.5 / 0.208 * WORLD  # stage px per Unity unit (src/rb1/w2_level.h: the same)
R = 100.0                 # image px per Unity unit (tk2d's texel size, 0.01)
ZOOM = R / S              # image px per stage px
PAGE = 2048
LEVELS = 16
os.makedirs(OUT, exist_ok=True)

colls = json.load(open(os.path.join(SRC, 'colls.json')))
anims = json.load(open(os.path.join(SRC, 'anims.json')))


# ---------------------------------------------------------------- scenes
def load_scene(path):
    gos = json.load(open(path))
    tr = {}
    for gid, g in gos.items():
        g['gid'] = gid
        t = g['comps'][0]
        g['tid'] = t['id']
        tr[t['id']] = g
    for g in gos.values():
        f = g['comps'][0]['m_Father']
        g['parent'] = tr.get(f['id']) if f else None
        g['children'] = []
    for g in gos.values():
        if g['parent']: g['parent']['children'].append(g)
    return gos


def local(g):
    t = g['comps'][0]
    q, s, p = t['m_LocalRotation'], t['m_LocalScale'], t['m_LocalPosition']
    a = 2 * math.atan2(q['z'], q['w'])
    c, si = math.cos(a), math.sin(a)
    return [c * s['x'], si * s['x'], -si * s['y'], c * s['y'], p['x'], p['y']], p['z']


def mul(A, B):
    a, b, c, d, tx, ty = A
    e, f, g, h, ux, uy = B
    return [a * e + c * f, b * e + d * f, a * g + c * h, b * g + d * h, a * ux + c * uy + tx, b * ux + d * uy + ty]


def inv(M):
    a, b, c, d, tx, ty = M
    det = a * d - b * c
    ia, ib, ic, id_ = d / det, -b / det, -c / det, a / det
    return [ia, ib, ic, id_, -(ia * tx + ic * ty), -(ib * tx + id_ * ty)]


def world(g):
    m, z = local(g)
    p = g['parent']
    while p:
        pm, pz = local(p)
        m = mul(pm, m)
        z += pz
        p = p['parent']
    return m, z


def ap(m, x, y):
    return (m[0] * x + m[2] * y + m[4], m[1] * x + m[3] * y + m[5])


def comp(g, t):
    for c in g['comps']:
        if c['type'] == t: return c


def stage_m(m):
    """a Unity matrix (units, y up) as a stage one (px, y down)"""
    a, b, c, d, tx, ty = m
    return [a, -b, -c, d, tx * S, -ty * S]


# ---------------------------------------------------------------- sprites
symbols = {}     # key -> sym id ; key: ('s', cid, sid) or ('a', animlib)
sym_list = []    # (id, frames [(cid, sid)], class)


def sprite_sym(cid, sid):
    k = ('s', cid, sid)
    if k not in symbols:
        symbols[k] = len(sym_list) + 1
        sym_list.append((symbols[k], [(cid, sid)], ''))
    return symbols[k]


def anim_sym(lib, cls=''):
    k = ('a', lib)
    if k not in symbols:
        clip = anims[lib][0]
        symbols[k] = len(sym_list) + 1
        sym_list.append((symbols[k], [tuple(f) for f in clip['frames']], cls))
    return symbols[k]


texcache = {}


def tex(path):
    if path not in texcache: texcache[path] = Image.open(os.path.join(SRC, path)).convert('RGBA')
    return texcache[path]


def bake(cid, sid):
    """the sprite as drawn, upright, at R px a unit: (image, local x0, local y1 (top), in units)"""
    c = colls[cid]
    d = c['defs'][sid]
    t = c['tex'][d['tex']]
    im, W, H = tex(t[0]), t[1], t[2]
    pos, uv = d['pos'], d['uv']
    xs = [p[0] for p in pos]
    ys = [p[1] for p in pos]
    x0, x1, y0, y1 = min(xs), max(xs), min(ys), max(ys)
    w, h = max(1, round((x1 - x0) * R)), max(1, round((y1 - y0) * R))
    # affine: local (x, y) -> texture px, from three corners of the first triangle
    i0, i1, i2 = d['idx'][0], d['idx'][1], d['idx'][2]
    P = [pos[i0], pos[i1], pos[i2]]
    T = [(uv[i][0] * W, (1 - uv[i][1]) * H) for i in (i0, i1, i2)]
    (ax, ay), (bx, by), (cx, cy) = P
    det = (bx - ax) * (cy - ay) - (cx - ax) * (by - ay)
    # solve u = p*x + q*y + r for both texture coordinates
    def solve(k):
        va, vb, vc = T[0][k], T[1][k], T[2][k]
        p = ((vb - va) * (cy - ay) - (vc - va) * (by - ay)) / det
        q = ((bx - ax) * (vc - va) - (cx - ax) * (vb - va)) / det
        r = va - p * ax - q * ay
        return p, q, r
    pu, qu, ru = solve(0)
    pv, qv, rv = solve(1)
    # output px (i, j) -> local x = x0 + i / R, y = y1 - j / R
    coef = (pu / R, -qu / R, pu * x0 + qu * y1 + ru, pv / R, -qv / R, pv * x0 + qv * y1 + rv)
    out = im.transform((w, h), Image.AFFINE, coef, Image.BILINEAR)
    return out, x0, y1


# ---------------------------------------------------------------- levels
def collider_shapes(g, c, rel):
    """a Unity 2D collider as convex polygons / circles in its body's stage space: [('poly', pts) | ('circle', x, y, r)]"""
    out = []
    if c['type'] == 'BoxCollider2D':
        o, sz = c['m_Offset'], c['m_Size']
        hx, hy = sz['x'] / 2, sz['y'] / 2
        pts = [ap(rel, o['x'] + a * hx, o['y'] + b * hy) for a, b in ((-1, -1), (1, -1), (1, 1), (-1, 1))]
        out.append(('poly', pts))
    elif c['type'] == 'CircleCollider2D':
        o = c['m_Offset']
        x, y = ap(rel, o['x'], o['y'])
        r = c['m_Radius'] * max(math.hypot(rel[0], rel[1]), math.hypot(rel[2], rel[3]))
        out.append(('circle', x, y, r))
    elif c['type'] == 'PolygonCollider2D':
        o = c['m_Offset']
        for path in c['m_Points']['m_Paths']:
            pts = [ap(rel, p['x'] + o['x'], p['y'] + o['y']) for p in path]
            for piece in convex_pieces(pts):
                out.append(('poly', piece))
    return out


def area(p):
    return sum(p[i][0] * p[(i + 1) % len(p)][1] - p[(i + 1) % len(p)][0] * p[i][1] for i in range(len(p))) / 2


def is_convex(p):
    n = len(p)
    sgn = 0
    for i in range(n):
        a, b, c = p[i], p[(i + 1) % n], p[(i + 2) % n]
        cr = (b[0] - a[0]) * (c[1] - b[1]) - (b[1] - a[1]) * (c[0] - b[0])
        if abs(cr) < 1e-9: continue
        s = 1 if cr > 0 else -1
        if sgn and s != sgn: return False
        sgn = s
    return True


def dedupe(p):
    out = []
    for q in p:
        if not out or math.hypot(q[0] - out[-1][0], q[1] - out[-1][1]) > 1e-4: out.append(q)
    if len(out) > 1 and math.hypot(out[0][0] - out[-1][0], out[0][1] - out[-1][1]) < 1e-4: out.pop()
    return out


def convex_pieces(pts):
    pts = dedupe(pts)
    if len(pts) < 3: return []
    if area(pts) < 0: pts = pts[::-1]
    if is_convex(pts) and len(pts) <= 16: return [pts]
    # ear clipping, then merge neighbouring triangles while the union stays convex (Hertel-Mehlhorn)
    idx = list(range(len(pts)))
    tris = []
    def inside(p, a, b, c):
        def s(p1, p2, p3): return (p1[0] - p3[0]) * (p2[1] - p3[1]) - (p2[0] - p3[0]) * (p1[1] - p3[1])
        d1, d2, d3 = s(p, a, b), s(p, b, c), s(p, c, a)
        return not ((d1 < 0 or d2 < 0 or d3 < 0) and (d1 > 0 or d2 > 0 or d3 > 0))
    guard = 0
    while len(idx) > 3 and guard < 10000:
        guard += 1
        n = len(idx)
        for k in range(n):
            ia, ib, ic = idx[(k - 1) % n], idx[k], idx[(k + 1) % n]
            a, b, c = pts[ia], pts[ib], pts[ic]
            cr = (b[0] - a[0]) * (c[1] - b[1]) - (b[1] - a[1]) * (c[0] - b[0])
            if cr <= 1e-12: continue
            if any(inside(pts[j], a, b, c) for j in idx if j not in (ia, ib, ic)): continue
            tris.append([ia, ib, ic])
            idx.pop(k)
            break
        else:
            break
    if len(idx) == 3: tris.append(idx[:])
    polys = [t[:] for t in tris]
    merged = True
    while merged:
        merged = False
        for i in range(len(polys)):
            for j in range(i + 1, len(polys)):
                a, b = polys[i], polys[j]
                # a shared edge: (u, v) in a and (v, u) in b
                for ka in range(len(a)):
                    u, v = a[ka], a[(ka + 1) % len(a)]
                    if v in b and b[(b.index(v) + 1) % len(b)] == u:
                        kb = b.index(u)
                        rest = [b[(kb + 1 + m) % len(b)] for m in range(len(b) - 2)]
                        cand = a[:ka + 1] + rest + a[ka + 1:]
                        if len(cand) <= 16 and is_convex([pts[q] for q in cand]):
                            polys[i] = cand
                            polys.pop(j)
                            merged = True
                        break
                if merged: break
            if merged: break
    return [[pts[q] for q in p] for p in polys if abs(area([pts[q] for q in p])) > 1e-5]


SCRIPTS = {'CheckPoint', 'FlagWorld2', 'MovePlatHoriz', 'MovePlatVert', 'JumpPlatform', 'Sawblade', 'SawBladePlat',
           'RotateSteelBall', 'Destroyer', 'Star', 'RockGenerator', 'ActivateRockGen', 'RockDestroyer',
           'AngrySteelBallSpawner', 'AngrySteelBallDestroyer', 'WallCreator', 'RollingBallWrap', 'HappyBall', 'HappyBox',
           'LOLActivate'}
SKIP_NAMES = {'tk2dCameraButtons', 'tk2dCameraMove', 'tk2dCameraBackground', 'LevelController', 'Menu', 'Restart',
              'SwapControls', 'LeftTouchButton', 'RightTouchButton', 'JumpTouchButton', 'LeftTouchButtonSwap',
              'RightTouchButtonSwap', 'JumpTouchButtonSwap', 'MusicController', 'GetWorld2'}
KIN_SCRIPTS = {'SawBladePlat'}  # moved by the script with no rigidbody of its own


def fmt(v):
    return ('%.3f' % v).rstrip('0').rstrip('.') if isinstance(v, float) else str(v)


def color_hex(c):
    if not c: return 'ffffffff'
    return ''.join('%02x' % max(0, min(255, round(c[k] * 255))) for k in 'rgba')


class Writer:
    def __init__(self, gos, prefab_files):
        self.gos = gos
        self.lines = []
        self.index = {}   # gid -> index
        self.order = []

    def skip(self, g):
        p = g
        while p:
            if p['name'] in SKIP_NAMES or p['layer'] == 5: return True
            p = p['parent']
        return False


def body_owner(g):
    p = g
    while p:
        if comp(p, 'Rigidbody2D') or any(c['type'] in KIN_SCRIPTS for c in p['comps']): return p
        p = p['parent']
    return None


def write_objects(gos, lines, prefix=''):
    """GO, BODY, SHAPE, SPRITE, SCRIPT, JOINT lines for every object (the scene's or a prefab's)"""
    keep = []
    for g in gos.values():
        p, skip = g, False
        while p:
            if p['name'] in SKIP_NAMES or p['layer'] == 5: skip = True
            p = p['parent']
        if not skip: keep.append(g)
    index = {g['gid']: i for i, g in enumerate(keep)}
    for i, g in enumerate(keep):
        par = index.get(g['parent']['gid'], -1) if g['parent'] else -1
        # its parent's place in the world (Unity units): the scripts that read transform.localPosition use it
        pm = world(g['parent'])[0] if g['parent'] else [1, 0, 0, 1, 0, 0]
        om = world(g)[0]
        lines.append('GO %d %d %d %s %s %s %s %s %s' % (i, par, 1 if g['active'] else 0, g['tag'] or '-', g['name'].replace(' ', '_'),
                                                     fmt(pm[4]), fmt(pm[5]), fmt(om[4]), fmt(om[5])))
    # bodies: every rigidbody, and objects a script moves; the rest belongs to the ground (body -1)
    for i, g in enumerate(keep):
        rb = comp(g, 'Rigidbody2D')
        kin_script = any(c['type'] in KIN_SCRIPTS for c in g['comps'])
        if not rb and not kin_script: continue
        m, _ = world(g)
        x, y = m[4] * S, -m[5] * S
        ang = -math.degrees(math.atan2(m[1], m[0]))
        if rb:
            kind = 'kin' if rb['m_IsKinematic'] else 'dyn'
            lines.append('BODY %d %s %s %s %s %s %s %s %s %s %d' % (i, kind, fmt(x), fmt(y), fmt(ang), fmt(rb['m_Mass']),
                fmt(rb['m_GravityScale']), fmt(rb['m_LinearDrag']), fmt(rb['m_AngularDrag']),
                1 if rb['m_CollisionDetection'] else 0, rb['m_Constraints']))
        else:
            lines.append('BODY %d kin %s %s %s 1 0 0 0 0 0' % (i, fmt(x), fmt(y), fmt(ang)))
    for i, g in enumerate(keep):
        owner = body_owner(g)
        oi = index[owner['gid']] if owner and owner['gid'] in index else -1
        m, z = world(g)
        if owner:
            om, _ = world(owner)
            # the body's frame: its position and angle, no scale
            a = math.atan2(om[1], om[0])
            frame = [math.cos(a), math.sin(a), -math.sin(a), math.cos(a), om[4], om[5]]
            rel = mul(inv(frame), m)
        else:
            rel = m
        # colliders
        for c in g['comps']:
            if c['type'] not in ('BoxCollider2D', 'CircleCollider2D', 'PolygonCollider2D'): continue
            mat = None
            if c.get('m_Material'): mat = c['m_Material']
            fr, bo = phys_material(c, owner)
            for sh in collider_shapes(g, c, rel):
                head = 'SHAPE %d %d %d %d %s %s %s' % (oi, i, 1 if c.get('m_IsTrigger') else 0, 1 if c.get('m_Enabled', 1) else 0,
                                                       fmt(fr), fmt(bo), fmt(c.get('m_Density', 1.0)))
                if sh[0] == 'circle':
                    lines.append(head + ' circle %s %s %s' % (fmt(sh[1] * S), fmt(-sh[2] * S), fmt(sh[3] * S)))
                else:
                    pts = [(p[0] * S, -p[1] * S) for p in sh[1]]
                    if area(pts) < 0: pts = pts[::-1]
                    lines.append(head + ' poly ' + ' '.join('%s,%s' % (fmt(p[0]), fmt(p[1])) for p in pts))
        # sprite
        sp = comp(g, 'tk2dSprite')
        an = comp(g, 'tk2dSpriteAnimator')
        if sp and sp.get('collection'):
            cid = '%s:%d' % (sp['collection']['file'], sp['collection']['id'])
            if cid in colls:
                sym = sprite_sym(cid, sp['_spriteId'])
                if an and an.get('library'):
                    lib = '%s:%d' % (an['library']['file'], an['library']['id'])
                    if lib in anims: sym = anim_sym(lib)
                s = sp['_scale']
                sm = stage_m(mul(rel, [s['x'], 0, 0, s['y'], 0, 0]))
                mr = comp(g, 'MeshRenderer')
                order = mr['m_SortingOrder'] if mr else 0
                play = 1 if an and an.get('playAutomatically') else 0
                lines.append('SPRITE %d %d %d %s %s %d %s %d' % (oi, i, sym, fmt(-z), fmt(order), play, color_hex(sp.get('_color')),
                                                                1 if (comp(g, 'MeshRenderer') or {}).get('m_Enabled', True) else 0) +
                             ' ' + ' '.join(fmt(v) for v in sm))
        # text (the level's title; "LOL")
        tm = comp(g, 'tk2dTextMesh')
        if tm and tm.get('data'):
            d = tm['data']
            x, y = m[4] * S, -m[5] * S
            mr = comp(g, 'MeshRenderer')
            lines.append('TEXT %d %d %s %s %s %s %d %s' % (oi, i, fmt(x), fmt(y), fmt(d['scale']['x'] * S), color_hex(d['color']),
                                                            1 if (mr or {}).get('m_Enabled', True) else 0, d['text'].replace(' ', '_')))
        # scripts
        for c in g['comps']:
            if c['type'] not in SCRIPTS: continue
            args = []
            for k, v in c.items():
                if k in ('type', 'id', 'm_Enabled', 'm_Name'): continue
                if isinstance(v, dict) and 'ref' in v:
                    if v['ref'] == 'GameObject':
                        if v['file'].startswith('level'): args.append('%s=@%d' % (k, index.get(str(v['id']), -1)))
                        else: args.append('%s=prefab:%s:%d' % (k, v['file'], v['id']))
                    continue
                if isinstance(v, dict) and set(v) >= {'x', 'y'}:
                    args.append('%s=%s,%s' % (k, fmt(v['x']), fmt(v['y'])))
                elif isinstance(v, (int, float)):
                    args.append('%s=%s' % (k, fmt(float(v)) if isinstance(v, float) else v))
            if c['type'] in ('Destroyer', 'WallCreator') and sp and sp.get('collection'):
                # SetSprite("checkdestroyblue2"): the switch once pressed
                cid = '%s:%d' % (sp['collection']['file'], sp['collection']['id'])
                for k2, dd in enumerate(colls[cid]['defs']):
                    if dd['name'] == 'checkdestroyblue2': args.append('alt=%d' % sprite_sym(cid, k2))
            lines.append('SCRIPT %d %s %s' % (i, c['type'], ' '.join(args)))
        # joints: anchors in the body's own space (its scale included), the connected one in the other body's or the
        # world's
        for c in g['comps']:
            if 'Joint2D' not in c['type'] or not c.get('m_Enabled', 1): continue  # (the trampolines' springs are off)
            cb = c.get('m_ConnectedRigidBody')
            ci = -1
            if cb:
                for gg in keep:
                    rb = comp(gg, 'Rigidbody2D')
                    if rb and rb['id'] == cb['id']: ci = index[gg['gid']]
            a = c['m_Anchor']
            ax, ay = ap([m[0], m[1], m[2], m[3], 0, 0], a['x'], a['y'])  # anchor offset in world units (scale, angle)
            ax, ay = ax + m[4], ay + m[5]
            ca = c['m_ConnectedAnchor']
            if ci >= 0:
                cm, _ = world(keep[ci])
                cx, cy = ap(cm, ca['x'], ca['y'])
            else:
                cx, cy = ca['x'], ca['y']
            extra = ''
            t = c['type']
            if t == 'HingeJoint2D':
                lim = c['m_AngleLimits']
                mot = c['m_Motor']
                extra = '%d %s %s %d %s %s' % (c['m_UseLimits'], fmt(lim['m_LowerAngle']), fmt(lim['m_UpperAngle']), c['m_UseMotor'],
                                               fmt(mot['m_MotorSpeed']), fmt(mot['m_MaximumMotorForce']))
            elif t == 'SpringJoint2D':
                extra = '%s %s %s' % (fmt(c['m_Distance']), fmt(c['m_DampingRatio']), fmt(c['m_Frequency']))
            elif t == 'SliderJoint2D':
                lim = c['m_TranslationLimits']
                extra = '%s %d %s %s' % (fmt(c['m_Angle']), c['m_UseLimits'], fmt(lim['m_LowerTranslation'] * S), fmt(lim['m_UpperTranslation'] * S))
            elif t == 'DistanceJoint2D':
                extra = '%s %d' % (fmt(c['m_Distance'] * S), c['m_MaxDistanceOnly'])
            lines.append('JOINT %s %d %d %s %s %s %s %d %s' % (t, i, ci, fmt(ax * S), fmt(-ay * S), fmt(cx * S), fmt(-cy * S),
                                                             c['m_EnableCollision'], extra))
        # a LineRenderer: a "Star"'s rope to its point (in the world, set by the script), or a rope drawn in its own
        # space (level 7's platforms, level 8's steel ball, level 9's wooden balls): its points in its body's frame
        lr = comp(g, 'LineRenderer')
        if lr:
            pars = lr.get('m_Parameters') or {}
            w = pars.get('startWidth', 0.05)
            col = (pars.get('m_StartColor') or {}).get('rgba', 0xff000000)
            rgb = '%02x%02x%02x' % (col & 255, (col >> 8) & 255, (col >> 16) & 255)
            pts = []
            if not lr.get('m_UseWorldSpace', True):
                for q in lr.get('m_Positions', []):
                    v = mul(rel, [1, 0, 0, 1, q['x'], q['y']])
                    pts.append('%s,%s' % (fmt(v[4] * S), fmt(-v[5] * S)))
            lines.append('LINE %d %d %s %s %d %s' % (oi, i, fmt(w * S), rgb, len(pts), ' '.join(pts)))
    return keep, index


materials = {}


def phys_material(c, owner):
    m = c.get('m_Material')
    if not m: return 0.4, 0.0
    k = (m['file'], m['id'])
    return materials.get(k, (0.4, 0.0))


def main():
    global materials
    materials = {(k.split('|')[0], int(k.split('|')[1])): tuple(v)
                 for k, v in json.load(open(os.path.join(SRC, 'materials.json'))).items()}
    titles = []
    prefabs = {}
    for f in sorted(os.listdir(os.path.join(SRC, 'scenes'))):
        if f.startswith('prefab_'): prefabs[f[7:-5]] = load_scene(os.path.join(SRC, 'scenes', f))
    for n in range(1, LEVELS + 1):
        gos = load_scene(os.path.join(SRC, 'scenes', 'Level%dWorld2.json' % n))
        lines = ['LEVEL %d' % n]
        # the camera's background: the sky sprite, fitted to the screen
        for g in gos.values():
            sp = comp(g, 'tk2dSprite')
            if g['layer'] == 8 and sp:
                cid = '%s:%d' % (sp['collection']['file'], sp['collection']['id'])
                lines.append('BACKGROUND %d' % sprite_sym(cid, sp['_spriteId']))
        keep, index = write_objects(gos, lines)
        for g in keep:
            if g['name'] == 'RedBall':
                m, _ = world(g)
                lines.append('BALL %d %s %s' % (index[g['gid']], fmt(m[4] * S), fmt(-m[5] * S)))
        open(os.path.join(OUT, 'level%d.txt' % n), 'w').write('\n'.join(lines) + '\n')
    # prefabs the scripts make: a rock, an angry steel ball, a piece of the burst ball
    for name, gos in prefabs.items():
        lines = ['PREFAB %s' % name]
        keep, index = write_objects(gos, lines)
        for g in keep:
            if not g['parent']: lines.append('ROOT %s %d' % (g['gid'], index[g['gid']]))
        open(os.path.join(OUT, 'prefab_%s.txt' % name), 'w').write('\n'.join(lines) + '\n')
    pack()


# ---------------------------------------------------------------- World 1's pictures
# the same picture, by name: Unity's names for World 1's symbols (PlayerBox, PlayerDiePart, checkPoint's clip,
# levelAim's clip)
W1_BY_NAME = {'PlayerBox2': 23, 'PlayerDiePart': 19, 'checkpoint1': 85, 'flag1': 68}
MATCH = 0.03  # mean difference of the two pictures at 24x24 (the same picture: under 0.025; another: over 0.09)


def w1_library():
    """World 1's baked symbols: {id: [frames (page, x, y, w, h, ox, oy, zoom)]}"""
    syms = {}
    for l in open(os.path.join(W1, 'scene.txt')):
        p = l.split()
        if p[0] == 'IMG':
            syms.setdefault(int(p[1]), {})[int(p[2])] = tuple(map(int, p[3:8])) + tuple(map(float, p[8:11]))
    return {k: [v[i] for i in sorted(v)] for k, v in syms.items()}


w1_pages = {}


def w1_image(e):
    pg, x, y, w, h = e[:5]
    if pg not in w1_pages: w1_pages[pg] = Image.open(os.path.join(W1, 'atlas%d.png' % pg)).convert('RGBA')
    return w1_pages[pg].crop((x, y, x + w, y + h))


def feature(im):
    a = [p for p in im.resize((24, 24), Image.BILINEAR).getdata()]
    return [c * p[3] / 65025 for p in a for c in p[:3]] + [p[3] / 255 for p in a]


def w1_match(frames, baked):
    """World 1's symbol with the same picture as this one (its first frame), or None"""
    if not os.path.exists(os.path.join(W1, 'scene.txt')): return None
    global w1_syms, w1_feats
    if 'w1_syms' not in globals():
        w1_syms = w1_library()
        w1_feats = {}
    cid, spr = frames[0]
    name = colls[cid]['defs'][spr]['name']
    if name in W1_BY_NAME: return W1_BY_NAME[name]
    im = baked[0]
    w, h = im.width / ZOOM, im.height / ZOOM  # stage px
    f = feature(im)
    best = None
    for k, fr in w1_syms.items():
        if len(fr) < len(frames): continue
        e = fr[0]
        if abs(e[3] / e[7] * WORLD / w - 1) > 0.08 or abs(e[4] / e[7] * WORLD / h - 1) > 0.08: continue
        if k not in w1_feats: w1_feats[k] = feature(w1_image(e))
        d = sum(abs(a - b) for a, b in zip(w1_feats[k], f)) / len(f)
        if d < MATCH and (best is None or d < best[0]): best = (d, k)
    return best and best[1]


def pack():
    """every symbol's frames baked and packed in pages (shelves, tallest first)"""
    imgs = []
    reused = []
    for sid, frames, cls in sym_list:
        baked = [bake(cid, spr) for cid, spr in frames]
        m = w1_match(frames, [b[0] for b in baked])
        if m is None:
            for fi, (im, x0, y1) in enumerate(baked):
                imgs.append([sid, fi, im, x0, y1])
            continue
        # World 1's frames, their first one's box over the Unity picture's
        fr = w1_syms[m]
        im0, x0, y1 = baked[0]
        e = fr[0]
        s = (im0.width / ZOOM) / (e[3] / e[7])
        for fi in range(len(frames)):
            e2 = fr[fi]
            # an image's top left, in units: Unity's box plus World 1's offset from its first frame, scaled
            ox = x0 + (e2[5] - e[5]) * s / S
            oy = y1 - (e2[6] - e[6]) * s / S
            imgs.append([sid, fi, w1_image(e2), ox, oy, (e2[7] / s) / ZOOM])
        reused.append('%d=%d' % (sid, m))
    print('from World 1:', ' '.join(reused))
    order = sorted(range(len(imgs)), key=lambda k: -imgs[k][2].height)
    pages = [Image.new('RGBA', (PAGE, PAGE), (0, 0, 0, 0))]
    x = y = shelf = 0
    place = {}
    for k in order:
        im = imgs[k][2]
        w, h = im.width + 2, im.height + 2
        if w > PAGE or h > PAGE:
            s = min((PAGE - 2) / im.width, (PAGE - 2) / im.height)
            im = imgs[k][2] = im.resize((max(1, int(im.width * s)), max(1, int(im.height * s))), Image.LANCZOS)
            if len(imgs[k]) > 5: imgs[k][5] *= s
            else: imgs[k].append(s)
            w, h = im.width + 2, im.height + 2
        if x + w > PAGE:
            x, y, shelf = 0, y + shelf, 0
        if y + h > PAGE:
            pages.append(Image.new('RGBA', (PAGE, PAGE), (0, 0, 0, 0)))
            x = y = shelf = 0
        pages[-1].paste(im, (x + 1, y + 1))
        place[k] = (len(pages) - 1, x + 1, y + 1)
        x += w
        shelf = max(shelf, h)
    lines = ['PAGES %d %d' % (len(pages), PAGE)]
    for k, (sid, fi, im, x0, y1, *sc) in enumerate(imgs):
        p, px, py = place[k]
        z = ZOOM * (sc[0] if sc else 1)
        lines.append('IMG %d %d %d %d %d %d %d %s %s %s' % (sid, fi, p, px, py, im.width, im.height, fmt(x0 * S), fmt(-y1 * S), fmt(z)))
    for sid, frames, cls in sym_list:
        xs, ys = [], []
        for cid, spr in frames:
            d = colls[cid]['defs'][spr]
            xs += [q[0] * S for q in d['pos']]
            ys += [-q[1] * S for q in d['pos']]
        lines.append('SYM %d B %d %s %s %s %s %s' % (sid, len(frames), fmt(min(xs)), fmt(min(ys)), fmt(max(xs)), fmt(max(ys)), cls or '-'))
    for i, pg in enumerate(pages): pg.save(os.path.join(OUT, 'atlas%d.png' % i), optimize=True)
    open(os.path.join(OUT, 'scene.txt'), 'w').write('\n'.join(lines) + '\n')
    print('symbols', len(sym_list), 'images', len(imgs), 'pages', len(pages))


main()
