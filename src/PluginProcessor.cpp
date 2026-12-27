/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (WINDBEUTEL) */
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "WindowSize.h"
#include <thread>
using namespace wbp;

static float tapeOf(float v) { const float a[] = { 0, .22f, .42f, .80f }; return a[juce::jlimit(0, 3, juce::roundToInt(v))]; }
juce::String wbp::keyName(int k) { static const char *n[] = { "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" }; return k < 0 ? juce::String() : juce::String(n[k % 12]) + (k < 12 ? " MAJOR" : " MINOR"); }
juce::String wbp::shownAs(int p, float v)
{
    const int i = juce::roundToInt(v);
    if (p == LEFT) { const char *n[] = { "OFF", "SPLIT", "LEGATO", "WALTZ", "TANGO", "POLKA" }; return n[juce::jlimit(0, 5, i)]; }
    if (p == KEY) return i <= 0 ? "AUTO" : keyName(juce::jmin(i, 24) - 1);
    if (p == PACE) { const char *n[] = { "HALF", "NORMAL", "DOUBLE" }; return n[juce::jlimit(0, 2, i)]; }
    if (p == LEVEL) { const char *n[] = { "SOFT", "MEDIUM", "LOUD" }; return n[juce::jlimit(0, 2, i)]; }
    if (p == INST) { const char *n[] = { "BANDONEON", "ACCORDION", "BASS" }; return n[juce::jlimit(0, 2, i)]; }
    if (p == SAG) { const char *n[] = { "OFF", "LIGHT", "MEDIUM", "HEAVY" }; return n[juce::jlimit(0, 3, i)]; }
    if (p == TAPE) { const char *n[] = { "OFF", "LIGHT", "WARM", "DARK" }; return n[juce::jlimit(0, 3, i)]; }
    if (p == OCT) { const char *n[] = { "0", "-1", "-2" }; return n[juce::jlimit(0, 2, i)]; }
    if (isSwitch(p)) return v > .5f ? "ON" : "OFF";
    if (p == VOL) return (v > .05f ? "+" : "") + juce::String(v, 1) + " dB";
    return juce::String(juce::roundToInt(v * 100));
}
std::shared_ptr<const Bank::Three> Bank::get(double sr)
{
    const juce::ScopedLock l(lock); const int key = juce::roundToInt(sr); if (auto have = made[key].lock()) return have;
    auto t = std::make_shared<Three>(); std::thread a[2]; for (int i = 0; i < 2; i++) a[i] = std::thread([&, i] { (*t)[(size_t)(i + 1)].prepare((float)sr, i + 1); }); (*t)[0].prepare((float)sr, 0); for (auto &x : a) x.join();
    made[key] = t; return t;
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
    reeds = bank->get(sr); instNow = whole(INST); const float at = bellows.travel; const int way = bellows.dir; bellows = wb::Bellows(); bellows.travel = at; bellows.dir = way; bellows.prepare((*reeds)[(size_t)instNow], instNow, (float)sr);
    hall = pk::Reverb(); hall.init((float)sr); lastSize = -1; tape.prepare((float)sr); tape.set(tapeOf(value(TAPE))); tape.amt = tape.to; tape.tune(); brake.prepare((float)sr, .84f);
    for (auto &h : held) h = {}; for (auto &t : chordTones) t = -1; hand = wb::LeftHand(); for (auto &k : handKeys) k = -1; pedal = false; cc2 = cc11 = 1; wheel = bendAll = pressAll = 0; std::fill(std::begin(bend), std::end(bend), 0.f); std::fill(std::begin(push), std::end(push), 0.f);
    vol = juce::Decibels::decibelsToGain(value(VOL), -30.0f); fade = 1; untilControls = 0; quietFor = 0; resting = true; controls(true); L.assign((size_t)juce::jmax(block, 512), 0.f); R = L; setLatencySamples(brake.look() + dp::Tape::LAG);
}
void WindbeutelProcessor::silence() { bellows.allOff(); hand.reset(); for (auto &k : handKeys) k = -1; for (auto &h : held) h = {}; for (auto &t : chordTones) t = -1; }
/* every 64 samples: the knobs glide */
void WindbeutelProcessor::controls(bool now)
{
    auto g = [&](float &a, int p) { const float b = value(p); a = now || std::abs(b - a) < 2e-4f ? b : a + (b - a) * .14f; }; auto &s = bellows.s;
    g(s.musette, MUSETTE); g(s.bite, BITE); g(s.warm, WARM); g(s.wood, WOOD); g(s.air, AIR); g(s.buttons, BUTTONS); g(s.breath, BREATH); g(s.shake, SHAKE); g(s.life, LIFE); s.sag = value(SAG) / 3.f;
    const float to = .75f * value(ROOM); wet = now ? to : wet + (to - wet) * .10f; const float z = value(SIZE); if (std::abs(z - lastSize) > 1e-4f) { lastSize = z; hall.set((float)getSampleRate(), .444f * z + .18f * z * z * z, .25f, .45f, .42f); }
    tape.set(tapeOf(value(TAPE))); const float x = juce::jlimit(0.f, 1.f, cc2 * cc11); bellows.expr += (x - bellows.expr) * (now ? 1.f : .16f); bellows.wheel += (wheel - bellows.wheel) * (now ? 1.f : .16f);
    for (auto &k : bellows.keys) if (k.live) { const bool own = k.tag < 128; const int ch = own ? held[k.tag].ch : 1; if (!own || held[k.tag].down || held[k.tag].waits) { k.bend += ((own ? bendOf(ch) : 0.f) - k.bend) * .45f; k.push += ((own ? pushOf(ch) : pressAll) - k.push) * .16f; } k.tuned = tuning.connected() ? tuning.semis[juce::jlimit(0, 127, k.key)] : 0.f; }
}
/* ---- the left hand: the lowest octave plays basses, the next one chords. One key is a major chord, with the next higher key minor, with two of them a seventh, with three a minor seventh */
void WindbeutelProcessor::chord(float vel)
{
    int low = -1, more = 0; for (int n = CHORDS; n < SPLITKEY; n++) if (held[n].left && (held[n].down || held[n].waits)) { if (low < 0) low = n; else more++; }
    int to[4] { -1, -1, -1, -1 }; if (low >= 0) { const int third = more == 1 || more >= 3 ? 3 : 4; const int st[4] { 0, third, 7, more >= 2 ? 10 : -1 }; for (int i = 0; i < 4; i++) if (st[i] >= 0) to[i] = 53 + ((low + st[i] - 53) % 12 + 12) % 12; }
    for (int i = 0; i < 4; i++) if (chordTones[i] >= 0 && chordTones[i] != to[i]) bellows.noteOff(200 + i);
    for (int i = 0; i < 4; i++) if (to[i] >= 0 && chordTones[i] != to[i]) bellows.noteOn(to[i], vel * .85f, 200 + i, 0, tuning.semis[to[i]], .75f * leftLevel());
    for (int i = 0; i < 4; i++) chordTones[i] = to[i];
}
void WindbeutelProcessor::press(int n, float vel, int ch)
{
    if (tuning.skips(n)) return;
    auto &h = held[n]; const bool left = whole(LEFT) == L_SPLIT && n < SPLITKEY; if (h.down || h.waits) lift(n); h = { true, false, ch, n, vel, left }; resting = false; quietFor = 0;
    if (left && n >= CHORDS) { chord(vel); return; }
    if (left) { h.engine = juce::jmax(wb::Reeds::LO, n); bellows.noteOn(h.engine, vel, n, bendOf(ch), tuning.semis[n], leftLevel()); bellows.noteOn(h.engine + 12, vel * .9f, 300 + n, 0, tuning.semis[juce::jmin(127, n + 12)], .8f * leftLevel()); return; }
    h.engine = juce::jlimit(wb::Reeds::LO, wb::Reeds::HI, n - 12 * whole(OCT)); bellows.noteOn(h.engine, vel, n, bendOf(ch), tuning.semis[h.engine]); hand.noteOn(h.engine);
}
void WindbeutelProcessor::lift(int n)
{
    auto &h = held[n]; const bool left = h.left; h.down = h.waits = false; if (left && n >= CHORDS) { chord(.6f); return; } bellows.noteOff(n); if (left) bellows.noteOff(300 + n); else hand.noteOff(h.engine);
}
/* the left hand that plays by itself */
void WindbeutelProcessor::accompany(int n)
{
    auto off = [this](int v) { bellows.noteOff(400 + v); handKeys[v] = -1; }; auto on = [this](int v, int k, float lev, float vel) { k = juce::jlimit(wb::Reeds::LO, wb::Reeds::HI, k); handKeys[v] = k; bellows.noteOn(k, vel, 400 + v, 0, tuning.semis[k], lev * leftLevel(), false); };
    if (!playsAlong()) { if (wasAlong) hand.stop(on, off); wasAlong = false; chordShown = -1; hand.run((float)n / (float)getSampleRate(), song, [](int, int, float, float) {}, [](int) {}, false); return; }
    wasAlong = true; hand.style = whole(LEFT) - L_LEGATO; hand.fixed = whole(KEY); hand.pace = whole(PACE) == 0 ? .5f : whole(PACE) == 2 ? 2.f : 1.f; hand.life = value(LIFE) * 2; hand.deep = instNow == wb::BASSO;
    const float dt = (float)n / (float)getSampleRate(); hand.run(dt, song, on, off); if (song.runs) song.ppq += dt * song.bpm / 60; if (hand.turnHere && bellows.travel > .72f) bellows.change(.30f);
    chordShown = hand.now.root < 0 ? -1 : hand.now.root + 12 * hand.now.kind;
}
void WindbeutelProcessor::handle(const juce::MidiMessage &m)
{
    const int ch = juce::jlimit(1, 16, m.getChannel()); const bool own = value(MPE) > .5f && ch > 1;
    if (m.isNoteOn()) { if (own) push[ch] = 0; press(m.getNoteNumber(), m.getFloatVelocity(), ch); }
    else if (m.isNoteOff()) { auto &h = held[m.getNoteNumber()]; if (!h.down) return; if (pedal) { h.down = false; h.waits = true; } else lift(m.getNoteNumber()); }
    else if (m.isPitchWheel()) { const float x = (float)(m.getPitchWheelValue() - 8192) / 8192.f; if (own) bend[ch] = 48 * x; else bendAll = 2 * x; }
    else if (m.isChannelPressure()) { const float x = (float)m.getChannelPressureValue() / 127.f; if (own) push[ch] = x; else pressAll = x; }
    else if (m.isAftertouch()) pressAll = (float)m.getAfterTouchValue() / 127.f;
    else if (m.isAllNotesOff() || m.isAllSoundOff()) silence();
    else if (m.isController()) { const float x = (float)m.getControllerValue() / 127.f; switch (m.getControllerNumber()) {
        case 1: wheel = x; break; case 2: cc2 = x; break; case 11: cc11 = x; break;
        case 64: pedal = x >= .5f; if (!pedal) for (int n = 0; n < 128; n++) if (held[n].waits) lift(n); break; default: break; } }
}
void WindbeutelProcessor::render(float *l, float *r, int n)
{
    if (resting) { std::fill(l, l + n, 0.f); std::fill(r, r + n, 0.f); vol = juce::Decibels::decibelsToGain(value(VOL), -30.0f); controls(true); if (song.runs) song.ppq += n / getSampleRate() * song.bpm / 60; return; }
    const float sr = (float)getSampleRate();
    while (n > 0) {
        if (untilControls <= 0) { controls(false); untilControls = 64; }
        const int c = juce::jmin(n, untilControls, wb::Bellows::B); std::fill(l, l + c, 0.f); std::fill(r, r + c, 0.f); accompany(c); bellows.run(l, r, c);
        const bool other = whole(INST) != instNow; const float to = juce::Decibels::decibelsToGain(value(VOL), -30.0f), step = 1 / (.012f * sr); float most = 0;
        for (int i = 0; i < c; i++) {
            fade = juce::jlimit(0.f, 1.f, fade + (other ? -step : step)); float x = l[i] * fade, y = r[i] * fade, a = 0, b = 0; hall.run(x, y, a, b, 1.f); x += wet * a; y += wet * b;
            vol += (to - vol) * .002f; const float v = vol * .60f; x *= .32f; y *= .32f; tape.run(x, y); x *= v / .32f; y *= v / .32f;      /* (the level the tape likes) */ brake.run(x, y);
            auto safe = [](float q) { return q > .9f ? .9f + .07f * std::tanh((q - .9f) / .07f) : q < -.9f ? -.9f + .07f * std::tanh((q + .9f) / .07f) : q; };
            l[i] = safe(x); r[i] = safe(y); if (!std::isfinite(l[i]) || !std::isfinite(r[i])) { l[i] = r[i] = 0; brake.clear(); bellows.quiet(); hall.clear(); tape.prepare(sr); } most = juce::jmax(most, std::abs(l[i]), std::abs(r[i])); }
        if (other && fade <= 0) { instNow = whole(INST); bellows.allOff(); bellows.quiet(); hand.reset(); for (auto &k : handKeys) k = -1; bellows.take((*reeds)[(size_t)instNow], instNow); for (auto &t : chordTones) t = -1; for (int k = 0; k < 128; k++) if (held[k].down || held[k].waits) { const auto h = held[k]; held[k] = {}; press(k, h.vel, h.ch); held[k].down = h.down; held[k].waits = h.waits; } }      /* the other instrument takes over what is held */
        if (most < 2e-5f && bellows.idle) { quietFor += c; if (quietFor > (int)(1.2f * sr)) resting = true; } else quietFor = 0;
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
    tuning.update(); int pos = 0;
    for (const auto meta : midi) { const int at = juce::jlimit(0, n, meta.samplePosition); if (at > pos) { out(pos, at); pos = at; } if (meta.numBytes > 3) continue; /* (SysEx: nothing here, and copying it would need memory) */ const auto m = meta.getMessage(); if (!midiLearn.handle(m, *this, value(MPE) > .5f && m.getChannel() > 1)) handle(m); }
    if (pos < n) out(pos, n);
    for (int c = 2; c < buf.getNumChannels(); c++) buf.clear(c, 0, n);
    /* what the picture shows */
    float most = 0; for (int i = 0; i < n; i++) most = juce::jmax(most, std::abs(buf.getSample(0, i))); uint32_t t = 0;
    for (int k = 0; k < 128; k++) if (held[k].down || held[k].waits) { const bool right = k >= SPLITKEY; const int row = 8 - juce::jlimit(0, 8, right ? (k - 60) / 4 : (k - 24) / 4); t |= 1u << (row + (right ? 9 : 0)); }
    for (int k : handKeys) if (k >= 0) t |= 1u << (8 - juce::jlimit(0, 8, (k - 36) / 4));
    keyShown = hand.key; rowsShown = t; openShown = bellows.dir ? 1 - bellows.travel : bellows.travel; loudShown = juce::jlimit(0.f, 1.f, std::pow(most / juce::jmax(.05f, vol) * 3.2f, .6f));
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
    auto st = apvts.copyState(); st.setProperty("uiScale", uiScale, nullptr); st.setProperty("program", program.load(), nullptr); st.setProperty("user", userName(), nullptr); midiLearn.save(st, *this);
    if (auto x = st.createXml()) copyXmlToBinary(*x, dest);
}
void WindbeutelProcessor::setStateInformation(const void *data, int size)
{
    if (auto x = getXmlFromBinary(data, size)) if (x->hasTagName(apvts.state.getType())) { auto t = juce::ValueTree::fromXml(*x); uiScale = (double)t.getProperty("uiScale", 0.0); program = juce::jlimit(0, getNumPrograms() - 1, (int)t.getProperty("program", 0)); setUserName(t.getProperty("user", "").toString()); midiLearn.load(t, *this); apvts.replaceState(t); }
}
juce::AudioProcessorEditor *WindbeutelProcessor::createEditor() { return new WindbeutelEditor(*this); }
juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new WindbeutelProcessor(); }
