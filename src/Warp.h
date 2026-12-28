/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (WINDBEUTEL) */
/* Draws the instrument in any posture: the two rendered places on either side of it are both bent to where it stands now and
 * only then mixed. So no edge is ever seen twice, and what is printed on a fold stays on that fold. Pixels are premultiplied. */
#pragma once
#include "Fold.h"
#include <cstdint>
#include <vector>
#if defined(__SSE2__) || defined(_M_X64)
#include <emmintrin.h>
#elif defined(__ARM_NEON) || defined(_M_ARM64)
#include <arm_neon.h>
#endif

namespace warp {
/* a pixel as four numbers with room to calculate */
#if defined(__SSE2__) || defined(_M_X64)
struct Px { __m128i v; };
inline Px wide(uint32_t p) { return {_mm_unpacklo_epi8(_mm_cvtsi32_si128((int)p), _mm_setzero_si128())}; }
inline uint32_t narrow(Px a) { return (uint32_t)_mm_cvtsi128_si32(_mm_packus_epi16(a.v, a.v)); }
inline Px mix(Px a, Px b, uint32_t f) { return {_mm_srli_epi16(_mm_add_epi16(_mm_add_epi16(_mm_mullo_epi16(a.v, _mm_set1_epi16((short)(256 - f))), _mm_mullo_epi16(b.v, _mm_set1_epi16((short)f))), _mm_set1_epi16(128)), 8)}; }      /* f 0..256 */
inline Px sum(Px a, Px b) { return {_mm_add_epi16(a.v, b.v)}; }
inline uint32_t solid(Px a) { return (uint32_t)_mm_extract_epi16(a.v, 3) & 0xffff; }
inline Px four(const uint32_t *p, int w, uint32_t f, uint32_t g)
{
    const __m128i z = _mm_setzero_si128(), r = _mm_set1_epi16(128), a = _mm_unpacklo_epi8(_mm_loadl_epi64((const __m128i *)p), z), b = _mm_unpacklo_epi8(_mm_loadl_epi64((const __m128i *)(p + w)), z), c = _mm_srli_epi16(_mm_add_epi16(_mm_add_epi16(_mm_mullo_epi16(a, _mm_set1_epi16((short)(256 - g))), _mm_mullo_epi16(b, _mm_set1_epi16((short)g))), r), 8); return mix({c}, {_mm_unpackhi_epi64(c, c)}, f);
}
#elif defined(__ARM_NEON) || defined(_M_ARM64)
struct Px { uint16x4_t v; };
inline Px wide(uint32_t p) { return {vget_low_u16(vmovl_u8(vreinterpret_u8_u32(vdup_n_u32(p))))}; }
inline uint32_t narrow(Px a) { return vget_lane_u32(vreinterpret_u32_u8(vqmovn_u16(vcombine_u16(a.v, a.v))), 0); }
inline Px mix(Px a, Px b, uint32_t f) { return {vrshr_n_u16(vmla_n_u16(vmul_n_u16(a.v, (uint16_t)(256 - f)), b.v, (uint16_t)f), 8)}; }
inline Px sum(Px a, Px b) { return {vadd_u16(a.v, b.v)}; }
inline uint32_t solid(Px a) { return vget_lane_u16(a.v, 3); }
inline Px four(const uint32_t *p, int w, uint32_t f, uint32_t g)
{
    const uint16x8_t a = vmovl_u8(vreinterpret_u8_u32(vld1_u32(p))), b = vmovl_u8(vreinterpret_u8_u32(vld1_u32(p + w))), c = vrshrq_n_u16(vmlaq_n_u16(vmulq_n_u16(a, (uint16_t)(256 - g)), b, (uint16_t)g), 8); return mix({vget_low_u16(c)}, {vget_high_u16(c)}, f);
}
#else
struct Px { uint64_t v; };
inline Px wide(uint32_t p) { return {((uint64_t)(p & 0xff00ff00u) << 24) | (p & 0x00ff00ffu)}; }
inline uint32_t narrow(Px a) { return (uint32_t)((a.v >> 24) & 0xff00ff00u) | (uint32_t)(a.v & 0x00ff00ffu); }
inline Px mix(Px a, Px b, uint32_t f) { return {((a.v * (256 - f) + b.v * f + 0x0080008000800080ull) >> 8) & 0x00ff00ff00ff00ffull}; }
inline Px sum(Px a, Px b) { return {a.v + b.v}; }
inline uint32_t solid(Px a) { return (uint32_t)(a.v >> 48); }
inline Px four(const uint32_t *p, int w, uint32_t f, uint32_t g) { return mix(mix(wide(p[0]), wide(p[1]), f), mix(wide(p[w]), wide(p[w + 1]), f), g); }
#endif
/* o over what lies there already */
inline void lay(uint32_t &o, Px q) { const uint32_t a = solid(q); if (a >= 255) o = narrow(q); else if (a > 0) o = narrow(sum(q, mix(wide(o), wide(0), a + (a >> 7)))); }
struct Layer      /* a rendered cut-out; x, y: where it lies on the scene, in its own pixels */
{
    int w = 0, h = 0; float x = 0, y = 0; std::vector<uint32_t> px; std::vector<uint8_t> weight, mark;      /* weight: only the lights and the buttons. mark: only the instrument itself: 1 + the group that lies over it here, 0 none */
    Px at(int u, int v) const { const int i = u >> 16, j = v >> 16; if ((unsigned)i >= (unsigned)(w - 1) || (unsigned)j >= (unsigned)(h - 1)) return wide(0); return four(&px[(size_t)(j * w + i)], w, (uint32_t)(u >> 8) & 255, (uint32_t)(v >> 8) & 255); }      /* 16.16 */
};
constexpr int EXTRA = 4, GROUPS = 20;      /* the glow left and right, the ends left and right; two lights and eighteen rows of buttons */
struct Place { fold::Mesh mesh; Layer body, extra[EXTRA]; };      /* mesh: how it stood there, in pixels of the scene */
struct Canvas { uint32_t *p = nullptr; int stride = 0, w = 0, h = 0; };      /* stride in pixels */

/* a: the place before, b: the one behind, m 0..1 between them (by column). level: how strong each group is; only the rows from top to bottom */
inline void draw(const Canvas &c, const fold::Mesh &to, const Place &a, const Place *b, const float *m, const float *level, int top, int bottom)
{
    using namespace fold; constexpr float F = 65536.f; uint32_t lv[GROUPS]; for (int i = 0; i < GROUPS; ++i) lv[i] = (uint32_t)(256 * std::clamp(level[i], 0.f, 1.f) + .5f);
    auto tri = [&](const int (*n)[2]) {
        P2 d[3]; for (int i = 0; i < 3; ++i) d[i] = to.p[n[i][0]][n[i][1]]; const float det = (d[1].x - d[0].x) * (d[2].y - d[0].y) - (d[2].x - d[0].x) * (d[1].y - d[0].y); if (std::fabs(det) < 1e-4f) return;
        const float y0 = std::min({d[0].y, d[1].y, d[2].y}), y1 = std::max({d[0].y, d[1].y, d[2].y}); const int from = std::max(top, (int)std::ceil(y0 - .5f)), last = std::min(bottom - 1, (int)std::ceil(y1 - .5f) - 1); if (from > last) return;
        /* where a pixel of the canvas comes from: one plane each for u and v */
        struct Plane { float o, x, y; float operator()(float X, float Y) const { return o + X * x + Y * y; } }; auto plane = [&](float p0, float p1, float p2) { const float gx = ((p1 - p0) * (d[2].y - d[0].y) - (p2 - p0) * (d[1].y - d[0].y)) / det, gy = ((p2 - p0) * (d[1].x - d[0].x) - (p1 - p0) * (d[2].x - d[0].x)) / det; return Plane{p0 - gx * d[0].x - gy * d[0].y, gx, gy}; };
        struct Src { const Place *q; Plane u, v; } s[2]; int ns = 0; const float mm = (m[n[0][0]] + m[n[1][0]] + m[n[2][0]]) / 3; uint32_t mi = b ? (uint32_t)(256 * std::clamp(mm, 0.f, 1.f) + .5f) : 0; if (mi < 12) mi = 0; else if (mi > 244) mi = 256;
        for (const Place *q : {&a, b}) if (q && !(q == &a ? mi == 256 : mi == 0)) { const P2 *e[3]; for (int i = 0; i < 3; ++i) e[i] = &q->mesh.p[n[i][0]][n[i][1]]; auto &z = s[ns++]; z.q = q; z.u = plane(e[0]->x, e[1]->x, e[2]->x); z.v = plane(e[0]->y, e[1]->y, e[2]->y); }
        for (int y = from; y <= last; ++y) {
            const float Y = (float)y + .5f; float x0 = 1e9f, x1 = -1e9f; for (int i = 0; i < 3; ++i) { const P2 *p = &d[i], *q = &d[(i + 1) % 3]; if (p->y > q->y || (p->y == q->y && p->x > q->x)) std::swap(p, q); if (Y < p->y || Y >= q->y) continue; const float x = p->x + (q->x - p->x) * ((Y - p->y) / (q->y - p->y)); x0 = std::min(x0, x); x1 = std::max(x1, x); }
            const int l = std::max(0, (int)std::ceil(x0 - .5f)), r = std::min(c.w - 1, (int)std::ceil(x1 - .5f) - 1); if (l > r) continue; uint32_t *o = c.p + (ptrdiff_t)y * c.stride + l; const float X = (float)l + .5f; int u[2], v[2], du[2], dv[2];
            for (int i = 0; i < ns; ++i) { const Layer &q = s[i].q->body; u[i] = (int)((s[i].u(X, Y) - q.x - .5f) * F); v[i] = (int)((s[i].v(X, Y) - q.y - .5f) * F); du[i] = (int)(s[i].u.x * F); dv[i] = (int)(s[i].v.x * F); }
            for (int x = l; x <= r; ++x, ++o) {
                Px w[2] = {wide(0), wide(0)}; for (int i = 0; i < ns; ++i) { const Layer &q = s[i].q->body; const int I = u[i] >> 16, J = v[i] >> 16;
                    if ((unsigned)I < (unsigned)(q.w - 1) && (unsigned)J < (unsigned)(q.h - 1)) { const size_t at = (size_t)(J * q.w + I); w[i] = four(&q.px[at], q.w, (uint32_t)(u[i] >> 8) & 255, (uint32_t)(v[i] >> 8) & 255); if (const int g = q.mark[at]; g > 0 && lv[g - 1] > 0) { const Layer &e = s[i].q->extra[g < 3 ? g - 1 : 2 + (g - 3) / 9]; const int eu = u[i] + (int)((q.x - e.x) * F), ev = v[i] + (int)((q.y - e.y) * F), X_ = eu >> 16, Y_ = ev >> 16; if ((unsigned)X_ < (unsigned)(e.w - 1) && (unsigned)Y_ < (unsigned)(e.h - 1)) w[i] = mix(w[i], e.at(eu, ev), (e.weight[(size_t)(Y_ * e.w + X_)] * lv[g - 1] + 128) >> 8); } }
                    u[i] += du[i]; v[i] += dv[i]; }
                lay(*o, ns == 2 ? mix(w[0], w[1], mi) : w[0]);
            }
        }
    };
    for (int i = 0; i + 1 < COLS; ++i) for (int j = 0; j + 1 < ROWS; ++j) { const int t[2][3][2] = {{{i, j}, {i + 1, j}, {i + 1, j + 1}}, {{i, j}, {i + 1, j + 1}, {i, j + 1}}}; tri(t[0]); tri(t[1]); }
}
}
