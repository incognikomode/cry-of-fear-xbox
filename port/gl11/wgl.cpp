// The Windows side: lets this library stand in for opengl32.dll on a PC, to test there. The Xbox app calls gl11_window and gl11_present itself.
#include "gl11.h"
#include "procs.h"
static HDC cdc; static HGLRC crc; static int sync = 1; extern "C" IMAGE_DOS_HEADER __ImageBase;
#ifdef GL11_APP
static void size(HDC) {}
#else
static void size(HDC d) { HWND w = WindowFromDC(d); RECT r = {}; GetClientRect(w, &r); if (w) gl11_window(w, 0, r.right, r.bottom); }
#endif
extern "C" { 
HGLRC API w_CreateContext(HDC) { static size_t n = 1; char p[MAX_PATH]; static bool once; if (!once) { once = true; const char *e = getenv("GL11_SHADERS"); GetModuleFileNameA((HMODULE)&__ImageBase, p, MAX_PATH); *strrchr(p, '\\') = 0; strcat(p, "\\shaders"); gl11_paths(p, e ? e : p); } return (HGLRC)n++; }
BOOL API w_DeleteContext(HGLRC c) { if (c == crc) crc = 0; return TRUE; } BOOL API w_ShareLists(HGLRC, HGLRC) { return TRUE; }
BOOL API w_MakeCurrent(HDC d, HGLRC c) { cdc = d; crc = c; if (c && d) size(d); return TRUE; } HGLRC API w_GetCurrentContext() { return crc; } HDC API w_GetCurrentDC() { return cdc; }
static int API swapInterval(int n) { sync = n; return 1; } static int API getInterval() { return sync; } static const char *API extStr(HDC) { return "WGL_EXT_swap_control"; }
PROC API w_GetProcAddress(LPCSTR n) { if (!strcmp(n, "wglSwapIntervalEXT")) return (PROC)swapInterval; if (!strcmp(n, "wglGetSwapIntervalEXT")) return (PROC)getInterval; if (!strcmp(n, "wglGetExtensionsStringARB")) return (PROC)extStr; for (auto &p : glprocs) if (!strcmp(p.n, n)) return (PROC)p.f; size_t l = strlen(n); if (l > 3 && (!strcmp(n + l - 3, "ARB") || !strcmp(n + l - 3, "EXT"))) { std::string b(n, l - 3); for (auto &p : glprocs) if (b == p.n || b + "ARB" == p.n) return (PROC)p.f; } else { std::string b = std::string(n) + "ARB"; for (auto &p : glprocs) if (b == p.n) return (PROC)p.f; } glog("asked for %s: not there\n", n); return 0; }
int API w_ChoosePixelFormat(HDC, const PIXELFORMATDESCRIPTOR *) { return 1; } int API w_GetPixelFormat(HDC) { return 1; } BOOL API w_SetPixelFormat(HDC, int, const PIXELFORMATDESCRIPTOR *) { return TRUE; }
int API w_DescribePixelFormat(HDC, int, UINT n, PIXELFORMATDESCRIPTOR *p) { if (p && n >= sizeof *p) { memset(p, 0, sizeof *p); p->nSize = sizeof *p; p->nVersion = 1; p->dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER; p->cColorBits = 32; p->cRedBits = p->cGreenBits = p->cBlueBits = p->cAlphaBits = 8; p->cRedShift = 0; p->cGreenShift = 8; p->cBlueShift = 16; p->cAlphaShift = 24; p->cDepthBits = 24; p->cStencilBits = 8; } return 1; }
BOOL API w_SwapBuffers(HDC d) { gl11_present(sync ? 1 : 0); size(d); return TRUE; }
int gl11_stub() { return 0; } }
