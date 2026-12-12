# minimal typetree reader with tracing (for finding where a generated tree goes wrong)
import struct
PRIM = {'int': '<i', 'SInt32': '<i', 'UInt32': '<I', 'unsigned int': '<I', 'float': '<f', 'double': '<d', 'SInt64': '<q',
        'UInt64': '<Q', 'SInt16': '<h', 'UInt16': '<H', 'short': '<h', 'UInt8': '<B', 'SInt8': '<b', 'bool': '<?', 'char': '<b', 'long long': '<q'}
class R:
    def __init__(s, b, trace=None): s.b = b; s.p = 0; s.trace = trace
    def align(s): s.p = (s.p + 3) & ~3
def children(L, i):
    lv = L[i].m_Level; out = []; j = i + 1
    while j < len(L) and L[j].m_Level > lv:
        if L[j].m_Level == lv + 1: out.append(j)
        j += 1
    return out
def read(r, L, i, path=''):
    n = L[i]; t = n.m_Type; start = r.p
    if r.trace and n.m_Level <= r.trace[0]: r.trace[1].append((start, n.m_Level, t, path + '.' + n.m_Name))
    if t in PRIM:
        v = struct.unpack_from(PRIM[t], r.b, r.p)[0]; r.p += struct.calcsize(PRIM[t])
    elif t == 'string' and not (i + 3 < len(L) and L[i + 1].m_Type == 'Array' and L[i + 3].m_Type != 'char'):
        sz = struct.unpack_from('<i', r.b, r.p)[0]; r.p += 4
        if sz < 0 or r.p + sz > len(r.b): raise ValueError('bad string size %d at %d (%s)' % (sz, start, path + '.' + n.m_Name))
        v = r.b[r.p:r.p + sz].decode('utf8', 'replace'); r.p += sz; r.align()
    else:
        ch = children(L, i)
        if ch and L[ch[0]].m_Type == 'Array':
            a = ch[0]; ac = children(L, a)
            sz = struct.unpack_from('<i', r.b, r.p)[0]; r.p += 4
            if sz < 0 or sz > 10000000: raise ValueError('bad array size %d at %d (%s)' % (sz, start, path + '.' + n.m_Name))
            if L[ac[1]].m_Type in ('UInt8', 'char') and not children(L, ac[1]):
                v = r.b[r.p:r.p + sz]; r.p += sz
            else:
                v = [read(r, L, ac[1], path + '.' + n.m_Name + '[%d]' % k) for k in range(sz)]
            if L[a].m_MetaFlag & 0x4000: r.align()
        elif t == 'Array':
            raise ValueError('bare array')
        else:
            v = {}
            for c in ch: v[L[c].m_Name] = read(r, L, c, path + '.' + n.m_Name)
    if n.m_MetaFlag & 0x4000: r.align()
    return v
