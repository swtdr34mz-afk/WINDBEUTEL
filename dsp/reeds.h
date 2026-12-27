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

/* the box: its resonances */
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

/* what one key may open: tongues so many semitones away, their share, and how far they are tuned off (1 = as MUSETTE says) */
struct Register { int n; int semis[3]; float gain[3]; float off[3]; };
static const Register REG = {3, {0, 12, 12}, {.74f, 1.f, .8f}, {0, 1.f, -1.35f}};

/* the knobs. At these values the bandoneon is the approved example */
struct Set { float musette = .35f, bite = .45f, warm = .5f, wood = .5f, air = .40f, buttons = .30f, breath = .5f, shake = 0, life = .5f, sag = 0, age = 0; };
struct Tongue { float ph = 0, e = 0, was = 0, off = 0, own = 0, fault = 0, drift = 0, gain = 1, tau = .02f; int key = 0; };
struct Key { int key = -1, tag = -1; bool down = false, live = false; Tongue r[3]; int n = 0; float pal = 0, vel = 1, age = 0, wait = 0, gl = 0, gr = 0, nz = 0, nz2 = 0, k[4][2] = {}, bend = 0, push = 0, tuned = 0, sink = 0, lev = 1, weak = 0, flutter = 0, loose = 0; };

struct Bellows
{
    static constexpr int B = 16, KEYS = 32; const Reeds *reeds = nullptr; Set s; float sr = 48000; Key keys[KEYS]; Rng r;
    float arm = .6f, P = 0, sway = 0, sw2 = 0, shakePh = 0, turn = 0, turnBy = 1, nf[2][4] = {}, load = 0, hold = 0, shaking = 0; int dir = 0; std::vector<float> box[2]; int bi = 0; float bl[2] = {}, eq[2][6] = {}; bool idle = true;
    Rng rust; float creak = 0, creakLong = 1, tick = 0, creakAt = 1, wood3[3][2] = {}, gasp = 0;      /* AGE has its own dice: at NEW nothing is any different */
    /* the arms, when nobody leads them: they swell a little into every phrase */
    bool alone = true; float force = .6f, swell = 1, swellTo = 1, since = 9, rest = 9, expr = 1, wheel = 0, travel = .55f;
    void prepare(const Reeds &q, float x) { reeds = &q; sr = x; for (auto &b : box) b.assign((size_t)(.03f * x), 0.f); quiet(); }
    void quiet() { for (auto &k : keys) k = {}; for (auto &b : box) std::fill(b.begin(), b.end(), 0.f); P = load = turn = sway = sw2 = shaking = 0; std::memset(nf, 0, sizeof nf); std::memset(bl, 0, sizeof bl); std::memset(eq, 0, sizeof eq); std::memset(wood3, 0, sizeof wood3); creak = gasp = 0; idle = true; }
    void push(float x) { arm = x; alone = false; }
    void change(float by = 1) { if (turn <= 0) { turn = 1; turnBy = by; } }      /* the bellows turns round */
    bool sounding() const { for (auto &k : keys) if (k.live && k.pal > .02f) return true; return false; }
    int held() const { int n = 0; for (auto &k : keys) n += k.live && k.down; return n; }
    void noteOn(int key, float vel, int tag = -1, float bend = 0, float tuned = 0, float lev = 1, bool leads = true)      /* leads: the arms go by it. The accompaniment does not */
    {
        idle = false; if (tag < 0) tag = key; Key *k = nullptr; for (auto &x : keys) if (x.live && x.tag == tag) k = &x; if (!k) for (auto &x : keys) if (!x.live) { k = &x; break; }
        if (!k) { k = &keys[0]; for (auto &x : keys) if ((x.down ? 0.f : 1e3f) + x.age > (k->down ? 0.f : 1e3f) + k->age) k = &x; }
        /* the arms */
        const int before = held(); if (leads) { if (before == 0) { if (travel > .62f && rest > .10f && alone) { dir ^= 1; travel = 1 - travel; } if (rest > .30f) { swell = 1 - .36f * s.breath; force = .29f + .53f * vel; } } force += (.29f + .53f * vel - force) * (before ? .35f : .8f); swellTo = 1 + s.breath * (.20f + .30f * r.uni()); since = 0; }
        const bool again = k->live && k->key == key && k->tag == tag; if (!again) *k = {}; k->key = key; k->tag = tag; k->vel = vel; k->age = 0; k->down = k->live = true; k->bend = bend; k->tuned = tuned; k->lev = lev; k->n = REG.n; k->wait = s.sag * (.004f + .034f * r.uni()); k->sink = s.sag * (.5f + .5f * r.uni()); { Rng w; w.s = (uint32_t)(key + 7) * 2246822519u; w.uni(); w.uni(); const float x = w.uni(); k->weak = x < .30f ? .5f + 1.6f * x : 0; k->flutter = w.uni(); }      /* always the same keys are the bad ones */
        const float quick = std::exp2(2.2f * (.45f - s.bite));
        for (int i = 0; i < k->n; ++i) { const Register &g = REG; Tongue &t = k->r[i]; t.key = std::clamp(key + g.semis[i], Reeds::LO, Reeds::HI); Rng o; o.s = (uint32_t)(t.key * 5 + i + 3) * 2654435761u; o.uni(); o.uni(); const float f = 440.f * std::exp2((t.key - 69) / 12.f);
            t.gain = g.gain[i] * (1 + .10f * o.bi()); t.off = 5.f * g.off[i] * std::pow(262.f / f, .35f) * (i ? 1 + .35f * o.bi() : 1); t.own = 1.3f * o.bi(); t.fault = o.bi();
            t.tau = std::clamp(.021f * std::pow(220.f / f, .42f), .007f, .038f) * (1.45f - .75f * vel) * (1 + .18f * r.bi()) * quick * (1 + 1.2f * s.sag) * (leads || vel < .5f ? 1 + 2.2f * k->weak * std::max(0.f, s.age - .5f) * 2 : .32f); if (!again) { t.ph = i && g.semis[i] == g.semis[i - 1] ? k->r[i - 1].ph + .05f * r.uni() : r.uni(); t.ph -= std::floor(t.ph); t.e = 0; } t.e = std::max(t.e, leads || vel < .5f ? .045f + .06f * vel : .22f); }      /* (the short tones of the left hand must speak at once) */
        const float side = std::clamp((key - 57) / 26.f, -1.f, 1.f) * .42f + ((key * 7) % 5 - 2) * .03f; k->gl = std::sqrt(.5f * (1 - side)); k->gr = std::sqrt(.5f * (1 + side)); knock(*k, .55f + .45f * vel); if (s.age > .4f) k->loose = .024f + .026f * rust.uni();
    }
    void noteOff(int tag) { for (auto &x : keys) if (x.live && x.down && x.tag == tag) { x.down = false; if (s.age > .4f) x.loose = .020f + .022f * rust.uni(); if (x.wait > 0) x.live = x.pal > 0; else knock(x, -.5f); } }
    void allOff() { for (auto &x : keys) x.down = false; }
    void knock(Key &k, float g) { for (int i = 0; i < 4; ++i) k.k[i][1] += (g > 0 ? 1.f : -.6f) * std::fabs(g) * (.7f + .6f * r.uni()); }
    void run(float *L, float *R, int n) { if (idle) return; for (int i = 0; i < n; i += B) block(L + i, R + i, std::min(B, n - i)); }
    void block(float *L, float *R, int n)
    {
        const float dt = n / sr; int down = 0; float need = 0; bool live = false; for (auto &k : keys) if (k.live) { live = true; need += k.pal * k.lev * std::clamp(std::exp2((60 - k.key) / 24.f), .4f, 2.2f); down += k.down; }
        const float old = s.age * s.age; load += (need - load) * (1 - std::exp(-dt / .03f)); since += dt; rest = down ? 0 : rest + dt;
        if (alone) { swell += (swellTo - swell) * (1 - std::exp(-dt / .55f)); if (since > 1.6f) swellTo += (1 - .10f * s.breath * std::sin(since * 1.1f) - swellTo) * dt * .8f; const float to = (force * swell) * (.16f + .84f * expr); arm += (std::min(1.f, to) - arm) * (1 - std::exp(-dt / .05f)); }
        /* the arms: never quite still; the air is a spring between them and the tongues */
        const float life = 2 * s.life; sway += dt * 2.2f * -sway + std::sqrt(dt) * .85f * r.bi() * 1.7f; sw2 += (sway - sw2) * (1 - std::exp(-dt / .09f)); shaking += (std::clamp(s.shake + wheel, 0.f, 1.f) - shaking) * (1 - std::exp(-dt / .08f)); shakePh += dt * (4.9f + 1.6f * shaking + .25f * life * sw2); if (shakePh > 1) shakePh -= 1;
        float t = down || load > .05f ? arm : arm * .25f * std::exp(-rest * 4); t *= 1 + life * (.055f * sw2 + .006f * std::sin(TAU * shakePh)); { const float w = .5f + .5f * std::sin(TAU * shakePh); t *= 1 - .62f * shaking * w * (1.4f - .4f * w); }
        if (turn > 0) { const float was = turn; turn -= dt / .25f; const float x = 1 - turn; t *= 1 - .93f * turnBy * std::pow(std::max(0.f, std::sin(TAU * .5f * std::clamp(x, 0.f, 1.f))), 1.5f); if (was > .5f && turn <= .5f) { dir ^= 1; travel = 1 - travel; } }
        t /= 1 + (.045f + .035f * old) * load; if (old > 0) { gasp += (rust.bi() - gasp) * (1 - std::exp(-dt / .16f)); t *= 1 + .55f * old * gasp; } P += (t - P) * (1 - std::exp(-dt / (t < P ? .028f : .045f))); const float p = std::clamp(P, 0.f, 1.2f);
        if (alone && turn <= 0) { travel += dt * p * (1 + .7f * old) * std::min(1.f, 2 * load) * (.055f + .020f * std::min(load, 5.f)); if (travel > 1) { travel = 1; change(.35f + .45f * s.breath); } }      /* no air left: round it goes, in the middle of the tone if it must */
        if (s.age > .4f) {
            const bool round_ = turn > 0 && creak <= 0 && creakAt > .4f; creakAt += dt; if (round_ || (p > .2f && load > .3f && rust.uni() < dt * .16f * old)) { creakLong = round_ ? .30f + .25f * rust.uni() : .16f + .16f * rust.uni(); creak = 1; tick = 0; creakAt = 0; } }
        const float slow = 1 - std::exp(-dt / .25f), hissBy = std::pow(s.air / .40f, 1.4f), knockBy = std::pow(s.buttons / .30f, 1.3f), tune = s.musette / .35f, third = std::clamp((s.musette - .45f) / .4f, 0.f, 1.f), bite = std::max(0.f, s.bite - .45f); float hiss[B], rush = 0;
        for (int i = 0; i < n; ++i) hiss[i] = r.bi();
        for (auto &k : keys) if (k.live) {
            if (k.wait > 0) { k.wait -= dt; if (!k.down) k.live = false; if (k.wait > 0) continue; }
            k.age += dt; k.pal += ((k.down ? 1.f : 0.f) - k.pal) * (1 - std::exp(-dt / (k.down ? .006f : .013f))); rush += k.pal; float tone[B] = {}; const float pk_ = std::clamp(p * (1 + .55f * k.push), 0.f, 1.3f), shiver = k.weak > 0 && s.age > .7f ? 1 - 1.1f * (s.age - .7f) / .3f * k.weak * .30f * (.22f + std::exp(-k.age / .7f)) * (1 + std::sin(TAU * k.age * (7.f + 4.f * k.flutter) + 1.5f * gasp)) : 1.f, amp = shiver * std::pow(pk_, 1.25f) * (1 + 1.1f * bite * std::exp(-k.age / .055f)) * k.lev;
            for (int i = 0; i < k.n; ++i) {
                Tongue &q = k.r[i]; const float share = i < 2 ? 1.f : third; if (share <= 0 && q.was <= 0) { q.e = std::min(1.f, q.e + dt * 5); continue; }
                const float f0 = 440.f * std::exp2((q.key + k.bend + k.tuned - 69) / 12.f), hold_ = std::clamp(pk_ * 2.2f, .25f, 1.15f);
                if (k.down) q.e += dt / q.tau * hold_ * q.e * (1 - q.e) * 1.25f; else q.e *= std::exp(-dt / std::clamp(3.2f / f0, .011f, .034f)); q.e = std::min(q.e, 1.f);
                q.drift += slow * (r.bi() * 5.f * life - q.drift); const float deep = std::clamp((64 - q.key) / 30.f, 0.f, 1.2f);
                const float ce = q.own * life + q.off * tune + q.drift - (pk_ - .5f) * (2.f + 9.f * deep) - (13.f + 38.f * k.sink) * (1 - q.e) * (1 - q.e) - 30.f * k.sink * std::exp(-k.age / .09f) - (k.down ? 0 : 16.f * (1 - k.pal)) + s.age * (3.f + 6.f * old) * q.fault * std::pow(262.f / f0, .30f), inc = std::min(.45f, f0 * std::exp2(ce / 1200.f) / sr);
                const float lay = std::clamp(pk_ * (.30f + .70f * q.e) + .5f * bite * std::exp(-k.age / .08f), 0.f, .999f) * (Reeds::PR - 1); const int a = (int)lay; const float x = lay - a; const float *A = reeds->at(q.key, dir, a), *Z = reeds->at(q.key, dir, std::min(a + 1, Reeds::PR - 1));
                float g = q.was; const float g1 = q.e * k.pal * q.gain * amp * share, dg = (g1 - g) / n; q.was = g1;
                for (int j_ = 0; j_ < n; ++j_) { q.ph += inc; if (q.ph >= 1) q.ph -= 1; const float w = q.ph * Reeds::N; const int j = (int)w; const float y = w - j; const float u = A[j] + (A[j + 1] - A[j]) * y, v = Z[j] + (Z[j + 1] - Z[j]) * y; g += dg; tone[j_] += g * (u + (v - u) * x); }
            }
            /* air through the slots: it rides on the swinging of the tongues */
            const float na = hissBy * k.pal * p * .020f * (1 + 1.6f * std::exp(-k.age / .05f)); static const float KF[4] = {165, 390, 940, 1900}, KD[4] = {.017f, .011f, .006f, .003f}, KG[4] = {.030f, .020f, .011f, .005f};
            for (int i = 0; i < n; ++i) { k.nz += .13f * (hiss[i] - k.nz); k.nz2 += .03f * (k.nz - k.nz2); tone[i] += na * (k.nz - k.nz2) * (.35f + 6.f * std::fabs(tone[i])); }
            if (k.loose > 0) { k.loose -= dt; if (k.loose <= 0) knock(k, (k.down ? .42f : -.42f) * s.age); }
            float c1[4], d1[4]; for (int i = 0; i < 4; ++i) { c1[i] = 2 * std::sin(.5f * TAU * KF[i] * (1 + .013f * ((k.key * 5) % 11 - 5)) / sr); d1[i] = std::exp(-1.f / (KD[i] * sr)); }
            for (int j = 0; j < n; ++j) { float w = 0; for (int i = 0; i < 4; ++i) { float *z = k.k[i]; z[0] += c1[i] * z[1]; z[1] = (z[1] - c1[i] * z[0]) * d1[i]; w += z[0] * KG[i]; } tone[j] += w * .55f * knockBy * (1 + .55f * s.age) * (.4f + .6f * k.lev); L[j] += tone[j] * k.gl; R[j] += tone[j] * k.gr; }
            if (!k.down && k.pal < 1e-4f && k.age > .15f) k.live = false;
        }
        /* the box: thin wood close to the ears, two halves that answer each other */
        const float leak = (1 + 5.f * old) * hissBy * (.0011f * p * (1 + .5f * std::min(rush, 4.f)) + (turn > 0 ? .004f * turnBy * std::sin(TAU * .5f * std::clamp(turn, 0.f, 1.f)) : 0)); const int S = (int)box[0].size(); static const float TT[5] = {.0013f, .0031f, .0057f, .0092f, .0148f}, TG[5] = {.30f, -.22f, .24f, .16f, -.13f};
        /* WOOD: more or less of its two resonances; WARM: the scale between bright and dark. In the middle both do nothing */
        const float wd = (s.wood - .5f) * 2, wa = std::min(1.2f, (s.warm - .5f) * 2 + .30f * s.age); const float f1 = 2 * std::sin(.5f * TAU * 440.f / sr), f2 = 2 * std::sin(.5f * TAU * std::min(.2f * sr, 1500.f) / sr), w1 = wd > 0 ? 1.1f * wd : .55f * wd, w2 = wd > 0 ? .7f * wd : .45f * wd, lpk = 1 - std::exp(-TAU * 1500.f / sr), hi = wa > 0 ? 1 / (1 + 2.4f * wa) : 1 - 1.1f * wa, lpk2 = 1 - std::exp(-TAU * 190.f / sr), lo = wa > 0 ? .35f * wa : .3f * wa, even = (1 + .2f * s.age + .2f * old) / (1 + .62f * std::max(0.f, wd) + .34f * std::max(0.f, wa));      /* even: turning them does not make it louder */
        /* the creak: the leather sticks and slips, each slip rings in the thin wood */
        const bool ringing = creak > 0 || std::fabs(wood3[0][1]) + std::fabs(wood3[1][1]) + std::fabs(wood3[2][1]) > 1e-5f; float cry[B] = {};
        if (ringing) { static const float WF[3] = {270, 640, 1250}, WD[3] = {.012f, .008f, .004f}, WG[3] = {.55f, .75f, .30f}; const float at = 1 - creak, bend_ = 1 + .22f * std::sin(TAU * .5f * at), env = creak > 0 ? std::sin(TAU * .5f * std::clamp(at, 0.f, 1.f)) : 0;
            for (int j = 0; j < n; ++j) { float hit = 0; if (creak > 0) { tick -= 1 / sr; if (tick <= 0) { hit = env * (.5f + .5f * rust.uni()); tick = (.011f + .016f * rust.uni()) / (.55f + env); } creak -= 1 / (creakLong * sr); } for (int i = 0; i < 3; ++i) { float *z = wood3[i]; const float c = 2 * std::sin(.5f * TAU * WF[i] * bend_ / sr); z[1] += hit; z[0] += c * z[1]; z[1] = (z[1] - c * z[0]) * std::exp(-1 / (WD[i] * sr)); cry[j] += z[0] * WG[i]; } cry[j] *= .020f * s.age; } }
        for (int j = 0; j < n; ++j) {
            L[j] += .8f * cry[j]; R[j] += cry[j]; float air[2]; for (int c = 0; c < 2; ++c) { float *z = nf[c]; const float h = r.bi(); z[0] += .062f * (h - z[0]); z[1] += .062f * (z[0] - z[1]); z[2] += .012f * (z[1] - z[2]); air[c] = (z[1] - z[2]) * leak * 14.f; }
            L[j] += air[0]; R[j] += air[1]; box[0][(size_t)bi] = L[j]; box[1][(size_t)bi] = R[j]; float e[2] = {0, 0};
            for (int q = 0; q < 5; ++q) for (int c = 0; c < 2; ++c) { int i = bi - (int)(TT[q] * (c ? 1.f : 1.17f) * sr); if (i < 0) i += S; e[c] += TG[q] * box[(q & 1) ? c : 1 - c][(size_t)i]; }
            bl[0] += .34f * (e[0] - bl[0]); bl[1] += .34f * (e[1] - bl[1]); L[j] += bl[0]; R[j] += bl[1]; if (++bi >= S) bi = 0;
            for (int c = 0; c < 2; ++c) { float &x = c ? R[j] : L[j]; float *z = eq[c]; const float in = x; z[0] += f1 * z[1]; const float h1 = in - z[0] - .9f * z[1]; z[1] += f1 * h1; z[2] += f2 * z[3]; const float h2 = in - z[2] - .8f * z[3]; z[3] += f2 * h2; x += w1 * .9f * z[1] + w2 * .8f * z[3]; z[4] += lpk * (x - z[4]); z[5] += lpk2 * (x - z[5]); x = even * (z[4] + hi * (x - z[4]) + lo * z[5]); } }
        if (!live && P * hissBy < 1e-3f && !down) { bool hush = load < 1e-3f; if (hush) quiet(); }
    }
};
}
