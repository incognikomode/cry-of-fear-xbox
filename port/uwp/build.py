"""Build the Xbox app and its package: python port/uwp/build.py   (needs port/vsenv.sh; build the game first with port/pc.sh). Output work/build/Cof.msix"""
import os, subprocess, sys, shutil, re, glob
H = os.path.dirname(os.path.abspath(__file__)); R = os.path.dirname(os.path.dirname(H)); W = os.environ.get('COF_WORK', R + '/work').replace('\\', '/'); os.environ['COF_WORK'] = W; B = W + '/build'; O = B + '/uwp'; P = B + '/pkg'; os.makedirs(O, exist_ok=True); os.chdir(H)
def run(*a, cwd=H):
    r = subprocess.run(list(a), cwd=cwd, capture_output=True, text=True, errors='replace'); t = '\n'.join(l[:260] for l in (r.stdout + r.stderr).splitlines() if re.search(r'error|FAILED|missing|warning C4715', l))
    if r.returncode: print(t[:4000] or r.stdout[-2000:]); sys.exit(1)
    return r.stdout
CL = ['cl', '/nologo', '/c', '/O2', '/Z7', '/MT', '/EHsc', '/std:c++20', '/W2', '/wd4244', '/wd4305', '/wd4018', '/wd4996', '/wd4273', '/wd4005', f'/Fo{O}/']; APP = []
gone = ['kernel32', 'user32', 'gdi32', 'advapi32', 'shell32', 'ole32', 'oleaut32', 'uuid', 'libucrt']
def link(out, *a, dll=True, before=()): run('link', '/nologo', '/debug', '/opt:ref', '/subsystem:windows', '/appcontainer', *(['/dll'] if dll else []), f'/out:{O}/{out}', f'/pdb:{O}/{out[:-4]}.pdb', *a, *before, 'WindowsApp.lib', '/defaultlib:ucrt.lib', '/ignore:4217,4286,4049', *('/nodefaultlib:' + g + '.lib' for g in gone))
# the graphics library, as an app part
run(sys.executable, R + '/port/gl11/build.py'); run(*CL, *APP, '/DGL11_APP', '../gl11/gl11.cpp', '../gl11/shaders.cpp', '../gl11/wgl.cpp'); link('opengl32.dll', *(f'{O}/{x}.obj' for x in ('gl11', 'shaders', 'wgl')), f'/def:{B}/gl11/gl.def', 'd3d11.lib', 'dxgi.lib', 'dxguid.lib', 'd3dcompiler.lib')
run(*CL, *APP, f'/I{W}/sdl2/SDL2-2.32.10/include', 'sdl.cpp'); link('SDL2.dll', f'{O}/sdl.obj', f'{O}/opengl32.lib', 'xaudio2.lib')
# w32x: real ones from win32.cpp, the others answer 0, or 1 where 0 would mean success
real = re.findall(r'WINAPI x_(\w+)\(', open('win32.cpp').read()); names = open('stand_ins.txt').read().split(); fail = [n[1:] for n in names if n[0] == '!']; zero = [n for n in names if n[0] != '!']
open(O + '/w32x.def', 'w').write('LIBRARY w32x\nEXPORTS\n' + ''.join(f'  {n}=x_{n}\n' for n in dict.fromkeys(real)) + ''.join(f'  {n}=x_no\n' for n in zero if n not in real) + ''.join(f'  {n}=x_one\n' for n in fail if n not in real))
open(O + '/in6.c', 'w').write('const unsigned char in6addr_any[16];\n'); run(*CL[:4], '/MT', f'/Fo{O}/', O + '/in6.c')
run(*CL, 'win32.cpp'); link('w32x.dll', f'{O}/win32.obj', f'/def:{O}/w32x.def', f'{O}/SDL2.lib')
run(*CL, *APP, 'main.cpp'); link('Cof.exe', f'{O}/main.obj', f'{O}/SDL2.lib', '/stack:16777216', dll=False)
r = subprocess.run([sys.executable, 'link.py'], capture_output=True, text=True); print(r.stdout[-3000:])
if r.returncode: sys.exit(1)
# package
shutil.rmtree(P, ignore_errors=True); os.makedirs(P + '/Assets'); os.makedirs(P + '/shaders')
for f in glob.glob(O + '/*.dll') + [O + '/Cof.exe']: shutil.copy2(f, P)
for f in glob.glob(B + '/shaders/*.cso'): shutil.copy2(f, P + '/shaders')
n = int(open(O + '/number.txt').read()) + 1 if os.path.exists(O + '/number.txt') else 1; open(O + '/number.txt', 'w').write(str(n)); open(P + '/AppxManifest.xml', 'w', encoding='utf8').write(open('AppxManifest.xml', encoding='utf8').read().replace('Version="1.0.0.0"', f'Version="1.0.{n}.0"'))   # a new number each time: the Xbox keeps the app's data only when the number goes up
run('pwsh', '-NoProfile', '-File', 'package.ps1'); print('package', os.path.getsize(B + '/Cof.msix') >> 10, 'KB')
