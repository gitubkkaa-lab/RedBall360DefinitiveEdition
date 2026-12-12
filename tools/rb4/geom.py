"""Polygons for Box2D: a simple polygon cut into convex pieces of at most 8 vertices (b2_maxPolygonVertices)."""
import math

MAXV = 8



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
    if is_convex(pts) and len(pts) <= MAXV: return [pts]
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
                        if len(cand) <= MAXV and is_convex([pts[q] for q in cand]):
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

