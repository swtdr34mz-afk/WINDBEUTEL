/* listening example: single tones, then a slow bound piece. render OUT.f32 */
#include "../dsp/reeds.h"
#include "../dsp/room.h"
#include <cstdio>
struct Ev { double t; int key; float vel; bool on; };
int main(int c, char **v)
{
    static wb::Reeds reeds; reeds.prepare(48000); wb::Bellows b; b.prepare(reeds, wb::BANDONEON, 48000); pk::Reverb room; room.init(48000); room.set(48000, .20f, .25f, .45f, .42f);
    std::vector<Ev> e; std::vector<std::pair<double, float>> arm; std::vector<double> turns; double t0 = .3; const double q = 60 / 66.;
    auto note = [&](double t, double d, int k, float vel) { e.push_back({t, k, vel, true}); e.push_back({t + d, k, vel, false}); };
    /* alone */
    int solo[4] = {36, 45, 52, 60}; for (int i = 0; i < 4; ++i) { note(t0, 1.75, solo[i], .55f); arm.push_back({t0 - .05, .42f}); arm.push_back({t0 + .8, .78f}); arm.push_back({t0 + 1.7, .5f}); t0 += 2.15; turns.push_back(t0 - .2); }
    t0 += .35;
    struct M { double b, d; int k; float v; };
    static const M mel[] = {{0,2,64,.5f},{2,.5,65,.5f},{2.5,.5,64,.4f},{3,.5,62,.4f},{3.5,.5,60,.4f},{4,1.5,62,.55f},{5.5,.5,60,.4f},{6,1,59,.4f},{7,1,57,.4f},{8,1,56,.5f},{9,1,59,.5f},{10,1.5,62,.55f},{11.5,.5,59,.4f},{12,2.5,57,.45f},{15,.5,64,.5f},{15.5,.5,69,.6f},{16,2.5,65,.7f},{18.5,.5,64,.5f},{19,.5,62,.5f},{19.5,.5,61,.5f},{20,2,64,.6f},{22,1,60,.5f},{23,1,57,.5f},{24,1,57,.5f},{25,1,59,.5f},{26,1,62,.55f},{27,.5,59,.4f},{27.5,.5,56,.4f},{28,4.2,57,.4f}};
    static const M left[] = {{0,3.85,45,.35f},{0,3.85,52,.35f},{4,3.85,41,.35f},{4,3.85,50,.35f},{8,3.85,40,.35f},{8,3.85,47,.35f},{8,3.85,50,.3f},{12,1.9,45,.35f},{12,1.9,52,.35f},{14,1.8,43,.35f},{16,3.85,38,.45f},{16,3.85,45,.4f},{16,3.85,53,.35f},{20,3.85,36,.45f},{20,3.85,45,.4f},{20,3.85,52,.35f},{24,1.95,41,.45f},{24,1.95,48,.35f},{24,1.95,51,.3f},{26,1.95,40,.45f},{26,1.95,47,.35f},{26,1.95,50,.3f},{28,4.2,33,.4f},{28,4.2,45,.4f},{28,4.2,52,.3f}};
    wb::Rng h; for (auto &m : mel) note(t0 + (m.b + .012 * h.bi()) * q, m.d * q + .03, m.k, m.v); for (auto &m : left) note(t0 + (m.b + .008 + .018 * h.bi()) * q, m.d * q, m.k, m.v);
    static const float A[][2] = {{-.1f,.35f},{1.4f,.66f},{2,.55f},{3.8f,.48f},{4,.5f},{5,.72f},{7.8f,.42f},{8,.46f},{10.3f,.80f},{11.9f,.5f},{12,.5f},{13.2f,.62f},{14.6f,.36f},{15,.55f},{15.9f,.78f},{17.2f,.98f},{19.8f,.7f},{20,.72f},{21.2f,.88f},{23.8f,.55f},{24,.55f},{26.2f,.76f},{27.8f,.42f},{28,.42f},{29.2f,.58f},{32.1f,.10f}}; for (auto &a : A) arm.push_back({t0 + a[0] * q, a[1]}); for (float x : {7.93f, 14.75f, 19.93f, 27.93f}) turns.push_back(t0 + x * q);
    const double end = t0 + 32.4 * q + 2.2; std::sort(e.begin(), e.end(), [](const Ev &a, const Ev &b) { return a.t < b.t; }); size_t ei = 0, ai = 0, ti = 0; FILE *f = fopen(v[1], "wb"); const float wet = c > 2 ? (float)atof(v[2]) : .30f; float pk = 0;
    for (long s = 0; s < (long)(end * 48000); s += 16) { const double t = s / 48000.; while (ei < e.size() && e[ei].t <= t) { if (e[ei].on) b.noteOn(e[ei].key, e[ei].vel); else b.noteOff(e[ei].key); ++ei; } while (ai + 1 < arm.size() && arm[ai + 1].first <= t) ++ai; float x = arm[ai].second; if (ai + 1 < arm.size() && t > arm[ai].first) { double y = (t - arm[ai].first) / (arm[ai + 1].first - arm[ai].first); y = y * y * (3 - 2 * y); x += (float)y * (arm[ai + 1].second - x); } b.push(x); if (ti < turns.size() && turns[ti] <= t) { b.change(); ++ti; }
        float L[16] = {}, R[16] = {}; b.run(L, R, 16); for (int i = 0; i < 16; ++i) { float a = 0, d = 0; room.run(L[i], R[i], a, d, 1.f); float o[2] = {L[i] + wet * a, R[i] + wet * d}; pk = std::max({pk, std::fabs(o[0]), std::fabs(o[1])}); fwrite(o, 4, 2, f); } }
    fclose(f); printf("peak %.3f, %.1f s\n", pk, end);
}
