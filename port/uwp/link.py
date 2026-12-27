"""Link the game's parts once more as Xbox app parts: link.py [names]. Same objects as the PC build; Windows calls an app may not make come from w32x.dll (win32.cpp)."""
import json, os, subprocess, sys, re, collections
H = os.path.dirname(os.path.abspath(__file__)); R = os.path.dirname(os.path.dirname(H)); W = os.environ.get('COF_WORK', R + '/work').replace('\\', '/'); B = W + '/build'; O = B + '/uwp'; os.makedirs(O, exist_ok=True); L = json.load(open(H + '/links.json')); want = sys.argv[1:]
for d in ('hl', 'client'): L[d + '_amd64.dll'] = [l.strip().strip('"') for l in open(f'{B}/{d}/link.rsp')]
gone = {'kernel32.lib', 'user32.lib', 'gdi32.lib', 'advapi32.lib', 'shell32.lib', 'ole32.lib', 'oleaut32.lib', 'winmm.lib', 'wsock32.lib', 'dbghelp.lib', 'psapi.lib', 'bcrypt.lib', 'ws2_32.lib', 'opengl32.lib', 'sdl2.lib', 'winspool.lib', 'comdlg32.lib', 'uuid.lib', 'odbc32.lib', 'odbccp32.lib', 'crypt32.lib', 'iphlpapi.lib'}; bad = 0
ps = []
for out, a in L.items():
    if want and out.split('.')[0] not in want: continue
    b = []
    for x in a:
        y = x.lower()
        if os.path.basename(y) in gone or y.startswith(('/out:', '/implib:', '/pdb:', '/subsystem', '/nologo', '/dll', '/debug', '/incremental')): continue
        b.append(x)
    x = [B + '/uwp/w32x.lib', B + '/uwp/in6.obj']
    b = ['/nologo', '/dll', '/debug', '/opt:ref', '/subsystem:windows', '/appcontainer', f'/out:{O}/{out}', f'/implib:{O}/{out[:-4]}.lib', f'/pdb:{O}/{out[:-4]}.pdb'] + b + x + [B + '/uwp/WindowsApp.lib' if 0 else 'WindowsApp.lib', B + '/uwp/SDL2.lib' if os.path.exists(B + '/uwp/SDL2.lib') else W + '/sdl2/SDL2-2.32.10/lib/x64/SDL2.lib', B + '/uwp/opengl32.lib', '/nodefaultlib:libucrt.lib', '/defaultlib:ucrt.lib', '/ignore:4217,4286,4049'] + ['/nodefaultlib:' + g for g in sorted(gone)]
    r = f'{O}/{out}.rsp'; open(r, 'w').write('\n'.join(f'"{x}"' for x in b)); ps.append((out, subprocess.Popen(['link', '@' + r], cwd=B + '/xash', stdout=subprocess.PIPE, text=True, errors='replace')))
miss = collections.defaultdict(set)
for out, p in ps:
    t = p.communicate()[0]; bad |= p.returncode; other = []
    for l in t.splitlines():
        m = re.search(r'unresolved external symbol (?:"[^"]*" \()?(\S+?)\)?(?: referenced|$)', l)
        if m: miss[m[1].replace('__imp_', '')].add(out)
        elif 'error' in l and 'LNK1120' not in l: other.append(l[:200])
    print(out, 'FAILED' if p.returncode else f'ok {os.path.getsize(O + "/" + out) >> 10} KB', *other[:5], sep='\n   ' if other else ' ')
if miss: print(len(miss), 'missing:'); [print('  ', k, *(x.split('.')[0] for x in sorted(v))) for k, v in sorted(miss.items())]
sys.exit(1 if bad else 0)
