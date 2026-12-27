// w32x.dll: the Windows calls that the game's parts make but an Xbox app may not. Most only answer "no". Text drawing is real, with font files instead of Windows' own fonts.
#define WIN32_LEAN_AND_MEAN
#define _CRT_SECURE_NO_WARNINGS
#define NOMINMAX
#include <windows.h>
#include <string>
#include <map>
#include <vector>
#include <stdio.h>
#include <math.h>
#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#include "../../third_party/xash/3rdparty/mainui/font/stb_truetype.h"
extern "C" __declspec(dllimport) int cof_keystate(int vk); extern "C" __declspec(dllimport) void cof_mouse(int *x, int *y); extern "C" __declspec(dllimport) void cof_log(const char *f, ...);
typedef void *P; typedef long long Q;
static std::string dir() { char b[600] = ""; GetEnvironmentVariableA("COF_GAMEDIR", b, sizeof b); return b; }
extern "C" {
// ---- libraries: only the ones in the app's package can be loaded, by name
static HMODULE lib(std::wstring n) { size_t s = n.find_last_of(L"/\\"); if (s != n.npos) n = n.substr(s + 1); HMODULE m = GetModuleHandleW(n.c_str()); if (!m) m = LoadPackagedLibrary(n.c_str(), 0); if (!m) cof_log("library %ls: not loaded (%lu)\n", n.c_str(), GetLastError()); return m; }
HMODULE WINAPI x_LoadLibraryW(LPCWSTR n) { return lib(n); } HMODULE WINAPI x_LoadLibraryExW(LPCWSTR n, HANDLE, DWORD) { return lib(n); } HMODULE WINAPI x_LoadLibraryA(LPCSTR n) { std::string s = n; return lib(std::wstring(s.begin(), s.end())); }
BOOL WINAPI x_FreeLibrary(HMODULE) { return TRUE; }
DWORD WINAPI x_GetModuleFileNameA(HMODULE m, LPSTR o, DWORD n) { std::string d = dir(); if (!m) { d += "\\cof.exe"; } else { wchar_t w[600]; GetModuleFileNameW(m, w, 600); std::wstring s = w; size_t i = s.find_last_of(L'\\'); d += "\\" + std::string(s.begin() + i + 1, s.end()); } if (!n) return 0; strncpy(o, d.c_str(), n); o[n - 1] = 0; return (DWORD)strlen(o); }   // the game looks for its files next to the program
HRESULT WINAPI x_SHGetFolderPathA(HWND, int, HANDLE, DWORD, LPSTR o) { strcpy(o, dir().c_str()); return S_OK; }
// ---- keyboard, mouse
__declspec(dllimport) int cof_asked(int vk);
SHORT WINAPI x_GetAsyncKeyState(int k) { return cof_asked(k) ? (SHORT)0x8000 : 0; } SHORT WINAPI x_GetKeyState(int k) { return cof_keystate(k) ? (SHORT)0x8000 : 0; } BOOL WINAPI x_GetKeyboardState(PBYTE b) { for (int i = 0; i < 256; i++) b[i] = cof_keystate(i) ? 0x80 : 0; return TRUE; }
BOOL WINAPI x_GetCursorPos(LPPOINT p) { int x, y; cof_mouse(&x, &y); p->x = x; p->y = y; return TRUE; } BOOL WINAPI x_SetCursorPos(int, int) { return TRUE; }
UINT WINAPI x_MapVirtualKeyA(UINT, UINT) { return 0; } SHORT WINAPI x_VkKeyScanA(CHAR) { return -1; } int WINAPI x_ToUnicode(UINT, UINT, const BYTE *, LPWSTR, int, UINT) { return 0; }
int WINAPI x_MessageBoxA(HWND, LPCSTR t, LPCSTR, UINT) { cof_log("message: %s\n", t); return IDNO; }
UINT WINAPI x_joyGetNumDevs() { return 0; }
int WINAPI x_GetSystemMetrics(int i) { return i == SM_CXSCREEN ? 1920 : i == SM_CYSCREEN ? 1080 : 0; }
// ---- text drawing into a picture in memory
struct Face { std::vector<uint8_t> d; stbtt_fontinfo f; bool ok = false; };
struct Obj { int t = 0; }; struct Fnt : Obj { Face *f; float sx, sy; int asc, desc, wmax, wavg, bold, em; }; struct Bmp : Obj { uint8_t *p; int w, h; bool up; }; struct Dc : Obj { Fnt *f = 0; Bmp *b = 0; COLORREF c = 0xffffff, bk = 0; int mode = OPAQUE, align = 0, x = 0, y = 0; };
static std::map<std::string, Face> faces;
static Face *face(std::string n) { Face &f = faces[n]; if (f.ok || !f.d.empty()) return f.ok ? &f : 0; f.d.push_back(0); FILE *h = fopen((dir() + "\\fonts\\" + n + ".ttf").c_str(), "rb"); if (!h) return 0; fseek(h, 0, SEEK_END); f.d.resize(ftell(h)); rewind(h); fread(f.d.data(), 1, f.d.size(), h); fclose(h); f.ok = stbtt_InitFont(&f.f, f.d.data(), stbtt_GetFontOffsetForIndex(f.d.data(), 0)); return f.ok ? &f : 0; }
static std::string low(const char *n) { std::string s; for (; n && *n; n++) if (*n != ' ') s += (char)tolower(*n); return s; }
HFONT WINAPI x_CreateFontA(int h, int w, int, int, int weight, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, DWORD, LPCSTR name) {
    std::string n = low(name); Face *f = 0; bool bold = weight >= 600, real = false; if (bold) f = face(n + "bold"), real = f; if (!f) f = face(n); if (!f) { cof_log("font %s is not there, using Arial\n", name); f = face(bold ? "arialbold" : "arial"); real = bold; if (!f) f = face("arial"); } if (!f) return 0;
    Fnt *o = new Fnt; o->t = 1; o->f = f; o->bold = bold && !real; int a, d, g; stbtt_GetFontVMetrics(&f->f, &a, &d, &g); { int os = stbtt__find_table(f->d.data(), f->f.fontstart, "OS/2"); if (os) { auto u = [&](int i) { return f->d[os + i] << 8 | f->d[os + i + 1]; }; if (u(74) + u(76) > 0) a = u(74), d = -u(76); } }   // Windows measures a line by these two numbers
    float s = h > 0 ? (float)h / (a - d) : stbtt_ScaleForMappingEmToPixels(&f->f, (float)(h ? -h : 12)); o->sx = o->sy = s; o->asc = (int)ceilf(a * s - 0.01f); o->desc = (int)ceilf(-d * s - 0.01f); if (h > 0) o->desc = h - o->asc; int x0, y0, x1, y1, adv, lsb; stbtt_GetFontBoundingBox(&f->f, &x0, &y0, &x1, &y1); stbtt_GetCodepointHMetrics(&f->f, 'x', &adv, &lsb); o->wavg = (int)(adv * s + .5f); if (w) o->sx = s * w / (adv * s); o->wmax = (int)ceilf((x1 - x0) * o->sx) + 2; o->em = (int)(s / stbtt_ScaleForMappingEmToPixels(&f->f, 1) + .5f); return (HFONT)o; }
HDC WINAPI x_CreateCompatibleDC(HDC) { Dc *d = new Dc; d->t = 3; return (HDC)d; } BOOL WINAPI x_DeleteDC(HDC d) { delete (Dc *)d; return TRUE; }
BOOL WINAPI x_DeleteObject(HGDIOBJ o) { Obj *p = (Obj *)o; if (!p) return FALSE; if (p->t == 1) delete (Fnt *)p; else if (p->t == 2) { free(((Bmp *)p)->p); delete (Bmp *)p; } return TRUE; }
HGDIOBJ WINAPI x_SelectObject(HDC h, HGDIOBJ o) { Dc *d = (Dc *)h; Obj *p = (Obj *)o; if (!p) return 0; if (p->t == 1) { auto r = d->f; d->f = (Fnt *)p; return r; } auto r = d->b; d->b = (Bmp *)p; return r; }
HBITMAP WINAPI x_CreateDIBSection(HDC, const BITMAPINFO *i, UINT, void **bits, HANDLE, DWORD) { Bmp *b = new Bmp; b->t = 2; b->w = i->bmiHeader.biWidth; b->h = abs(i->bmiHeader.biHeight); b->up = i->bmiHeader.biHeight > 0; b->p = (uint8_t *)calloc(b->w * b->h + 4, 4); *bits = b->p; return (HBITMAP)b; }
COLORREF WINAPI x_SetBkColor(HDC h, COLORREF c) { auto &v = ((Dc *)h)->bk; std::swap(v, c); return c; } COLORREF WINAPI x_SetTextColor(HDC h, COLORREF c) { auto &v = ((Dc *)h)->c; std::swap(v, c); return c; } int WINAPI x_SetBkMode(HDC h, int m) { std::swap(((Dc *)h)->mode, m); return m; } int WINAPI x_SetMapMode(HDC, int) { return MM_TEXT; } UINT WINAPI x_SetTextAlign(HDC h, UINT a) { int o = ((Dc *)h)->align; ((Dc *)h)->align = a; return o; }
BOOL WINAPI x_MoveToEx(HDC h, int x, int y, LPPOINT o) { Dc *d = (Dc *)h; if (o) o->x = d->x, o->y = d->y; d->x = x; d->y = y; return TRUE; }
static void box(Fnt *f, int g, int &a, int &b, int &c, int &y0, int &y1) { int adv, l, x0, x1; stbtt_GetGlyphHMetrics(&f->f->f, g, &adv, &l); stbtt_GetGlyphBitmapBox(&f->f->f, g, f->sx, f->sy, &x0, &y0, &x1, &y1); int w = (int)(adv * f->sx + .5f) + f->bold; a = x0; b = x1 - x0 + f->bold; if (b < 1) a = 0, b = w; c = w - a - b; }
static BOOL abc(HDC h, UINT i, UINT j, LPABC o) { Fnt *f = ((Dc *)h)->f; if (!f) return FALSE; for (; i <= j; i++, o++) { int a, b, c, y, z; box(f, stbtt_FindGlyphIndex(&f->f->f, i), a, b, c, y, z); o->abcA = a; o->abcB = b; o->abcC = c; } return TRUE; }
BOOL WINAPI x_GetCharABCWidthsW(HDC h, UINT i, UINT j, LPABC o) { return abc(h, i, j, o); } BOOL WINAPI x_GetCharABCWidthsA(HDC h, UINT i, UINT j, LPABC o) { return abc(h, i, j, o); } BOOL WINAPI x_GetCharWidth32W(HDC h, UINT i, UINT j, LPINT o) { for (; i <= j; i++) { ABC a; if (!abc(h, i, i, &a)) return FALSE; *o++ = a.abcA + a.abcB + a.abcC; } return TRUE; }
BOOL WINAPI x_GetTextMetricsW(HDC h, LPTEXTMETRICW m) { Fnt *f = ((Dc *)h)->f; if (!f) return FALSE; memset(m, 0, sizeof *m); m->tmAscent = f->asc; m->tmDescent = f->desc; m->tmHeight = f->asc + f->desc; m->tmInternalLeading = m->tmHeight - f->em; m->tmAveCharWidth = f->wavg; m->tmMaxCharWidth = f->wmax; m->tmWeight = 400; m->tmFirstChar = 32; m->tmLastChar = 0xffff; m->tmPitchAndFamily = TMPF_TRUETYPE | TMPF_VECTOR | TMPF_FIXED_PITCH; return TRUE; }
BOOL WINAPI x_ExtTextOutW(HDC h, int x, int y, UINT, const RECT *, LPCWSTR s, UINT n, const INT *) { Dc *d = (Dc *)h; Fnt *f = d->f; Bmp *m = d->b; if (!f || !m) return FALSE; if (d->align & TA_UPDATECP) x = d->x, y = d->y; static std::vector<uint8_t> g;
    for (; n--; s++) { int gi = stbtt_FindGlyphIndex(&f->f->f, *s), a, b, c, y0, y1; box(f, gi, a, b, c, y0, y1); if (d->mode == OPAQUE) for (int j = 0; j < f->asc + f->desc; j++) for (int i = 0; i < a + b + c; i++) { int px = x + i, py = y + j; if (px < 0 || py < 0 || px >= m->w || py >= m->h) continue; uint8_t *o = m->p + ((m->up ? m->h - 1 - py : py) * m->w + px) * 4; o[0] = d->bk >> 16 & 255; o[1] = d->bk >> 8 & 255; o[2] = d->bk & 255; o[3] = 0; }   // the letters are drawn one over the other: wipe first
        int w = b, hh = y1 - y0; if (w > 0 && hh > 0) { g.assign(w * hh, 0); stbtt_MakeGlyphBitmap(&f->f->f, g.data(), w - f->bold, hh, w, f->sx, f->sy, gi); if (f->bold) for (int j = 0; j < hh; j++) for (int i = w - 1; i > 0; i--) g[j*w+i] = std::max(g[j*w+i], g[j*w+i-1]);
            for (int j = 0; j < hh; j++) for (int i = 0; i < w; i++) { int px = x + a + i, py = y + f->asc + y0 + j; if (px < 0 || py < 0 || px >= m->w || py >= m->h) continue; uint8_t *o = m->p + ((m->up ? m->h - 1 - py : py) * m->w + px) * 4; int v = g[j*w+i]; for (int k = 0; k < 3; k++) { int t = d->c >> (16 - k * 8) & 255; o[k] = (uint8_t)((t * v + o[k] * (255 - v)) / 255); } o[3] = 255; } } x += a + b + c; }
    if (d->align & TA_UPDATECP) d->x = x; return TRUE; }
DWORD WINAPI x_GetGlyphOutlineW(HDC h, UINT ch, UINT fmt, LPGLYPHMETRICS g, DWORD n, LPVOID out, const MAT2 *) {   // one letter as a picture with 65 shades, rows padded to 4 bytes
    Fnt *f = ((Dc *)h)->f; if (!f || (fmt != GGO_GRAY8_BITMAP && fmt != GGO_METRICS)) return GDI_ERROR; int gi = stbtt_FindGlyphIndex(&f->f->f, ch), a, b, c, y0, y1; box(f, gi, a, b, c, y0, y1); int hh = y1 - y0; bool none = hh < 1; if (none) hh = 0; g->gmBlackBoxX = none ? 1 : b; g->gmBlackBoxY = none ? 1 : hh; g->gmptGlyphOrigin.x = a; g->gmptGlyphOrigin.y = -y0; g->gmCellIncX = (short)(a + b + c); g->gmCellIncY = 0; if (fmt == GGO_METRICS || none) return 0;
    int row = (b + 3) & ~3; DWORD need = row * hh; if (!out || !n) return need; if (n < need) return GDI_ERROR; std::vector<uint8_t> t(row * hh); stbtt_MakeGlyphBitmap(&f->f->f, t.data(), b - f->bold, hh, row, f->sx, f->sy, gi); if (f->bold) for (int j = 0; j < hh; j++) for (int i = b - 1; i > 0; i--) t[j*row+i] = std::max(t[j*row+i], t[j*row+i-1]); auto *o = (uint8_t *)out; for (DWORD i = 0; i < need; i++) o[i] = (uint8_t)((t[i] * 64 + 127) / 255); return need; }
int WINAPI x_EnumFontFamiliesExA(HDC, LPLOGFONTA f, FONTENUMPROCA p, LPARAM a, DWORD) { ENUMLOGFONTEXA e = {}; NEWTEXTMETRICEXA t = {}; e.elfLogFont = *f; strcpy((char *)e.elfFullName, f->lfFaceName); return p(&e.elfLogFont, (TEXTMETRICA *)&t, TRUETYPE_FONTTYPE, a); }
// ---- everything else: not on this machine
Q x_no() { return 0; } Q x_one() { return 1; }
}
