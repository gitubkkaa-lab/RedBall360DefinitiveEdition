# Red Ball 4 (Unity 6, IL2CPP) data reading: the APK's data.unity3d with UnityPy, its MonoBehaviours read with type
# trees made from Il2CppDumper's DummyDll (UnityPy's TypeTreeGenerator), two of the generator's slips fixed, and a
# plain reader (ttread.py) for what UnityPy still can't read.
#
#   APK  the APK unzipped (assets/bin/Data/data.unity3d and its .resource files)
#   DUMP Il2CppDumper's output for its libil2cpp.so and global-metadata.dat (DummyDll/)
import os, sys
import UnityPy
from UnityPy.helpers.TypeTreeGenerator import TypeTreeGenerator
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import ttread

UNITY = '6000.0.67f1'


class Data:
    def __init__(self, apk, dump):
        self.dir = os.path.join(apk, 'assets', 'bin', 'Data')
        env = UnityPy.load(os.path.join(self.dir, 'data.unity3d'))
        self.gen = TypeTreeGenerator(UNITY)
        self.gen.load_local_dll_folder(os.path.join(dump, 'DummyDll'))
        bundle = list(env.files.values())[0]
        self.bundle = bundle
        self.files = {k: v for k, v in bundle.files.items() if hasattr(v, 'objects')}
        self.scripts = {}
        for fn, f in self.files.items():
            for pid, o in f.objects.items():
                if o.type.name == 'MonoScript':
                    s = o.read()
                    self.scripts[(fn, pid)] = (s.m_ClassName, s.m_Namespace, s.m_AssemblyName)
        self._nodes = {}
        self._mb = {}

    def nodes_for(self, sc):
        cls, ns, asm = sc
        key = (asm, ns, cls)
        if key not in self._nodes:
            try:
                n = self.gen.get_nodes_up(asm, f'{ns}.{cls}' if ns else cls)
                L = list(n.traverse())
                for i, x in enumerate(L):
                    # m_Enabled is aligned (the generator leaves the flag out)
                    if x.m_Level == 1 and x.m_Name == 'm_Enabled': x.m_MetaFlag |= 0x4000
                    # a List<string> comes out typed 'string': only a string whose array holds chars is one
                    if x.m_Type == 'string' and i + 3 < len(L) and L[i + 1].m_Type == 'Array' and L[i + 3].m_Type != 'char':
                        x.m_Type = 'vector'
            except Exception:
                n = None
            self._nodes[key] = n
        return self._nodes[key]

    def target(self, fn, ptr):
        """the file a PPtr of file fn points into"""
        fid = ptr['m_FileID'] if isinstance(ptr, dict) else ptr.m_FileID
        if fid == 0: return fn
        f = self.files[fn]
        if fid > len(f.externals): return None
        return os.path.basename(f.externals[fid - 1].path)

    def script_of(self, fn, o):
        r = o.read(check_read=False)
        tgt = self.target(fn, r.m_Script)
        return self.scripts.get((tgt, r.m_Script.m_PathID))

    def read_mb(self, fn, pid):
        """(class, dict) of a MonoBehaviour, or (class, None) when its tree is unknown"""
        key = (fn, pid)
        if key in self._mb: return self._mb[key]
        o = self.files[fn].objects[pid]
        sc = self.script_of(fn, o)
        res = (None, None)
        if sc:
            n = self.nodes_for(sc)
            res = (sc[0], None)
            if n is not None:
                try:
                    res = (sc[0], o.read_typetree(nodes=n, check_read=False))
                except Exception:
                    try:
                        r = ttread.R(o.get_raw_data())
                        res = (sc[0], ttread.read(r, list(n.traverse()), 0))
                    except Exception:
                        pass
        self._mb[key] = res
        return res

    def resource(self, src, off, size):
        """bytes of a .resource / .resS file, on disk or in the bundle"""
        name = os.path.basename(src)
        p = os.path.join(self.dir, name)
        if os.path.exists(p):
            with open(p, 'rb') as fh:
                fh.seek(off)
                return fh.read(size)
        for k, v in self.bundle.files.items():
            if os.path.basename(k) == name:
                v.seek(off) if hasattr(v, 'seek') else None
                b = v.bytes if hasattr(v, 'bytes') else v.read()
                return bytes(b[off:off + size])
        return None
