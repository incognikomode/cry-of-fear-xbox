"""Builds gl11 as a stand-in opengl32.dll for tests on the PC: python port/gl11/build.py   (needs port/vsenv.sh). Writes procs.h, the table of what exists, and exports every classic name; missing ones do nothing."""
import re, subprocess, os, sys
os.chdir(os.path.dirname(os.path.abspath(__file__))); R = os.path.dirname(os.path.dirname(os.getcwd())); W = os.environ.get('COF_WORK', R + '/work').replace('\\', '/'); out = W + '/build/gl11'; os.makedirs(out, exist_ok=True)
src = open('gl11.cpp').read(); have = sorted(set(re.findall(r'\bGLF [^(;{]*?API (gl\w+)\(', src)))
classic = re.findall(r'APIENTRY (gl\w+)', open('C:/Program Files (x86)/Windows Kits/10/Include/10.0.26100.0/um/gl/GL.h').read())
new = '#pragma once\nextern "C" int gl11_stub();\n' + ''.join(f'extern "C" void API {n}();\n' for n in have if n not in classic) + 'static const struct { const char *n; void *f; } glprocs[] = {' + ', '.join(f'{{"{n}", (void *){n}}}' for n in have) + '};\n'
new = re.sub(r'extern "C" void API (gl\w+)\(\);\n', '', new); decl = {}   # real declarations, taken from the definitions
for m in re.finditer(r'\bGLF ([^(;{]*?API )(gl\w+)(\([^{]*?\)) \{', src): decl[m[2]] = f'extern "C" {m[1]}{m[2]}{m[3]};\n'
new = new.replace('static const', ''.join(decl[n] for n in have if n not in classic) + 'static const', 1)
if not os.path.exists('procs.h') or open('procs.h').read() != new: open('procs.h', 'w').write(new)
w = ['CreateContext', 'DeleteContext', 'ShareLists', 'MakeCurrent', 'GetCurrentContext', 'GetCurrentDC', 'GetProcAddress', 'ChoosePixelFormat', 'GetPixelFormat', 'SetPixelFormat', 'DescribePixelFormat', 'SwapBuffers']
open(out + '/gl.def', 'w').write('LIBRARY opengl32\nEXPORTS\n' + ''.join(f'  wgl{n}=w_{n}\n' for n in w) + ''.join(f'  {n}\n' if n in have else f'  {n}=gl11_stub\n' for n in dict.fromkeys(classic + have)) + '  gl11_present\n  gl11_window\n  gl11_paths\n  gl11_cursor\n  gl11_overlay\n')
r = subprocess.run(['cl', '/nologo', '/std:c++20', '/O2', '/Zi', '/MT', '/EHsc', '/W3', '/wd4244', '/wd4305', '/wd4018', '/wd4996', '/wd4273', '/LD', 'gl11.cpp', 'shaders.cpp', 'wgl.cpp', f'/Fo{out}/', f'/Fd{out}/gl11.pdb', f'/Fe{out}/opengl32.dll', '/link', '/DEBUG', '/OPT:REF', '/OPT:ICF', f'/DEF:{out}/gl.def', 'd3d11.lib', 'dxgi.lib', 'dxguid.lib', 'd3dcompiler.lib', 'user32.lib'], capture_output=True, text=True)
print('\n'.join(l[:300] for l in r.stdout.splitlines() if 'error' in l or 'warning' in l)[:5000] or 'gl11 ok'); print(len(have), 'functions'); sys.exit(r.returncode)
