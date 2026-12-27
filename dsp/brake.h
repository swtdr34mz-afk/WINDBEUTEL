/* SPDX-License-Identifier: MPL-2.0
 * The last guard before the ears (from DOEDEL) */
#pragma once
#include <vector>
#include <algorithm>
#include <cmath>
namespace pk
{
/* THE BRAKE: the only thing that holds the peaks, at the very end. A low wave has nothing that would cover a fast hand on the volume: every quick move
 * is heard as a crack (test version 2 had one that closed within half a millisecond). So it looks ahead, keeps the loudest peak of the last 60 ms
 * (longer than the lowest wave), and goes there on a round path that ends exactly when the peak arrives. Then it lets go slowly. */
struct Brake {
    static constexpr int STEP = 16; std::vector<float> d[2]; std::vector<double> box[3]; std::vector<float> low; int at = 0, bat = 0, lat = 0, n = 0, count = 0; double sum[3]{}; float now = 1, held = 1, to = 1, rel = .001f, ceil = .8f;
    int look() const { return 3 * n + STEP; }
    void prepare(float sr, float ceiling) { n = std::max(8, (int)(sr * .00266f)); ceil = ceiling; rel = 1 - std::exp(-STEP / (.7f * sr)); low.assign((size_t)((.060f * sr) / STEP) + 1, 1.f); for (auto &x : d) x.assign((size_t)look(), 0.f); clear(); }
    void clear() { for (auto &x : d) std::fill(x.begin(), x.end(), 0.f); std::fill(low.begin(), low.end(), 1.f); for (int i = 0; i < 3; ++i) { box[i].assign((size_t)n, 1.); sum[i] = n; } at = bat = lat = count = 0; now = held = to = 1; }
    float gain() const { return (float)(sum[2] / n); }
    void run(float &l, float &r) {
        const float pk = std::max(std::fabs(l), std::fabs(r)); if (pk * now > ceil) now = ceil / pk;
        if (++count >= STEP) { count = 0; low[(size_t)lat] = now; if (++lat >= (int)low.size()) lat = 0; now = 1; held = *std::min_element(low.begin(), low.end()); to = held < to ? held : to + (held - to) * rel; }
        double g = to; for (int i = 0; i < 3; ++i) { double &o = box[i][(size_t)bat]; sum[i] += g - o; o = g; g = sum[i] / n; } if (++bat >= n) bat = 0;
        std::swap(l, d[0][(size_t)at]); std::swap(r, d[1][(size_t)at]); if (++at >= (int)d[0].size()) at = 0; l *= (float)g; r *= (float)g; }
};
}
