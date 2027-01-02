/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (WINDBEUTEL) */
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include <map>
#include <memory>
#include "reeds.h"
#include "room.h"
#include "scales.h"
#include "left.h"
#include "follow.h"
#include "brake.h"
#include "SwtdMidiLearn.h"
#include "SwtdTuning.h"

namespace wbp {
enum Param { MUSETTE, BITE, WARM, WOOD, AIR, BUTTONS, BREATH, SHAKE, LIFE, ROOM, SIZE, OCT, AGE, VOL, LEFT, SAG, MPE, KEY, KIND, SCALE, BLACK, PACE, LEVEL, SONG, MINE, HOLD, LOW, FOLLOW, NPARAM };
enum Left { L_OFF, L_SPLIT, L_LEGATO, L_WALTZ, L_TANGO, L_POLKA };
inline bool isSwitch(int p) { return p == MPE || p == SCALE || p == BLACK || p >= MINE; }
inline bool isChoice(int p) { return p == AGE || p == OCT || p >= LEFT; }
juce::String shownAs(int param, float value);
inline bool ofTheSound(int p) { return p < VOL; }      /* the volume, the left hand, SAG and MPE belong to the piece and the way one plays, not to the sound */
struct Def { const char *id, *name; float lo, hi, def; const char *unit; };
/* the start values: the bandoneon as in its accepted example (27.12.2026) */
inline const Def DEF[NPARAM] = {
    { "musette", "MUSETTE", 0, 1, .35f, "" }, { "bite", "BITE", 0, 1, .45f, "" }, { "warm", "WARM", 0, 1, .50f, "" }, { "wood", "WOOD", 0, 1, .50f, "" }, { "air", "AIR", 0, 1, .40f, "" }, { "buttons", "BUTTONS", 0, 1, .30f, "" },
    { "breath", "BREATH", 0, 1, .50f, "" }, { "shake", "SHAKE", 0, 1, 0, "" }, { "life", "LIFE", 0, 1, .50f, "" }, { "room", "ROOM", 0, 1, .40f, "" }, { "size", "SIZE", 0, 1, .45f, "" }, { "oct", "OCT", 0, 2, 0, "" }, { "age", "AGE", 0, 3, 0, "" }, { "vol", "VOLUME", -30, 12, 0, "dB" },
    { "left", "LEFT HAND", 0, 5, 0, "" }, { "sag", "SAG", 0, 3, 0, "" }, { "mpe", "MPE", 0, 1, 1, "" },
    { "key", "KEY", 0, 12, 0, "" }, { "kind", "SCALE KIND", 0, scales::NSCALES - 1, 0, "" }, { "scale", "SCALE", 0, 1, 1, "" }, { "black", "BLACK KEYS", 0, 1, 0, "" }, { "pace", "PACE", 0, 2, 1, "" }, { "level", "LEFT LEVEL", 0, 2, 1, "" }, { "song", "CHORDS", 0, 2, 0, "" },
    { "mine", "MINE", 0, 1, 0, "" }, { "hold", "HOLD", 0, 1, 0, "" }, { "low", "LOW", 0, 1, 0, "" }, { "follow", "FOLLOW", 0, 1, 1, "" } };      /* (a project from before 1.3 has no FOLLOW: it stays off there) */
const char *toneName(int k);
constexpr int SPLITKEY = 60, CHORDS = 48;      /* LEFT HAND: below middle C chords, an octave lower the basses */
struct Set { int p; float v; };
struct Preset { const char *name; std::vector<Set> set; };      /* what is not named is the start value */
inline const std::vector<Preset> &presets()
{
    static const std::vector<Preset> p {
        { "INIT", {} },
        /* a small orchestra gone home, one stays: dark, near, on a worn instrument, heavy breath */
        { "DARK TANGO", { { MUSETTE, .30f }, { BITE, .58f }, { WARM, .70f }, { WOOD, .72f }, { AIR, .55f }, { BUTTONS, .42f }, { BREATH, .78f }, { LIFE, .66f }, { ROOM, .34f }, { SIZE, .40f }, { AGE, 2 } } },
        /* the third reed is open: all three beat against each other under the bridge, the last train above it */
        { "LAST METRO", { { MUSETTE, .72f }, { BITE, .50f }, { WARM, .58f }, { WOOD, .56f }, { AIR, .36f }, { BUTTONS, .28f }, { BREATH, .46f }, { LIFE, .55f }, { ROOM, .50f }, { SIZE, .54f }, { AGE, 1 } } },
        /* the river at night: an octave down, slow to speak, a carpet */
        { "DEEP SEINE", { { MUSETTE, .42f }, { BITE, .22f }, { WARM, .60f }, { WOOD, .62f }, { AIR, .48f }, { BUTTONS, .16f }, { BREATH, .62f }, { LIFE, .60f }, { ROOM, .62f }, { SIZE, .74f }, { OCT, 1 }, { AGE, 1 } } } };
    return p;
}
/* the tongues, once for every plugin in the session */
struct Bank
{
    std::shared_ptr<const wb::Reeds> get(double sr);
private:
    juce::CriticalSection lock; std::map<int, std::weak_ptr<const wb::Reeds>> made;
};
}
class WindbeutelProcessor : public juce::AudioProcessor, public swtd::MidiLearnHost
{
public:
    swtd::MidiLearn midiLearn;
    swtd::MidiLearn &getMidiLearn() override { return midiLearn; }
    WindbeutelProcessor();
    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout &) const override;
    void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;
    using AudioProcessor::processBlock;
    juce::AudioProcessorEditor *createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "WINDBEUTEL"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    bool supportsMPE() const override { return true; }
    double getTailLengthSeconds() const override { return 6.0; }
    int getNumPrograms() override { return (int)wbp::presets().size(); }
    int getCurrentProgram() override { return program; }
    void setCurrentProgram(int) override;
    const juce::String getProgramName(int i) override { return i >= 0 && i < getNumPrograms() ? wbp::presets()[(size_t)i].name : ""; }
    void changeProgramName(int, const juce::String &) override {}
    void getStateInformation(juce::MemoryBlock &) override;
    void setStateInformation(const void *, int) override;
    juce::RangedAudioParameter *param(int p) const { return params[p]; }
    float value(int p) const { return raw[p]->load(); }
    int whole(int p) const { return juce::roundToInt(value(p)); }
    void sound(const float *v);                          /* a whole sound: everything that is `ofTheSound` */
    /* for the picture */
    float open() const { return openShown.load(); }      /* how far the bellows stands open, 0..1 */
    float loud() const { return loudShown.load(); }      /* how strongly it sounds, 0..1 */
    uint32_t rows() const { return rowsShown.load(); }   /* the rows of buttons that are down: 9 bits for the left side, 9 for the right */
    int heardKey() const { return keyShown.load(); }     /* the key the left hand hears, -1: none yet */
    bool playsAlong() const { return value(wbp::LEFT) > 1.5f; }
    int chordNow() const { return chordShown.load(); }   /* the chord it plays: root + 12 x (major, minor, seventh), -1: none */
    int gripNow() const { return gripShown.load(); }     /* the chord the player holds: root + 256 x its kind (wb::Grip::name), -1: none */
    bool mine() const { return value(wbp::MINE) > .5f && playsAlong(); }      /* the player holds the chords, the left hand plays them */
    bool scaled() const { return value(wbp::SCALE) > .5f && (mine() || value(wbp::KEY) > .5f); }
    float trembling() const { return shakeShown.load(); }
    int beat() const { return blocks.load(); }           /* counts the blocks: a host may stop asking for sound */
    juce::String userName() const { const juce::ScopedLock l(nameLock); return user; }
    void setUserName(const juce::String &n) { const juce::ScopedLock l(nameLock); user = n; }
    double uiScale = 0.0;
    std::atomic<int> program { 0 };
    juce::AudioProcessorValueTreeState apvts;
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void handle(const juce::MidiMessage &);
    void press(int note, float vel, int ch); void lift(int note); void accompany(int samples); int mapping() const { return value(wbp::KEY) < .5f || value(wbp::SCALE) < .5f ? scales::OFF : value(wbp::BLACK) > .5f ? scales::BLACK : scales::WHITE; }      /* a key has been chosen: the keyboard is its scale */
    float leftLevel() const { static const float a[] = { .60f, .90f, 1.35f }; return a[juce::jlimit(0, 2, whole(wbp::LEVEL))]; } void chord(float vel);
    void silence(); int toneOf(int n); void goAlong(); void modes(); void controls(bool atOnce); void render(float *, float *, int);
    float bendOf(int ch) const { return ch > 1 && value(wbp::MPE) > .5f ? bendAll + bend[ch] : bendAll; }
    float pushOf(int ch) const { return ch > 1 && value(wbp::MPE) > .5f ? juce::jmax(pressAll, push[ch]) : pressAll; }
    juce::SharedResourcePointer<wbp::Bank> bank; std::shared_ptr<const wb::Reeds> reeds;
public:
    wb::Bellows bellows; wb::LeftHand hand; wb::Follow follow; wb::Grip grip; bool wasMine = false, ranSong = false; std::atomic<int> gripShown { -1 }; std::atomic<bool> silentBlack { false }; wb::LeftHand::Clock song; int handKeys[wb::LeftHand::VOICES] { -1, -1, -1, -1, -1 }; bool wasAlong = false; std::atomic<int> keyShown { -1 }, chordShown { -1 }; pk::Reverb hall; pk::Brake brake; swtd::Tuning tuning;
private:
    struct Held { bool down = false, waits = false; int ch = 1, engine = 0; float vel = 0; bool left = false; int step = 0; bool chord = false; int shift = 0; } held[128];      /* engine: the key it sounds at (OCT may change while it is held) */
    int chordTones[4] { -1, -1, -1, -1 };
    bool pedal = false; float cc2 = 1, cc11 = 1, wheel = 0, bendAll = 0, pressAll = 0, bend[17] {}, push[17] {}, vol = 1, wet = .3f, fade = 1, lastSize = -1; int untilControls = 0, quietFor = 0; bool resting = true;
    juce::RangedAudioParameter *params[wbp::NPARAM] {}; std::atomic<float> *raw[wbp::NPARAM] {};
    std::atomic<float> openShown { .55f }, loudShown { 0 }, shakeShown { 0 }; std::atomic<uint32_t> rowsShown { 0 }; std::atomic<int> blocks { 0 };
    juce::CriticalSection nameLock; juce::String user; std::vector<float> L, R;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WindbeutelProcessor)
};
