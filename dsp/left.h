/* SPDX-License-Identifier: MPL-2.0
 * WINDBEUTEL - the left hand for people who play with one: it listens to the melody, finds out the key, looks for the
 * chord that carries the tone and plays it, held under the melody or as a waltz, a tango, a polka. */
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include "scales.h"
namespace wb
{
struct LeftHand
{
    enum Style { LEGATO, WALTZ, TANGO, POLKA };
    enum Kind { MAJ, MIN, DOM };
    struct Chord { int root = -1, kind = MAJ; bool operator==(const Chord &o) const { return root == o.root && kind == o.kind; } };
    struct Clock { double bpm = 120, ppq = 0, bar = 0; int beats = 4; bool runs = false; };      /* where the song is: quarters, the start of its bar, how many quarters a bar has */
    static constexpr int VOICES = 5;      /* the bass, its octave, three tones of the chord */
    int style = WALTZ, fixed = 0, scale = 0; float pace = 1, life = .5f;      /* fixed: 0 finds the key itself, 1..12 C to B, then in this scale */
    Chord now; int key = -1; bool going = false, turnHere = false;      /* key: 0..11 major, 12..23 minor. turnHere: a bar begins, a good moment for the bellows */

    void reset() { *this = with(); }
    void forget() { std::fill(hist, hist + 12, 0.f); if (!fixed) key = -1; }
    void noteOn(int k)
    {
        for (auto &h : held) if (h.key == k) h.key = -1;
        Tone *t = &held[0]; for (auto &h : held) { if (h.key < 0) { t = &h; break; } if (h.age > t->age) t = &h; } *t = {k, 0}; hist[mod(k)] += .5f; listen(); if (time - struck > .07) { gaps[gi++ % 8] = (float)(time - struck); struck = time; hit = true; } fresh = 0; news = true; silent = 0;
    }
    void noteOff(int k) { for (auto &h : held) if (h.key == k) { recent[ri++ % 4] = {k, 0}; h.key = -1; } }
    template <class On, class Off> void stop(On &&, Off &&off) { for (int v = 0; v < VOICES; ++v) if (out[v].key >= 0) { off(v); out[v].key = -1; } going = false; now = {}; }
    /* on(voice, key, level, velocity), off(voice) */
    template <class On, class Off> void run(float dt, const Clock &c, On &&on, Off &&off, bool plays = true)      /* plays false: it only listens */
    {
        bool any = false; for (auto &h : held) if (h.key >= 0) { any = true; h.age += dt; if (h.age < 1) hist[mod(h.key)] += dt; } for (auto &h : recent) h.age += dt; fresh += dt; time += dt; silent = any ? 0 : silent + dt;
        const float fade = std::exp(-dt / 25.f); if (any) for (auto &h : hist) h *= fade; else if (silent > 6) forget(); if (fixed) key = -1;
        turnHere = false; if (!plays) { news = hit = false; return; } if (style == LEGATO) legato(dt, any, on, off); else rhythm(dt, any, c, on, off);
        news = hit = false;
    }
    float tempo() const { return (float)(60 / std::max(.05, period)); }
private:
    struct Tone { int key = -1; float age = 99; };
    struct Out { int key = -1; double until = 0; };
    struct Hit { float at; int what; float len, level; };      /* what: 1 the root, 2 the other bass, 4 the chord */
    Tone held[12], recent[4]; int ri = 0; Out out[VOICES]; float hist[12] = {}, fresh = 99, silent = 99, since = 0; bool news = false; double beat = 0, done = 0, shift = 0; int bars = 0, lastStyle = -1; bool ran = false; float lastPace = 1;
    double time = 0, struck = -9, period = .5, wants = .5; float gaps[8] = {}; int gi = 0; bool hit = false; double first = 0, played = -9; float votes = 0; bool settled = false;
    LeftHand with() const { LeftHand l; l.style = style; l.fixed = fixed; l.pace = pace; l.life = life; l.scale = scale; return l; }
    static int mod(int k) { return ((k % 12) + 12) % 12; }
    static bool inside(int iv, int kind) { return iv == 0 || iv == (kind == MIN ? 3 : 4) || iv == 7 || (kind == DOM && iv == 10); }
    /* the key: how the tones of the last while are spread, against what a major and a minor piece use (Krumhansl) */
    void listen()
    {
        if (fixed) return;
        static const float P[2][12] = {{6.35f, 2.23f, 3.48f, 2.33f, 4.38f, 4.09f, 2.52f, 5.19f, 2.39f, 3.66f, 2.29f, 2.88f}, {6.33f, 2.68f, 3.52f, 5.38f, 2.60f, 3.53f, 2.54f, 4.75f, 3.98f, 2.69f, 3.34f, 3.17f}};
        float m = 0; for (float h : hist) m += h / 12; const float little = std::exp(-12 * m / 3.f); static const float EASY[24] = {.30f, 0, .08f, 0, 0, .18f, 0, .20f, 0, 0, 0, 0, 0, 0, .20f, 0, .20f, 0, 0, .08f, 0, .30f, 0, 0};      /* who has only played a few tones most likely stays on the white keys */
        float best = -9, own = -9; int at = 0;
        for (int k = 0; k < 24; ++k) { const float *p = P[k / 12]; float pm = 0; for (int i = 0; i < 12; ++i) pm += p[i] / 12; float a = 0, b = 0, d = 0; for (int i = 0; i < 12; ++i) { const float x = hist[(i + k) % 12] - m, y = p[i] - pm; a += x * y; b += x * x; d += y * y; } const float s = a / std::sqrt(b * d + 1e-9f) + (k >= 12 ? .02f : 0.f) + little * EASY[k]; if (k == key) own = s; if (s > best) { best = s; at = k; } }
        if (key < 0 || best > own + .05f * (1 - little)) key = at;
    }
    static float fits(int iv, int kind)
    {
        if (inside(iv, kind)) return iv == 0 ? .92f : iv == 7 ? .85f : iv == 10 ? .72f : 1.f;
        if (kind != MIN && iv == 3) return -1.f;
        return inside(mod(iv - 1), kind) ? -1.2f : -.32f;
    }
    float how(const Chord &c) const      /* how well the melody sits on it */
    {
        float sum = 0, all = 0; int top = -1; for (auto &h : held) top = std::max(top, h.key);
        for (auto &h : held) if (h.key >= 0) { const float w = h.key == top ? 1.2f : .8f; sum += w * fits(mod(h.key - c.root), c.kind); all += w; }
        for (auto &h : recent) if (h.key >= 0) { const float w = .30f * std::exp(-h.age / .4f); sum += w * fits(mod(h.key - c.root), c.kind); all += w; }
        return all > .02f ? sum / std::max(all, .5f) : 0;
    }
    Chord choose(float stay) const
    {
        const int tonic = fixed ? fixed - 1 : std::max(key, 0) % 12; const scales::Scale &q = scales::SCALES[fixed ? scale : key >= 12 ? scales::MINOR : scales::MAJOR]; Chord best; float most = -99;
        for (int i = 0; i < q.n; ++i) { const Chord c{(tonic + q.chords[i].root) % 12, q.chords[i].kind}; float s = 1.6f * how(c) + q.chords[i].is; if (c == now) s += stay; else if (now.root >= 0 && now.kind == DOM) s += mod(c.root - now.root) == 5 ? .25f : -.25f; if (s > most) { most = s; best = c; } }
        return best;
    }
    /* where it lies: the chord round middle C, the bass under it */
    void tones(int *t, int bassStep) const
    {
        const int b = 38 + mod(now.root + bassStep - 38); t[0] = b; t[1] = b + 12; const int s[3] = {0, now.kind == MIN ? 3 : 4, now.kind == DOM ? 10 : 7}; for (int i = 0; i < 3; ++i) t[2 + i] = 53 + mod(now.root + s[i] - 53); std::sort(t + 2, t + 5);
    }
    template <class On, class Off> void put(int v, int k, float level, float vel, double until, On &on, Off &off) { if (out[v].key >= 0) off(v); out[v].key = -1; if (k < 0) return; on(v, k, level, vel); out[v] = {k, until}; }
    /* ---- held under the melody: it goes along when the tone asks for it, not with every passing one */
    template <class On, class Off> void legato(float dt, bool any, On &on, Off &off)
    {
        if (lastStyle != style) { stop(on, off); lastStyle = style; } if (!any) { if (going && silent > .45f) stop(on, off); return; }
        since += dt; if (!going) { going = true; since = 0; now = {}; lay(choose(0), on, off); asked = true; return; }
        if (news) asked = false;
        if (asked) return; const float h = how(now), wait = h > .3f ? .30f : h < -.8f ? .055f : .13f; if (fresh < wait) return;
        asked = true; const Chord c = choose(.55f - .10f * since); if (!(c == now)) lay(c, on, off);
    }
    template <class On, class Off> void lay(const Chord &c, On &on, Off &off)
    {
        now = c; since = 0; int t[VOICES]; tones(t, 0); static const float L[VOICES] = {.78f, .44f, .44f, .44f, .44f}; bool there[VOICES] = {};
        for (int v = 2; v < VOICES; ++v) for (int i = 2; i < VOICES; ++i) if (out[v].key >= 0 && out[v].key == t[i] && !there[i]) { there[i] = true; if (i != v) std::swap(there[i], there[v]), std::swap(t[i], t[v]); break; }      /* what both chords share stays */
        for (int v = 0; v < VOICES; ++v) if (!(v >= 2 ? there[v] && out[v].key == t[v] : out[v].key >= 0 && out[v].key == t[v])) put(v, t[v], L[v], .30f, 1e18, on, off);
    }
    bool asked = true;
    /* ---- the rhythms */
    static int pattern(int style, const Hit *&h, double &cycle, double &bar)
    {
        static const Hit W[] = {{0, 1, .88f, 1.f}, {1, 4, .40f, .80f}, {2, 4, .36f, .70f}, {3, 2, .88f, .94f}, {4, 4, .40f, .80f}, {5, 4, .36f, .70f}};
        static const Hit T[] = {{0, 5, .50f, 1.f}, {1, 4, .30f, .66f}, {2, 6, .46f, .92f}, {3, 4, .30f, .70f}, {3.5f, 4, .30f, .52f}};      /* marcato: four short strokes, one and three heavy, and the little drag into the next bar. Every bar the same */
        static const Hit P[] = {{0, 1, .42f, 1.f}, {.5f, 4, .24f, .78f}, {1, 2, .42f, .94f}, {1.5f, 4, .24f, .74f}};
        if (style == WALTZ) { h = W; cycle = 6; bar = 3; return 6; } if (style == TANGO) { h = T; cycle = 4; bar = 4; return 5; } h = P; cycle = 2; bar = 2; return 4;
    }
    /* the song stands still: the left hand goes by the player. From the gaps between his last tones it finds the beat they are whole, half or dotted ones of, near the tempo of the song; and it leans on every tone that falls close to a beat */
    void follow(double song, double least)
    {
        if (!hit) return; const int n = std::min(gi - 1, 6); int used = 0; float g[6]; for (int i = 0; i < n; ++i) { const float q = gaps[(gi - 1 - i) % 8]; if (q < 1.6f) g[used++] = q; else break; }
        if (used >= 3) {
            static const float V[] = {.5f, 1, 1.5f, 2, 3, 4, .25f, .75f}, C[] = {0, .05f, -.06f, 0, -.12f, -.10f, -.25f, -.42f}; auto fit = [&](double P) { double e = 0; for (int i = 0; i < used; ++i) { double m = -.3; for (int k = 0; k < 8; ++k) { const double x = (g[i] - V[k] * P) / (.030 + .035 * g[i]); m = std::max(m, std::exp(-.5 * x * x) + C[k]); } e += m * (1 - .08 * i); } const double a = std::log2(P / song); return e / used - .32 * a * a; };
            double best = fit(wants) + .16, at = wants;      /* it only changes its mind for a much better one; close by it glides */
            for (double P = std::max(song * .55, least); P <= song * 1.7; P *= 1.012) { const double e = fit(P) + (std::fabs(P / wants - 1) < .08 ? .16 : 0); if (e > best) { best = e; at = P; } }
            const bool other = std::fabs(at / wants - 1) > .03; wants = at;
            if (!settled || other) { period = wants; votes = 0; if (!settled) beat = (time - first) / period; else {      /* later: from the last tones, so that as many as can be lie on a beat */
                double top = -99, ph = 0; for (double x = 0; x < 1; x += .04) { double e = 0, back = 0; for (int i = 0; i <= used; ++i) { const double b = x - back / period, d1 = std::fabs(b - std::round(b)), d2 = std::fabs(b * 2 - std::round(b * 2)) / 2; e += std::max(std::exp(-d1 * d1 / .008), .45 * std::exp(-d2 * d2 / .008)); if (i < used) back += g[i]; } if (e > top) { top = e; ph = x; } }
                beat = std::round(beat - ph) + ph; }
                settled = settled || !other; done = beat - .02; } }      /* a new tempo is counted from the very first tone: that was the one */
        double near_ = std::round(beat * 2) / 2, off = beat - near_; const bool whole = std::fabs(near_ - std::round(near_)) < .01;
        votes = .84f * votes + (std::fabs(off) < .17 ? (whole ? 1.f : -1.f) * std::min(1.f, .5f + .5f * (float)(gaps[(gi - 1) % 8] / period)) : 0);      /* tunes sit on the beat, not between: if most tones fall between, the hand is half a beat off */
        if (votes < -1.6f) { beat += .5; done = beat - .02; votes = 0; near_ = std::round(beat * 2) / 2; off = beat - near_; }
        const double pull = std::exp(-.5 * off * off / (.16 * .16)) * (std::fabs(near_ - std::round(near_)) < .01 ? .45 : .22); beat -= off * pull;      /* (what has been struck is not struck again: `done` stays) */
    }
    template <class On, class Off> void rhythm(float dt, bool any, const Clock &c, On &on, Off &off)
    {
        const Hit *h; double cycle, bar; const int n = pattern(style, h, cycle, bar); const bool free = !c.runs; const double song = 60 / (std::max(20., c.bpm) * pace); if (free && going) { follow(song, style == POLKA ? .30 : .27); period += (wants - period) * (1 - std::exp(-dt / .18)); } else period = wants = song; const double per = 1 / period, was = beat; if (lastStyle != style || ran != c.runs || lastPace != pace) { stop(on, off); lastStyle = style; ran = c.runs; lastPace = pace; }
        if (!going) {
            if (!any) return;
            going = true; now = {}; bars = 0; gi = 0; hit = false; first = time; votes = 0; settled = false; played = -9;      /* the first tone is the one: of the song's bar if that has the same number of beats, else of the nearest beat */
            if (c.runs) { const double p = c.ppq * pace; const bool same = pace == 1 && c.beats > 0 && std::fmod(c.beats, bar) == 0; shift = same ? c.bar : std::round(p); beat = p - shift; done = beat - .25; } else { shift = 0; beat = 0; done = -.01; } }
        else { beat = c.runs ? c.ppq * pace - shift : beat + dt * per; if (std::fabs(beat - was) > .5 + 4 * dt * per) { for (int v = 0; v < VOICES; ++v) put(v, -1, 0, 0, 0, on, off); done = beat - .02; } }      /* the song jumped */
        for (int v = 0; v < VOICES; ++v) if (out[v].key >= 0 && beat >= out[v].until) put(v, -1, 0, 0, 0, on, off);
        const double late = .016 * per, wide = .012 * per * life;      /* a hair behind the melody, so that it hears it first */
        for (long q = (long)std::floor((done - 1) / cycle); q <= (long)std::floor(beat / cycle); ++q) for (int i = 0; i < n; ++i) {
            const double at = q * cycle + h[i].at, t = at + late + wide * dice((uint32_t)(q * 16 + i)); if (t <= done || t > beat) continue;
            if (free && time - played < .11) continue; played = time;      /* after a correction not twice in a row */
            const double inBar = at - bar * std::floor(at / bar + 1e-6);
            if (inBar < .01) { if (!any && silent * per > 1) { stop(on, off); return; } turnHere = true; }
            const Chord old = now; if (now.root < 0) now = choose(0); else if (inBar < .01) { ++bars; now = choose(bars < 2 ? .15f : .15f - .14f * (float)(bars - 1)); } else if (how(now) < (style == WALTZ ? -.75f : .30f) && fresh > (style == WALTZ ? .05f : .002f)) now = choose(style == WALTZ ? .35f : .12f); if (!(now == old)) bars = 0;
            int tn[VOICES]; tones(tn, (h[i].what & 2) && now == old ? 7 : 0); const double until = beat + std::max<double>(h[i].len, .15 * per); const float a = h[i].level * (style == WALTZ ? 1.f : .86f) * (1 + .07f * life * (dice((uint32_t)(q * 16 + i + 7)) - .5f));
            if (h[i].what & 3) { put(0, tn[0], 1.45f * a, .75f, until, on, off); put(1, tn[1], .85f * a, .75f, until, on, off); }
            if (h[i].what & 4) for (int v = 2; v < VOICES; ++v) put(v, tn[v], .74f * a, .70f, until, on, off);
            else if (h[i].what & 1) for (int v = 2; v < VOICES; ++v) put(v, -1, 0, 0, 0, on, off); }
        done = std::max(done, beat);
    }
    static float dice(uint32_t x) { x = (x ^ 0x5bd1e995u) * 2654435761u; x ^= x >> 15; x *= 2246822519u; x ^= x >> 13; return (float)(x >> 8) / 16777216.f; }
};
}
