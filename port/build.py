"""Build the 64-bit game code: build.py hl|client [-v]. Only changed files are recompiled."""
import collections, glob, json, os, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__))).replace('\\', '/'); dll = sys.argv[1]; W = os.environ.get('COF_WORK', R + '/work').replace('\\', '/')
O = f'{W}/build/{dll}'; os.makedirs(O, exist_ok=True)
vs = sorted(glob.glob('C:/Program Files*/Microsoft Visual Studio/*/*/VC/Tools/MSVC/*'))[-1]; kits = 'C:/Program Files (x86)/Windows Kits/10/'
kit = sorted(glob.glob(kits + 'Include/10.*'))[-1]; ver = os.path.basename(kit)
env = dict(os.environ, INCLUDE=';'.join([vs + '/include'] + [f'{kit}/{x}' for x in ('ucrt', 'um', 'shared', 'winrt')]), LIB=';'.join([vs + '/lib/x64'] + [f'{kits}Lib/{ver}/{x}/x64' for x in ('ucrt', 'um')]))
d = json.load(open(R + '/port/units.json'))['dlls'][dll]
port = json.load(open(R + '/port/port.json'))[dll]   # what this port leaves out, adds and defines
units = [u for u in d['units'] if u['name'] not in port['skip']] + [{'name': x[:-4], 'source': x} for x in port['add']]
inc = [f'/I{R}/{x}' for x in port['includes'] + [i for i in d['includes'] if i.startswith('src')]]
def obj(u): return f"{O}/{u['name'].replace('/', '_')}.obj"
def stale(u):
    o = obj(u)
    if not os.path.exists(o) or not os.path.exists(o + '.d'): return True
    t = os.path.getmtime(o); return any(not os.path.exists(f) or os.path.getmtime(f) > t for f in [f"{R}/{u['source']}"] + open(o + '.d').read().split('\n') if f)
def one(u):
    a = ['/nologo', '/c', '/O2', '/Ob1', '/GR', '/EHsc', '/MT', '/W3', '/Z7', '/fp:precise', '/showIncludes', '/wd4996'] + ['/D' + x for x in d['defines'] + port['defines'] + u.get('defines', [])] + inc + [f"/I{R}/{x}" for x in u.get('includes', []) if x.startswith('src')] + [x for x in u.get('cflags', []) if x.startswith(('/D', '/std'))]
    p = subprocess.run([vs + '/bin/Hostx64/x64/cl.exe'] + a + ['/Fo' + obj(u), f"{R}/{u['source']}"], env=env, cwd=R, capture_output=True, text=True, errors='replace')
    deps = {l.split('including file:')[1].strip() for l in p.stdout.splitlines() if 'including file:' in l}
    if not p.returncode: open(obj(u) + '.d', 'w').write('\n'.join(x for x in deps if x.replace('\\', '/').lower().startswith(R.lower())))
    elif os.path.exists(obj(u)): os.remove(obj(u))
    return u['name'], p.returncode, '\n'.join(l for l in p.stdout.splitlines() if 'including file:' not in l)
todo = [u for u in units if stale(u)]
with ThreadPoolExecutor(8) as ex: r = list(ex.map(one, todo))
bad = [x for x in r if x[1]]; print(dll, 'units', len(units), 'compiled', len(r), 'failed', len(bad))
for pat, n in ((r'error', 25), (r'C4311|C4302|C4312|C4244: .*ptr|C4477', 30)):
    c = collections.Counter(re.sub(r'^.*[\\/]([^\\/]+\(\d+)', r'\1', l)[:180] for x in r for l in x[2].splitlines() if re.search(pat, l))
    for k in list(c)[:n]: print(' ', k)
    if len(c) > n: print('  ...', len(c) - n, 'more')
if bad: sys.exit(1)
rsp = ['/nologo', '/dll', '/debug', '/machine:x64', '/subsystem:windows', '/opt:ref', '/nodefaultlib:libucrt.lib', '/defaultlib:ucrt.lib', f'/out:{O}/{dll}.dll', f'/pdb:{O}/{dll}.pdb'] + ([f'/def:{R}/{port["def"]}'] if port.get('def') else []) + [obj(u) for u in units] + [x.replace('WORK', W) for x in port['libs']]
open(O + '/link.rsp', 'w').write('\n'.join(f'"{x}"' for x in rsp))
p = subprocess.run([vs + '/bin/Hostx64/x64/link.exe', '@' + O + '/link.rsp'], env=env, capture_output=True, text=True, errors='replace')
c = collections.Counter(re.sub(r'^\S+ : ', '', l)[:200] for l in p.stdout.splitlines() if 'error' in l or 'warning' in l)
for k, n in c.most_common(60): print(n, k)
print('link', 'FAILED' if p.returncode else 'ok ' + str(os.path.getsize(f'{O}/{dll}.dll') // 1024) + ' KB'); sys.exit(p.returncode)
