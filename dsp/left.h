/* SPDX-License-Identifier: MPL-2.0
 * WINDBEUTEL - the left hand for people who play with one: eight bars with a way out and a way home,
 * as in every waltz, tango and polka, or held. The melody does not change them; where a tone of hers would rub, the hand leaves that tone out. */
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
    struct Chord { int root = -1, kind = MAJ; unsigned set = 0; bool operator==(const Chord &o) const { return root == o.root && kind == o.kind && set == o.set; } };      /* set: which of the twelve tones, if the player holds it himself */
    struct Clock { double bpm = 120, ppq = 0, bar = 0; int beats = 4; bool runs = false; };      /* where the song is: quarters, the start of its bar, how many quarters a bar has */
    static constexpr int VOICES = 5;      /* the bass, its octave, three tones of the chord */
    int style = WALTZ, fixed = 0, scale = 0, song = 0; float pace = 1, life = .5f;      /* fixed: 0 finds the key itself, 1..12 C to B, then in this scale. song: which of the three */
    Chord now; int key = -1, bar = -1; bool going = false, turnHere = false;      /* key: 0..11 major, 12..23 minor. bar: of the eight. turnHere: a bar begins, a good moment for the bellows */

    /* MINE: the player holds the chords himself, the hand only plays them in its rhythm. It starts with the first one, changes when he changes, stops when he lets go */
    bool mine = false; unsigned grip = 0; int gripRoot = -1; bool gripNew = false;

    void reset() { *this = with(); }
    void forget() { std::fill(hist, hist + 12, 0.f); if (!fixed) key = -1; }
    void noteOn(int k)
    {
        for (auto &h : held) if (h.key == k) h.key = -1;
        Tone *t = &held[0]; for (auto &h : held) { if (h.key < 0) { t = &h; break; } if (h.age > t->age) t = &h; } *t = {k, 0}; hist[mod(k)] += .5f; listen(); silent = 0;
    }
    void noteOff(int k) { for (auto &h : held) if (h.key == k) h.key = -1; }
    template <class On, class Off> void stop(On &&, Off &&off) { for (int v = 0; v < VOICES; ++v) if (out[v].key >= 0) { off(v); out[v].key = -1; } going = closing = false; now = {}; bar = -1; }
    /* on(voice, key, level, velocity), off(voice) */
    template <class On, class Off> void run(float dt, const Clock &c, On &&on, Off &&off, bool plays = true)      /* plays false: it only listens */
    {
        bool any = false; for (auto &h : held) if (h.key >= 0) { any = true; h.age += dt; if (h.age < 1) hist[mod(h.key)] += dt; } silent = any ? 0 : silent + dt;
        const float fade = std::exp(-dt / 25.f); if (any) for (auto &h : hist) h *= fade; else if (silent > 6) forget(); if (fixed) key = -1;
        turnHere = false; if (plays) play(dt, mine ? gripRoot >= 0 : any, c, on, off); gripNew = false;
    }
private:
    struct Tone { int key = -1; float age = 99; };
    struct Out { int key = -1; double until = 0; }; struct Stroke { float level = .5f, vel = .7f; double until = 0; } last[VOICES];
    struct Hit { float at; int what; float len, level; };      /* what: 1 the root, 2 the other bass, 4 the chord */
    Tone held[12]; Out out[VOICES]; float hist[12] = {}, silent = 99, lastPace = 1; double beat = 0, done = 0, shift = 0, home = 0; int lastStyle = -1, own = 0; bool ran = false, closing = false, turned = false; int struck = 0; double struckAt = -9;
    LeftHand with() const { LeftHand l; l.style = style; l.fixed = fixed; l.pace = pace; l.life = life; l.scale = scale; l.song = song; l.mine = mine; return l; }
    static int mod(int k) { return ((k % 12) + 12) % 12; }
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
    Chord chordOf(int b) const { if (mine) { auto in = [&](int i) { return (grip >> mod(gripRoot + i) & 1) != 0; }; return {gripRoot, in(3) && !in(4) ? MIN : in(10) ? DOM : MAJ, grip}; } const int k = fixed ? fixed - 1 : std::max(own, 0) % 12; const auto q = scales::chord(fixed ? scale : own >= 12 ? scales::MINOR : scales::MAJOR, style, song, b); return {(k + q.root) % 12, q.kind}; }
    bool rubs(int k) const { if (mine) return false; for (auto &h : held) if (h.key >= 0 && (mod(h.key - k) == 1 || mod(k - h.key) == 1)) return true; return false; }      /* a half tone beside the melody */
    /* where it lies: the chord round middle C, the bass under it */
    void tones(int *t, int bassStep) const
    {
        const int b = 38 + mod(now.root + bassStep - 38); t[0] = b; t[1] = b + 12;
        if (now.set) { int n = 0; for (int i : {3, 4, 10, 11, 9, 2, 5, 7, 6, 8, 0}) if (n < 3 && (now.set >> mod(now.root + i) & 1)) t[2 + n++] = 53 + mod(now.root + i - 53); while (n < 3) t[2 + n++] = -1; std::sort(t + 2, t + 5); return; }      /* what makes the chord comes first, the bass has the root anyway */
        const int s[3] = {0, now.kind == MIN ? 3 : 4, now.kind == DOM ? 10 : 7}; for (int i = 0; i < 3; ++i) t[2 + i] = 53 + mod(now.root + s[i] - 53); std::sort(t + 2, t + 5);
    }
    int fifth() const { if (now.set) for (int i : {7, 6, 8}) if (now.set >> mod(now.root + i) & 1) return i; return 7; }
    template <class On, class Off> void put(int v, int k, float level, float vel, double until, On &on, Off &off) { if (out[v].key >= 0) off(v); out[v].key = -1; if (k < 0) return; on(v, k, level, vel); out[v] = {k, until}; last[v] = {level, vel, until}; }
    static int pattern(int style, const Hit *&h, double &cycle, double &bar)
    {
        static const Hit W[] = {{0, 1, .88f, 1.f}, {1, 4, .40f, .80f}, {2, 4, .36f, .70f}, {3, 2, .88f, .94f}, {4, 4, .40f, .80f}, {5, 4, .36f, .70f}};
        static const Hit T[] = {{0, 5, .50f, 1.f}, {1, 4, .30f, .66f}, {2, 6, .46f, .92f}, {3, 4, .30f, .70f}, {3.5f, 4, .30f, .52f}};      /* marcato: four short strokes, one and three heavy, and the little drag into the next bar. Every bar the same */
        static const Hit P[] = {{0, 1, .42f, 1.f}, {.5f, 4, .24f, .78f}, {1, 2, .42f, .94f}, {1.5f, 4, .24f, .74f}};
        static const Hit L[] = {{0, 5, 0, 1.f}};
        if (style == WALTZ) { h = W; cycle = 6; bar = 3; return 6; } if (style == TANGO) { h = T; cycle = 4; bar = 4; return 5; } if (style == POLKA) { h = P; cycle = 2; bar = 2; return 4; } h = L; cycle = bar = 4; return 1;
    }
    template <class On, class Off> void play(float dt, bool any, const Clock &c, On &on, Off &off)
    {
        const Hit *h; double cycle, meter; const int n = pattern(style, h, cycle, meter); if (style == LEGATO && c.runs && pace == 1 && c.beats >= 2 && c.beats <= 7) cycle = meter = c.beats < 3 ? 2 * c.beats : c.beats; const double each = style == POLKA ? 2 * meter : meter;      /* how long a chord lasts */
        const double per = std::max(20., c.bpm) / 60 * pace, was = beat; if (lastStyle != style || ran != c.runs || lastPace != pace) { stop(on, off); lastStyle = style; ran = c.runs; lastPace = pace; }
        if (mine && !any) { if (going) stop(on, off); return; } if (mine && gripNew) turned = true;
        if (closing && any) stop(on, off);
        if (!going) {
            if (!any) return;
            going = true; now = {}; bar = -1; own = key; home = 0;      /* the first tone is the one: of the song's bar if that has the same number of beats, else of the nearest beat */
            if (c.runs) { const double p = c.ppq * pace; const bool same = pace == 1 && c.beats > 0 && std::fmod(c.beats, meter) == 0; shift = same ? c.bar : std::round(p); beat = p - shift; done = beat - .25;
                if (same) { const double in = beat - meter * std::floor(beat / meter); home = meter * std::floor(beat / meter); if (in > meter - .30) home += meter; else if (in > .45) home += meter; } if (mine) done = beat - .13; }      /* tones before the bar are the way in: the round begins on the next one */
            else { shift = 0; beat = 0; done = -.01; } }
        else { beat = c.runs ? c.ppq * pace - shift : beat + dt * per; if (std::fabs(beat - was) > .5 + 4 * dt * per) { for (int v = 0; v < VOICES; ++v) put(v, -1, 0, 0, 0, on, off); done = beat - .02; now = {}; } }      /* the song jumped */
        for (int v = 0; v < VOICES; ++v) if (out[v].key >= 0 && beat >= out[v].until) put(v, -1, 0, 0, 0, on, off);
        if (closing) { bool still = false; for (auto &o : out) still = still || o.key >= 0; if (!still) stop(on, off); return; }
        if (style == LEGATO && mine) { if (now.root < 0 || gripNew) { strike(0, on, off); turnHere = true; } done = std::max(done, beat); return; }
        if (mine && gripNew && now.root >= 0 && beat - struckAt < .10 * per) {      /* the chord came a moment after the beat: this stroke already is the new one */
            now = chordOf(0); int tn[VOICES]; tones(tn, 0); if (struck & 3) turned = false; for (int v = 0; v < VOICES; ++v) if (struck & (v < 2 ? 3 : 4)) if (out[v].key != tn[v]) put(v, tn[v], last[v].level, last[v].vel, out[v].key >= 0 ? out[v].until : last[v].until, on, off); }
        if (style == LEGATO) { if (now.root < 0) { strike(0, on, off); done = std::max(done, beat); } for (int v = 2; v < VOICES; ++v) if (out[v].key >= 0) for (auto &q : held) if (q.key >= 0 && q.age > .10f && (mod(q.key - out[v].key) == 1 || mod(out[v].key - q.key) == 1)) { put(v, -1, 0, 0, 0, on, off); break; } }      /* a tone that rubs for longer makes room */
        const double late = .016 * per, wide = .012 * per * life;      /* a hair behind the melody */
        for (long q = (long)std::floor((done - 1) / cycle); q <= (long)std::floor(beat / cycle); ++q) for (int i = 0; i < n; ++i) {
            const double at = q * cycle + h[i].at, t = at + late + wide * dice((uint32_t)(q * 16 + i)); if (t <= done || t > beat) continue;
            const double inBar = at - meter * std::floor(at / meter + 1e-6); const int b = std::max(0, (int)std::floor((at - home) / each + 1e-6));
            if (inBar < .01) { turnHere = true; if (!any && silent * per > 1.9) { finish(on, off); done = std::max(done, beat); return; } if (!fixed && key >= 0 && (b < 2 || b % scales::LONG == 0)) own = key; }
            const Chord old = now; now = chordOf(b); bar = b % scales::LONG; if (style == LEGATO) { if (!(now == old)) strike(b, on, off); continue; }
            int tn[VOICES]; const bool other = (h[i].what & 2) && (mine ? !turned : now == old); if (h[i].what & 3) turned = false; tones(tn, other ? fifth() : 0); struck = h[i].what; struckAt = beat; const double until = beat + std::max<double>(h[i].len, .15 * per); const float a = h[i].level * (style == WALTZ ? 1.f : .86f) * (1 + .07f * life * (dice((uint32_t)(q * 16 + i + 7)) - .5f));
            if (h[i].what & 3) { put(0, tn[0], 1.45f * a, .75f, until, on, off); put(1, tn[1], .85f * a, .75f, until, on, off); }
            if (h[i].what & 4) for (int v = 2; v < VOICES; ++v) put(v, rubs(tn[v]) ? -1 : tn[v], .74f * a, .70f, until, on, off);
            else if (h[i].what & 1) for (int v = 2; v < VOICES; ++v) put(v, -1, 0, 0, 0, on, off); }
        done = std::max(done, beat);
    }
    /* held: what two chords share stays, the rest moves by a step */
    template <class On, class Off> void strike(int b, On &on, Off &off)
    {
        now = chordOf(b); bar = b % scales::LONG; int t[VOICES]; tones(t, 0); static const float L[VOICES] = {.78f, .44f, .44f, .44f, .44f}; bool there[VOICES] = {};
        for (int v = 2; v < VOICES; ++v) for (int i = 2; i < VOICES; ++i) if (out[v].key >= 0 && out[v].key == t[i] && !there[i]) { there[i] = true; if (i != v) std::swap(there[i], there[v]), std::swap(t[i], t[v]); break; }
        for (int v = 0; v < VOICES; ++v) { const bool same = out[v].key >= 0 && out[v].key == t[v]; if (!same) put(v, v >= 2 && rubs(t[v]) ? -1 : t[v], L[v], .30f, 1e18, on, off); }
    }
    /* the melody has ended: one last stroke at home */
    template <class On, class Off> void finish(On &on, Off &off)
    {
        const double len = style == LEGATO ? 2. : .8; now = chordOf(scales::LONG - 1); bar = scales::LONG - 1; closing = true;
        if (style == LEGATO) { strike(scales::LONG - 1, on, off); for (auto &o : out) o.until = beat + len; return; }
        int t[VOICES]; tones(t, 0); static const float L[VOICES] = {1.3f, .75f, .62f, .62f, .62f}; for (int v = 0; v < VOICES; ++v) put(v, t[v], L[v] * .86f, .60f, beat + len, on, off);
    }
public:
    /* the chord that sounds so many seconds from now: what the melody's next tone will stand on */
    Chord soon(double dt, const Clock &c) const
    {
        const Hit *h; double cycle, meter; pattern(style, h, cycle, meter); if (style == LEGATO && c.runs && pace == 1 && c.beats >= 2 && c.beats <= 7) meter = c.beats < 3 ? 2 * c.beats : c.beats;
        if (!going || closing) return chordOf(0); const double each = style == POLKA ? 2 * meter : meter; return chordOf(std::max(0, (int)std::floor((beat + dt * std::max(20., c.bpm) / 60 * pace - home) / each + 1e-6)));
    }
private:
    static float dice(uint32_t x) { x = (x ^ 0x5bd1e995u) * 2654435761u; x ^= x >> 15; x *= 2246822519u; x ^= x >> 13; return (float)(x >> 8) / 16777216.f; }
};
}
