"""Make a smaller copy of your own Cry of Fear files for the Xbox (its Dev Mode storage is small): pack.py "<Cry of Fear folder>"
Kept: the main story, the Doctor story, the menu rooms, and every file they, the code or the models name; unknown files stay in too. Left out: co-op, custom and bonus maps with the files only they use.
Textures stored again and again inside the maps go once into shared.wad. Output: work/build/xdata/cryoffear (zips the engine reads, and loose files for what the game opens itself). The game folder is only read."""
import collections, os, re, shutil, struct, sys, zipfile, hashlib
from concurrent.futures import ThreadPoolExecutor
G = (sys.argv[1] if len(sys.argv) > 1 else sys.exit(__doc__)) + '/cryoffear'; SRC = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))) + '/src'; W = os.environ.get('COF_WORK', SRC[:-4] + '/work').replace('\\', '/'); O = W + '/build/xdata/cryoffear'
shutil.rmtree(O, ignore_errors=True); os.makedirs(O); rd = lambda r: open(G + '/' + r, 'rb').read()
files = [os.path.relpath(os.path.join(d, n), G).replace('\\', '/') for d, _, N in os.walk(G) for n in N if not n.lower().endswith(('.dll', '.exe', '.mdmp', '.dmp', '.log', '.pdb', '.psd'))]; files = [f for f in files if f.split('/')[0].lower() not in ('save', 'cgshaders')]
def lump(d, i): o, n = struct.unpack_from('<ii', d, 4 + 8 * i); return d[o:o + n]
MAP = {f[5:-4].lower(): f for f in files if f.lower().endswith('.bsp') and f.count('/') == 1}; E = {}
for m, f in MAP.items(): d = rd(f); t = lump(d, 0); E[m] = t if b'classname' in t else lump(d, 1)   # Blue Shift order in some maps
go = lambda m: {v.decode('latin1').lower() for v in re.findall(rb'"(?:map|doctormap|message)"\s+"([^"]*)"', E[m])} & set(MAP)
story = {m for m in ('c_start', 'c_intro', 'c_doc_city', 'c_game_menu1', 'c_difficulty_settings', 'c_server_settings', 'c_video_stress_test', 'c_loadgame', 'c_unlockables') if m in MAP}; q = list(story)
while q: n = go(q.pop()) - story; story |= n; q += n
P = re.compile(rb'[\w\-./\\ ~!+()&\',#]+?\.(?:wav|mdl|mp3|tga|spr|avi|wad|txt|bmp|res)', re.I); refs = lambda b: {x.decode('latin1').lower().replace('\\', '/').strip().lstrip('/~*#!&').split('/')[-1] for x in P.findall(b)}
used = set(); sent = set()
for d, _, N in os.walk(SRC): used |= set().union(*(refs(open(d + '/' + n, 'rb').read()) for n in N if n.endswith(('.cpp', '.h'))), set())
for f in files:
    if f.lower().endswith(('.txt', '.res', '.cfg', '.lst', '.scr', '.rc', '.gam')) and not f.lower().startswith('maps/'): used |= refs(rd(f))
    if f.lower().endswith('sentences.txt'):
        for w in (l.split('//')[0].split() for l in rd(f).decode('latin1').splitlines()):
            dr = 'vox/'
            for x in w[1:]:
                x = re.sub(r'\(.*?\)', '', x).strip('.,')
                if '/' in x: dr, x = x[:x.rindex('/') + 1], x[x.rindex('/') + 1:]
                sent.add(('sound/' + dr + x + '.wav').lower())
for m in story: used |= refs(E[m])
base = lambda f: f.lower().split('/')[-1]; other = set().union(*(refs(E[m]) for m in MAP if m not in story)); want = lambda f: base(f) in used or f.lower() in sent or (f.lower().endswith('.mdl') and re.sub(r'(t|\d\d)\.mdl$', '.mdl', base(f)) in used); M = [f for f in files if f.lower().endswith('.mdl')]; mref = {f: refs(rd(f)) for f in M}
for f in M: (used if want(f) else other).update(mref[f])
# textures
wads = {}
def wad(n):
    n = n.lower()
    if n not in wads:
        wads[n] = {}; f = next((f for f in files if f.lower() == n), None)
        if f:
            d = rd(f); k, o = struct.unpack_from('<ii', d, 4)
            for i in range(k):
                p, s, _, t, c, _, _, nm = struct.unpack_from('<iiibbbb16s', d, o + 32 * i)
                if t == 0x43 and not c: wads[n].setdefault(nm.split(b'\0')[0].lower(), d[p:p + s])
    return wads[n]
def clean(b):   # exactly the picture, no padding
    w, h, o = struct.unpack_from('<3I', b, 16); n = 40 + w * h // 64 * 85; return b[:n + 2 + 768] if struct.unpack_from('<4I', b, 24) == (40, 40 + w * h, 40 + w * h // 4 * 5, 40 + w * h // 16 * 21) and len(b) >= n + 770 else None
maps = {}; pool = collections.defaultdict(collections.Counter); data = {}
for m in sorted(story):
    d = rd(MAP[m]); t = lump(d, 2); k = struct.unpack_from('<i', t)[0]; off = [x for x in struct.unpack_from(f'<{k}i', t, 4)]; ends = sorted(x for x in off if x >= 0) + [len(t)]; L = []; wl = [w.replace('\\', '/').split('/')[-1] for w in (re.search(rb'"wad"\s+"([^"]*)"', E[m]) or [0, b''])[1].decode('latin1').split(';') if w]
    for x in off:
        if x < 0: L.append(None); continue
        b = t[x:ends[ends.index(x) + 1]]; n = b[:16].split(b'\0')[0].lower(); c = None
        if struct.unpack_from('<I', b, 24)[0]: c = clean(b)
        else: c = next((clean(wad(w)[n]) for w in wl if n in wad(w)), None)
        h = hashlib.md5(c[16:]).digest() if c and n else None
        if h: pool[n][h] += 1; data[h] = c
        L.append((n, h, b))
    maps[m] = (d, L)
best = {n: c.most_common(1)[0][0] for n, c in pool.items()}
def bsp(m):   # the same map with its shared textures taken out
    d, L = maps[m]; head = struct.pack('<i', len(L)); body = b''; off = []
    for x in L:
        if not x: off.append(-1); continue
        n, h, b = x; off.append(4 + 4 * len(L) + len(body))
        if h and best[n] == h: b = b[:24] + bytes(16)
        elif h: b = data[h][:0] + b[:16] + data[h][16:]   # a different picture under the same name stays inside the map
        body += b + bytes(-len(b) % 4)
    lumps = [lump(d, i) for i in range(15)]; lumps[2] = head + struct.pack(f'<{len(L)}i', *off) + body; e = 0 if b'classname' in lumps[0] else 1; lumps[e] = re.sub(rb'("wad"\s+)"[^"]*"', rb'\1"shared.wad"', lumps[e], count=1)
    if b'"wad"' not in lumps[e]: lumps[e] = lumps[e].replace(b'{', b'{\n"wad" "shared.wad"', 1)
    o = 124; tab = b''; out = b''
    for l in lumps: tab += struct.pack('<ii', o, len(l)); p = l + bytes(-len(l) % 4); out += p; o += len(p)
    return d[:4] + tab + out
w = bytearray(b'WAD3' + bytes(8)); tab = b''
for n, h in sorted(best.items()): b = n.ljust(16, b'\0') + data[h][16:]; tab += struct.pack('<iii4b16s', len(w), len(b), len(b), 0x43, 0, 0, 0, n); w += b + bytes(-len(b) % 4)
struct.pack_into('<ii', w, 4, len(best), len(w)); w += tab; print(len(story), 'maps,', len(best), 'shared textures', len(w) >> 20, 'MB')
tn = {n.decode('latin1') for n in best}
def keep(f):
    l = f.lower(); n = base(f); s = n.rsplit('.', 1)[0]
    if l.startswith('maps/'): return s in story
    if l.startswith('mp3/commentary/iam'): return False   # about a bonus map
    if l.endswith('.wad'): return l in ('decals.wad', 'gfx.wad', 'cached.wad', 'tempdecal.wad')
    if l.startswith('gfx/bumpmaps/'): return s in tn or re.sub(r'_[a-z]+$', '', s) in tn or n in used
    return want(f) or n not in other
def loose(f): l = f.lower(); return (l.split('/')[0] not in ('maps', 'gfx', 'models', 'sound', 'sprites') or l.endswith(('.txt', '.res')))
open(f'{O}/shared.wad', 'wb').write(w); K = [f for f in files if keep(f)];   # wads stay outside the zips: the engine reads one texture at a time from them
Z = [f for f in K if not loose(f)]; n = 0; z = None; size = collections.Counter()
for f in K:
    if loose(f): os.makedirs(os.path.dirname(f'{O}/{f}'), exist_ok=True); shutil.copyfile(f'{G}/{f}', f'{O}/{f}'); size['loose ' + f.split('/')[0]] += os.path.getsize(f'{O}/{f}')
shutil.copytree(W + '/recof/tools/dist_extra/cryoffear/resource/rml', O + '/resource/rml', dirs_exist_ok=True)   # the text styles and free fonts of the game code's newer menus
import zlib
def comp(f):
    b = bsp(base(f)[:-4]) if f.lower().endswith('.bsp') else rd(f); c = zlib.compressobj(9, zlib.DEFLATED, -15); return f, b, c.compress(b) + c.flush()
def cat(f): return f.split('/')[0]
# zip files written by hand, so packing can use all the processor's cores
class Zip:
    def __init__(s, p): s.f = open(p, 'wb'); s.d = b''; s.n = 0
    def add(s, name, b, c):
        m = 8 if len(c) < len(b) * 0.97 else 0; c = c if m else b; e = name.encode(); h = struct.pack('<HHHHHIIIHH', 20, 0, m, 0, 0x5a21, zlib.crc32(b), len(c), len(b), len(e), 0); s.d += b'PK\1\2' + struct.pack('<H', 20) + h + struct.pack('<HHHII', 0, 0, 0, 0, s.f.tell()) + e; s.f.write(b'PK\3\4' + h + e + c); s.n += 1
    def end(s): o = s.f.tell(); s.f.write(s.d + b'PK\5\6' + struct.pack('<HHHHIIH', 0, 0, s.n, s.n, len(s.d), o, 0)); s.f.close()
with ThreadPoolExecutor(6) as ex:
    size['shared.wad'] = len(w); L = Z
    for i in range(0, len(L), 64):
        for f, b, c in ex.map(comp, L[i:i + 64]):
            if not z or z.f.tell() + len(c) > 250 << 20: z and z.end(); z = Zip(f'{O}/data{n:02}.pk3'); n += 1
            z.add(f, b, c); size[cat(f)] += min(len(c), len(b))
z.end(); print({k: v >> 20 for k, v in size.most_common() if v >> 20}); print('total', sum(size.values()) >> 20, 'MB in', n, 'zips;', len(K), 'of', len(files), 'files'); open(os.path.dirname(O) + '/maps.txt', 'w').write(' '.join(sorted(story))); open(os.path.dirname(O) + '/left_out.txt', 'w', encoding='utf8').write('\n'.join(f for f in files if not keep(f)))
