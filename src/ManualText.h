/* the offline manual of WINDBEUTEL */
#pragma once
#include "SwtdHelp.h"

static const swtd::ManLine kManual[] = {
    { 'P', "An old bandoneon, an accordion and a bass accordion. No samples: every steel reed is calculated while you play, and all of them hang on one bellows.", "" },
    { 'H', "The bellows", "" },
    { 'P', "All tones share the same air. Play harder and the whole box gets louder and brighter. Hold many keys and the pressure gives way a little. The picture shows the bellows as the engine moves it: it opens, runs out of air and turns round, most of the time in a gap between your phrases.", "" },
    { 'R', "Velocity", "how hard the arms work, and how fast the reed starts" },
    { 'R', "Aftertouch", "more pressure while you hold a tone, with MPE for every finger on its own" },
    { 'R', "Mod wheel", "shakes the bellows (the same as SHAKE)" },
    { 'R', "CC 11, CC 2", "the arms themselves: draw a curve and you play the bellows" },
    { 'R', "Sustain pedal", "holds the keys" },
    { 'H', "Three instruments", "" },
    { 'R', "BANDONEON", "Two reeds for every key, an octave apart. Dark, nasal, sad." },
    { 'R', "ACCORDION", "Three reeds in unison, tuned apart by MUSETTE." },
    { 'R', "BASS", "A big box an octave down. Slow chords, a carpet." },
    { 'H', "LEFT HAND", "" },
    { 'P', "You need only one hand: play the melody, and the left hand listens, looks for the chord that carries your tone and plays along. Nothing to prepare.", "" },
    { 'R', "LEGATO", "Chords held under the melody. They change when your tone asks for it, not with every quick one." },
    { 'R', "WALTZ", "Three beats: bass, chord, chord." },
    { 'R', "TANGO", "Four beats, short and strict, every second bar with the old 3-3-2." },
    { 'R', "POLKA", "Two beats: bass, chord, bass, chord." },
    { 'R', "KEY", "AUTO finds the key by itself. If you know it, choose it: then the first chord is right as well." },
    { 'R', "PACE", "Half, normal or double time against your song. If the song stands still, your first tone is the one." },
    { 'R', "LEVEL", "How loud the left hand is." },
    { 'P', "In a song with three beats in the bar the waltz follows the bars. In any other song it starts with your first tone. When you stop, it finishes the bar and stops too.", "" },
    { 'H', "SPLIT: with two hands", "" },
    { 'R', "C2 to B2", "Chords. One key: major. With any second key above it: minor. With two more: seventh. With three more: minor seventh. (Middle C is C3 here.)" },
    { 'R', "Below C2", "Basses, always in two octaves." },
    { 'H', "Right-click", "" },
    { 'P', "On any knob: MIDI Learn and your DAW's own menu. Double-click a knob: back to its start value.", "" },
};
