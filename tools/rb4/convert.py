#!/usr/bin/env python3
"""Red Ball 4's levels, converted for the engine.

usage: convert.py <apk dir> <Il2CppDumper output> <data/rb4> [levels, e.g. 1-15]

The APK's scenes (level1..75: Volume N's level k is level 15*(N-1)+k) are read as they are (rb4data.py) and written,
for each level, to data/rb4/levelN/:
  atlasN.png, scene.txt  the sprites the level shows, as the engine's Library symbols (an image a symbol; a
                         SpriteRenderer drawn sliced or tiled is baked at its size as a symbol of its own)
  level.json             the scene: its GameObjects (name, tag, layer, active, parent, local transform) and their
                         components (renderers, rigidbodies, colliders, joints, effectors, audio sources, the
                         game's MonoBehaviours with their serialized fields, PlayMaker FSMs reduced to their
                         states, transitions and actions), and the assets they point at (sprites as symbols, the
                         ScriptableObjects' fields, animation clips as symbol frames, sounds, prefabs as scenes)
and to data/rb4/common/ the player's prefab and what every level shares (level.json and its atlas, the same way), and
data/rb4/sounds/<name>.wav, every sound a level uses (48 kHz 16-bit stereo, as the engine plays them).

Units are Unity's: a unit is a metre of Box2D, y points up. A symbol is in hundredths of a unit, y down (the
Library's convention), so the runtime draws it at its transform scaled by 1/100 and flipped.
Sprites are baked at most 48 pixels a unit (most of the 96-pixel ones are halved), so a level fits in a few pages.
"""
import json, math, os, re, subprocess, sys
from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from rb4data import Data
import geom

SU = 100.0      # symbol units per Unity unit
MAXPPU = 48.0   # atlas pixels per unit, at most
PAGE = 2048
# MonoBehaviours kept by name only (Master Audio's sound groups: the AudioSources under them say what they play)
LEAN = {'DynamicSoundGroupCreator', 'DynamicSoundGroup', 'DynamicGroupVariation', 'EventSounds'}
SKIP_FIELDS = {'christmasSprite', 'halloweenSprite', 'easterSprite', 'm_Script', 'm_GameObject', 'm_Name'}

D = None


def fmt(v):
    if isinstance(v, float):
        if v != v: return 0.0
        if v in (float('inf'), float('-inf')): return 1e30 if v > 0 else -1e30
        return float('%.5g' % v)
    return v


def zangle(q):
    return math.degrees(2 * math.atan2(q['z'], q['w']))


class Writer:
    """one output directory: its symbols (a Library) and the scene(s) it holds"""

    def __init__(self, out):
        self.out = out
        self.syms = {}       # key -> sym id
        self.sym_imgs = []   # (sid, [(img, ox, oy, zoom)])
        self.assets = {}     # key -> dict
        self.prefabs = {}    # key -> scene
        self.sounds = set()

    # ------------------------------------------------------------ sprites
    def sprite_sym(self, fn, pid, mode=0, size=None):
        key = '%s:%d' % (fn, pid) + ('' if mode == 0 else ':%d:%.3f:%.3f' % (mode, size[0], size[1]))
        if key in self.syms: return self.syms[key]
        s = D.files[fn].objects[pid].read()
        try:
            img = s.image.convert('RGBA')
        except Exception:
            # a mesh UnityPy can't draw (a degenerate triangle): the texture's rectangle as it is
            rd = s.m_RD
            tex = rd.texture.read().image
            r = rd.textureRect
            img = tex.transpose(Image.FLIP_TOP_BOTTOM).crop((int(r.x), int(r.y), int(r.x + r.width), int(r.y + r.height)))
            img = img.transpose(Image.FLIP_TOP_BOTTOM).convert('RGBA')
        ppu = s.m_PixelsToUnits
        w, h = s.m_Rect.width / ppu, s.m_Rect.height / ppu  # units
        piv = (s.m_Pivot.x, s.m_Pivot.y)
        if mode:
            img = self.draw_mode(img, s, mode, size, ppu)
            w, h = size
        sc = min(1.0, MAXPPU / ppu)
        tw, th = max(1, round(img.width * sc)), max(1, round(img.height * sc))
        if (tw, th) != img.size: img = img.resize((tw, th), Image.LANCZOS)
        ox, oy = -piv[0] * w * SU, -(1 - piv[1]) * h * SU
        zoom = img.width / (w * SU)
        sid = len(self.syms) + 1
        self.syms[key] = sid
        self.sym_imgs.append((sid, [(img, ox, oy, zoom)]))
        return sid

    def draw_mode(self, img, s, mode, size, ppu):
        """a sliced (1) or tiled (2) SpriteRenderer's picture at its size"""
        W, H = max(1, round(size[0] * ppu)), max(1, round(size[1] * ppu))
        b = s.m_Border  # left, bottom, right, top (pixels)
        l, bo, r, t = int(b.x), int(b.y), int(b.z), int(b.w)
        out = Image.new('RGBA', (W, H), (0, 0, 0, 0))
        iw, ih = img.size
        if mode == 1:
            l, r = min(l, W // 2), min(r, W // 2)
            t, bo = min(t, H // 2), min(bo, H // 2)
            xs = [(0, l, 0, l), (l, iw - r, l, W - r), (iw - r, iw, W - r, W)]
            ys = [(0, t, 0, t), (t, ih - bo, t, H - bo), (ih - bo, ih, H - bo, H)]
            for sx0, sx1, dx0, dx1 in xs:
                for sy0, sy1, dy0, dy1 in ys:
                    if sx1 <= sx0 or sy1 <= sy0 or dx1 <= dx0 or dy1 <= dy0: continue
                    out.paste(img.crop((sx0, sy0, sx1, sy1)).resize((dx1 - dx0, dy1 - dy0)), (dx0, dy0))
        else:
            # tiled: the middle repeated from the centre outwards (Unity's continuous tiling)
            x0 = (W - iw) // 2 % iw - iw
            y0 = (H - ih) // 2 % ih - ih
            for y in range(y0, H, ih):
                for x in range(x0, W, iw):
                    out.alpha_composite(img, (max(x, 0), max(y, 0)), (max(-x, 0), max(-y, 0)))
        return out

    def clip_frames(self, fn, pid):
        """an AnimationClip's sprite frames: (symbol ids, seconds a frame, loops)"""
        c = D.files[fn].objects[pid].read()
        maps = c.m_ClipBindingConstant.pptrCurveMapping
        frames = []
        for p in maps:
            tf = D.target(fn, {'m_FileID': p.m_FileID, 'm_PathID': p.m_PathID})
            if tf and p.m_PathID and D.files[tf].objects[p.m_PathID].type.name == 'Sprite':
                frames.append(self.sprite_sym(tf, p.m_PathID))
        mc = c.m_MuscleClip
        length = mc.m_StopTime - mc.m_StartTime
        rate = c.m_SampleRate or 60
        loop = bool(getattr(mc, 'm_LoopTime', False))
        times = self.pptr_times(c, len(maps))
        return {'t': 'Clip', 'n': c.m_Name, 'frames': frames, 'len': fmt(length), 'rate': fmt(rate), 'loop': loop,
                'times': times}

    def pptr_times(self, c, n):
        """the times a clip's sprite curve changes frame (its streamed or dense keys), or None"""
        try:
            d = c.m_MuscleClip.m_Clip.data
            dense = d.m_DenseClip
            if dense.m_CurveCount and dense.m_SampleArray:
                # one float per curve per frame; the sprite curve is the last
                k = dense.m_CurveCount
                arr = dense.m_SampleArray
                out = []
                last = None
                for i in range(len(arr) // k):
                    v = int(round(arr[i * k + k - 1]))
                    if v != last:
                        out.append([fmt(dense.m_BeginTime + i / dense.m_SampleRate), v])
                        last = v
                return out
            # streamed keys: (time, count, then index + 4 coefficients each); the sprite index is the constant one
            import struct
            words = d.m_StreamedClip.data
            raw = struct.pack('<%dI' % len(words), *words)
            o, out = 0, []
            while o + 8 <= len(raw):
                t, k = struct.unpack_from('<fI', raw, o)
                o += 8
                for _ in range(k):
                    _, _, _, _, v = struct.unpack_from('<I4f', raw, o)
                    o += 20
                    if abs(t) < 1e30: out.append([fmt(max(0.0, t)), int(round(v))])
                    elif t < 0: out.append([0.0, int(round(v))])
            if out: return out
        except Exception:
            pass
        return None

    # ------------------------------------------------------------ assets
    def asset(self, fn, ptr, field=''):
        """an asset another file holds (or a prefab): its key in assets / prefabs"""
        tf = D.target(fn, ptr)
        pid = ptr['m_PathID']
        if not tf or tf not in D.files or pid not in D.files[tf].objects: return None
        key = '%s:%d' % (tf, pid)
        if key in self.assets: return {'a': key}
        o = D.files[tf].objects[pid]
        t = o.type.name
        a = {'t': t}
        self.assets[key] = a  # (recursion guard)
        try:
            if t == 'Sprite':
                a['sym'] = self.sprite_sym(tf, pid)
            elif t == 'MonoBehaviour':
                cls, d = D.read_mb(tf, pid)
                a.update({'t': 'MB', 'c': cls, 'f': self.fields(tf, d, None) if d else {}})
                if d and d.get('m_Name'): a['n'] = d['m_Name']
            elif t == 'AudioClip':
                a['snd'] = self.sound(tf, pid)
            elif t == 'AnimationClip':
                a.update(self.clip_frames(tf, pid))
            elif t == 'PhysicsMaterial2D':
                r = o.read_typetree()
                a.update({'f': fmt(r['friction']), 'b': fmt(r['bounciness'])})
            elif t == 'GameObject':
                a = {'t': 'Prefab', 'n': o.read().m_Name}
                self.assets[key] = a
                if key not in self.prefabs:
                    self.prefabs[key] = None
                    self.prefabs[key] = Scene(self, tf, root_go=pid).data
            elif t in ('Transform', 'RectTransform'):
                r = o.read_typetree()
                g = r['m_GameObject']['m_PathID']
                self.assets.pop(key)
                return self.asset(tf, {'m_FileID': 0, 'm_PathID': g}) | {'tr': 1}
            else:
                try:
                    a['n'] = o.read().m_Name
                except Exception:
                    pass
        except Exception as e:
            a['err'] = str(e)[:80]
        self.assets[key] = a
        return {'a': key}

    def sound(self, fn, pid, rate=48000):
        c = D.files[fn].objects[pid].read()
        name = c.m_Name
        if name in self.sounds: return name
        self.sounds.add(name)
        path = os.path.join(SOUNDS, name + '.wav')
        if os.path.exists(path): return name
        r = c.m_Resource
        data = D.resource(r.m_Source, r.m_Offset, r.m_Size)
        if not data: return name
        import fsb5
        fsb = fsb5.FSB5(data)
        raw = fsb.rebuild_sample(fsb.samples[0])
        ext = fsb.get_sample_extension()
        tmp = path + '.' + ext
        open(tmp, 'wb').write(raw)
        subprocess.run(['ffmpeg', '-v', 'error', '-y', '-i', tmp, '-ar', str(rate), '-ac', '2', '-c:a', 'pcm_s16le', path], check=True)
        os.remove(tmp)
        return name

    # ------------------------------------------------------------ values
    def fields(self, fn, d, scene):
        return {k: self.value(fn, v, scene, k) for k, v in d.items() if k not in SKIP_FIELDS}

    def value(self, fn, v, scene, name=''):
        if isinstance(v, dict):
            if set(v.keys()) == {'m_FileID', 'm_PathID'}:
                if v['m_PathID'] == 0 or name in SKIP_FIELDS: return None
                if v['m_FileID'] == 0 and scene is not None:
                    return scene.ref(v['m_PathID'])
                return self.asset(fn, v, name)
            if 'm_Curve' in v:
                return {'curve': [[fmt(k['time']), fmt(k['value']), fmt(k['inSlope']), fmt(k['outSlope'])] for k in v['m_Curve']]}
            if 'm_PersistentCalls' in v:
                calls = []
                for c in v['m_PersistentCalls']['m_Calls']:
                    calls.append({'target': self.value(fn, c['m_Target'], scene), 'm': c['m_MethodName'],
                                  'arg': self.value(fn, c['m_Arguments'], scene)})
                return calls
            return {k: self.value(fn, x, scene, k) for k, x in v.items()}
        if isinstance(v, list):
            return [self.value(fn, x, scene, name) for x in v]
        if isinstance(v, (bytes, bytearray)):
            return v.hex()
        return fmt(v)

    # ------------------------------------------------------------ output
    def pack(self):
        imgs = []
        for sid, frames in self.sym_imgs:
            for fi, (im, ox, oy, z) in enumerate(frames):
                imgs.append([sid, fi, im, ox, oy, z])
        order = sorted(range(len(imgs)), key=lambda k: -imgs[k][2].height)
        pages = [Image.new('RGBA', (PAGE, PAGE), (0, 0, 0, 0))]
        x = y = shelf = 0
        place = {}
        for k in order:
            im = imgs[k][2]
            if im.width + 2 > PAGE or im.height + 2 > PAGE:
                s = min((PAGE - 2) / im.width, (PAGE - 2) / im.height)
                im = imgs[k][2] = im.resize((max(1, int(im.width * s)), max(1, int(im.height * s))), Image.LANCZOS)
                imgs[k][5] *= s
            w, h = im.width + 2, im.height + 2
            if x + w > PAGE: x, y, shelf = 0, y + shelf, 0
            if y + h > PAGE:
                pages.append(Image.new('RGBA', (PAGE, PAGE), (0, 0, 0, 0)))
                x = y = shelf = 0
            pages[-1].paste(im, (x + 1, y + 1))
            extrude(pages[-1], im, x + 1, y + 1)
            place[k] = (len(pages) - 1, x + 1, y + 1)
            x += w
            shelf = max(shelf, h)
        # the last page only as tall as it's used
        lines = ['PAGES %d %d' % (len(pages), PAGE)]
        for k, (sid, fi, im, ox, oy, z) in enumerate(imgs):
            p, px, py = place[k]
            lines.append('IMG %d %d %d %d %d %d %d %s %s %s' % (sid, fi, p, px, py, im.width, im.height, fmt(ox), fmt(oy), fmt(z)))
        for sid, frames in self.sym_imgs:
            im, ox, oy, z = frames[0]
            lines.append('SYM %d B %d %s %s %s %s -' % (sid, len(frames), fmt(ox), fmt(oy), fmt(ox + im.width / z), fmt(oy + im.height / z)))
        os.makedirs(self.out, exist_ok=True)
        for f in os.listdir(self.out):
            if f.startswith('atlas'): os.remove(os.path.join(self.out, f))
        for i, pg in enumerate(pages):
            pg.save(os.path.join(self.out, 'atlas%d.png' % i), optimize=True)
        open(os.path.join(self.out, 'scene.txt'), 'w').write('\n'.join(lines) + '\n')
        return len(pages)


def extrude(page, im, x, y):
    """the picture's edge pixels copied into its 1-pixel margin: filtered, its edges don't fade into the page"""
    w, h = im.size
    page.paste(im.crop((0, 0, w, 1)), (x, y - 1))
    page.paste(im.crop((0, h - 1, w, h)), (x, y + h))
    page.paste(page.crop((x, y - 1, x + 1, y + h + 1)), (x - 1, y - 1))
    page.paste(page.crop((x + w - 1, y - 1, x + w, y + h + 1)), (x + w, y - 1))


class Scene:
    """a scene's (or a prefab's) GameObjects and components"""

    def __init__(self, w, fn, root_go=None):
        self.w, self.fn = w, fn
        f = D.files[fn]
        self.f = f
        objs = f.objects
        self.go_idx = {}     # GO path id -> index
        self.comp_idx = {}   # component path id -> (go index, component index)
        gos = []
        # GameObjects: the scene's all, or a prefab's hierarchy from its root
        tr_of = {}
        trees = {}
        if root_go is None:
            for pid, o in objs.items():
                if o.type.name == 'GameObject': gos.append(pid)
        else:
            stack = [root_go]
            while stack:
                g = stack.pop()
                gos.append(g)
                go = objs[g].read_typetree()
                for c in go['m_Component']:
                    cp = c['component']['m_PathID']
                    if objs[cp].type.name in ('Transform', 'RectTransform'):
                        t = objs[cp].read_typetree()
                        for ch in reversed(t['m_Children']):
                            stack.append(objs[ch['m_PathID']].read_typetree()['m_GameObject']['m_PathID'])
        # parents first, children in their order
        info = {}
        for g in gos:
            go = objs[g].read_typetree()
            comps = [c['component']['m_PathID'] for c in go['m_Component']]
            tr = next(c for c in comps if objs[c].type.name in ('Transform', 'RectTransform'))
            t = objs[tr].read_typetree()
            info[g] = (go, comps, t)
            tr_of[tr] = g
        roots = [g for g in gos if info[g][2]['m_Father']['m_PathID'] not in tr_of]
        order = []

        def walk(g):
            order.append(g)
            for ch in info[g][2]['m_Children']:
                if ch['m_PathID'] in tr_of: walk(tr_of[ch['m_PathID']])
        roots.sort(key=lambda g: info[g][2].get('m_RootOrder', 0))
        for g in roots: walk(g)
        for i, g in enumerate(order):
            self.go_idx[g] = i
            for k, c in enumerate(info[g][1]): self.comp_idx[c] = (i, k)
        self.data = {'gos': []}
        for g in order:
            go, comps, t = info[g]
            par = t['m_Father']['m_PathID']
            p, sc = t['m_LocalPosition'], t['m_LocalScale']
            rec = {'n': go['m_Name'], 'p': self.go_idx[tr_of[par]] if par in tr_of else -1, 'a': 1 if go['m_IsActive'] else 0,
                   'tag': tag_name(go['m_Tag']), 'l': go['m_Layer'],
                   'pos': [fmt(p['x']), fmt(p['y']), fmt(p['z'])], 'rot': fmt(zangle(t['m_LocalRotation'])),
                   'sc': [fmt(sc['x']), fmt(sc['y'])], 'c': []}
            self.data['gos'].append(rec)
        for g in order:
            rec = self.data['gos'][self.go_idx[g]]
            for c in info[g][1]:
                rec['c'].append(self.component(c))

    def ref(self, pid):
        if pid in self.go_idx: return {'g': self.go_idx[pid]}
        if pid in self.comp_idx:
            g, k = self.comp_idx[pid]
            return {'g': g, 'k': k}
        return None

    def mat(self, ptr):
        r = self.w.asset(self.fn, ptr) if ptr['m_PathID'] else None
        if not r: return None
        a = self.w.assets[r['a']]
        return [a.get('f', 0.4), a.get('b', 0)]

    def component(self, pid):
        o = self.f.objects[pid]
        t = o.type.name
        fn = self.fn
        if t in ('Transform', 'RectTransform'): return {'t': 'T'}
        if t == 'MonoBehaviour':
            cls, d = D.read_mb(fn, pid)
            if cls == 'PlayMakerFSM' and d: return self.fsm(d)
            if d is None: return {'t': 'MB', 'c': cls or '?', 'en': 1, 'f': {}}
            if cls in LEAN: return {'t': 'MB', 'c': cls, 'en': int(bool(d.get('m_Enabled', 1))), 'f': {}}
            return {'t': 'MB', 'c': cls, 'en': int(bool(d.get('m_Enabled', 1))), 'f': self.w.fields(fn, d, self)}
        try:
            r = o.read_typetree()
        except Exception as e:
            return {'t': t, 'err': str(e)[:60]}
        en = int(bool(r.get('m_Enabled', 1)))
        v = lambda k: self.w.value(fn, r[k], self)
        xy = lambda q: [fmt(q['x']), fmt(q['y'])]
        if t == 'SpriteRenderer':
            sp = r['m_Sprite']
            sym = 0
            if sp['m_PathID']:
                tf = D.target(fn, sp)
                mode = r['m_DrawMode']
                sym = self.w.sprite_sym(tf, sp['m_PathID'], mode, (r['m_Size']['x'], r['m_Size']['y']))
            c = r['m_Color']
            return {'t': 'SR', 'en': en, 'sym': sym, 'col': [fmt(c['r']), fmt(c['g']), fmt(c['b']), fmt(c['a'])],
                    'fx': int(r['m_FlipX']), 'fy': int(r['m_FlipY']), 'lay': r['m_SortingLayer'], 'ord': r['m_SortingOrder'],
                    'mask': r['m_MaskInteraction']}
        if t == 'Rigidbody2D':
            return {'t': 'RB', 'type': r['m_BodyType'], 'sim': int(r['m_Simulated']), 'auto': int(r['m_UseAutoMass']),
                    'mass': fmt(r['m_Mass']), 'ld': fmt(r['m_LinearDamping']), 'ad': fmt(r['m_AngularDamping']),
                    'gs': fmt(r['m_GravityScale']), 'mat': self.mat(r['m_Material']), 'cons': r['m_Constraints'],
                    'cont': r['m_CollisionDetection'], 'sleep': r['m_SleepingMode']}
        if t.endswith('Collider2D'):
            c = {'t': t[:-10], 'en': en, 'trig': int(r['m_IsTrigger']), 'eff': int(r['m_UsedByEffector']),
                 'off': xy(r['m_Offset']), 'dens': fmt(r['m_Density']), 'mat': self.mat(r['m_Material'])}
            if t == 'BoxCollider2D':
                c['size'] = xy(r['m_Size'])
                c['er'] = fmt(r.get('m_EdgeRadius', 0))
            elif t == 'CircleCollider2D':
                c['r'] = fmt(r['m_Radius'])
            elif t == 'CapsuleCollider2D':
                c['size'] = xy(r['m_Size'])
                c['dir'] = r['m_Direction']
            elif t == 'PolygonCollider2D':
                c['paths'] = [[xy(q) for q in path] for path in r['m_Points']['m_Paths']]
                # convex pieces of at most 8 vertices, for Box2D
                c['convex'] = [[[fmt(x), fmt(y)] for x, y in piece] for path in c['paths'] for piece in geom.convex_pieces(path)]
            elif t == 'EdgeCollider2D':
                c['pts'] = [xy(q) for q in r['m_Points']]
                c['er'] = fmt(r['m_EdgeRadius'])
            return c
        if t.endswith('Joint2D'):
            j = {'t': t[:-7], 'en': en}
            for k, x in r.items():
                if k in ('m_GameObject', 'm_Enabled'): continue
                j[k[2:] if k.startswith('m_') else k] = self.w.value(fn, x, self)
            return j
        if t.endswith('Effector2D'):
            e = {'t': t}
            for k, x in r.items():
                if k in ('m_GameObject',): continue
                e[k[2:] if k.startswith('m_') else k] = self.w.value(fn, x, self)
            return e
        if t == 'AudioSource':
            clip = r.get('m_Resource') or r.get('m_audioClip')
            snd = None
            if clip and clip['m_PathID']:
                a = self.w.asset(fn, clip)
                snd = self.w.assets[a['a']].get('snd') if a else None
            return {'t': 'AS', 'en': en, 'snd': snd, 'vol': fmt(r['m_Volume']), 'pitch': fmt(r['m_Pitch']),
                    'loop': int(r['Loop']), 'awake': int(r['m_PlayOnAwake'])}
        if t == 'Animator':
            return {'t': 'Animator', 'en': en, 'ctrl': self.w.value(fn, r['m_Controller'], self)}
        if t == 'LineRenderer':
            pos = r.get('m_Positions', [])
            return {'t': 'Line', 'en': en, 'pts': [[fmt(q['x']), fmt(q['y'])] for q in pos],
                    'world': int(r.get('m_UseWorldSpace', 1)), 'w': fmt(r['m_Parameters']['widthMultiplier']),
                    'mats': [self.w.value(fn, m, self) for m in r['m_Materials']], 'lay': r['m_SortingLayer'],
                    'ord': r['m_SortingOrder']}
        if t == 'Camera':
            return {'t': 'Camera', 'size': fmt(r['orthographic size'])}
        return {'t': t}

    def fsm(self, d):
        """a PlayMakerFSM: its states, their transitions and actions (CallMethod, Wait, ...)"""
        F = d['fsm']
        out = {'t': 'FSM', 'en': int(bool(d.get('m_Enabled', 1))), 'name': F['name'], 'start': F['startState'], 'states': [],
               'global': [[g['fsmEvent']['name'], g['toState']] for g in F.get('globalTransitions', [])]}
        for s in F['states']:
            ad = s['actionData']
            acts = []
            names = ad['actionNames']
            starts = list(ad['actionStartIndex']) + [len(ad['paramName'])]
            en = bytes.fromhex(ad['actionEnabled']) if isinstance(ad['actionEnabled'], str) else ad['actionEnabled']
            byte = bytes.fromhex(ad['byteData']) if isinstance(ad['byteData'], str) else ad['byteData']
            for ai, an in enumerate(names):
                a = {'a': an.split('.')[-1], 'on': en[ai] if ai < len(en) else 1}
                for pi in range(starts[ai], starts[ai + 1]):
                    pn, pt, pos = ad['paramName'][pi], ad['paramDataType'][pi], ad['paramDataPos'][pi]
                    size = ad['paramByteDataSize'][pi]
                    val = None
                    if pt == 24:      # FsmObject
                        val = self.w.value(self.fn, ad['fsmObjectParams'][pos]['value'], self)
                    elif pt == 18:    # FsmString
                        val = ad['fsmStringParams'][pos]['value']
                    elif pt == 17:    # FsmFloat
                        val = self.fsm_float(byte, pos)
                    elif pt == 23:    # FsmEvent
                        val = ad['stringParams'][pos] if pos < len(ad['stringParams']) else None
                    elif pt == 1:     # bool
                        val = byte[pos] if pos < len(byte) else 0
                    elif pt in (7, 0):  # enum / int
                        val = int.from_bytes(byte[pos:pos + 4], 'little', signed=True) if size >= 4 else 0
                    elif pt == 2:     # float
                        import struct
                        val = fmt(struct.unpack_from('<f', byte, pos)[0]) if size >= 4 else 0
                    elif pt == 3:     # string
                        val = ad['stringParams'][pos] if pos < len(ad['stringParams']) else None
                    else:
                        val = ['?', pt, pos, size]
                    a[pn] = val
                acts.append(a)
            out['states'].append({'n': s['name'], 'tr': [[x['fsmEvent']['name'], x['toState']] for x in s['transitions']],
                                  'acts': acts})
        return out

    def fsm_float(self, byte, pos):
        # FsmFloat in byteData: useVariable (1 byte), then the variable's name (string), then the value
        import struct
        try:
            use = byte[pos]
            n = byte[pos + 1]
            p = pos + 1
            if use:
                return {'var': byte[pos + 2:pos + 2 + n].decode()}
            # (layout: bool useVariable, string name, float value) -- the name is empty when not a variable
            return fmt(struct.unpack_from('<f', byte, p + 1 + n)[0])
        except Exception:
            return None


def physics_settings():
    """Physics2DSettings: gravity, iterations, and which layers collide (bit j of layers[i])"""
    for pid, o in D.files['globalgamemanagers'].objects.items():
        if o.type.name == 'Physics2DSettings':
            r = o.read_typetree()
            return {'gravity': [fmt(r['m_Gravity']['x']), fmt(r['m_Gravity']['y'])], 'vel': r['m_VelocityIterations'],
                    'pos': r['m_PositionIterations'], 'layers': list(r['m_LayerCollisionMatrix']),
                    'bounce': fmt(r['m_BounceThreshold'])}


def tag_name(t):
    # Unity's tag ids: 0..19 the built-in ones, 20000 on the project's own
    if t >= 20000: t = t - 20000 + 20
    return TAGS[t] if t < len(TAGS) else str(t)


def tags():
    gg = D.files['globalgamemanagers']
    for pid, o in gg.objects.items():
        if o.type.name == 'TagManager':
            r = o.read_typetree()
            return ['Untagged', 'Respawn', 'Finish', 'EditorOnly', 'MainCamera', 'Player', 'GameController'] + \
                   [''] * 13 + list(r['tags'])
    return []


def convert_level(n):
    w = Writer(os.path.join(OUT, 'level%d' % n))
    s = Scene(w, 'level%d' % n)
    data = s.data
    data['assets'] = w.assets
    data['prefabs'] = w.prefabs
    pages = w.pack()
    json.dump(data, open(os.path.join(w.out, 'level.json'), 'w'), separators=(',', ':'))
    print('level%d: %d objects, %d symbols, %d pages, %d assets, %d prefabs, %d sounds' % (
        n, len(data['gos']), len(w.syms), pages, len(w.assets), len(w.prefabs), len(w.sounds)), flush=True)


COMMON_DATA = {'PlayerArtData', 'PlayerSkinData', 'BodyMoveData', 'BodyJumpData', 'HealthHeartArtData'}


def convert_common():
    """the player (PlayerSkin1) and what resources.assets gives the levels"""
    w = Writer(os.path.join(OUT, 'common'))
    f = D.files['resources.assets']
    want = set(sys.argv[5].split(',')) if len(sys.argv) > 5 else {'PlayerSkin1'}
    prefabs = {}
    for pid, o in f.objects.items():
        if o.type.name == 'GameObject':
            nm = o.read().m_Name
            if nm in want:
                prefabs[nm] = Scene(w, 'resources.assets', root_go=pid).data
    # the ScriptableObjects the game finds itself (its databases): the player's data, art and first skin
    named = {}
    for fn in ('resources.assets', 'sharedassets0.assets'):
        for pid, o in D.files[fn].objects.items():
            if o.type.name != 'MonoBehaviour': continue
            r = o.read(check_read=False)
            if r.m_GameObject.m_PathID: continue
            sc = D.script_of(fn, o)
            if not sc or sc[0] not in COMMON_DATA: continue
            if sc[0] == 'PlayerSkinData' and r.m_Name != 'Player_01': continue
            named['%s/%s' % (sc[0], r.m_Name)] = w.asset(fn, {'m_FileID': 0, 'm_PathID': pid})
    # the game's own sounds (Master Audio's groups in its first scene): effects, and the music (streamed, so smaller)
    for pid, o in D.files['sharedassets0.assets'].objects.items():
        if o.type.name == 'AudioClip':
            nm = o.read().m_Name
            if nm in ('menuChristmas', 'get_achievement', 'get_medal'): continue
            w.sound('sharedassets0.assets', pid, 32000 if nm.startswith(('game', 'boss', 'menu')) else 48000)
    data = {'prefabs': prefabs, 'named': named, 'assets': w.assets, 'sub': w.prefabs, 'physics': physics_settings()}
    pages = w.pack()
    json.dump(data, open(os.path.join(w.out, 'level.json'), 'w'), separators=(',', ':'))
    print('common: %s, %d symbols, %d pages' % (sorted(prefabs), len(w.syms), pages))


if __name__ == '__main__':
    APK, DUMP, OUT = sys.argv[1], sys.argv[2], sys.argv[3]
    SOUNDS = os.path.join(OUT, 'sounds')
    os.makedirs(SOUNDS, exist_ok=True)
    D = Data(APK, DUMP)
    TAGS = tags()
    rng = sys.argv[4] if len(sys.argv) > 4 else '1-15'
    if rng == 'common':
        convert_common()
    else:
        a, _, b = rng.partition('-')
        for n in range(int(a), int(b or a) + 1):
            convert_level(n)
