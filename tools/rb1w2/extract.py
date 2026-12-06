#!/usr/bin/env python3
"""Takes Red Ball 1's World 2 out of the Unity edition's Android build (its assets/bin/Data folder): the 16
"LevelNWorld2" scenes, the prefabs their scripts make, the tk2d sprite collections and animations they draw with,
and the physics materials. Writes source/rb1w2 (JSON and the collections' textures), which convert.py turns into
data/rb1w2.

Needs UnityPy and TypeTreeGeneratorAPI (pip), which read the scripts' fields from the build's Managed DLLs.
usage: extract.py <apk>/assets/bin/Data <source/rb1w2>
"""
import json, os, re, sys
import UnityPy
from UnityPy.helpers.TypeTreeGenerator import TypeTreeGenerator
from UnityPy.streams import EndianBinaryReader

D, OUT = sys.argv[1], sys.argv[2]
os.makedirs(os.path.join(OUT, 'scenes'), exist_ok=True)
os.makedirs(os.path.join(OUT, 'colls'), exist_ok=True)

# the split asset files joined
groups = {}
for f in os.listdir(D):
    m = re.match(r'(.*)\.split(\d+)$', f)
    if m: groups.setdefault(m.group(1), []).append((int(m.group(2)), f))
for base, parts in groups.items():
    if not os.path.exists(os.path.join(D, base)):
        with open(os.path.join(D, base), 'wb') as o:
            for _, f in sorted(parts): o.write(open(os.path.join(D, f), 'rb').read())

names = [f for f in os.listdir(D) if '.split' not in f and os.path.isfile(os.path.join(D, f)) and f != 'settings.xml']
env = UnityPy.load(*[os.path.join(D, f) for f in names])
gen = TypeTreeGenerator('5.3.4f1')
gen.load_local_dll_folder(os.path.join(D, 'Managed'))
env.typetree_generator = gen
files = {os.path.basename(k).lower(): v for k, v in env.files.items()}

# the build's scene list (BuildSettings): World 2 is level23.. (Level1..4World2, Level15World2, Level5..14World2,
# Level16World2)
ORDER = (['Main', 'Credits', 'LevelSelect', 'LevelSelectWorld2', 'AdLevelWorld1', 'AdLevelWorld2'] +
         ['Level%d' % i for i in range(1, 18)] + ['Level%dWorld2' % i for i in [1, 2, 3, 4, 15, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 16]])
TAGS = ['RedBall', 'Spikes', 'DropPlat', 'Rock', 'Platform', 'Parachute', 'FinalFlag', 'AngrySteelBall', 'ShortCutFinalLevel',
        'GateSwitcher']
BUILTIN_TAGS = {0: None, 1: 'Respawn', 2: 'Finish', 3: 'EditorOnly', 5: 'MainCamera', 6: 'Player', 7: 'GameController'}


def tag(t):
    if t is None: return None
    return TAGS[t - 20000] if t >= 20000 else BUILTIN_TAGS.get(t, 't%d' % t)


def resolve(af, p):
    fid, pid = p['m_FileID'], p['m_PathID']
    if pid == 0 or fid < 0 or fid > len(af.externals): return None
    f = af if fid == 0 else files.get(af.externals[fid - 1].path.split('/')[-1].lower())
    return None if f is None else f.objects.get(pid)


_scripts = {}


def script_name(o):
    r = EndianBinaryReader(o.get_raw_data(), endian='<')
    r.read_int(); r.read_long(); r.read_u_byte(); r.align_stream()
    s = resolve(o.assets_file, {'m_FileID': r.read_int(), 'm_PathID': r.read_long()})
    if s is None: return '?'
    k = (s.assets_file.name, s.path_id)
    if k not in _scripts:
        try: _scripts[k] = s.read().m_ClassName
        except Exception: _scripts[k] = '?'
    return _scripts[k]


def tt(o):
    try: return o.read_typetree()
    except Exception as e: return {'ERR': str(e)}


def clean(v, af):
    if isinstance(v, dict):
        if set(v) == {'m_FileID', 'm_PathID'}:
            if v['m_PathID'] == 0: return None
            r = resolve(af, v)
            if r is None: return {'ref': [v['m_FileID'], v['m_PathID']]}
            return {'ref': r.type.name, 'file': os.path.basename(r.assets_file.name), 'id': r.path_id}
        return {k: clean(x, af) for k, x in v.items()}
    if isinstance(v, list): return [clean(x, af) for x in v]
    if isinstance(v, float) and v in (float('inf'), float('-inf')): return 1e30 if v > 0 else -1e30
    return v


def scene(fname):
    af = files[fname]
    gos = {}
    for pid, o in af.objects.items():
        if o.type.name != 'GameObject': continue
        d = tt(o)
        g = gos[pid] = {'name': d['m_Name'], 'tag': tag(d.get('m_Tag')), 'layer': d['m_Layer'], 'active': d['m_IsActive'], 'comps': []}
        for c in d['m_Component']:
            p = c[1] if isinstance(c, (tuple, list)) else (c.get('component') or c.get('second'))
            co = resolve(af, p)
            if co is None: continue
            cd = tt(co)
            t = co.type.name
            if t == 'MonoBehaviour': t = script_name(co)
            cd = {k: v for k, v in cd.items() if k not in ('m_GameObject', 'm_Script', 'm_ObjectHideFlags', 'm_PrefabParentObject', 'm_PrefabInternal')}
            g['comps'].append({'type': t, 'id': co.path_id, **clean(cd, af)})
    return gos


used_colls, used_anims, used_mats = set(), set(), set()


def note(gos):
    for g in gos.values():
        for c in g['comps']:
            if c['type'] in ('tk2dSprite', 'tk2dTextMesh') and c.get('collection'): used_colls.add((c['collection']['file'], c['collection']['id']))
            if c['type'] == 'tk2dSpriteAnimator' and c.get('library'): used_anims.add((c['library']['file'], c['library']['id']))
            if c.get('m_Material') and isinstance(c['m_Material'], dict) and 'file' in c['m_Material']:
                used_mats.add((c['m_Material']['file'], c['m_Material']['id']))
            for v in c.values():
                if isinstance(v, dict) and v.get('ref') == 'GameObject' and not v['file'].startswith('level'): prefab_refs.add(v['file'])


prefab_refs = set()
for i, n in enumerate(ORDER):
    if not n.endswith('World2') or not n.startswith('Level'): continue
    gos = scene('level%d' % i)
    note(gos)
    json.dump(gos, open(os.path.join(OUT, 'scenes', n + '.json'), 'w'), indent=0)
for f in sorted(prefab_refs):
    gos = scene(f)
    note(gos)
    json.dump(gos, open(os.path.join(OUT, 'scenes', 'prefab_%s.json' % f.split('.')[0]), 'w'), indent=0)

# animations (their frames may be in other collections)
anims = {}
for fn, pid in sorted(used_anims):
    d = files[fn].objects[pid].read_typetree()
    clips = []
    for cl in d['clips']:
        frames = []
        for f in cl['frames']:
            co = resolve(files[fn], f['spriteCollection'])
            k = (os.path.basename(co.assets_file.name), co.path_id)
            used_colls.add(k)
            frames.append(['%s:%d' % k, f['spriteId']])
        clips.append({'name': cl['name'], 'fps': cl['fps'], 'loopStart': cl['loopStart'], 'wrap': cl['wrapMode'], 'frames': frames})
    anims['%s:%d' % (fn, pid)] = clips
json.dump(anims, open(os.path.join(OUT, 'anims.json'), 'w'))

colls = {}
for fn, pid in sorted(used_colls):
    o = files[fn].objects[pid]
    d = o.read_typetree()
    tex_ids, texs = [], []
    for i, t in enumerate(d['textures']):
        to = resolve(o.assets_file, t)
        tex_ids.append(None if to is None else (os.path.basename(to.assets_file.name), to.path_id))
        if to is None:
            texs.append(None)
            continue
        tx = to.read()
        p = 'colls/%s_%d_%d.png' % (fn.split('.')[0], pid, i)
        tx.image.save(os.path.join(OUT, p), optimize=True)
        texs.append([p, tx.m_Width, tx.m_Height])
    mats = []
    for m in d['materials']:
        mo = resolve(o.assets_file, m)
        if mo is None:
            mats.append(None)
            continue
        md = mo.read_typetree()
        te = {(k['name'] if isinstance(k, dict) else k): v for k, v in md['m_SavedProperties']['m_TexEnvs']}
        tob = resolve(mo.assets_file, (te.get('_MainTex') or list(te.values())[0])['m_Texture'])
        mats.append(None if tob is None else (os.path.basename(tob.assets_file.name), tob.path_id))
    defs = []
    for sd in d['spriteDefinitions']:
        mid = sd['materialId']
        ti = tex_ids.index(mats[mid]) if mid < len(mats) and mats[mid] in tex_ids else 0
        defs.append({'name': sd['name'], 'tex': ti, 'pos': [[p['x'], p['y']] for p in sd['positions']],
                     'uv': [[p['x'], p['y']] for p in sd['uvs']], 'idx': sd['indices'], 'flipped': sd['flipped']})
    colls['%s:%d' % (fn, pid)] = {'name': d['spriteCollectionName'], 'tex': texs, 'defs': defs}
    print(fn, pid, d['spriteCollectionName'], len(defs))
json.dump(colls, open(os.path.join(OUT, 'colls.json'), 'w'))

mats = {}
for fn, pid in sorted(used_mats):
    d = files[fn].objects[pid].read_typetree()
    mats['%s|%d' % (fn, pid)] = [d['friction'], d['bounciness']]
json.dump(mats, open(os.path.join(OUT, 'materials.json'), 'w'))
print('scenes', len(os.listdir(os.path.join(OUT, 'scenes'))), 'collections', len(colls), 'animations', len(anims), 'materials', len(mats))
