/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (WINDBEUTEL) */
/* The two hands know each other. Grip: the chord that is held on the left of the keyboard, one finger or two completed from the key. Follow: the melody's scale; every key owns one tone of it
 * and keeps it, and a new chord only bends a tone that bites, by one semitone. The rule of LAPIDAR (dsp/steel.h, dsp/band.h), for the seven scales of this family. */
#pragma once
#include <algorithm>
#include <cmath>
#include "scales.h"
namespace wb {
struct Follow
{
    int scale = 0, tonic = -1; unsigned chord = 0; int root = 0;      /* tonic -1: heard from the chords. chord: which of the twelve it has */
    int home = -1;      /* the song's key, heard: its major root */
    static constexpr int FROM[scales::NSCALES] = {9, 9, 0, 2, 4, 4, 9};      /* on AUTO every scale begins where the white keys are its own, or nearly */
    struct Seen { int root = 0; unsigned triad = 0; } seen[8]; int nseen = 0;
    static int mod(int k) { return ((k % 12) + 12) % 12; }
    static unsigned major(int k) { unsigned m = 0; for (int i : {0, 2, 4, 5, 7, 9, 11}) m |= 1u << ((k + i) % 12); return m; }
    int key0() const { return tonic >= 0 ? tonic : (std::max(0, home) + FROM[scale]) % 12; }
    unsigned mask() const { unsigned m = 0; for (int i : scales::SCALES[scale].st) m |= 1u << ((key0() + i) % 12); return m; }
    void forget() { chord = 0; home = -1; nseen = 0; now = {}; }
    static float fits(int k, const Seen &c) { const unsigned m = major(k); if ((m & c.triad) == c.triad) return 1; if (m >> c.root & 1) return .6f; const int i = mod(c.root - k); return i == 10 || i == 8 || i == 3 ? .5f : 0; }
    /* The key begins as the white keys and stays, until the chords clearly belong to another: a white key is a white key as long as nobody plays black ones */
    void play(unsigned set, int r, double rest)
    {
        chord = set; root = r; const bool min = (set >> ((r + 3) % 12) & 1) && !(set >> ((r + 4) % 12) & 1); const Seen c{r, set & (1u << r | 1u << ((r + (min ? 3 : 4)) % 12) | 1u << ((r + 7) % 12))}; if (home < 0) home = 0;
        if (rest > 6 && fits(home, c) < 1) nseen = 0; if (nseen > 0 && seen[0].triad == c.triad) return; for (int i = 7; i > 0; --i) seen[i] = seen[i - 1]; seen[0] = c; nseen = std::min(8, nseen + 1);
        auto sum = [&](int k) { float a = 0; for (int i = 0; i < nseen; ++i) a += fits(k, seen[i]); const int f = k * 7 % 12; return a - .12f * (float)std::min(f, 12 - f); }; int best = home; float w = sum(home) + .6f; for (int k = 0; k < 12; ++k) if (const float q = sum(k); q > w + .01f) { w = q; best = k; } home = best;
    }
    /* one finger: the chord that stands on this tone in the key. Where none does (B in A minor), the seventh it leads home with (G7, in HARMONIC E7). A root from outside is major */
    unsigned finger(int &r) const
    {
        const unsigned m = mask(); auto in = [&](int i) { return (m >> ((r + i) % 12) & 1) != 0; }; auto bit = [&](int i) { return 1u << ((r + i) % 12); }; if (!in(0)) return bit(0) | bit(4) | bit(7);
        if ((!in(3) && !in(4)) || (!in(7) && in(6) && in(3))) { r = (r + (in(8) ? 8 : 5)) % 12; return bit(0) | bit(4) | bit(7) | bit(10); } return bit(0) | bit(in(4) ? 4 : 3) | bit(7);
    }
    /* two fingers: a third, a sixth, a fifth, a fourth, a seventh; what lies too close together is no chord, then the low one speaks alone */
    unsigned pair(int low, int high, int &r) const
    {
        const int i = mod(high - low); const unsigned both = 1u << low | 1u << high; r = low; auto third = [&](int q) { int z = q; const unsigned f = finger(z); return z != q ? 1u << ((q + 3) % 12) : f & (1u << ((q + 3) % 12) | 1u << ((q + 4) % 12)); };
        if (i == 3) { int z = low; const unsigned f = finger(z); if (z != low) { r = z; return f; } return both | 1u << ((low + 7) % 12); } if (i == 4) return both | 1u << ((low + 7) % 12); if (i == 8 || i == 9) { r = high; return both | 1u << ((high + 7) % 12); }
        if (i == 7 || i == 10 || i == 11) return both | third(low); if (i == 5) { r = high; return both | third(high); } return finger(r);
    }
    /* how far each tone of the scale goes for this chord. A tone of the chord the scale does not have: the one beside it gives way. Nothing else moves */
    struct Bent { unsigned chord = 0, key = ~0u; signed char d[12] = {}; }; mutable Bent now;
    int bend(int q) const
    {
        if (chord == 0) return q; const int t = key0(); const unsigned id = (unsigned)(scale << 8 | t << 4 | root);
        if (now.chord != chord || now.key != id) {
            now.chord = chord; now.key = id; std::fill(now.d, now.d + 12, (signed char)0); unsigned m = mask(); int from[12]; for (int i = 0; i < 12; ++i) from[i] = i; auto has = [&](int i) { return (chord >> mod(root + i) & 1) != 0; }; auto on = [&](int i) { return (m >> mod(root + i) & 1) != 0; };
            auto go = [&](int i, int d) { const int a = mod(root + i), b = mod(a + d); if (!(m >> a & 1) || (m >> b & 1) || from[a] != a) return false; m = (m & ~(1u << a)) | 1u << b; from[b] = a; now.d[a] = (signed char)d; return true; };
            auto need = [&](int i, int first) { if (!has(i) || on(i)) return; if (!has(i - first) && go(i - first, first)) return; if (!has(i + first)) go(i + first, -first); };
            need(0, -1); need(4, 1); need(3, -1); need(7, has(4) ? -1 : 1); need(6, -1); need(8, 1); need(10, -1); need(11, 1);
            if (on(3) && has(4) && !has(3)) go(3, -1); if (on(4) && has(3) && !has(4)) go(4, 1); if (on(11) && has(10) && !has(11)) go(11, -1);
        }
        return q + now.d[mod(q)];
    }
    /* every white key as near to its own name as the scale allows; a black key is the semitone between */
    static int walk(unsigned m, int q, int step) { auto in = [&](int k) { return (m >> mod(k) & 1) != 0; }; while (!in(q)) ++q; while (step > 0) { do ++q; while (!in(q)); --step; } while (step < 0) { do --q; while (!in(q)); ++step; } return q; }
    int white(int step) const
    {
        const unsigned m = mask(); int best = 0; double c = 1e9; for (int k = -3; k <= 3; ++k) { double d = 0; for (int i = 0; i < 7; ++i) { const double e = walk(m, 60, i + k) - walk(0xab5, 60, i); d += e * e; } if (d < c - .01 || (d < c + .01 && std::abs(k) < std::abs(best))) { c = d; best = k; } } return walk(m, 60, step + best);
    }
    int black(int step) const { const int o = mod7(step); const int a = bend(white(step)), b = bend(white(step + 1)); return std::clamp(walk(0xab5, 60, step) + (o == 2 || o == 6 ? 0 : 1), std::min(a, b), std::max(a, b)); }
    static int mod7(int k) { return ((k % 7) + 7) % 7; }
    int fit(int n) const
    {
        static const int S[12] = {0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6}; static const bool B[12] = {false, true, false, true, false, false, true, false, true, false, true, false}; const int step = 7 * (n / 12 - 5) + S[n % 12]; return std::clamp(B[n % 12] ? black(step) : bend(white(step)), 0, 127);
    }
};
/* the chord held on the left */
struct Grip
{
    unsigned set = 0; int root = -1, kind = 0; bool changed = false;      /* kind: see NAMES, -1 one without a name */
    static const char *name(int k) { static const char *n[] = {"", "m", "7", "m7", "maj7", "6", "m6", "dim", "dim7", "aug", "sus4", "sus2", "5", "9", "m9", "add9", "m7b5"}; return k < 0 || k > 16 ? "*" : n[k]; }
    struct Read { unsigned set = 0; int root = 0, kind = 0; };
    static Read of(unsigned s, int low)
    {
        struct T { unsigned m; int k; }; auto m = [](std::initializer_list<int> l) { unsigned u = 0; for (int i : l) u |= 1u << i; return u; };
        static const T all[] = {{m({0, 4, 7}), 0}, {m({0, 3, 7}), 1}, {m({0, 4, 7, 10}), 2}, {m({0, 4, 10}), 2}, {m({0, 3, 7, 10}), 3}, {m({0, 3, 10}), 3}, {m({0, 4, 7, 11}), 4}, {m({0, 4, 11}), 4}, {m({0, 4, 7, 9}), 5}, {m({0, 4, 9}), 5}, {m({0, 3, 7, 9}), 6}, {m({0, 3, 6}), 7}, {m({0, 3, 6, 9}), 8}, {m({0, 4, 8}), 9}, {m({0, 5, 7}), 10}, {m({0, 2, 7}), 11}, {m({0, 7}), 12}, {m({0, 2, 4, 7, 10}), 13}, {m({0, 2, 4, 10}), 13}, {m({0, 2, 3, 7, 10}), 14}, {m({0, 2, 4, 7}), 15}, {m({0, 3, 6, 10}), 16}};
        Read c{s, low, -1}; float best = -9;      /* C E A is A minor turned round, not a C6 */
         for (int r = 0; r < 12; ++r) { if (!(s >> r & 1)) continue; unsigned q = 0; for (int i = 0; i < 12; ++i) if (s >> ((r + i) % 12) & 1) q |= 1u << i; for (auto &t : all) if (t.m == q) { const float w = (r == low ? 2.f : 0.f) + (t.k <= 4 ? 1.f : t.k == 5 && !(q >> 7 & 1) ? -1.5f : t.k == 5 || t.k == 6 ? .2f : .5f); if (w > best) { best = w; c.root = r; c.kind = t.k; } } } return c;
    }
    static Read read(const bool *q, const Follow &f)
    {
        unsigned s = 0; int p[3] = {}, n = 0; for (int i = 0; i < 128; ++i) if (q[i] && !(s >> (i % 12) & 1)) { s |= 1u << (i % 12); if (n < 3) p[n] = i % 12; ++n; } if (n == 0) return {}; if (n > 2) return of(s, p[0]); int r = p[0]; const unsigned m = n == 1 ? f.finger(r) : f.pair(p[0], p[1], r); Read c = of(m, r); c.root = r; return c;
    }
    bool down[128] = {}; int count = 0; double clock = 0, born[128] = {}, gather = 0, again = 0, resting = 0; bool quick = false, hold = false;
    bool held() const { return root >= 0; }
    void reset() { const bool h = hold; *this = {}; hold = h; }
    void drop() { if (count == 0 && held()) { root = -1; set = 0; changed = true; } }      /* the song has stopped: HOLD lets go */
    void key(int n, bool d)
    {
        if (down[n] == d) return; down[n] = d; count += d ? 1 : -1; if (d) { born[n] = clock; gather = std::max(gather, .022); } else if (count > 0) { if (gather <= 0) again = .12; } else if (gather > 0) quick = true;
    }
    /* what the melody will stand on in a moment: a key of the right hand that comes together with the chord */
    void ahead(Follow &f, const bool *more = nullptr) const { if (gather <= 0 && more == nullptr) return; bool q[128]; bool young = false; for (int i = 0; i < 128; ++i) { q[i] = (more != nullptr && more[i]) || (down[i] && clock - born[i] < .12); young = young || q[i]; } if (!young) return; const Read c = read(q, f); if (c.set) { f.chord = c.set; f.root = c.root; } }
    /* played bound, the old finger still lies on its key when the new one comes: then only the new ones count. What is still held together a moment later was meant so */
    void take(Follow &f, bool settled)
    {
        if (count == 0 && !quick) return; Read n = read(quick && count == 0 ? last : down, f);
        if (!settled && count > 0) { bool young[128] = {}; int y = 0, o = 0; for (int i = 0; i < 128; ++i) if (down[i]) { if (clock - born[i] < .12) { young[i] = true; ++y; } else ++o; } if (y > 0 && o > 0) { if (!(o >= 3 && y == 1 && n.kind >= 0)) n = read(young, f); again = .35; } } else if (settled && (n.kind < 0 || (n.set == set && n.root == root))) return;
        changed = changed || n.set != set || n.root != root; set = n.set; root = n.root; kind = n.kind; f.play(set, root, resting); resting = 0;
    }
    void run(double dt, Follow &f)
    {
        clock += dt; if (count > 0) std::copy(down, down + 128, last); if (!held()) resting += dt;
        if (again > 0 && (again -= dt) <= 0) { again = 0; if (count > 0 && gather <= 0) take(f, true); }
        if (gather > 0 && (gather -= dt) <= 0) { gather = 0; take(f, false); quick = false; }
        if (count == 0 && gather <= 0 && !hold && held()) { root = -1; set = 0; changed = true; }
    }
private:
    bool last[128] = {};
};
}
