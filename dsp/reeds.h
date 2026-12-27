/* SPDX-License-Identifier: MPL-2.0
 * WINDBEUTEL - free reeds on one common bellows, all computed. No samples.
 * A reed is a tongue of steel: it needs a moment to swing in, it goes flat a hair when pushed, it has its own small faults.
 * Every key opens two of them, an octave apart. All of them breathe the same air. */
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <algorithm>
#include <vector>
#include <complex>
namespace wb
{
constexpr float TAU = 6.28318530718f;
struct Rng { uint32_t s = 0x1234567u; float uni() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float)(s >> 8) * (1.f / 16777216.f); } float bi() { return 2 * uni() - 1; } };
inline float lerpAt(const float *x, const float *y, int n, float v) { if (v <= x[0]) return y[0]; for (int i = 1; i < n; ++i) if (v < x[i]) return y[i - 1] + (y[i] - y[i - 1]) * (v - x[i - 1]) / (x[i] - x[i - 1]); return y[n - 1]; }
inline float db(float d) { return std::pow(10.f, d * .05f); }

/* measured: what the tongue gives (over the number of the overtone) and what the wooden box makes of it (over the frequency) */
static const float SK[11] = {0, 1, 1.585f, 2, 2.585f, 3.17f, 3.70f, 4.32f, 4.91f, 5.49f, 6.49f}, SV[11] = {0, -6.f, -3.2f, -5.f, -4.8f, -4.6f, -6.9f, -14.2f, -22.8f, -27.f, -39.f};
static const float BF[20] = {40, 60, 80, 110, 160, 220, 300, 400, 520, 680, 880, 1150, 1500, 2000, 2700, 3600, 4800, 6500, 9000, 13000}, BV[20] = {-6, -1.5f, .5f, 1.5f, 6.8f, 10.4f, 11.5f, 15.5f, 14.3f, 11, 9.6f, 5, 6, 1.3f, -4.2f, -4.8f, -5.6f, -8.8f, -15, -31};

using C = std::complex<float>;
inline void fft(std::vector<C> &a, bool inv)
{
    const size_t n = a.size(); for (size_t i = 1, j = 0; i < n; ++i) { size_t b = n >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) std::swap(a[i], a[j]); }
    for (size_t l = 2; l <= n; l <<= 1) { const double w = (inv ? 1 : -1) * 6.283185307179586 / (double)l; for (size_t k = 0; k < l / 2; ++k) { const C z((float)std::cos(w * (double)k), (float)std::sin(w * (double)k)); for (size_t i = k; i < n; i += l) { const C u = a[i], v = a[i + l / 2] * z; a[i] = u + v; a[i + l / 2] = u - v; } } }
    if (inv) for (auto &x : a) x /= (float)n;
}

struct Reeds   /* every tongue, at four pressures, for the opening and the closing bellows (they are different tongues) */
{
    static constexpr int N = 4096, LO = 24, HI = 112, PR = 4; std::vector<float> t; float sr = 0;
    const float *at(int key, int dir, int p) const { return &t[(size_t)(((std::clamp(key, LO, HI) - LO) * 2 + dir) * PR + p) * (N + 1)]; }
    void prepare(float s)
    {
        if (sr == s) return;
        sr = s; t.assign((size_t)(HI - LO + 1) * 2 * PR * (N + 1), 0.f); std::vector<C> a(N), c(N);
        for (int key = LO; key <= HI; ++key) for (int dir = 0; dir < 2; ++dir) {
            const float f = 440.f * std::exp2((key - 69) / 12.f); const int K = std::min(N / 2 - 1, (int)(std::min(14500.f, .45f * s) / f)); std::vector<float> own((size_t)K + 1); Rng r; r.s = (uint32_t)(key * 2 + dir + 11) * 2654435761u; r.uni(); r.uni();
            for (int k = 1; k <= K; ++k) own[(size_t)k] = (r.bi() + r.bi()) * (k < 3 ? 1.2f : 2.9f);
            float norm = 1;
            for (int p = PR - 1; p >= 0; --p) {
                const float push = (float)p / (PR - 1); std::vector<float> g((size_t)K + 1); double loud = 0;
                for (int k = 1; k <= K; ++k) { const float lk = std::log2((float)k), fk = f * k; float d = lerpAt(SK, SV, 11, lk) + lerpAt(BF, BV, 20, fk) + own[(size_t)k]; d -= (1 - push) * (4.3f * std::log2(1 + k / 5.f) + 1.6f * std::log2(1 + fk / 1800.f)); if (k > 90) d -= (k - 90) * .15f; g[(size_t)k] = db(d); const float w = fk * fk / (fk * fk + 190.f * 190.f) * 1.f / (1 + (fk / 9000.f) * (fk / 9000.f)); loud += (double)(g[(size_t)k] * g[(size_t)k] * w); }
                if (p == PR - 1) norm = .22f / (float)std::sqrt(loud * .5);
                /* the overtones start together, as a puff through the slot does: least possible delay for this spectrum */
                for (int i = 0; i <= N / 2; ++i) { const float x = (float)std::clamp(i, 1, K); const int k = (int)x; float l = std::log(g[(size_t)k]); if (i > K) l -= .02f * (i - K); c[(size_t)i] = c[(size_t)((N - i) % N)] = C(l, 0); }
                fft(c, true); for (int i = 1; i < N / 2; ++i) { c[(size_t)i] *= 2.f; c[(size_t)(N - i)] = 0; } fft(c, false);
                std::fill(a.begin(), a.end(), C()); Rng q; q.s = (uint32_t)(key * 2 + dir + 77) * 2654435761u; q.uni(); q.uni();
                for (int k = 1; k <= K; ++k) { const float ph = c[(size_t)k].imag() + std::min(1.15f, .25f + .06f * k) * q.bi(); const C z = std::polar(g[(size_t)k] * norm * .5f * N, ph); a[(size_t)k] = z; a[(size_t)(N - k)] = std::conj(z); }
                fft(a, true); float *o = const_cast<float *>(at(key, dir, p)); for (int i = 0; i < N; ++i) o[i] = a[(size_t)i].real(); o[N] = o[0];
            }
        }
    }
};

struct Tongue
{
    float ph = 0, e = 0, was = 0, cents = 0, own = 0, drift = 0, gain = 1, tau = .02f; int key = 0; bool on = false;
};
struct Key { int key = -1; bool down = false, live = false; Tongue r[3]; int n = 0; float pal = 0, vel = 1, age = 0, gl = 0, gr = 0, nz = 0, nz2 = 0, k[4][2] = {}, thud = 0; };

/* what one key may open */
struct Register { int n; int oct[3]; float gain[3]; float cents[3]; };
static const Register BANDONEON = {2, {0, 12, 0}, {.74f, 1.f, 0}, {0, 5.f, 0}};

struct Bellows
{
    static constexpr int B = 16; const Reeds *reeds = nullptr; Register reg = BANDONEON; float sr = 48000; std::vector<Key> keys; Rng r;
    float arm = .6f, want = 0, P = 0, sway = 0, sw2 = 0, tremPh = 0, travel = 0, turn = 0, air[4] = {}, nf[2][4] = {}, load = 0; int dir = 0; std::vector<float> box[2]; int bi = 0; float bl[2] = {}; bool breathing = false;
    void prepare(const Reeds &q, float s) { reeds = &q; sr = s; keys.assign(24, {}); for (auto &b : box) b.assign((size_t)(.03f * s), 0.f); }
    void push(float x) { arm = x; }   /* 0..1: how hard the arms work */
    void change() { if (turn <= 0) turn = 1; }   /* the bellows turns round */
    void noteOn(int key, float vel)
    {
        Key *k = nullptr; for (auto &x : keys) if (x.live && x.key == key) k = &x; if (!k) for (auto &x : keys) if (!x.live) { k = &x; break; } if (!k) { k = &keys[0]; for (auto &x : keys) if (x.age > k->age) k = &x; }
        const bool again = k->live && k->key == key; if (!again) *k = {}; k->key = key; k->vel = vel; k->age = 0; k->down = k->live = true; k->n = reg.n;
        for (int i = 0; i < reg.n; ++i) { Tongue &t = k->r[i]; t.key = key + reg.oct[i]; Rng o; o.s = (uint32_t)(t.key * 5 + i + 3) * 2654435761u; o.uni(); o.uni(); const float f = 440.f * std::exp2((t.key - 69) / 12.f);
            t.gain = reg.gain[i] * (1 + .10f * o.bi()); t.cents = reg.cents[i] * std::pow(262.f / f, .35f) * (i ? 1 + .35f * o.bi() : 1) + 1.3f * o.bi(); t.tau = std::clamp(.021f * std::pow(220.f / f, .42f), .007f, .038f) * (1.45f - .75f * vel) * (1 + .18f * r.bi()); if (!again) { t.ph = r.uni(); t.e = 0; } t.e = std::max(t.e, .045f + .06f * vel); t.on = true; t.own = 0; }
        const float side = std::clamp((key - 57) / 26.f, -1.f, 1.f) * .42f + ((key * 7) % 5 - 2) * .03f; k->gl = std::sqrt(.5f * (1 - side)); k->gr = std::sqrt(.5f * (1 + side)); knock(*k, .55f + .45f * vel);
    }
    void noteOff(int key) { for (auto &x : keys) if (x.live && x.down && x.key == key) { x.down = false; knock(x, -.5f); } }
    void knock(Key &k, float g) { k.thud = g > 0 ? g : -g * .7f; for (int i = 0; i < 4; ++i) k.k[i][1] += (g > 0 ? 1.f : -.6f) * std::fabs(g) * (.7f + .6f * r.uni()); }
    void run(float *L, float *R, int n) { for (int i = 0; i < n; i += B) block(L + i, R + i, std::min(B, n - i)); }
    void block(float *L, float *R, int n)
    {
        const float dt = n / sr; int down = 0; float need = 0; for (auto &k : keys) if (k.live) { need += k.pal * std::clamp(std::exp2((60 - k.key) / 24.f), .4f, 2.2f); down += k.down; }
        load += (need - load) * (1 - std::exp(-dt / .03f));
        /* the arms: never quite still; the air is a spring between them and the tongues */
        sway += dt * 2.2f * -sway + std::sqrt(dt) * .85f * r.bi() * 1.7f; sw2 += (sway - sw2) * (1 - std::exp(-dt / .09f)); tremPh += dt * 5.3f; if (tremPh > 1) tremPh -= 1;
        float t = down || load > .05f ? arm : arm * .25f; t *= 1 + .055f * sw2 + .006f * std::sin(TAU * tremPh);
        if (turn > 0) { const float was = turn; turn -= dt / .25f; const float x = 1 - turn; t *= 1 - .93f * std::pow(std::max(0.f, std::sin(TAU * .5f * std::clamp(x, 0.f, 1.f))), 1.5f); if (was > .5f && turn <= .5f) dir ^= 1; }
        t /= 1 + .045f * load; P += (t - P) * (1 - std::exp(-dt / (t < P ? .028f : .045f))); const float p = std::clamp(P, 0.f, 1.2f);
        const float amp = std::pow(p, 1.25f), slow = 1 - std::exp(-dt / .25f); float hiss[B], rush = 0;
        for (int s = 0; s < n; ++s) hiss[s] = r.bi();
        for (auto &k : keys) if (k.live) {
            k.age += dt; k.pal += ((k.down ? 1.f : 0.f) - k.pal) * (1 - std::exp(-dt / (k.down ? .006f : .013f))); rush += k.pal; float tone[B] = {};
            for (int i = 0; i < k.n; ++i) {
                Tongue &q = k.r[i]; const float f0 = 440.f * std::exp2((q.key - 69) / 12.f), hold = std::clamp(p * 2.2f, .25f, 1.15f); 
                if (k.down) q.e += dt / q.tau * hold * q.e * (1 - q.e) * 1.25f; else q.e *= std::exp(-dt / std::clamp(3.2f / f0, .011f, .034f)); q.e = std::min(q.e, 1.f);
                q.drift += slow * (r.bi() * 5.f - q.drift); const float deep = std::clamp((64 - q.key) / 30.f, 0.f, 1.2f);
                const float ce = q.cents + q.drift - (p - .5f) * (2.f + 9.f * deep) - 13.f * (1 - q.e) * (1 - q.e) - (k.down ? 0 : 16.f * (1 - k.pal)), inc = f0 * std::exp2(ce / 1200.f) / sr;
                const float lay = std::clamp(p * (.30f + .70f * q.e), 0.f, .999f) * (Reeds::PR - 1); const int a = (int)lay; const float x = lay - a; const float *A = reeds->at(q.key, dir, a), *Z = reeds->at(q.key, dir, std::min(a + 1, Reeds::PR - 1));
                float g = q.was; const float g1 = q.e * k.pal * q.gain * amp, dg = (g1 - g) / n; q.was = g1;
                for (int s = 0; s < n; ++s) { q.ph += inc; if (q.ph >= 1) q.ph -= 1; const float w = q.ph * Reeds::N; const int j = (int)w; const float y = w - j; const float u = A[j] + (A[j + 1] - A[j]) * y, v = Z[j] + (Z[j + 1] - Z[j]) * y; g += dg; tone[s] += g * (u + (v - u) * x); }
            }
            /* air through the slots: it rides on the swinging of the tongues */
            const float na = k.pal * p * .020f * (1 + 1.6f * std::exp(-k.age / .05f)); static const float KF[4] = {165, 390, 940, 1900}, KD[4] = {.017f, .011f, .006f, .003f}, KG[4] = {.030f, .020f, .011f, .005f};
            for (int s = 0; s < n; ++s) { k.nz += .13f * (hiss[s] - k.nz); k.nz2 += .03f * (k.nz - k.nz2); tone[s] += na * (k.nz - k.nz2) * (.35f + 6.f * std::fabs(tone[s])); }
            float c1[4], d1[4]; for (int i = 0; i < 4; ++i) { c1[i] = 2 * std::sin(.5f * TAU * KF[i] * (1 + .013f * ((k.key * 5) % 11 - 5)) / sr); d1[i] = std::exp(-1.f / (KD[i] * sr)); }
            for (int s = 0; s < n; ++s) { float w = 0; for (int i = 0; i < 4; ++i) { float *z = k.k[i]; z[0] += c1[i] * z[1]; z[1] = (z[1] - c1[i] * z[0]) * d1[i]; w += z[0] * KG[i]; } tone[s] += w * .55f; L[s] += tone[s] * k.gl; R[s] += tone[s] * k.gr; }
            if (!k.down && k.pal < 1e-4f && k.age > .15f) k.live = false;
        }
        /* the box: thin wood close to the ears, two halves that answer each other */
        const float leak = .0011f * p * (1 + .5f * std::min(rush, 4.f)) + (turn > 0 ? .004f * std::sin(TAU * .5f * std::clamp(turn, 0.f, 1.f)) : 0); const int S = (int)box[0].size(); static const float TT[5] = {.0013f, .0031f, .0057f, .0092f, .0148f}, TG[5] = {.30f, -.22f, .24f, .16f, -.13f};
        for (int s = 0; s < n; ++s) {
            for (int c = 0; c < 2; ++c) { float *z = nf[c]; const float h = r.bi(); z[0] += .062f * (h - z[0]); z[1] += .062f * (z[0] - z[1]); z[2] += .012f * (z[1] - z[2]); air[c] = (z[1] - z[2]) * leak * 14.f; }
            L[s] += air[0]; R[s] += air[1]; box[0][(size_t)bi] = L[s]; box[1][(size_t)bi] = R[s]; float e[2] = {0, 0};
            for (int q = 0; q < 5; ++q) for (int c = 0; c < 2; ++c) { int j = bi - (int)(TT[q] * (c ? 1.f : 1.17f) * sr); if (j < 0) j += S; e[c] += TG[q] * box[(q & 1) ? c : 1 - c][(size_t)j]; }
            bl[0] += .34f * (e[0] - bl[0]); bl[1] += .34f * (e[1] - bl[1]); L[s] += bl[0]; R[s] += bl[1]; if (++bi >= S) bi = 0; }
    }
};
}
