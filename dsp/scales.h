/* SPDX-License-Identifier: MPL-2.0
 * SCALE: only tones of the scale come out of the keyboard, as on the flutes of this family. Every white key is a tone of it, middle C the root;
 * or five of them lie on the five black keys. The left hand takes its chords from the same scale. Semitones from the root. */
#pragma once
namespace scales
{
enum { OFF, WHITE, BLACK };
enum { MAJ, MIN, DOM };
struct Chord { int root, kind; float is; };      /* is: how much at home it is in the scale */
struct Scale { const char *name; int st[7]; int five[5]; Chord chords[11]; int n; };
static const Scale SCALES[] = {
    {"MINOR",    {0, 2, 3, 5, 7, 8, 10}, {0, 3, 5, 7, 10}, {{0, MIN, .50f}, {5, MIN, .36f}, {7, DOM, .42f}, {8, MAJ, .22f}, {3, MAJ, .20f}, {10, MAJ, .12f}, {0, DOM, -.25f}, {2, DOM, -.30f}, {3, DOM, -.40f}, {5, MAJ, -.35f}, {0, MAJ, -.50f}}, 11},
    {"HARMONIC", {0, 2, 3, 5, 7, 8, 11}, {0, 3, 5, 7, 11}, {{0, MIN, .50f}, {5, MIN, .36f}, {7, DOM, .46f}, {8, MAJ, .24f}, {0, DOM, -.35f}, {2, DOM, -.40f}}, 6},      /* the old tangos */
    {"MAJOR",    {0, 2, 4, 5, 7, 9, 11}, {0, 2, 4, 7, 9},  {{0, MAJ, .50f}, {5, MAJ, .34f}, {7, DOM, .40f}, {9, MIN, .24f}, {2, MIN, .24f}, {4, MIN, -.10f}, {2, DOM, -.25f}, {9, DOM, -.30f}, {4, DOM, -.32f}, {0, DOM, -.35f}, {0, MIN, -.60f}}, 11},
    {"DORIAN",   {0, 2, 3, 5, 7, 9, 10}, {0, 3, 5, 7, 10}, {{0, MIN, .50f}, {5, MAJ, .38f}, {10, MAJ, .28f}, {7, MIN, .20f}, {3, MAJ, .14f}, {2, MIN, .08f}}, 6},
    {"PHRYGIAN", {0, 1, 3, 5, 7, 8, 10}, {0, 1, 5, 7, 10}, {{0, MIN, .50f}, {1, MAJ, .40f}, {10, MIN, .24f}, {5, MIN, .18f}, {8, MAJ, .14f}, {3, MAJ, .10f}}, 6},
    {"SPANISH",  {0, 1, 4, 5, 7, 8, 10}, {0, 1, 4, 7, 8},  {{0, MAJ, .50f}, {1, MAJ, .42f}, {5, MIN, .30f}, {10, MIN, .20f}}, 4},
    {"GYPSY",    {0, 2, 3, 6, 7, 8, 11}, {0, 3, 6, 7, 11}, {{0, MIN, .50f}, {7, MAJ, .42f}, {8, MAJ, .28f}}, 3},
};
constexpr int NSCALES = (int)(sizeof(SCALES) / sizeof(SCALES[0])), MINOR = 0, MAJOR = 2;
inline int floorDiv(int a, int b) { return (a >= 0 ? a : a - b + 1) / b; }
struct Tone { bool on; int key; int step; };      /* the key it sounds as; how many steps of the scale above the root next to middle C */
inline int home(int root) { return 60 + (root > 6 ? root - 12 : root); }
inline int step(int scale, int n) { const int o = floorDiv(n, 7); return 12 * o + SCALES[scale].st[n - 7 * o]; }
inline Tone map(int key, int mode, int scale, int root)
{
    if (mode == OFF) return {true, key, 0};
    static const int W[12] = {0, -1, 1, -1, 2, 3, -1, 4, -1, 5, -1, 6}, B[12] = {-1, 0, -1, 1, -1, -1, 2, -1, 3, -1, 4, -1};
    const int oct = floorDiv(key, 12) - 5, n = (mode == WHITE ? W : B)[key - 12 * (oct + 5)]; if (n < 0) return {false, key, 0};
    if (mode == WHITE) return {true, home(root) + step(scale, 7 * oct + n), 7 * oct + n};
    int s = 0; while (SCALES[scale].st[s] != SCALES[scale].five[n]) ++s; return {true, home(root) + 12 * oct + SCALES[scale].five[n], 7 * oct + s};
}
}
