/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (WINDBEUTEL) */
/* Paris, evening. An old box before the station clock, its bellows spread like a sun. It opens and closes with the air the engine really moves, the cloth behind the carving glows as loud as it
 * sounds, the buttons at its ends go down with the keys. Everything is rendered (tools/design): the instrument in 21 places of the bellows and bent to every place between them (Fold.h, Warp.h), the room, the board dark and alight, the knobs in 64 positions where they stand. */
#pragma once
#include "../common/SwtdPicture.h"
#include "PluginProcessor.h"
#include "Pictures.h"
#include "Warp.h"
#include "Keys.h"
#include "SwtdKofi.h"
#include "SwtdHelp.h"
#include "SwtdGrip.h"
#include "SwtdWelcome.h"
#include "SectionZoom.h"
#include <array>

namespace wb_ui {
class Panel;
/* one light: cut out of the lit picture, laid over the dark one, as strong as it shines */
struct Lamp { juce::Image light; juce::Rectangle<float> box; float v = 0, shown = 0; void draw(juce::Graphics &, float level) const; bool towards(float to, float dt, float up, float down); };
class Control : public juce::Component      /* a turned knob, and the little holes around it, alight as far as it is turned */
{
public:
    static constexpr int SIDE = 116;
    Control(Panel &p, int index, int param);
    void paint(juce::Graphics &) override;
    bool hitTest(int, int) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    void mouseDoubleClick(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    void mouseEnter(const juce::MouseEvent &) override;
    void mouseExit(const juce::MouseEvent &) override;
    const int param; float drawn = -1;
private:
    void make(float value);
    Panel &panel; const int index; float start = 0; bool open = false; swtd::Grip grip; juce::Image body; double madeFor = 0;
};
class Bead : public juce::Component         /* a switch: a small lamp */
{
public:
    Bead(Panel &p, int index, int param, int width);
    void paint(juce::Graphics &) override; void step(float dt);
    void mouseDown(const juce::MouseEvent &) override;
    void mouseEnter(const juce::MouseEvent &) override { repaint(); }
    void mouseExit(const juce::MouseEvent &) override { repaint(); }
    bool on() const;
    const int index, param; Lamp lamp;
private:
    Panel &panel;
};
class Word : public juce::Component         /* OCT, SAG, AGE, the left hand: one of the words glows */
{
public:
    Word(Panel &p, int index, int param, int value);
    bool hitTest(int x, int) override { return x >= 3 && x < getWidth() - 3; }      /* (the light reaches further than the word) */
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseEnter(const juce::MouseEvent &) override { repaint(); }
    void mouseExit(const juce::MouseEvent &) override { repaint(); }
    void step(float dt);
    bool on() const; const int index, param, value; Lamp lamp;
private:
    Panel &panel;
};
class Slot : public juce::Component      /* under glass: the key, and the scale both hands play in. A click opens the list */
{
public:
    Slot(Panel &p, int param, const float *box);
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    void mouseEnter(const juce::MouseEvent &) override { repaint(); }
    void mouseExit(const juce::MouseEvent &) override { repaint(); }
    void step(); juce::String text() const; float level() const; const int param;
private:
    juce::String seen; float lit = -1; Panel &panel;
};
/* the picture. The places of the bellows come from a thread of its own, the last few are kept; between two of them it melts */
class Scene : public juce::Component, private juce::Thread
{
public:
    explicit Scene(Panel &p);
    ~Scene() override { stopThread(4000); }
    void paint(juce::Graphics &) override;
    void step(float dt);
    void fit(double scale);
    bool settled() const { return shownA >= 0; }
    void now();                               /* waits until the picture for the present place is there (tests) */
    float open = -1, glow = 0; bool rest = false;      /* rest: as it stands when nobody moves it (pictures for the website) */
    fold::Player player;
private:
    using Ptr = std::shared_ptr<warp::Place>; struct Room { int w = 0, h = 0, low = 0; std::vector<uint32_t> px[ROOMS], top; std::vector<std::array<int, 2>> span; };      /* low: from this row on the rooms differ; span: in every row where something stands before the instrument, left and right */
    void run() override; static Ptr make(int at, double px); static std::shared_ptr<Room> build(double px); void compose();
    Panel &panel; juce::CriticalSection lock; std::array<Ptr, FRAMES> places; std::shared_ptr<Room> room; double havePx = 0; std::atomic<int> want { -1 }; std::atomic<double> wantPx { 0 }; std::atomic<int> count { 0 };
    juce::Image canvas; std::shared_ptr<Room> drawnRoom; fold::Mesh shownMesh; int shownA = -1, shownB = -1, shownCount = -1; float shownGlow = -1, shownFlame = 0, down[18] {}, shownDown[18] {}, awake = 0, flame = 0, time = 0; int beatSeen = -1; float quiet = 0, since = 1;
};
class Help : public swtd::HelpButton { public: using swtd::HelpButton::HelpButton; void paint(juce::Graphics &) override; };
class Cup : public swtd::KofiButton { public: void paint(juce::Graphics &) override; };
class Panel : public juce::Component, private juce::Timer
{
public:
    static constexpr int W = 1500, H = 1012;
    explicit Panel(WindbeutelProcessor &);
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void step(int dir);
    void askName();
    juce::String at(juce::Point<int>) const;
    juce::String soundName() const { const auto u = proc.userName(); return u.isNotEmpty() ? u : proc.getProgramName(proc.program); }
    void fit(double scale);
    static std::vector<szoom::Section> sections();
    void show(int p); void say(const juce::String &t, double ms = 1300);
    int shownNow() const { return shown; }
    void choose(int param, int v); void chooseScale(int v); void own(); int chordSeen = -1;
    void tick(float dt);
    juce::Font font(float h, float kern = 0) const { return juce::Font(juce::FontOptions(face)).withPointHeight(h).withExtraKerningFactor(kern); }
    void hotText(juce::Graphics &, const juce::String &, juce::Point<float> middle, float height, float kern, float level, float most = 1e6f) const;      /* writing that glows */
    void write(juce::Graphics &, const juce::String &, juce::Point<float> middle, float height, float kern, float most = 1e6f) const;      /* centred on its capitals */
    const pics::Rgb &knobs(int place);                                  /* the row of knobs at one of its 64 positions */
    WindbeutelProcessor &proc;
    juce::OwnedArray<Control> controls; juce::OwnedArray<Bead> beads; juce::OwnedArray<Word> words; Scene scene; Slot key, kind;
    Cup kofi; Help help { "windbeutel" };
    juce::Image back; pics::Rgb dark, lit; double px = 0; juce::Typeface::Ptr face;
private:
    void timerCallback() override;
    void menu(); void done(bool keep);
    struct Glow { juce::String key; juce::Image im; uint32_t used = 0; }; mutable Glow glows[14]; mutable uint32_t glowClock = 0;
    struct Strip { int at = -1; uint32_t used = 0; pics::Rgb im; } strips[10]; uint32_t stripClock = 0;
    juce::TextEditor entry; int shown = -1; juce::String seen, note; double noteEnd = 0, last = 0;
};
}
class WindbeutelEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit WindbeutelEditor(WindbeutelProcessor &);
    ~WindbeutelEditor() override;
    void paint(juce::Graphics &g) override { g.fillAll(juce::Colour(0xff0a0603)); }
    void resized() override;
    void sharp() { stopTimer(); nearBefore = 0; timerCallback(); }
    wb_ui::Panel panel;
    szoom::Driver zoom;                      /* (after the panel: gone before it) */
    juce::Component *welcomeCard() const { return card.get(); }
private:
    void timerCallback() override;
    std::unique_ptr<swtd::Tips> tips; std::unique_ptr<swtd::ValueEntry> values; std::unique_ptr<welcome::Card> card; double nearBefore = 0;
    double wanted() const;
    WindbeutelProcessor &proc; bool ready = false;
    swtd::SoftWindow softWindow { *this };      /* Windows: drawn in software (SwtdPicture.h) */
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WindbeutelEditor)
};
