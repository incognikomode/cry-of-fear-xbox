// Texture compression while loading. BC1 (no alpha, an eighth of the memory) and BC3 for Direct3D level 10, which is what the Xbox gives an app; BC7 for level 11.
// Fast BC7 (mode 6 only: one line through colour+alpha per 4x4 block, 16 steps). A quarter of the memory of plain RGBA.
#pragma once
#include <windows.h>
#undef min
#undef max
#include <emmintrin.h>
#include <algorithm>
#include <cstdint>
#include <vector>
namespace bc7 {
inline float dot(__m128 a, __m128 b) { a = _mm_mul_ps(a, b); a = _mm_add_ps(a, _mm_movehl_ps(a, a)); return _mm_cvtss_f32(_mm_add_ss(a, _mm_shuffle_ps(a, a, 1))); }
inline void block(const uint32_t *s, uint64_t *out) {
    __m128 p[16], mean = _mm_setzero_ps(); const __m128i z = _mm_setzero_si128(); __m128i lo = _mm_set1_epi8(-1), hi = z;
    for (int i = 0; i < 16; i++) { const __m128i v = _mm_cvtsi32_si128((int)s[i]); lo = _mm_min_epu8(lo, v); hi = _mm_max_epu8(hi, v); p[i] = _mm_cvtepi32_ps(_mm_unpacklo_epi16(_mm_unpacklo_epi8(v, z), z)); mean = _mm_add_ps(mean, p[i]); }
    mean = _mm_mul_ps(mean, _mm_set1_ps(1 / 16.f)); const uint32_t L = (uint32_t)_mm_cvtsi128_si32(lo), H = (uint32_t)_mm_cvtsi128_si32(hi); const bool opaque = L >> 24 == 255;
    __m128 a = mean, b = mean;
    if (L != H) {   // direction of the widest spread: a few rounds of the power method on the covariance
        __m128 c[4] = {_mm_setzero_ps(), _mm_setzero_ps(), _mm_setzero_ps(), _mm_setzero_ps()}; for (auto &q : p) { const __m128 d = _mm_sub_ps(q, mean); c[0] = _mm_add_ps(c[0], _mm_mul_ps(d, _mm_shuffle_ps(d, d, 0x00))); c[1] = _mm_add_ps(c[1], _mm_mul_ps(d, _mm_shuffle_ps(d, d, 0x55))); c[2] = _mm_add_ps(c[2], _mm_mul_ps(d, _mm_shuffle_ps(d, d, 0xaa))); c[3] = _mm_add_ps(c[3], _mm_mul_ps(d, _mm_shuffle_ps(d, d, 0xff))); }
        int k = 0; float best = -1; for (int i = 0; i < 4; i++) { alignas(16) float t[4]; _mm_store_ps(t, c[i]); if (t[i] > best) best = t[i], k = i; } __m128 d = c[k];
        for (int r = 0; r < 4; r++) { const float n = dot(d, d); if (n < 1e-12f) break; d = _mm_mul_ps(d, _mm_set1_ps(1 / _mm_cvtss_f32(_mm_sqrt_ss(_mm_set_ss(n))))); d = _mm_add_ps(_mm_add_ps(_mm_mul_ps(c[0], _mm_shuffle_ps(d, d, 0x00)), _mm_mul_ps(c[1], _mm_shuffle_ps(d, d, 0x55))), _mm_add_ps(_mm_mul_ps(c[2], _mm_shuffle_ps(d, d, 0xaa)), _mm_mul_ps(c[3], _mm_shuffle_ps(d, d, 0xff)))); }
        const float n = dot(d, d); if (n > 1e-12f) { d = _mm_mul_ps(d, _mm_set1_ps(1 / _mm_cvtss_f32(_mm_sqrt_ss(_mm_set_ss(n))))); float t0 = 1e9f, t1 = -1e9f; for (auto &q : p) { const float t = dot(_mm_sub_ps(q, mean), d); t0 = std::min(t0, t); t1 = std::max(t1, t); } a = _mm_add_ps(mean, _mm_mul_ps(d, _mm_set1_ps(t0))); b = _mm_add_ps(mean, _mm_mul_ps(d, _mm_set1_ps(t1))); } }
    int e[2][4], pb[2]; __m128 ev[2] = {a, b};   // ends: 7 bits a channel and one shared lowest bit
    for (int n = 0; n < 2; n++) { float be = 1e30f; const __m128 v = _mm_min_ps(_mm_max_ps(ev[n], _mm_setzero_ps()), _mm_set1_ps(255)); __m128 bv = v; for (int q = opaque ? 1 : 0; q < 2; q++) { __m128i i = _mm_cvtps_epi32(_mm_mul_ps(_mm_sub_ps(v, _mm_set1_ps((float)q)), _mm_set1_ps(.5f))); i = _mm_max_epi16(_mm_min_epi16(i, _mm_set1_epi32(127)), z); const __m128 g = _mm_cvtepi32_ps(_mm_or_si128(_mm_slli_epi32(i, 1), _mm_set1_epi32(q))), d = _mm_sub_ps(g, v); const float er = dot(d, d); if (er < be) be = er, pb[n] = q, bv = g, _mm_storeu_si128((__m128i *)e[n], i); } ev[n] = bv; }
    const __m128 d = _mm_sub_ps(ev[1], ev[0]); const float n = dot(d, d), k = n > 0 ? 15 / n : 0; int ix[16]; for (int i = 0; i < 16; i++) ix[i] = std::clamp((int)(dot(_mm_sub_ps(p[i], ev[0]), d) * k + .5f), 0, 15);
    if (ix[0] > 7) { for (int i = 0; i < 4; i++) std::swap(e[0][i], e[1][i]); std::swap(pb[0], pb[1]); for (int &i : ix) i = 15 - i; }
    uint64_t w0 = 0x40, w1 = 0; int at = 7; for (int c = 0; c < 4; c++) for (int j = 0; j < 2; j++, at += 7) { const uint64_t v = (uint64_t)e[j][c]; if (at < 64) { w0 |= v << at; if (at > 57) w1 |= v >> (64 - at); } else w1 |= v << (at - 64); }
    w0 |= (uint64_t)pb[0] << 63; w1 |= (uint64_t)pb[1]; w1 |= (uint64_t)ix[0] << 1; for (int i = 1; i < 16; i++) w1 |= (uint64_t)ix[i] << (4 * i); out[0] = w0; out[1] = w1; }
inline __m128 rgb(uint32_t v) { const __m128i z = _mm_setzero_si128(); return _mm_cvtepi32_ps(_mm_unpacklo_epi16(_mm_unpacklo_epi8(_mm_cvtsi32_si128((int)(v & 0xffffff)), z), z)); }
inline uint64_t block1(const uint32_t *s) {   // colour: 2 ends in 5:6:5 and 2 steps between
    __m128 p[16], mean = _mm_setzero_ps(); for (int i = 0; i < 16; i++) p[i] = rgb(s[i]), mean = _mm_add_ps(mean, p[i]); mean = _mm_mul_ps(mean, _mm_set1_ps(1 / 16.f));
    __m128 c[3] = {_mm_setzero_ps(), _mm_setzero_ps(), _mm_setzero_ps()}; for (auto &q : p) { const __m128 d = _mm_sub_ps(q, mean); c[0] = _mm_add_ps(c[0], _mm_mul_ps(d, _mm_shuffle_ps(d, d, 0x00))); c[1] = _mm_add_ps(c[1], _mm_mul_ps(d, _mm_shuffle_ps(d, d, 0x55))); c[2] = _mm_add_ps(c[2], _mm_mul_ps(d, _mm_shuffle_ps(d, d, 0xaa))); }
    int k = 0; float best = -1; for (int i = 0; i < 3; i++) { alignas(16) float t[4]; _mm_store_ps(t, c[i]); if (t[i] > best) best = t[i], k = i; } __m128 d = c[k], a = mean, b = mean;
    for (int r = 0; r < 3; r++) { const float n = dot(d, d); if (n < 1e-12f) break; d = _mm_mul_ps(d, _mm_set1_ps(1 / _mm_cvtss_f32(_mm_sqrt_ss(_mm_set_ss(n))))); d = _mm_add_ps(_mm_add_ps(_mm_mul_ps(c[0], _mm_shuffle_ps(d, d, 0x00)), _mm_mul_ps(c[1], _mm_shuffle_ps(d, d, 0x55))), _mm_mul_ps(c[2], _mm_shuffle_ps(d, d, 0xaa))); }
    const float n = dot(d, d); if (n > 1e-12f) { d = _mm_mul_ps(d, _mm_set1_ps(1 / _mm_cvtss_f32(_mm_sqrt_ss(_mm_set_ss(n))))); float t0 = 1e9f, t1 = -1e9f; for (auto &q : p) { const float t = dot(_mm_sub_ps(q, mean), d); t0 = std::min(t0, t); t1 = std::max(t1, t); } a = _mm_add_ps(mean, _mm_mul_ps(d, _mm_set1_ps(t0))); b = _mm_add_ps(mean, _mm_mul_ps(d, _mm_set1_ps(t1))); }
    alignas(16) float A[4], B[4]; _mm_store_ps(A, a); _mm_store_ps(B, b); uint64_t out = 0; float be = 1e30f; static const float mx[3] = {31, 63, 31};
    for (int way = 0; way < 2; way++) {   // ends rounded, or rounded outwards (better in smooth areas); keep the closer one
        int e[2][3]; for (int i = 0; i < 3; i++) { const float u = std::clamp(A[i], 0.f, 255.f) * mx[i] / 255, v = std::clamp(B[i], 0.f, 255.f) * mx[i] / 255; const bool up = v >= u; e[0][i] = (int)(way ? (up ? u : u + .999f) : u + .5f); e[1][i] = (int)(way ? (up ? v + .999f : v) : v + .5f); }
        uint32_t c0 = e[1][0] << 11 | e[1][1] << 5 | e[1][2], c1 = e[0][0] << 11 | e[0][1] << 5 | e[0][2]; if (c0 < c1) std::swap(c0, c1); auto wide = [](uint32_t v) { const int r = v >> 11, g = v >> 5 & 63, b = v & 31; return _mm_set_ps(0, float(b << 3 | b >> 2), float(g << 2 | g >> 4), float(r << 3 | r >> 2)); };
        const __m128 q0 = wide(c0), q1 = wide(c1), l = _mm_sub_ps(q1, q0); const float m = dot(l, l), f = m > 0 ? 3 / m : 0; float er = 0; uint32_t ix = 0; static const uint32_t code[4] = {0, 2, 3, 1};
        for (int i = 0; i < 16; i++) { const int t = std::clamp((int)(dot(_mm_sub_ps(p[i], q0), l) * f + .5f), 0, 3); const __m128 g = _mm_sub_ps(_mm_add_ps(q0, _mm_mul_ps(l, _mm_set1_ps(t / 3.f))), p[i]); er += dot(g, g); ix |= code[t] << (2 * i); }
        if (er < be) be = er, out = c0 | (uint64_t)c1 << 16 | (uint64_t)ix << 32; }
    return out; }
inline uint64_t alpha3(const uint32_t *s) { int lo = 255, hi = 0; for (int i = 0; i < 16; i++) { const int a = s[i] >> 24; lo = std::min(lo, a); hi = std::max(hi, a); } uint64_t o = (uint64_t)hi | (uint64_t)lo << 8; if (hi == lo) return o; for (int i = 0; i < 16; i++) { const int t = ((hi - int(s[i] >> 24)) * 14 + (hi - lo)) / (2 * (hi - lo)); o |= (uint64_t)(t == 0 ? 0 : t == 7 ? 1 : t + 1) << (16 + 3 * i); } return o; }
struct Job { const uint32_t *s; int w, h; uint64_t *o; int kind; volatile LONG row; };
inline void rows(Job &j) { const int bw = (j.w + 3) / 4, bh = (j.h + 3) / 4; for (;;) { const int y0 = InterlockedAdd(&j.row, 8) - 8; if (y0 >= bh) return; for (int y = y0; y < std::min(y0 + 8, bh); y++) for (int x = 0; x < bw; x++) { uint32_t t[16]; for (int i = 0; i < 16; i++) t[i] = j.s[std::min(y * 4 + i / 4, j.h - 1) * j.w + std::min(x * 4 + i % 4, j.w - 1)]; const int at = y * bw + x; if (j.kind == 7) block(t, j.o + at * 2); else if (j.kind == 3) j.o[at * 2] = alpha3(t), j.o[at * 2 + 1] = block1(t); else j.o[at] = block1(t); } } }
inline void encode(const uint32_t *s, int w, int h, int kind, std::vector<uint64_t> &o) {
    o.resize((size_t)((w + 3) / 4) * ((h + 3) / 4) * 2); Job j = {s, w, h, o.data(), kind, 0}; PTP_WORK k = w * h >= 65536 ? CreateThreadpoolWork([](PTP_CALLBACK_INSTANCE, void *p, PTP_WORK) { rows(*(Job *)p); }, &j, 0) : 0;
    if (k) for (int i = 0; i < 3; i++) SubmitThreadpoolWork(k); rows(j); if (k) { WaitForThreadpoolWorkCallbacks(k, FALSE); CloseThreadpoolWork(k); } }
}
