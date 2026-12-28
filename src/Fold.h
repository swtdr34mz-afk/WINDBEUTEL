/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (WINDBEUTEL) */
/* How the instrument stands and how it moves. The same measures as tools/design/scene.py: two boxes, and between them a chain of
 * fifteen folds and two frames. Every fold has its own width, so the bellows can open from the hands, swing and shiver. */
#pragma once
#include <algorithm>
#include <cmath>

namespace fold {
constexpr float H = 2.3f, BX = 3.30f, PI = 3.14159265f, LEAST = -.5f, MOST = 1.f;
constexpr int LINKS = 17, COLS = 5 + 2 * LINKS - 1 + 5, ROWS = 7;      /* across: five in either box, every fold in two halves; down: below, foot, middle, .., top edge, its back, above */
struct P2 { float x = 0, y = 0; };
inline float turnOf(float o) { return 2 * (13 + 14 * o) * PI / 180; }                  /* how far the bellows is bent */
inline float longOf(float o) { return 2 * 27 * PI / 180 * 8.5f * (.62f + .38f * o); }      /* and how long it is */
inline float share(int i) { return i == 5 || i == 11 ? .055f : (1 - .11f) / 15; }
struct Pose { float open[LINKS]; float bendL = 0, bendR = 0, liftL = 0, liftR = 0, side = 0; void all(float o) { std::fill(open, open + LINKS, o); } };
struct Mesh { P2 p[COLS][ROWS]; };
/* world: x to the right, z up from the table, y away from us; to pixels of the scene (1500 x 640) */
inline P2 see(float x, float y, float z)
{
    static const float l = std::sqrt(25.f * 25 + 2.38f * 2.38f), fy = 25 / l, fz = -2.38f / l; const float dy = y + 25, dz = z - 6, d = dy * fy + dz * fz, up = dz * fy - dy * fz, k = 1500 * 53 / 36.f; return {750 + k * x / d, 320 - k * up / d};
}
inline Mesh stand(const Pose &q)
{
    /* the chain, from the left hand to the right one: for every seam the place on the arc and the direction */
    struct S { float x, z, a; } s[2 * LINKS + 1]; float turn = 0, l[LINKS], t[LINKS]; for (int i = 0; i < LINKS; ++i) { l[i] = share(i) * longOf(q.open[i]); t[i] = share(i) * turnOf(q.open[i]); if (i < 5) t[i] += q.bendL / 5; if (i > 11) t[i] += q.bendR / 5; turn += t[i]; }
    s[0] = {0, 0, -turn / 2}; for (int i = 0; i < 2 * LINKS; ++i) { const float w = l[i / 2] / 2, b = t[i / 2] / 2, m = s[i].a + b / 2, c = w * (1 - b * b / 24); s[i + 1] = {s[i].x + c * std::cos(m), s[i].z - c * std::sin(m), s[i].a + b}; }
    auto at = [&](const S &e, float x, float z) { return P2{e.x + x * std::cos(e.a) + z * std::sin(e.a), e.z - x * std::sin(e.a) + z * std::cos(e.a)}; };
    /* both boxes stand on the table with their outer corners; a jerk lifts one */
    const S &A = s[0], &B = s[2 * LINKS]; const P2 cl = at(A, -BX - .05f, -H - .10f), cr = at(B, BX + .05f, -H - .10f); const float lean = std::atan2(cr.y - cl.y, cr.x - cl.x) - std::atan2(q.liftR - q.liftL, cr.x - cl.x), co = std::cos(lean), si = std::sin(lean), mx = (cl.x + cr.x) / 2, mz = (cl.y + cr.y) / 2;
    Mesh m; auto col = [&](int c, const S &e, float x) {
        static const float Y[ROWS] = {-H, -H, -H, -H, -H, H, H}, Z[ROWS] = {-H - .45f, -H, -H / 3, H / 3, H, H, H + .30f};
        for (int r = 0; r < ROWS; ++r) { const P2 w = at(e, x, Z[r]); const float X = w.x - mx, V = w.y - mz; m.p[c][r] = see(X * co + V * si + q.side, Y[r], V * co - X * si + (q.liftL + q.liftR) / 2); } };
    static const float out[5] = {BX + 1.1f, BX, BX * 2 / 3, BX / 3, 0}; for (int i = 0; i < 5; ++i) { col(i, A, -out[i]); col(COLS - 1 - i, B, out[i]); } for (int i = 1; i < 2 * LINKS; ++i) col(4 + i, s[i], 0);
    return m;
}
/* The two hands. Each is a weight on a spring that follows the air; every tone gives its hand a jerk. The folds follow from the
 * hands to the middle, one after the other. */
struct Player
{
    struct Hand { float x = 0, v = 0, jerk = 0, push = 0, lift = 0, lv = 0; } hand[2]; float node[LINKS] {}, live = 0, shake = 0, t = 0, near = 0, goal = 0, sense = 1; bool begun = false; Pose pose;
    void place(float o) { for (auto &h : hand) { h = {}; h.x = o; } std::fill(node, node + LINKS, o); pose = {}; pose.all(o); near = goal = o; live = shake = 0; begun = true; }
    /* air: how far open the engine is, 0..1. opens: 1 opening, -1 closing. loud 0..1, trembling 0..1, kick: the tones since the last time, left and right; body: how much the player moves */
    void step(float dt, float air, float opens, float loud, float trembling, const float *kick, float body)
    {
        const float to = LEAST + (MOST - LEAST) * air; if (!begun) place(to); for (int k = 0; k < 2; ++k) { hand[k].push = std::min(1.6f, hand[k].push + kick[k]); hand[k].lv += .85f * std::max(0.f, std::min(1.f, kick[k]) - .35f) * body; }
        const int n = std::max(1, (int)std::ceil(dt / .004f)); const float h = dt / (float)n;
        for (int i = 0; i < n; ++i) {
            t += h; near += (to - near) * h / .10f; goal += (near - goal) * h / .10f; sense += (opens - sense) * h / .16f; live += (std::min(1.f, loud * 1.6f) - live) * h / (loud > live ? .25f : .9f); shake += (trembling * live - shake) * h / .10f;
            for (int k = 0; k < 2; ++k) { Hand &q = hand[k]; const Hand &other = hand[1 - k];
                /* a tone: the hand pulls (or presses) hard and then gives in again */
                q.jerk += (q.push - q.jerk) * h / .035f; q.push -= q.push * h / .20f;
                const float tremble = shake * .075f * std::sin(2 * PI * 5.7f * t + (k ? 0.f : .5f)), slow = live * body * .070f * std::sin(t * (k ? 1.55f : 1.13f) + (k ? .4f : 2.1f)), aim = goal + sense * .165f * body * (q.jerk + .35f * other.jerk) + tremble + slow;
                const float w = 2 * PI * (k ? 3.1f : 2.6f); q.v += ((aim - q.x) * w * w - q.v * 2 * .52f * w) * h; q.x += q.v * h;
                q.lv += (-q.lift * 190.f - q.lv * 15.f) * h; q.lift += q.lv * h; if (q.lift < 0) { q.lift = 0; q.lv = std::max(0.f, q.lv); } }
            for (int k = 0; k <= LINKS / 2; ++k) { const float f = h / .022f; if (k == 0) { node[0] += (hand[0].x - node[0]) * f; node[LINKS - 1] += (hand[1].x - node[LINKS - 1]) * f; } else if (k == LINKS / 2) node[k] += ((node[k - 1] + node[k + 1]) / 2 - node[k]) * f; else { node[k] += (node[k - 1] - node[k]) * f; node[LINKS - 1 - k] += (node[LINKS - k] - node[LINKS - 1 - k]) * f; } }
        }
        for (int i = 0; i < LINKS; ++i) { const float o = node[i]; pose.open[i] = o > MOST ? MOST + .06f * std::tanh((o - MOST) / .06f) : o < LEAST ? LEAST + .05f * std::tanh((o - LEAST) / .05f) : o; }
        const float b = live * body; pose.bendL = b * (.050f * std::sin(t * 1.31f) + .020f * std::sin(t * 2.7f + 1)) - .030f * body * hand[0].jerk; pose.bendR = b * (.050f * std::sin(t * 1.13f + 2) + .020f * std::sin(t * 2.3f)) - .030f * body * hand[1].jerk; pose.liftL = hand[0].lift; pose.liftR = hand[1].lift; pose.side = .09f * b * std::sin(t * .83f);
    }
    float mean() const { float s = 0, w = 0; for (int i = 0; i < LINKS; ++i) { s += share(i) * pose.open[i]; w += share(i); } return s / w; }
    bool still() const { return live < .004f && std::fabs(hand[0].v) + std::fabs(hand[1].v) < .002f && hand[0].jerk + hand[1].jerk < .004f && hand[0].lift + hand[1].lift < .0005f; }
};
}
