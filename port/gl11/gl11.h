// gl11: the part of OpenGL 1.x/2.x that this game uses, drawn with Direct3D 11.
// Everything is drawn into an own picture whose first row is the bottom one, as in OpenGL, so copies between screen and textures need no flipping. It is flipped once, on its way to the window.
#pragma once
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <array>
#include <windows.h>
#undef WINGDIAPI
#define WINGDIAPI
#include <GL/gl.h>
#include "glext.h"
#include <d3d11_1.h>
#include <dxgi1_2.h>
#include <d3dcompiler.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <string>
#include <vector>
#include <unordered_map>
#include <memory>
#define GLF extern "C" __declspec(noinline)
#define API APIENTRY
enum { UNITS = 4, TGT_NONE = 0, TGT_1D, TGT_2D, TGT_RECT, TGT_3D, TGT_CUBE, TGTS };
struct Mat { float m[16]; bool operator==(const Mat &o) const { return !memcmp(this, &o, sizeof *this); } };
struct Env { uint16_t mode, crgb, ca, srgb[3], sa[3], orgb[3], oa[3]; uint8_t scrgb, sca; float color[4]; };
struct Gen { uint16_t mode; float eye[4], obj[4]; };
struct Unit { uint8_t on[TGTS]; uint32_t bind[TGTS]; Env env; uint8_t gen[4]; Gen g[4]; };
struct State {   // what glPushAttrib saves
    Unit u[UNITS]; int active; uint8_t blend, atest, dtest, dmask, cull, stencil, scissor, fog, poff, fp, clip[2], cmask[4]; uint32_t sfac, dfac, afunc; float aref; uint32_t dfunc, cullface, front, pmode;
    uint32_t sfunc, sfail, szfail, szpass; int sref; uint32_t smask, swmask; float pofac, pounits; int vp[4], sc[4]; float dn, df, clearc[4], cleard; int clears; uint32_t fogmode; float fogc[4], fogd, fogs, foge; float color[4]; uint32_t colorp; float tc[UNITS][4]; float cplane[2][4]; uint32_t mmode; float psize;
};
struct Tex { int target = 0, w = 0, h = 0, d = 1, levels = 1, up = 0; uint32_t ifmt = 0; bool color = true, alpha = true, dirty = true; ID3D11Resource *res = nullptr; ID3D11ShaderResourceView *srv = nullptr; ID3D11SamplerState *smp = nullptr; uint32_t minf = GL_NEAREST_MIPMAP_LINEAR, magf = GL_LINEAR, ws = GL_REPEAT, wt = GL_REPEAT, wr = GL_REPEAT; float aniso = 1, bias = 0, border[4] = {}; bool genmip = false, packed = false; DXGI_FORMAT fmt = DXGI_FORMAT_R8G8B8A8_UNORM; };
struct Buf { std::vector<uint8_t> cpu; ID3D11Buffer *b = nullptr; size_t size = 0; bool dirty = false; };
struct Arr { uint8_t on; uint8_t size; uint16_t type; uint8_t norm; int stride; uint32_t buf; const uint8_t *p; };
enum { A_POS, A_COL, A_TC0, A_G0 = A_TC0 + UNITS, ARRS = A_G0 + 3 };
struct Vtx { float p[4]; uint32_t c; float t[UNITS][4]; };
void glog(const char *f, ...);
extern "C" void gl11_window(void *window, int isCore, int w, int h);   // HWND, or the CoreWindow of a Store app
extern "C" void gl11_present(int sync);
extern "C" void gl11_paths(const char *shipped, const char *writable);  // where compiled shaders are kept
extern "C" void gl11_shutdown();
