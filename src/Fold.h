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
struct Mesh { P2 p[COLS][ROWS]; };
/* world: x to the right, z up from the table, y away from us; to pixels of the scene (1500 x 640) */
inline P2 see(float x, float y, float z)
{
    static const float l = std::sqrt(25.f * 25 + 2.38f * 2.38f), fy = 25 / l, fz = -2.38f / l; const float dy = y + 25, dz = z - 6, d = dy * fy + dz * fz, up = dz * fy - dy * fz, k = 1500 * 53 / 36.f; return {750 + k * x / d, 320 - k * up / d};
}
/* how it stands when the bellows is open this far, LEAST to MOST: every fold alike, both sides alike, both boxes with their outer corners on the table */
inline Mesh stand(float o)
{
    const float phi = turnOf(o) / 2, r = longOf(o) / (2 * phi), foot = (r - H) * std::cos(phi) - (BX + .05f) * std::sin(phi) - .10f * std::cos(phi); Mesh m;
    auto col = [&](int c, float a, float x) { static const float Y[ROWS] = {-H, -H, -H, -H, -H, H, H}, Z[ROWS] = {-H - .45f, -H, -H / 3, H / 3, H, H, H + .30f}; for (int j = 0; j < ROWS; ++j) m.p[c][j] = see(x * std::cos(a) + (r + Z[j]) * std::sin(a), Y[j], -x * std::sin(a) + (r + Z[j]) * std::cos(a) - foot); };
    static const float out[5] = {BX + 1.1f, BX, BX * 2 / 3, BX / 3, 0}; for (int i = 0; i < 5; ++i) { col(i, -phi, -out[i]); col(COLS - 1 - i, phi, out[i]); }
    float t = 0; for (int i = 0; i < LINKS; ++i) { col(5 + 2 * i, -phi + 2 * phi * (t + share(i) / 2), 0); t += share(i); if (i + 1 < LINKS) col(6 + 2 * i, -phi + 2 * phi * t, 0); }
    return m;
}
/* One long pull and one long push, nothing else. The engine's air comes and goes with every tone; the instrument is heavy and does not: it glides, and turns round slowly. (Folds that follow one
 * another, hands that move on their own and a jerk with every tone were tried: it looked like a caterpillar.) */
struct Player
{
    float x = 0, v = 0, near = 0, shake = 0, t = 0; bool begun = false;
    void place(float o) { x = near = o; v = shake = 0; begun = true; }
    /* air: how far open the engine is, 0..1. trembling: SHAKE, while it sounds */
    void step(float dt, float air, float trembling)
    {
        const float to = LEAST + (MOST - LEAST) * air; if (!begun) place(to); const int n = std::max(1, (int)std::ceil(dt / .004f)); const float h = dt / (float)n;
        for (int i = 0; i < n; ++i) { constexpr float w = 4.2f; t += h; near += (to - near) * h / .18f; v += ((near - x) * w * w - 2 * w * v) * h; x += v * h; shake += (trembling - shake) * h / .20f; }
    }
    float open() const { return std::clamp(x + .016f * shake * std::sin(2 * PI * 5.7f * t), LEAST, MOST); }
    bool still() const { return std::fabs(v) < .0005f && shake < .004f; }
};
}
