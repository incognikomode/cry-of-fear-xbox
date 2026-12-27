"""Install, start and check the Cry of Fear port on an Xbox in Dev Mode. deploy.py <xbox-ip> [shot.png] [--data] [--script lines.txt] [--wait s] [--shots 10,20] [--args "size=1280x720 +map c_start"] [--keep] [--get remote local]
--data uploads the game files made by pack.py to the app's private storage, once; run it again to continue. --keep leaves the game running (its log can only be read once it is closed)."""
import base64, http.cookiejar, http.client, json, os, re, ssl, struct, sys, time, urllib.error, urllib.parse, urllib.request
a = sys.argv[1:]
def opt(n, d=None):
    if n not in a: return d
    i = a.index(n); v = a[i + 1]; del a[i:i + 2]; return v
game = '--data' in a; script, wait, shots, xargs, get = opt('--script'), int(opt('--wait', 25)), opt('--shots'), opt('--args'), opt('--get'); keep = '--keep' in a; re_ = '--reinstall' in a; nolaunch = '--no-launch' in a; a = [x for x in a if not x.startswith('--')]
H = os.path.dirname(os.path.abspath(__file__)); R = os.path.dirname(os.path.dirname(H)); W = os.environ.get('COF_WORK', R + '/work').replace('\\', '/'); B = W + '/build'; ip = a[0]; shot = a[1] if len(a) > 1 else B + '/xbox.png'; base = f'https://{ip}:11443'
ctx = ssl.create_default_context(); ctx.check_hostname = False; ctx.verify_mode = ssl.CERT_NONE   # Dev Mode uses a self-signed certificate
jar = http.cookiejar.CookieJar(); op = urllib.request.build_opener(urllib.request.HTTPSHandler(context=ctx), urllib.request.HTTPCookieProcessor(jar)); bd = 'cofboundary'; b64 = lambda s: urllib.parse.quote(base64.b64encode(s.encode()).decode(), safe='')
def call(path, data=None, headers=None, method=None, t=30):
    tok = next((c.value for c in jar if c.name == 'CSRF-Token'), ''); q = urllib.request.Request(base + path, data=data, headers={'X-CSRF-Token': tok, **(headers or {})}, method=method)
    try:
        with op.open(q, timeout=t) as r: return r.status, r.read()
    except urllib.error.HTTPError as e: return e.code, e.read()
def pkg(v=''): return next((p for p in json.loads(call('/api/app/packagemanager/packages')[1])['InstalledPackages'] if p['PackageFullName'].startswith('HomeDev.CofXbox_') and (not v or f'_{v}_' in p['PackageFullName'])), None)
def form(name, data): return f'--{bd}\r\nContent-Disposition: form-data; name="{name}"; filename="{name}"\r\nContent-Type: application/octet-stream\r\n\r\n'.encode() + data + f'\r\n--{bd}--\r\n'.encode(), {'Content-Type': f'multipart/form-data; boundary={bd}'}
call('/'); old = pkg(); stop = lambda f: call('/api/taskmanager/app?package=' + b64(f), method='DELETE')
if old: stop(old['PackageFullName'])
want = re.search(r'<Identity[^>]* Version="([^"]+)"', open(B + '/pkg/AppxManifest.xml', encoding='utf8').read())[1]
if old and f'_{want}_' in old['PackageFullName'] and not re_: print('already installed')
else:
    d, h = form('Cof.msix', open(B + '/Cof.msix', 'rb').read()); print('install', *call('/api/app/packagemanager/package?package=Cof.msix', d, h, t=300))
    for _ in range(60):
        time.sleep(1); s, r = call('/api/app/packagemanager/state')
        if s != 204: break
    print('state', s, r.decode(errors='replace').strip()[:300])
for _ in range(30):
    p = pkg(want) or pkg()
    if p and f'_{want}_' in p['PackageFullName']: break
    time.sleep(2)
else: sys.exit('the new version did not appear')
full = p['PackageFullName']; print(full); api = f'/api/filesystem/apps/file?knownfolderid=LocalAppData&packagefullname={full}&path=%5C%5CLocalState'
def put(name, data): d, h = form(name, data); r, b = call(api, d, h, t=900); r in (200, 201, 204) or print(name, r, b[:300]); return r
def read(name): return call(api + '&filename=' + urllib.parse.quote(name), t=120)
def launch(): return call(f"/api/taskmanager/app?appid={b64(p['PackageRelativeId'])}&package={b64(full)}", b'')
if get: s, d = read(get); print(s, len(d)); open(shot, 'wb').write(d); sys.exit()
def add(pak, r, f): d = open(f, 'rb').read(); e = r.encode(); pak += struct.pack('<IQ', len(e), len(d)) + e + d
def names(sub):   # what is there already, with sizes, so that an upload can be continued
    s, d = call(api.replace('/apps/file?', '/apps/files?') + urllib.parse.quote(sub), t=60); return {x['Name'].lower(): x.get('FileSize', 0) for x in json.loads(d).get('Items', [])} if s == 200 else {}
if game:   # made by pack.py
    X = B + '/xdata/cryoffear'; big = []; pak = bytearray(b'CPAK'); F = os.environ['WINDIR'] + '/Fonts/'
    for d, _, N in os.walk(X):
        for n in N: f = d.replace('\\', '/') + '/' + n; big.append(f) if os.path.getsize(f) > 1 << 20 else add(pak, 'cryoffear' + f[len(X):], f)
    for x in ('valve', 'cryoffear'): add(pak, f'{x}/extras.pk3', B + '/xash/3rdparty/extras/extras.pk3')
    for n, f in (('arial', 'arial.ttf'), ('arialbold', 'arialbd.ttf'), ('tahoma', 'tahoma.ttf'), ('tahomabold', 'tahomabd.ttf'), ('verdana', 'verdana.ttf'), ('verdanabold', 'verdanab.ttf'), ('trebuchetms', 'trebuc.ttf'), ('trebuchetmsbold', 'trebucbd.ttf'), ('impact', 'impact.ttf'), ('couriernew', 'cour.ttf'), ('couriernewbold', 'courbd.ttf'), ('timesnewroman', 'times.ttf'), ('lucidaconsole', 'lucon.ttf')):   # this PC's own fonts, so the text looks right
        if os.path.exists(F + f): add(pak, f'fonts/{n}.ttf', F + f)
    for f in big: add(pak, 'cryoffear' + os.path.dirname(f)[len(X):] + '/folder.txt', H + '/xbox.cfg')   # only to make the folders
    launch(); time.sleep(6); stop(full); time.sleep(1)   # the storage folder only exists after a first start
    print('small files', len(pak) >> 20, 'MB', put('aa.pak', bytes(pak + struct.pack('<I', 0)))); launch(); time.sleep(25); stop(full); time.sleep(2); print(read('startup.log')[1].decode(errors='replace')[:600]); have = {}; t0 = time.time(); done = 0
    for f in sorted(big):
        sub = '\\cof\\cryoffear' + os.path.dirname(f)[len(X):].replace('/', '\\'); n = os.path.basename(f); z = os.path.getsize(f); have.setdefault(sub, None)
        if have[sub] is None: have[sub] = names(sub)
        if have[sub].get(n.lower()) == z: continue
        for go in range(3):
            d, h = form(n, open(f, 'rb').read()); s, r = call(api + urllib.parse.quote(sub), d, h, t=900)
            if s in (200, 201, 204): break
            print(n, s, r[:200], flush=True); time.sleep(3)
        else: sys.exit('upload failed')
        done += z
    print(f'{len(big)} big files, {done >> 20} MB sent in {time.time() - t0:.0f} s')
small = bytearray(b'CPAK')   # the settings and the names of the game's code files (the code itself is in the app)
for r, f in (('cryoffear/xbox.cfg', H + '/xbox.cfg'), ('vgui.dll', B + '/uwp/vgui.dll'), ('cryoffear/cl_dlls/hl_amd64.dll', B + '/uwp/hl_amd64.dll'), ('cryoffear/cl_dlls/client_amd64.dll', B + '/uwp/client_amd64.dll')): d = open(f, 'rb').read(); e = r.encode(); small += struct.pack('<IQ', len(e), len(d)) + e + d
for d, _, N in os.walk(B + '/xdata/cryoffear/resource/rml'):
    for n in N: f = d.replace('\\', '/') + '/' + n; e = f[len(B + '/xdata/'):].encode(); z = open(f, 'rb').read(); small += struct.pack('<IQ', len(e), len(z)) + e + z
print('settings', put('zz.pak', bytes(small + struct.pack('<I', 0)))); print('args', put('args.txt', (xargs or '').encode() + b'\n'))
if script: print('script', put('test.txt', open(script, 'rb').read()))
if nolaunch: sys.exit()
print('launch', *launch()); t = time.time(); L = [int(x) for x in shots.split(',')] if shots else [wait]; wait = max(wait, max(L))
def info():
    x = [q for q in json.loads(call('/api/resourcemanager/processes')[1])['Processes'] if q.get('ImageName') == 'Cof.exe']; return x and f"cpu {x[0].get('CPUUsage')} memory {x[0].get('PrivateWorkingSet', 0) >> 20} MB" or 'not running'
for i, x in enumerate(L):
    time.sleep(max(0, t + x - time.time())); s, img = call('/ext/screenshot?download=true', t=60); f = shot if len(L) == 1 else shot.replace('.png', f'{i}.png'); open(f, 'wb').write(img); print(f'{x} s: screenshot {s} {f}', info())
time.sleep(max(0, t + wait - time.time()))
if keep: sys.exit()
stop(full); time.sleep(2)
for n in ('startup.log', 'gl11.log'): s, d = read(n); open(f'{B}/xbox-{n}', 'wb').write(d); print(f'--- {n} {s} {len(d)}'); print('\n'.join(d.decode(errors='replace').splitlines()[-45:]))
s, d = call(api + '%5C%5Ccof&filename=engine.log', t=60); open(f'{B}/xbox-engine.log', 'wb').write(d); print('--- engine.log', s, len(d))
