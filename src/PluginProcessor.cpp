/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (WINDBEUTEL) */
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "WindowSize.h"
#include <thread>
using namespace wbp;

const char *wbp::toneName(int k) { static const char *n[] = { "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" }; return n[((k % 12) + 12) % 12]; }
juce::String wbp::shownAs(int p, float v)
{
    const int i = juce::roundToInt(v);
    if (p == LEFT) { const char *n[] = { "OFF", "SPLIT", "LEGATO", "WALTZ", "TANGO", "POLKA" }; return n[juce::jlimit(0, 5, i)]; }
    if (p == KEY) return i <= 0 ? "AUTO" : toneName(i - 1);
    if (p == KIND) return scales::SCALES[juce::jlimit(0, scales::NSCALES - 1, i)].name;
    if (p == PACE) { const char *n[] = { "HALF", "NORMAL", "DOUBLE" }; return n[juce::jlimit(0, 2, i)]; }
    if (p == SONG) return juce::String(juce::jlimit(0, 2, i) + 1);
    if (p == LEVEL) { const char *n[] = { "SOFT", "MEDIUM", "LOUD" }; return n[juce::jlimit(0, 2, i)]; }
    if (p == SAG) { const char *n[] = { "OFF", "LIGHT", "MEDIUM", "HEAVY" }; return n[juce::jlimit(0, 3, i)]; }
    if (p == AGE) { const char *n[] = { "NEW", "OLD", "WORN", "RUIN" }; return n[juce::jlimit(0, 3, i)]; }
    if (p == OCT) { const char *n[] = { "0", "-1", "-2" }; return n[juce::jlimit(0, 2, i)]; }
    if (isSwitch(p)) return v > .5f ? "ON" : "OFF";
    if (p == VOL) return (v > .05f ? "+" : "") + juce::String(v, 1) + " dB";
    return juce::String(juce::roundToInt(v * 100));
}
std::shared_ptr<const wb::Reeds> Bank::get(double sr)
{
    const juce::ScopedLock l(lock); const int key = juce::roundToInt(sr); if (auto have = made[key].lock()) return have;
    auto t = std::make_shared<wb::Reeds>(); t->prepare((float)sr); made[key] = t; return t;
}
juce::AudioProcessorValueTreeState::ParameterLayout WindbeutelProcessor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (int p = 0; p < NPARAM; p++) {
        auto &d = DEF[p]; const juce::ParameterID id { d.id, 1 }; const auto name = juce::String(d.name).toLowerCase();
        if (isChoice(p)) { juce::StringArray a; for (int i = 0; i <= (int)d.hi; i++) a.add(shownAs(p, (float)i)); l.add(std::make_unique<juce::AudioParameterChoice>(id, name, a, (int)d.def)); continue; }
        l.add(std::make_unique<juce::AudioParameterFloat>(id, name, juce::NormalisableRange<float>(d.lo, d.hi), d.def, juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction([p](float v, int) { return shownAs(p, v); })
            .withValueFromStringFunction([p](const juce::String &t) { return t.getFloatValue() * (p == VOL ? 1.f : .01f); })));
    }
    return l;
}
WindbeutelProcessor::WindbeutelProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)), apvts(*this, nullptr, "WINDBEUTEL", layout())
{
    for (int p = 0; p < NPARAM; p++) { params[p] = apvts.getParameter(DEF[p].id); raw[p] = apvts.getRawParameterValue(DEF[p].id); }
    if (const int k = juce::jlimit(0, 3, winsize::kept("sag", 0)); k != 0) params[SAG]->setValueNotifyingHost((float)k / 3.f);      /* it belongs to the way one plays: a new window starts with the one last chosen */
}
bool WindbeutelProcessor::isBusesLayoutSupported(const BusesLayout &l) const { auto o = l.getMainOutputChannelSet(); return o == juce::AudioChannelSet::mono() || o == juce::AudioChannelSet::stereo(); }
void WindbeutelProcessor::prepareToPlay(double sr, int block)
{
    reeds = bank->get(sr); const float at = bellows.travel; const int way = bellows.dir; bellows = wb::Bellows(); bellows.travel = at; bellows.dir = way; bellows.prepare(*reeds, (float)sr);
    hall = pk::Reverb(); hall.init((float)sr); lastSize = -1; brake.prepare((float)sr, .84f);
    for (auto &h : held) h = {}; for (auto &t : chordTones) t = -1; hand = wb::LeftHand(); grip.reset(); follow.forget(); for (auto &k : handKeys) k = -1; pedal = false; cc2 = cc11 = 1; wheel = bendAll = pressAll = 0; std::fill(std::begin(bend), std::end(bend), 0.f); std::fill(std::begin(push), std::end(push), 0.f);
    vol = juce::Decibels::decibelsToGain(value(VOL), -30.0f); fade = 1; untilControls = 0; quietFor = 0; resting = true; controls(true); L.assign((size_t)juce::jmax(block, 512), 0.f); R = L; setLatencySamples(brake.look());
}
void WindbeutelProcessor::silence() { bellows.allOff(); hand.reset(); grip.reset(); follow.forget(); for (auto &k : handKeys) k = -1; for (auto &h : held) h = {}; for (auto &t : chordTones) t = -1; }
/* every 64 samples: the knobs glide */
void WindbeutelProcessor::controls(bool now)
{
    auto g = [&](float &a, int p) { const float b = value(p); a = now || std::abs(b - a) < 2e-4f ? b : a + (b - a) * .14f; }; auto &s = bellows.s;
    g(s.musette, MUSETTE); g(s.bite, BITE); g(s.warm, WARM); g(s.wood, WOOD); g(s.air, AIR); g(s.buttons, BUTTONS); g(s.breath, BREATH); g(s.shake, SHAKE); g(s.life, LIFE); s.sag = value(SAG) / 3.f; { const float to = value(AGE) / 3.f; s.age = now || std::abs(to - s.age) < .002f ? to : s.age + (to - s.age) * .02f; }
    const float to = .75f * value(ROOM); wet = now ? to : wet + (to - wet) * .10f; const float z = value(SIZE); if (std::abs(z - lastSize) > 1e-4f) { lastSize = z; hall.set((float)getSampleRate(), .444f * z + .18f * z * z * z, .25f, .45f, .42f); }
    const float x = juce::jlimit(0.f, 1.f, cc2 * cc11); bellows.expr += (x - bellows.expr) * (now ? 1.f : .16f); bellows.wheel += (wheel - bellows.wheel) * (now ? 1.f : .16f);
    for (auto &k : bellows.keys) if (k.live) { const bool own = k.tag < 128; const int ch = own ? held[k.tag].ch : 1; if (!own || held[k.tag].down || held[k.tag].waits) { k.bend += ((own ? bendOf(ch) : 0.f) - k.bend) * .45f; k.push += ((own ? pushOf(ch) : pressAll) - k.push) * .16f; } k.tuned = tuning.semis[juce::jlimit(0, 127, k.key)]; }
}
/* ---- the left hand: the lowest octave plays basses, the next one chords. One key is a major chord, with the next higher key minor, with two of them a seventh, with three a minor seventh */
void WindbeutelProcessor::chord(float vel)
{
    int low = -1, more = 0; for (int n = CHORDS; n < SPLITKEY; n++) if (held[n].left && !held[n].chord && (held[n].down || held[n].waits)) { if (low < 0) low = n; else more++; }
    int to[4] { -1, -1, -1, -1 }; const int root = juce::jmax(0, whole(KEY) - 1), kind = whole(KIND);
    if (low >= 0 && mapping() != scales::OFF) { for (int i = 0; i < 3; i++) to[i] = 53 + ((scales::home(root) + scales::step(kind, held[low].step + 2 * i) - 53) % 12 + 12) % 12; }      /* in a scale one key is the chord that belongs on this step */
    else if (low >= 0) { const int third = more == 1 || more >= 3 ? 3 : 4; const int st[4] { 0, third, 7, more >= 2 ? 10 : -1 }; for (int i = 0; i < 4; i++) if (st[i] >= 0) to[i] = 53 + ((low + st[i] - 53) % 12 + 12) % 12; }
    for (int i = 0; i < 4; i++) if (chordTones[i] >= 0 && chordTones[i] != to[i]) bellows.noteOff(200 + i);
    for (int i = 0; i < 4; i++) if (to[i] >= 0 && chordTones[i] != to[i]) bellows.noteOn(to[i], vel * .85f, 200 + i, 0, tuning.semis[to[i]], .75f * leftLevel());
    for (int i = 0; i < 4; i++) chordTones[i] = to[i];
}
void WindbeutelProcessor::press(int n, float vel, int ch)
{
    if (tuning.skips(n)) return;
    auto &h = held[n]; if (h.down || h.waits) lift(n);
    if (mine() && n < SPLITKEY) { h = { true, false, ch, n, vel, true, 0, true, 0 }; resting = false; quietFor = 0; grip.key(n, true); return; }      /* the rhythm asks for the chord when it needs it */
    if (mine()) grip.ahead(follow);
    const auto t = scales::map(n, mapping(), whole(KIND), juce::jmax(0, whole(KEY) - 1)); if (!t.on || (!t.own && silentBlack && value(FOLLOW) < .5f && !mine())) return;
    const bool left = whole(LEFT) == L_SPLIT && n < SPLITKEY; if (left && n >= CHORDS && !t.own) return;      /* no chord of the scale stands on a tone between */
    h = { true, false, ch, n, vel, left, t.step, false, 12 * whole(OCT) + (value(LOW) > .5f ? 12 : 0) }; resting = false; quietFor = 0;
    if (left && n >= CHORDS) { chord(vel); return; }
    if (left) { h.engine = juce::jmax(wb::Reeds::LO, t.key); bellows.noteOn(h.engine, vel, n, bendOf(ch), tuning.semis[h.engine], leftLevel()); bellows.noteOn(h.engine + 12, vel * .9f, 300 + n, 0, tuning.semis[juce::jmin(127, h.engine + 12)], .8f * leftLevel()); return; }
    h.engine = juce::jlimit(wb::Reeds::LO, wb::Reeds::HI, toneOf(n) - h.shift); bellows.noteOn(h.engine, vel, n, bendOf(ch), tuning.semis[h.engine]); hand.noteOn(h.engine);
}
void WindbeutelProcessor::lift(int n)
{
    auto &h = held[n]; const bool left = h.left; h.down = h.waits = false; if (h.chord) { h.chord = false; grip.key(n, false); return; } if (left && n >= CHORDS) { chord(.6f); return; } bellows.noteOff(n); if (left) bellows.noteOff(300 + n); else hand.noteOff(h.engine);
}
/* what a key of the right hand is: the scale has its tone, the chord may bend it by a semitone if it bites */
int WindbeutelProcessor::toneOf(int n)
{
    const int root = whole(KEY) - 1; follow.scale = whole(KIND); follow.tonic = root; const auto was = follow.chord; if (value(FOLLOW) < .5f) follow.chord = 0; int k = n;
    if (mine() && scaled() && mapping() != scales::BLACK) k = follow.fit(n);
    else if (mapping() != scales::OFF) { const auto t = scales::map(n, mapping(), whole(KIND), juce::jmax(0, root)); k = t.key;
        if (t.own && value(FOLLOW) > .5f && (mine() || playsAlong())) { if (!mine()) { const auto c = hand.soon(.07, song); follow.root = c.root; follow.chord = 0; for (int i : { 0, c.kind == scales::MIN ? 3 : 4, 7, c.kind == scales::DOM ? 10 : 0 }) follow.chord |= 1u << ((c.root + i) % 12); } k = follow.bend(k); } }
    follow.chord = was; return k;
}
/* the player has changed the chord: a held tone that would bite it goes along, as a finger moves to the next button */
void WindbeutelProcessor::goAlong()
{
    for (int n = SPLITKEY; n < 128; n++) { auto &h = held[n]; if (h.left || h.chord || !(h.down || h.waits)) continue; const int k = juce::jlimit(wb::Reeds::LO, wb::Reeds::HI, toneOf(n) - h.shift); if (k == h.engine) continue; bellows.noteOff(n); hand.noteOff(h.engine); h.engine = k; bellows.noteOn(k, h.vel, n, bendOf(h.ch), tuning.semis[k]); hand.noteOn(k); }
}
/* MINE switched: also while nothing sounds, before the next key arrives */
void WindbeutelProcessor::modes()
{
    if (const bool own = mine(); own != wasMine) { hand.stop([](int, int, float, float) {}, [this](int v) { bellows.noteOff(400 + v); handKeys[v] = -1; }); grip.reset(); follow.chord = 0; wasMine = own; }
}
/* the left hand that plays by itself */
void WindbeutelProcessor::accompany(int n)
{
    auto off = [this](int v) { bellows.noteOff(400 + v); handKeys[v] = -1; }; auto on = [this](int v, int k, float lev, float vel) { k = juce::jlimit(wb::Reeds::LO, wb::Reeds::HI, k); handKeys[v] = k; bellows.noteOn(k, vel, 400 + v, 0, tuning.semis[k], lev * leftLevel(), false); };
    const bool own = mine(); const double step = (double)n / getSampleRate(); modes();
    if (own) { follow.scale = whole(KIND); follow.tonic = whole(KEY) - 1; grip.hold = value(HOLD) > .5f || pedal; if (ranSong && !song.runs) grip.drop(); grip.run(step, follow); if (grip.resting > 3) follow.chord = 0;
        if (grip.changed) { grip.changed = false; hand.gripNew = true; if (grip.held() && scaled() && value(FOLLOW) > .5f) goAlong(); } hand.grip = grip.set; hand.gripRoot = grip.root; }
    ranSong = song.runs; hand.mine = own; gripShown = own && grip.held() ? grip.root + 256 * (grip.kind & 255) : -1;
    if (!playsAlong()) { if (wasAlong) hand.stop(on, off); wasAlong = false; chordShown = -1; hand.run((float)n / (float)getSampleRate(), song, [](int, int, float, float) {}, [](int) {}, false); return; }
    wasAlong = true; hand.style = whole(LEFT) - L_LEGATO; hand.fixed = whole(KEY); hand.scale = whole(KIND); hand.song = whole(SONG); hand.pace = whole(PACE) == 0 ? .5f : whole(PACE) == 2 ? 2.f : 1.f; hand.life = value(LIFE) * 2;
    const float dt = (float)n / (float)getSampleRate(); hand.run(dt, song, on, off); if (song.runs) song.ppq += dt * song.bpm / 60; if (hand.turnHere && bellows.travel > .72f) bellows.change(.30f);
    chordShown = hand.now.root < 0 ? -1 : hand.now.root + 12 * hand.now.kind;
}
void WindbeutelProcessor::handle(const juce::MidiMessage &m)
{
    const int ch = juce::jlimit(1, 16, m.getChannel()); const bool own = value(MPE) > .5f && ch > 1;
    if (m.isNoteOn()) { if (own) push[ch] = 0; press(m.getNoteNumber(), m.getFloatVelocity(), ch); }
    else if (m.isNoteOff()) { auto &h = held[m.getNoteNumber()]; if (!h.down) return; if (pedal && !h.chord) { h.down = false; h.waits = true; } else lift(m.getNoteNumber()); }
    else if (m.isPitchWheel()) { const float x = (float)(m.getPitchWheelValue() - 8192) / 8192.f; if (own) bend[ch] = 48 * x; else bendAll = 2 * x; }
    else if (m.isChannelPressure()) { const float x = (float)m.getChannelPressureValue() / 127.f; if (own) push[ch] = x; else pressAll = x; }
    else if (m.isAftertouch()) pressAll = (float)m.getAfterTouchValue() / 127.f;
    else if (m.isAllNotesOff() || m.isAllSoundOff()) silence();
    else if (m.isController()) { const float x = (float)m.getControllerValue() / 127.f; switch (m.getControllerNumber()) {
        case 1: wheel = x; break; case 2: cc2 = x; break; case 11: cc11 = x; break;
        case 121:   /* all controllers back: the pedal is up */
        case 64: pedal = m.getControllerNumber() == 64 && x >= .5f; if (!pedal) for (int n = 0; n < 128; n++) if (held[n].waits) lift(n); break; default: break; } }
}
void WindbeutelProcessor::render(float *l, float *r, int n)
{
    if (resting) { std::fill(l, l + n, 0.f); std::fill(r, r + n, 0.f); vol = juce::Decibels::decibelsToGain(value(VOL), -30.0f); controls(true); if (song.runs) song.ppq += n / getSampleRate() * song.bpm / 60; return; }
    const float sr = (float)getSampleRate();
    while (n > 0) {
        if (untilControls <= 0) { controls(false); untilControls = 64; }
        const int c = juce::jmin(n, untilControls, wb::Bellows::B); std::fill(l, l + c, 0.f); std::fill(r, r + c, 0.f); accompany(c); bellows.run(l, r, c);
        const float to = juce::Decibels::decibelsToGain(value(VOL), -30.0f), step = 1 / (.012f * sr); float most = 0;
        for (int i = 0; i < c; i++) {
            fade = juce::jlimit(0.f, 1.f, fade + step); float x = l[i] * fade, y = r[i] * fade, a = 0, b = 0; hall.run(x, y, a, b, 1.f); x += wet * a; y += wet * b;
            vol += (to - vol) * .002f; const float v = vol * .60f; x *= v; y *= v; brake.run(x, y);
            auto safe = [](float q) { return q > .9f ? .9f + .07f * std::tanh((q - .9f) / .07f) : q < -.9f ? -.9f + .07f * std::tanh((q + .9f) / .07f) : q; };
            l[i] = safe(x); r[i] = safe(y); if (!std::isfinite(l[i]) || !std::isfinite(r[i])) { l[i] = r[i] = 0; brake.clear(); bellows.quiet(); hall.clear(); } most = juce::jmax(most, std::abs(l[i]), std::abs(r[i])); }
        if (most < 2e-5f && bellows.idle && !(mine() && (grip.held() || grip.count > 0))) { quietFor += c; if (quietFor > (int)(1.2f * sr)) resting = true; } else quietFor = 0;
        l += c; r += c; n -= c; untilControls -= c; if (resting) { hall.clear(); if (n > 0) { std::fill(l, l + n, 0.f); std::fill(r, r + n, 0.f); } return; } }
}
void WindbeutelProcessor::processBlock(juce::AudioBuffer<float> &buf, juce::MidiBuffer &midi)
{
    juce::ScopedNoDenormals nd; const int n = buf.getNumSamples(); if (L.empty()) return; ++blocks;
    auto out = [&](int from, int to) { while (from < to) { const int c = juce::jmin(to - from, (int)L.size()); render(L.data(), R.data(), c);
        if (buf.getNumChannels() >= 2) { buf.copyFrom(0, from, L.data(), c); buf.copyFrom(1, from, R.data(), c); } else if (buf.getNumChannels() == 1) for (int i = 0; i < c; i++) buf.setSample(0, from + i, .5f * (L[(size_t)i] + R[(size_t)i]));
        from += c; } };
    if (auto *h = getPlayHead()) if (auto at = h->getPosition()) {      /* where the song is */
        song.bpm = juce::jlimit(20.0, 400.0, at->getBpm().orFallback(120.0)); song.runs = at->getIsPlaying() && at->getPpqPosition().hasValue(); song.ppq = at->getPpqPosition().orFallback(0.0); song.bar = at->getPpqPositionOfLastBarStart().orFallback(0.0);
        const auto sig = at->getTimeSignature().orFallback(juce::AudioPlayHead::TimeSignature { 4, 4 }); song.beats = sig.denominator > 0 && sig.numerator * 4 % sig.denominator == 0 ? sig.numerator * 4 / sig.denominator : 0; }
    tuning.update(); modes(); int pos = 0;
    for (const auto meta : midi) { const int at = juce::jlimit(0, n, meta.samplePosition); if (at > pos) { out(pos, at); pos = at; } if (meta.numBytes > 3) continue; /* (SysEx: nothing here, and copying it would need memory) */ const auto m = meta.getMessage(); if (!midiLearn.handle(m, *this, value(MPE) > .5f && m.getChannel() > 1)) handle(m); }
    if (pos < n) out(pos, n);
    for (int c = 2; c < buf.getNumChannels(); c++) buf.clear(c, 0, n);
    /* what the picture shows */
    float most = 0; for (int i = 0; i < n; i++) most = juce::jmax(most, std::abs(buf.getSample(0, i))); uint32_t t = 0;
    for (int k = 0; k < 128; k++) if (held[k].down || held[k].waits) { const bool right = k >= SPLITKEY; const int row = 8 - juce::jlimit(0, 8, right ? (k - 60) / 4 : (k - 24) / 4); t |= 1u << (row + (right ? 9 : 0)); }
    for (int k : handKeys) if (k >= 0) t |= 1u << (8 - juce::jlimit(0, 8, (k - 36) / 4));
    keyShown = mine() ? (follow.home < 0 ? -1 : follow.key0() + (scales::SCALES[juce::jlimit(0, scales::NSCALES - 1, whole(KIND))].st[2] == 3 ? 12 : 0)) : hand.key; rowsShown = t; openShown = bellows.dir ? 1 - bellows.travel : bellows.travel; shakeShown = bellows.shaking; loudShown = juce::jlimit(0.f, 1.f, std::pow(most / juce::jmax(.05f, vol) * 3.2f, .6f));
}
void WindbeutelProcessor::sound(const float *v) { for (int p = 0; p < NPARAM; p++) if (ofTheSound(p)) params[p]->setValueNotifyingHost(params[p]->convertTo0to1(v[p])); }
void WindbeutelProcessor::setCurrentProgram(int i)
{
    if (i < 0 || i >= getNumPrograms()) return;
    const auto &q = presets()[(size_t)i]; float v[NPARAM]; for (int p = 0; p < NPARAM; p++) v[p] = DEF[p].def; for (auto &s : q.set) v[s.p] = s.v;
    sound(v); program = i; setUserName({});
}
void WindbeutelProcessor::getStateInformation(juce::MemoryBlock &dest)
{
    auto st = apvts.copyState(); st.setProperty("uiScale", uiScale, nullptr); st.setProperty("program", program.load(), nullptr); if (silentBlack) st.setProperty("silentBlack", true, nullptr); st.setProperty("user", userName(), nullptr); midiLearn.save(st, *this); tuning.save(st);
    if (auto x = st.createXml()) copyXmlToBinary(*x, dest);
}
void WindbeutelProcessor::setStateInformation(const void *data, int size)
{
    if (auto x = getXmlFromBinary(data, size)) if (x->hasTagName(apvts.state.getType())) { auto t = juce::ValueTree::fromXml(*x); uiScale = (double)t.getProperty("uiScale", 0.0); program = juce::jlimit(0, getNumPrograms() - 1, (int)t.getProperty("program", 0)); setUserName(t.getProperty("user", "").toString()); silentBlack = (bool)t.getProperty("silentBlack", false); if (!t.getChildWithProperty("id", DEF[FOLLOW].id).isValid()) { silentBlack = true; juce::ValueTree f("PARAM"); f.setProperty("id", DEF[FOLLOW].id, nullptr); f.setProperty("value", 0.0f, nullptr); t.appendChild(f, nullptr); }      /* a project from before 1.3: its melody stays as it was, its black keys stay silent */
         midiLearn.load(t, *this); tuning.load(t); apvts.replaceState(t); }
}
juce::AudioProcessorEditor *WindbeutelProcessor::createEditor() { return new WindbeutelEditor(*this); }
juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new WindbeutelProcessor(); }
