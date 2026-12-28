/* SPDX-License-Identifier: MPL-2.0
 * SCALE: only tones of the scale come out of the keyboard, as on the flutes of this family. Every white key is a tone of it, middle C the root,
 * and the five tones it leaves out lie on the five black keys, from low to high (in A MINOR the G sharp under the root is the B flat key);
 * or five of them lie on the five black keys. The left hand takes its chords from the same scale. Semitones from the root. */
#pragma once
namespace scales
{
enum { OFF, WHITE, BLACK };
enum { MAJ, MIN, DOM };
struct Chord { int root, kind; };
struct Scale { const char *name; int st[7]; int five[5]; };
static const Scale SCALES[] = {
    {"MINOR",    {0, 2, 3, 5, 7, 8, 10}, {0, 3, 5, 7, 10}},
    {"HARMONIC", {0, 2, 3, 5, 7, 8, 11}, {0, 3, 5, 7, 11}},      /* the old tangos */
    {"MAJOR",    {0, 2, 4, 5, 7, 9, 11}, {0, 2, 4, 7, 9}},
    {"DORIAN",   {0, 2, 3, 5, 7, 9, 10}, {0, 3, 5, 7, 10}},
    {"PHRYGIAN", {0, 1, 3, 5, 7, 8, 10}, {0, 1, 5, 7, 10}},
    {"SPANISH",  {0, 1, 4, 5, 7, 8, 10}, {0, 1, 4, 7, 8}},
    {"GYPSY",    {0, 2, 3, 6, 7, 8, 11}, {0, 3, 6, 7, 11}},
};
constexpr int NSCALES = (int)(sizeof(SCALES) / sizeof(SCALES[0])), MINOR = 0, MAJOR = 2;
/* what the left hand plays: eight chords, the last one is home again. By the step of the scale: 1 to 7, 5 is the dominant */
constexpr int STYLES = 4, SONGS = 3, LONG = 8;      /* legato, waltz, tango, polka */
static const char *const MINORS[STYLES][SONGS] = {
    {"16371451", "14736451", "17654151"},      /* held: the sad one; the falling fifths; down the stairs */
    {"11445511", "14736451", "17654151"},      /* waltz: the oldest one there is */
    {"11555511", "14154151", "17651451"},      /* tango */
    {"15514151", "14734151", "16451651"}};     /* polka */
static const char *const MAJORS[STYLES][SONGS] = {{"15641451", "16251451", "13456451"}, {"11555511", "16251451", "14154151"}, {"11555511", "14516251", "16451451"}, {"15514151", "14511451", "16251251"}};
static const char *const OTHERS[4][SONGS] = {{"11447711", "14153451", "17413751"}, {"11227211", "14216421", "13214721"}, {"11227211", "14214721", "12714721"}, {"11556511", "16516151", "15651651"}};      /* dorian, phrygian, spanish, gypsy */
inline Chord chord(int scale, int style, int song, int bar)
{
    const int d = (scale < 2 ? MINORS[style][song] : scale == MAJOR ? MAJORS[style][song] : OTHERS[scale - 3][song])[bar % LONG] - '0';
    if (scale < 2) { static const Chord C[8] = {{0, MIN}, {0, MIN}, {0, MIN}, {3, MAJ}, {5, MIN}, {7, DOM}, {8, MAJ}, {10, MAJ}}; return scale == 1 && d == 3 ? C[1] : scale == 1 && d == 7 ? C[5] : C[d]; }
    const int *st = SCALES[scale].st; auto at = [&](int k) { return st[k % 7] + 12 * (k / 7); }; const int r = at(d - 1), third = at(d + 1) - r; return {r % 12, scale == MAJOR && d == 5 ? DOM : third == 4 ? MAJ : MIN};
}
inline int floorDiv(int a, int b) { return (a >= 0 ? a : a - b + 1) / b; }
struct Tone { bool on; int key; int step; bool own = true; };      /* the key it sounds as; how many steps of the scale above the root next to middle C; own: a tone of the scale */
inline int home(int root) { return 60 + (root > 6 ? root - 12 : root); }
inline int step(int scale, int n) { const int o = floorDiv(n, 7); return 12 * o + SCALES[scale].st[n - 7 * o]; }
inline Tone map(int key, int mode, int scale, int root)
{
    if (mode == OFF) return {true, key, 0};
    static const int W[12] = {0, -1, 1, -1, 2, 3, -1, 4, -1, 5, -1, 6}, B[12] = {-1, 0, -1, 1, -1, -1, 2, -1, 3, -1, 4, -1};
    const int oct = floorDiv(key, 12) - 5, pc = key - 12 * (oct + 5), n = (mode == WHITE ? W : B)[pc]; if (n < 0 && mode == BLACK) return {false, key, 0};
    if (n < 0) { int left = B[pc], s = 0, q = 0; for (;; ++s) { while (q < 7 && SCALES[scale].st[q] < s) ++q; if (q < 7 && SCALES[scale].st[q] == s) continue; if (left-- == 0) break; } return {true, home(root) + 12 * oct + s, 7 * oct + q, false}; }      /* a black key: one of the five between */
    if (mode == WHITE) return {true, home(root) + step(scale, 7 * oct + n), 7 * oct + n};
    int s = 0; while (SCALES[scale].st[s] != SCALES[scale].five[n]) ++s; return {true, home(root) + 12 * oct + SCALES[scale].five[n], 7 * oct + s};
}
}
