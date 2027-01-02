/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (WINDBEUTEL) */
#include "../common/SwtdPicture.h"
#include "PluginEditor.h"
#include "SwtdGesture.h"
#include "WindowSize.h"
#include "UserPresets.h"
#include "TipsText.h"
#include "ManualText.h"
using namespace wb_ui; using namespace wbp; using juce::Colour;

/* the layout is that of tools/design/place.py, written to Keys.h by assets.py */
namespace {
const Colour AMBER(0xffff8f1c), HOT(0xfffcd98a), NIGHT(0xff0a0603), FOIL(0xffd9b276);      /* one light for everything that shines: amber */
constexpr int rowK[12] = { MUSETTE, BITE, WARM, WOOD, AIR, BUTTONS, BREATH, SHAKE, LIFE, ROOM, SIZE, VOL };
const juce::Rectangle<int> DISPLAY(1160, 8, 302, 42), PREV(1160, 8, 48, 42), NEXT(1364, 8, 38, 42), SAVE(1400, 8, 58, 42), NAME(1208, 8, 164, 42);
inline float sm(float a, float b, float x) { x = juce::jlimit(0.0f, 1.0f, (x - a) / (b - a)); return x * x * (3 - 2 * x); }
/* a picture made for the screen's pixels, put exactly on them (while the window is being resized it only stretches) */
void exact(juce::Graphics &g, const juce::Image &im, juce::Point<float> at, float size, float opacity)
{
    const float s = g.getInternalContext().getPhysicalPixelScaleFactor(); g.setOpacity(opacity);
    if (std::abs((float)im.getWidth() - size * s) < 1.0f) g.drawImageTransformed(im, juce::AffineTransform::scale(1.0f / s).translated(at));
    else g.drawImageTransformed(im, juce::AffineTransform::scale(size / (float)im.getWidth()).translated(at));
}
inline void tap(const pics::Rgb &im, float x, float y, float *o) { x = juce::jlimit(0.0f, (float)im.w - 1.01f, x); y = juce::jlimit(0.0f, (float)im.h - 1.01f, y); const int i = (int)x, j = (int)y; const float p = x - (float)i, q = y - (float)j; const uint8_t *a = &im.p[(size_t)((j * im.w + i) * 3)], *c = a + im.w * 3; for (int z = 0; z < 3; z++) o[z] = ((float)a[z] * (1 - p) + (float)a[z + 3] * p) * (1 - q) + ((float)c[z] * (1 - p) + (float)c[z + 3] * p) * q; }
/* cuts one light out: `weight` says where it is its own (panel units) */
template <class F> juce::Image cut(const pics::Rgb &a, const pics::Rgb &b, float s, juce::Rectangle<float> r, juce::Rectangle<float> &box, F weight)
{
    const auto q = r.transformedBy(juce::AffineTransform::scale(s)).getSmallestIntegerContainer().getIntersection({ 0, 0, a.w, a.h }); auto im = pics::blank(juce::jmax(1, q.getWidth()), juce::jmax(1, q.getHeight())); box = q.toFloat() / s; const juce::Image::BitmapData o(im, juce::Image::BitmapData::writeOnly);
    for (int y = 0; y < q.getHeight(); y++) for (int x = 0; x < q.getWidth(); x++) {
        const size_t i = (size_t)(((y + q.getY()) * a.w + x + q.getX()) * 3); const uint8_t *A = &a.p[i], *B = &b.p[i]; const int most = juce::jmax(B[0] - A[0], B[1] - A[1], B[2] - A[2]); if (most < 3) continue;
        const float on = sm(2, 22, (float)most) * weight(((float)(x + q.getX()) + .5f) / s, ((float)(y + q.getY()) + .5f) / s); const int A8 = juce::jlimit(0, 255, juce::roundToInt(255 * on)); if (A8 < 1) continue;
        ((juce::PixelARGB *)o.getPixelPointer(x, y))->setARGB((uint8_t)A8, (uint8_t)juce::jmin(A8, (int)((float)B[0] * on)), (uint8_t)juce::jmin(A8, (int)((float)B[1] * on)), (uint8_t)juce::jmin(A8, (int)((float)B[2] * on))); }
    return im;
}
/* the light around a word: round at its ends and thinning out, never a box */
float shine(float x, float y, float hw, float hh, float soft) { const float d = std::hypot(juce::jmax(0.0f, std::abs(x) - hw), juce::jmax(0.0f, std::abs(y) - hh)), q = 1 - sm(1.5f, soft, d); return q * std::sqrt(q); }
}
void Lamp::draw(juce::Graphics &g, float l) const { if (l >= .004f && light.isValid()) exact(g, light, box.getPosition(), box.getWidth(), juce::jmin(1.0f, l)); }
bool Lamp::towards(float to, float dt, float up, float down)
{
    v += (to - v) * juce::jmin(1.0f, dt * (to > v ? up : down)); if (std::abs(v - to) < 0.004f) v = to;
    if (std::abs(v - shown) > 0.008f || (v == to && shown != to)) { shown = v; return true; } return false;
}

/* ---- the knobs: each is a picture of itself where it stands, at 64 places of its turn; between two of them it melts. The holes burn up to the value */
Control::Control(Panel &p, int i, int pr) : param(pr), panel(p), index(i) { setMouseCursor(juce::MouseCursor::UpDownResizeCursor); setTitle(DEF[pr].name); }
bool Control::hitTest(int x, int y) { return juce::Point<float>((float)x, (float)y).getDistanceFrom({ SIDE * .5f, SIDE * .5f }) < 52; }
void Control::make(float v)
{
    drawn = v; madeFor = panel.px; const auto &S = panel.dark, &B = panel.lit; const int n = juce::roundToInt(SIDE * panel.px); if (n < 4 || S.w < 4 || B.w < 4) return;
    const float at = v * 63, f = std::floor(at), q = at - f, half = SIDE * .5f, u = (float)SIDE / (float)n, s = (float)S.w / 1500, kx = KNOB_X[index], any = sm(0, .02f, v); const int i0 = juce::jlimit(0, 63, (int)f), i1 = juce::jmin(63, i0 + 1);
    std::vector<uint8_t> cap[2]; const int m = juce::jmax(2, juce::roundToInt(80 * panel.px)); for (int k = 0; k < 2; k++) { if (k == 1 && q < .004f) break; const auto &r = panel.knobs(k ? i1 : i0); const float z = (float)r.h / 80; const int side = r.h, x0 = juce::jlimit(0, r.w - side, juce::roundToInt((kx - 40 - 60) * z)); cap[k].resize((size_t)(m * m * 3)); pics::scale(&r.p[(size_t)(x0 * 3)], side, side, r.w * 3, cap[k].data(), m, m, 3); }
    auto b = pics::blank(n, n);
    { const juce::Image::BitmapData bd(b, juce::Image::BitmapData::writeOnly);
      for (int y = 0; y < n; y++) for (int x = 0; x < n; x++) {
        const float dx = ((float)x + .5f) * u - half, dy = ((float)y + .5f) * u - half, d = std::sqrt(dx * dx + dy * dy); if (d > half) continue; float k[3], q0[3], l[3]; const float X = (kx + dx) * s - .5f, Y = (KNOB_Y + dy) * s - .5f; tap(S, X, Y, q0); tap(B, X, Y, l); for (int z = 0; z < 3; z++) k[z] = q0[z];
        const float on = 1 - sm(37.6f, 39.4f, d); if (on > 0) { const float px_ = (dx + 40) / 80 * (float)m - .5f, py = (dy + 40) / 80 * (float)m - .5f; const int i = juce::jlimit(0, m - 2, (int)std::floor(px_)), j = juce::jlimit(0, m - 2, (int)std::floor(py)); const float a = juce::jlimit(0.f, 1.f, px_ - (float)i), c = juce::jlimit(0.f, 1.f, py - (float)j);
            for (int z = 0; z < 3; z++) { auto get = [&](const std::vector<uint8_t> &p) { const uint8_t *e = &p[(size_t)((j * m + i) * 3 + z)]; return ((float)e[0] * (1 - a) + (float)e[3] * a) * (1 - c) + ((float)e[m * 3] * (1 - a) + (float)e[m * 3 + 3] * a) * c; }; float w = get(cap[0]); if (q >= .004f) w += (get(cap[1]) - w) * q; k[z] += (w - k[z]) * on; } }
        /* the holes: each its own light, one after the other */
        const float ang = (std::atan2(dx, -dy) * 57.29578f + 135) / 270 * 18, fl = std::floor(ang), mid = sm(.30f, .70f, ang - fl); auto burn = [&](int i) { return i < 0 || i > 18 ? 0.0f : any * juce::jlimit(0.0f, 1.0f, v * 18 - (float)i + 1); };
        float shine_ = burn((int)fl) * (1 - mid) + burn((int)fl + 1) * mid; if (ang > 18) shine_ = burn(18) * (1 - sm(.4f, 1.6f, ang - 18)); else if (ang < 0) shine_ = burn(0) * (1 - sm(.4f, 1.6f, -ang)); shine_ *= (1 - sm(half - 6, half - 1, d)) * (1 - on); float most = 0; for (int z = 0; z < 3; z++) { const float e = juce::jmax(0.0f, l[z] - q0[z]) * shine_; most = juce::jmax(most, e); k[z] += e; }
        const float A = juce::jmax(on, juce::jmin(1.0f, most / 14)); if (A < .004f) continue; const int a8 = juce::roundToInt(255 * A); int o[3]; for (int z = 0; z < 3; z++) o[z] = juce::jlimit(0, a8, juce::roundToInt(k[z] * A)); ((juce::PixelARGB *)bd.getPixelPointer(x, y))->setARGB((uint8_t)a8, (uint8_t)o[0], (uint8_t)o[1], (uint8_t)o[2]); } }
    body = pics::finished(b);
}
void Control::paint(juce::Graphics &g)
{
    auto *pr = panel.proc.param(param); const float n = pr->getValue(); if (std::abs(n - drawn) > 1e-5f || madeFor != panel.px) make(n); if (body.isValid()) exact(g, body, {}, (float)SIDE, 1);
    if (panel.proc.midiLearn.isLearning(pr->getParameterIndex())) { g.setColour(HOT); g.drawEllipse(getLocalBounds().toFloat().withSizeKeepingCentre(86, 86), 2); }
}
void Control::mouseEnter(const juce::MouseEvent &) { panel.show(param); }
void Control::mouseExit(const juce::MouseEvent &) { if (!open) panel.show(-1); }
void Control::mouseDown(const juce::MouseEvent &e)
{
    auto *p = panel.proc.param(param);
    if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, p); return; }
    if (e.mods.isCommandDown()) return;      /* (typing a value: swtd::ValueEntry) */
    start = p->getValue(); open = true; grip.take(p); panel.show(param);
}
void Control::mouseDrag(const juce::MouseEvent &e)
{
    if (!open) return;
    auto *p = panel.proc.param(param); const float v = juce::jlimit(0.0f, 1.0f, start - (float)e.getDistanceFromDragStartY() / (e.mods.isShiftDown() ? 1100.0f : 240.0f));
    if (std::abs(v - p->getValue()) > 1e-6f) p->setValueNotifyingHost(v);
}
void Control::mouseUp(const juce::MouseEvent &) { if (!open) return; open = false; grip.letGo(); if (!isMouseOver()) panel.show(-1); }
void Control::mouseDoubleClick(const juce::MouseEvent &e)
{
    if (e.mods.isPopupMenu()) return;
    auto *p = panel.proc.param(param); swtd::gestureTouch(this, p); p->setValueNotifyingHost(p->getDefaultValue()); start = p->getValue();
}
void Control::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w)
{
    const int s = swtd::wheelSteps(this, w); if (s == 0) return;
    auto *p = panel.proc.param(param); const float v = juce::jlimit(0.0f, 1.0f, p->getValue() + (float)s * 0.02f); if (std::abs(v - p->getValue()) < 1e-6f) return;
    swtd::gestureTouch(this, p); p->setValueNotifyingHost(v);
}

Bead::Bead(Panel &p, int i, int pr, int w) : index(i), param(pr), panel(p) { setBounds((int)BEAD_X[i] - 20, (int)BEAD_Y[i] - 20, w, 40); setMouseCursor(juce::MouseCursor::PointingHandCursor); setTitle(DEF[pr].name); }
void Bead::step(float dt) { if (lamp.towards(on() ? .95f : 0.0f, dt, 16, 16)) repaint(); }
bool Bead::on() const { const auto &p = panel.proc; return param == SCALE ? p.scaled() : p.value(param) > .5f && (param != HOLD || p.mine()); }      /* a lamp that does nothing is dark */
void Bead::paint(juce::Graphics &g)
{
    { juce::Graphics::ScopedSaveState k(g); g.addTransform(juce::AffineTransform::translation((float)-getX(), (float)-getY())); lamp.draw(g, lamp.shown); }
    const auto c = juce::Point<float>(BEAD_X[index] - (float)getX(), BEAD_Y[index] - (float)getY()); if (isMouseOver()) { g.setColour(FOIL.withAlpha(.60f)); g.drawEllipse(c.x - 13, c.y - 13, 26, 26, 1.2f); }
    if (panel.proc.midiLearn.isLearning(panel.proc.param(param)->getParameterIndex())) { g.setColour(HOT); g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(2), 6, 2); }
}
void Bead::mouseDown(const juce::MouseEvent &e)
{
    auto *p = panel.proc.param(param); if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, p); return; }
    const bool to = !on(); auto turn = [&](int q, bool v) { auto *w = panel.proc.param(q); if ((w->getValue() > .5f) != v) { swtd::gestureTouch(this, w); w->setValueNotifyingHost(v ? 1.0f : 0.0f); } };
    if (to && param == SCALE && panel.proc.whole(KEY) == 0 && !panel.proc.mine()) panel.chooseScale(panel.proc.whole(KIND)); if (to && param == HOLD) panel.own(); turn(param, to); panel.say(juce::String(DEF[param].name) + "   " + (to ? "ON" : "OFF"));
}

Word::Word(Panel &p, int i, int pr, int v) : index(i), param(pr), value(v), panel(p) { setBounds(juce::Rectangle<int>((int)WORD_W[i], 40).withCentre({ (int)WORD_X[i], (int)WORD_Y[i] })); setMouseCursor(juce::MouseCursor::PointingHandCursor); setTitle(juce::String(DEF[pr].name) + " " + shownAs(pr, (float)v)); }
bool Word::on() const { const auto &p = panel.proc; return param == MINE ? p.mine() : p.whole(param) == value && !(param == SONG && p.mine()); }
void Word::step(float dt) { if (lamp.towards(on() ? 1.0f : 0.0f, dt, 16, 9)) repaint(); }
void Word::paint(juce::Graphics &g)
{
    { juce::Graphics::ScopedSaveState k(g); g.addTransform(juce::AffineTransform::translation((float)-getX(), (float)-getY())); lamp.draw(g, lamp.shown); }
    if (isMouseOver() && !on()) { g.setColour(AMBER.withAlpha(.55f)); g.fillRoundedRectangle(getLocalBounds().toFloat().withSizeKeepingCentre((float)getWidth() - 26, 1.6f).translated(0, 14), .8f); }
    if (panel.proc.midiLearn.isLearning(panel.proc.param(param)->getParameterIndex())) { g.setColour(HOT); g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(4), 6, 2); }
}
void Word::mouseDown(const juce::MouseEvent &e) { if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, panel.proc.param(param)); return; } if (param == MINE) panel.own(); else { if (param == SONG && panel.proc.whole(MINE)) panel.choose(MINE, 0); panel.choose(param, value); } if (param == SAG) winsize::keep("sag", value); }

Slot::Slot(Panel &p, int pr, const float *b) : param(pr), panel(p) { setBounds((int)b[0], (int)b[1], (int)b[2], (int)b[3]); setMouseCursor(juce::MouseCursor::PointingHandCursor); setTitle(DEF[pr].name); }
juce::String Slot::text() const
{
    if (param == KIND || panel.proc.whole(KEY) > 0) return shownAs(param, panel.proc.value(param));
    const int h = panel.proc.whole(LEFT) >= L_LEGATO ? panel.proc.heardKey() : -1; return h < 0 ? juce::String("AUTO") : "AUTO  " + juce::String(toneName(h)) + (h >= 12 ? "m" : "");
}
float Slot::level() const { return param == KIND && panel.proc.whole(KEY) == 0 && !panel.proc.mine() ? .42f : 1; }      /* without a key the scale waits, unless the player's chords tell the key */
void Slot::step() { if (auto t = text(); t != seen || std::abs(level() - lit) > .01f) { seen = t; lit = level(); repaint(); } else if (panel.proc.midiLearn.isLearning(panel.proc.param(param)->getParameterIndex())) repaint(); }
void Slot::paint(juce::Graphics &g)
{
    if (isMouseOver()) { g.setColour(AMBER.withAlpha(.10f)); g.fillRoundedRectangle(getLocalBounds().toFloat().reduced(3), 8); }
    panel.hotText(g, text(), getLocalBounds().toFloat().getCentre(), 20, .055f, level(), (float)getWidth() - 14);
    if (panel.proc.midiLearn.isLearning(panel.proc.param(param)->getParameterIndex())) { g.setColour(HOT); g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(2), 8, 2); }
}
void Slot::mouseDown(const juce::MouseEvent &e)
{
    if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, panel.proc.param(param)); return; }
    juce::PopupMenu m; const int now = panel.proc.whole(param), n = (int)DEF[param].hi; for (int i = 0; i <= n; i++) { m.addItem(i + 1, param == KEY && i == 0 ? juce::String("Auto: the left hand listens for it") : shownAs(param, (float)i), true, i == now); if (param == KEY && i == 0) m.addSeparator(); }
    if (param == KIND) { m.addSeparator(); m.addItem(101, "The melody gives way to the chord, by a semitone", panel.proc.scaled(), panel.proc.value(FOLLOW) > .5f); m.addItem(102, "Black keys only: the five easiest tones", panel.proc.whole(KEY) > 0 && panel.proc.scaled(), panel.proc.value(BLACK) > .5f); }
    juce::Component::SafePointer<Slot> me(this); m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this), [me](int r) { if (me == nullptr || r < 1) return; if (r > 100) { const int q = r == 101 ? FOLLOW : BLACK; me->panel.choose(q, me->panel.proc.whole(q) ? 0 : 1); } else if (me->param == KIND) me->panel.chooseScale(r - 1); else me->panel.choose(KEY, r - 1); });
}
void Slot::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w)
{
    const int d = swtd::wheelSteps(this, w), n = (int)DEF[param].hi + 1; if (d != 0) { const int to = ((panel.proc.whole(param) - d) % n + n) % n; panel.choose(param, to); }
}

/* ---- the picture */
constexpr int SCENE_H = SCENE_Y1 - SCENE_Y0; constexpr double NATIVE = 1.25;      /* the pictures are 1875 wide: more pixels than that they do not have */
Scene::Scene(Panel &p) : juce::Thread("windbeutel picture"), panel(p) { setInterceptsMouseClicks(false, false); setOpaque(false); }
/* a rendered cut-out at the window's size. box: on the panel; mask: how solid it is (empty: solid) */
static warp::Layer cutout(const juce::String &pic, const juce::String &mask, const float *box, float s)
{
    const auto c = pics::unpack(pics::load(pic)); warp::Layer l; l.x = box[0] * s; l.y = (box[1] - (float)SCENE_Y0) * s; l.w = juce::jmax(2, juce::roundToInt(box[2] * s)); l.h = juce::jmax(2, juce::roundToInt(box[3] * s)); const size_t n = (size_t)(l.w * l.h); std::vector<uint8_t> rgb(n * 3), al(n, 255);
    pics::scale(c.p.data(), c.w, c.h, c.w * 3, rgb.data(), l.w, l.h, 3); if (mask.isNotEmpty()) { const auto a = pics::grey(pics::load(mask)); pics::scale(a.p.data(), a.w, a.h, a.w, al.data(), l.w, l.h, 1); }
    l.px.resize(n); for (size_t i = 0; i < n; i++) { juce::PixelARGB p(al[i], rgb[i * 3], rgb[i * 3 + 1], rgb[i * 3 + 2]); p.premultiply(); l.px[i] = p.getNativeARGB(); } return l;
}
Scene::Ptr Scene::make(int at, double px)
{
    auto f = std::make_shared<warp::Place>(); const juce::String n = juce::String(at).paddedLeft('0', 2); const float s = (float)px; f->mesh = fold::stand(fold::LEAST + (fold::MOST - fold::LEAST) * (float)at / (FRAMES - 1)); for (auto &c : f->mesh.p) for (auto &p : c) p = { p.x * s, (p.y + SCENE_AT - (float)SCENE_Y0) * s };
    f->body = cutout("s" + n + "_jpg", "s" + n + "a_png", BOXES[at][0], s);
    for (int k = 0; k < 2; k++) {
        const juce::String side = k ? "r" : "l"; auto &g = f->extra[k], &e = f->extra[2 + k]; const auto &b = f->body; const float *bg = BOXES[at][1 + k]; g = cutout("g" + n + side + "_jpg", {}, bg, s); e = cutout("e" + n + side + "_jpg", "e" + n + side + "a_png", BOXES[at][3 + k], s);
        /* the glow: only where it is brighter than without; and as solid as the instrument itself */
        auto &mark = f->body.mark; mark.resize(b.px.size(), 0); g.weight.assign(g.px.size(), 0);
        for (int y = 0; y < g.h; y++) for (int x = 0; x < g.w; x++) { const int X = juce::roundToInt((float)x + g.x - b.x), Y = juce::roundToInt((float)y + g.y - b.y); if (X < 0 || Y < 0 || X >= b.w || Y >= b.h) continue; const uint32_t B = b.px[(size_t)(Y * b.w + X)]; auto &G = g.px[(size_t)(y * g.w + x)]; const int a = (int)(B >> 24); if (a < 8) { G = 0; continue; }
            juce::PixelARGB c((uint8_t)a, (uint8_t)(G >> 16), (uint8_t)(G >> 8), (uint8_t)G); int most = 0; { juce::PixelARGB o; std::memcpy(&o, &B, 4); o.unpremultiply(); most = juce::jmax(c.getRed() - o.getRed(), c.getGreen() - o.getGreen(), c.getBlue() - o.getBlue()); } c.premultiply(); G = c.getNativeARGB();
            const float edge = juce::jmin((float)juce::jmin(x, g.w - 1 - x), (float)juce::jmin(y, g.h - 1 - y)) / s; g.weight[(size_t)(y * g.w + x)] = (uint8_t)juce::roundToInt(255 * sm(6, 24, (float)most) * sm(0, 12, edge)); if (g.weight[(size_t)(y * g.w + x)] > 0) mark[(size_t)(Y * b.w + X)] = (uint8_t)(1 + k); }
        e.weight.assign(e.px.size(), 0);
        for (int r = 0; r < 9; r++) { const float *q9 = ROWS[at][k][r]; for (int y = 0; y < e.h; y++) for (int x = 0; x < e.w; x++) { const float dx = ((float)x + .5f + e.x) / s - q9[0], dy = ((float)y + .5f + e.y) / s + (float)SCENE_Y0 - q9[1], l = std::abs(dx * q9[2] + dy * q9[3]), t = std::abs(-dx * q9[3] + dy * q9[2]), a = (1 - sm(q9[4] - 3, q9[4], l)) * (1 - sm(q9[5] - 2.6f, q9[5], t)); const auto i = (size_t)(y * e.w + x); const auto w = (uint8_t)juce::roundToInt(255 * a); if (w > e.weight[i]) { e.weight[i] = w; const int X = juce::roundToInt((float)x + e.x - b.x), Y = juce::roundToInt((float)y + e.y - b.y); if (X >= 0 && Y >= 0 && X < b.w && Y < b.h) mark[(size_t)(Y * b.w + X)] = (uint8_t)(3 + k * 9 + r); } } }
    }
    return f;
}
std::shared_ptr<Scene::Room> Scene::build(double px)
{
    auto r = std::make_shared<Room>(); r->w = juce::jmax(4, juce::roundToInt(1500 * px)); r->h = juce::jmax(4, juce::roundToInt(SCENE_H * px)); const float all[4] = { 0, (float)SCENE_Y0, 1500, (float)SCENE_H }; r->low = r->h;
    pics::each(ROOMS + 1, [&](int i) { auto l = i == ROOMS ? cutout("top_jpg", "topa_png", all, (float)px) : cutout("r" + juce::String(i) + "_jpg", {}, all, (float)px); l.px.resize((size_t)(r->w * r->h), 0xff000000u); (i == ROOMS ? r->top : r->px[i]) = std::move(l.px); });
    for (int y = r->h; --y >= 0;) { int most = 0; for (int x = 0; x < r->w; x++) { const uint32_t a = r->px[0][(size_t)(y * r->w + x)], b = r->px[ROOMS - 1][(size_t)(y * r->w + x)]; most += std::abs((int)(a >> 8 & 255) - (int)(b >> 8 & 255)) > 8; } if (most > r->w / 200) r->low = y; }
    for (int y = 0; y < r->h; y++) { const uint32_t *t = &r->top[(size_t)(y * r->w)]; int a = 0, b = r->w, m = r->w / 2; auto solid = [&](int x) { return (t[x] >> 24) > 1; }; if (solid(m)) { a = r->w; b = r->w; } else { for (a = m; a > 0 && !solid(a - 1);) a--; for (b = m; b < r->w && !solid(b);) b++; } r->span.push_back({ a, b }); }
    return r;
}
void Scene::run()
{
    while (!threadShouldExit()) {
        const double p = wantPx; bool need = false; { const juce::ScopedLock l(lock); need = p > 0 && std::abs(p - havePx) > 1e-6; } if (need) { auto r = build(p); const juce::ScopedLock l(lock); room = r; for (auto &q : places) q = {}; havePx = p; ++count; }
        int todo = -1; { const juce::ScopedLock l(lock); const int w = juce::jlimit(0, FRAMES - 1, want.load()); if (p > 0) for (int i = 0; i < 2 * FRAMES && todo < 0; i++) { const int k = w + (i & 1 ? (i + 1) / 2 : -i / 2); if (k >= 0 && k < FRAMES && places[(size_t)k] == nullptr) todo = k; } }      /* the nearest first */
        if (todo < 0) { juce::Thread::wait(-1); continue; }
        auto f = make(todo, p); const juce::ScopedLock l(lock); if (std::abs(p - havePx) < 1e-6) { places[(size_t)todo] = f; ++count; }
    }
}
void Scene::fit(double s) { wantPx = juce::jmin(NATIVE, s); shownA = -1; if (!isThreadRunning()) startThread(juce::Thread::Priority::background); notify(); }
void Scene::now() { for (int i = 0; i < 4000; i++) { { const juce::ScopedLock l(lock); bool all = room != nullptr && std::abs(havePx - wantPx.load()) < 1e-6; for (auto &q : places) all = all && q != nullptr; if (all) break; } juce::Thread::sleep(5); } since = 1; step(.016f); }
void Scene::step(float dt)
{
    if (const int n = panel.proc.beat(); n != beatSeen) { beatSeen = n; quiet = 0; } else quiet += dt;      /* the host stopped asking for sound in the middle of a tone: nobody plays */
    const bool alive = quiet < .5f; const float air = panel.proc.open(), g = alive ? panel.proc.loud() : 0.0f; open = air;
    if (rest) player.place(fold::LEAST + (fold::MOST - fold::LEAST) * std::round(air * (FRAMES - 1)) / (FRAMES - 1)); else player.step(dt, air, panel.proc.trembling() * juce::jmin(1.0f, 2 * g));
    glow += (g - glow) * juce::jmin(1.0f, dt * (g > glow ? 18 : 3.2f)); if (glow < .004f && g <= 0) glow = 0; time += dt; awake = g > .01f ? 4.0f : juce::jmax(0.0f, awake - dt);
    const uint32_t r = alive ? panel.proc.rows() : 0; for (int i = 0; i < 18; i++) { const float t = (r >> i & 1) ? 1.0f : 0.0f; if (down[i] != t) { down[i] += (t - down[i]) * juce::jmin(1.0f, dt * (t > down[i] ? 60 : 45)); if (std::abs(down[i] - t) < .02f) down[i] = t; } }
    /* the candle lives as long as somebody plays */
    flame = awake > 0 ? juce::jmin(1.0f, awake) * (.5f + .30f * std::sin(time * 7.1f + 2 * std::sin(time * 2.3f)) + .20f * std::sin(time * 17.0f + std::sin(time * 5.0f))) : 0.0f;
    /* thirty pictures a second: the whole scene is calculated anew for each, and sixty took two cores while somebody played */
    since += dt; if (since > .029f) { since = 0; compose(); }
    if (std::abs(flame - shownFlame) > .07f || (flame == 0 && shownFlame != 0)) { shownFlame = flame; repaint(juce::Rectangle<int>(150, 170).withCentre({ (int)FLAME_X, (int)FLAME_Y - SCENE_Y0 })); }
}
/* the room, the instrument as it stands at this moment, and what stands before it: one picture */
void Scene::compose()
{
    const float at = juce::jlimit(0.0f, 1.0f, (player.open() - fold::LEAST) / (fold::MOST - fold::LEAST)) * (FRAMES - 1); const int i = juce::jlimit(0, FRAMES - 2, (int)at); if (want.exchange(i) != i) notify();
    Ptr a, b; std::shared_ptr<Room> rm; int ia = -1, ib = -1; { const juce::ScopedLock l(lock); rm = room; for (int k = i; k >= 0 && ia < 0; k--) if (places[(size_t)k]) ia = k; for (int k = i + 1; k < FRAMES && ib < 0; k++) if (places[(size_t)k]) ib = k; if (ia < 0) { ia = ib; ib = -1; } if (ia >= 0) a = places[(size_t)ia]; if (ib >= 0) b = places[(size_t)ib]; }
    if (a == nullptr || rm == nullptr) return; const float s = (float)rm->w / 1500.0f; auto mesh = fold::stand(player.open()); for (auto &c : mesh.p) for (auto &p : c) p = { p.x * s, (p.y + SCENE_AT - (float)SCENE_Y0) * s };
    float most = 0; for (int c = 0; c < fold::COLS; c++) for (int r = 0; r < fold::ROWS; r++) most = juce::jmax(most, std::abs(mesh.p[c][r].x - shownMesh.p[c][r].x), std::abs(mesh.p[c][r].y - shownMesh.p[c][r].y)); bool turn = shownA != ia || shownB != ib || drawnRoom != rm || most > .20f || std::abs(glow - shownGlow) > .015f || (glow == 0 && shownGlow != 0); for (int k = 0; k < 18; k++) turn = turn || down[k] != shownDown[k]; if (!turn) return;
    shownA = ia; shownB = ib; shownMesh = mesh; shownGlow = glow; std::copy(down, down + 18, shownDown);
    if (canvas.getWidth() != rm->w || canvas.getHeight() != rm->h || drawnRoom != rm) canvas = swtd::picture(juce::Image::ARGB, rm->w, rm->h, false); drawnRoom = rm;
    { juce::Image::BitmapData bd(canvas, juce::Image::BitmapData::writeOnly); const warp::Canvas c { (uint32_t *)bd.data, bd.lineStride / 4, rm->w, rm->h }; const float f = at / (FRAMES - 1) * (ROOMS - 1); const int k = juce::jlimit(0, ROOMS - 2, (int)f); const auto mi = (uint32_t)juce::roundToInt(256 * (f - (float)k)); const auto &A = rm->px[k], &B = rm->px[k + 1];
      float m[fold::COLS], level[warp::GROUPS]; std::fill(m, m + fold::COLS, ib < 0 ? 0.0f : juce::jlimit(0.0f, 1.0f, (at - (float)ia) / (float)(ib - ia))); level[0] = level[1] = .12f + .88f * std::pow(juce::jlimit(0.0f, 1.0f, glow), .8f); std::copy(down, down + 18, level + 2);
      const int bands = rm->w > 900 ? 4 : 2; pics::each(bands, [&](int n) { const int top = rm->h * n / bands, bottom = rm->h * (n + 1) / bands;
          for (int y = top; y < bottom; y++) { uint32_t *o = c.p + (ptrdiff_t)y * c.stride; const uint32_t *p = &A[(size_t)(y * rm->w)], *q = &B[(size_t)(y * rm->w)]; if (y < rm->low) std::memcpy(o, p, (size_t)rm->w * 4); else for (int x = 0; x < rm->w; x++) o[x] = warp::narrow(warp::mix(warp::wide(p[x]), warp::wide(q[x]), mi)); }
          warp::draw(c, mesh, *a, b.get(), m, level, top, bottom);
          for (int y = top; y < bottom; y++) { uint32_t *o = c.p + (ptrdiff_t)y * c.stride; const uint32_t *t = &rm->top[(size_t)(y * rm->w)]; auto lay = [&](int x0, int x1) { for (int x = x0; x < x1; x++) { const uint32_t v = t[x], al = v >> 24; if (al == 255) o[x] = v; else if (al > 0) warp::lay(o[x], warp::wide(v)); } }; const auto e = rm->span[(size_t)y]; lay(0, e[0]); lay(e[1], rm->w); } }); }
    repaint();
}
void Scene::paint(juce::Graphics &g)
{
    if (!canvas.isValid()) return; g.setImageResamplingQuality(juce::Graphics::mediumResamplingQuality); g.addTransform(juce::AffineTransform::translation((float)-getX(), (float)-getY())); exact(g, canvas, { 0, (float)SCENE_Y0 }, 1500, 1);
    if (shownFlame > .01f) { const float r = 64 + 8 * shownFlame; juce::ColourGradient c(Colour(0xffffb050).withAlpha(.05f + .15f * shownFlame), FLAME_X, FLAME_Y, Colour(0x00ff8020), FLAME_X + r, FLAME_Y, true); g.setGradientFill(c); g.fillEllipse(FLAME_X - r, FLAME_Y - r, 2 * r, 2 * r); }
}

Panel::Panel(WindbeutelProcessor &p) : proc(p), scene(*this), key(*this, KEY, KEYSLOT), kind(*this, KIND, SCALESLOT)
{
    setSize(W, H); setOpaque(true);
    { const auto m = pics::data("AmaranteRegular_ttf"); face = juce::Typeface::createSystemTypefaceFor(m.getData(), m.getSize()); }
    scene.setBounds(0, SCENE_Y0, W, SCENE_H); addAndMakeVisible(scene);
    auto bead = [&](int pr, int w) { addAndMakeVisible(beads.add(new Bead(*this, beads.size(), pr, w))); }; bead(SCALE, 82); bead(HOLD, 82); bead(LOW, 76); bead(MPE, 66); addAndMakeVisible(key); addAndMakeVisible(kind);
    for (int i = 0; i < 12; i++) { auto *c = controls.add(new Control(*this, i, rowK[i])); c->setBounds(juce::roundToInt(KNOB_X[i]) - Control::SIDE / 2, juce::roundToInt(KNOB_Y) - Control::SIDE / 2, Control::SIDE, Control::SIDE); addAndMakeVisible(c); }
    { int i = 0; auto row = [&](int pr, int n) { for (int v = 0; v < n; v++) addAndMakeVisible(words.add(new Word(*this, i++, pr, v))); }; row(OCT, 3); row(SAG, 4); row(AGE, 4); row(LEFT, 6); addAndMakeVisible(words.add(new Word(*this, i++, MINE, 1))); row(SONG, 3); row(PACE, 3); row(LEVEL, 3); jassert(i == WORDS); }
    help.withTuning(proc.tuning).withZoom().withManual(kManual, "WINDBEUTEL"); help.setBounds(HELP_X - 14, HEAD_Y - 14, 28, 28); addAndMakeVisible(help); kofi.setBounds(CUP_X - 14, HEAD_Y - 14, 28, 28); addAndMakeVisible(kofi);
    entry.setBounds(NAME.reduced(2, 5)); entry.setFont(font(21)); entry.setJustification(juce::Justification::centred); entry.setInputRestrictions(24); entry.setSelectAllWhenFocused(true); entry.setTextToShowWhenEmpty("NAME", AMBER.withAlpha(0.4f));
    entry.setColour(juce::TextEditor::backgroundColourId, Colour(0xff120a04)); entry.setColour(juce::TextEditor::outlineColourId, AMBER.withAlpha(0.5f)); entry.setColour(juce::TextEditor::focusedOutlineColourId, AMBER); entry.setColour(juce::TextEditor::textColourId, HOT); entry.setColour(juce::TextEditor::highlightColourId, AMBER.withAlpha(0.35f)); entry.setColour(juce::TextEditor::highlightedTextColourId, juce::Colours::white);
    entry.onReturnKey = [this] { done(true); }; entry.onEscapeKey = [this] { done(false); }; addChildComponent(entry); entry.toFront(false);
    startTimerHz(60);
}
std::vector<szoom::Section> Panel::sections()
{
    std::vector<szoom::Section> v; for (int q = 0; q < 12; q += 3) { const float x = KNOB_X[q] - 62, w = KNOB_X[q + 2] - KNOB_X[q] + 124; v.push_back({ { x, 704, w, 186 }, { x + 4, 708, w - 8, 24 } }); } return v;
}
const pics::Rgb &Panel::knobs(int at)
{
    auto *q = &strips[0]; for (auto &k : strips) { if (k.at == at) { k.used = ++stripClock; return k.im; } if (k.used < q->used) q = &k; }
    q->at = at; q->used = ++stripClock; q->im = pics::unpack(pics::load("k" + juce::String(at).paddedLeft('0', 2) + "_jpg")); return q->im;
}
void Panel::fit(double s)
{
    if (std::abs(s - px) < 1e-4) return;
    px = s; auto at = [s](double v) { return juce::jmax(1, juce::roundToInt(v * s)); }; const int w = at(W), h = at(H);
    pics::each(2, [&](int i) { (i ? lit : dark) = pics::sized(i ? "lit_jpg" : "panel_jpg", w, h); }); const float z = (float)dark.w / 1500.0f;
    for (auto *b : beads) { const float x = BEAD_X[b->index], y = BEAD_Y[b->index]; b->lamp.light = pics::finished(cut(dark, lit, z, juce::Rectangle<float>(40, 40).withCentre({ x, y }), b->lamp.box, [=](float X, float Y) { return 1 - sm(10, 19, std::hypot(X - x, Y - y)); })); }
    for (auto *q : words) { const float x = WORD_X[q->index], y = WORD_Y[q->index], hw = WORD_W[q->index] * .5f; q->lamp.light = pics::finished(cut(dark, lit, z, q->getBounds().toFloat(), q->lamp.box, [=](float X, float Y) { return shine(X - x, Y - y, hw - 13, 6, 13); })); }
    back = pics::finished(pics::image(dark)); for (auto *k : controls) k->drawn = -1; scene.fit(s); repaint();
}
void Panel::write(juce::Graphics &g, const juce::String &t, juce::Point<float> c, float h, float kern, float most) const
{
    auto f = font(h, kern); float w = juce::GlyphArrangement::getStringWidth(f, t) - kern * h; if (w > most) { f = f.withHeight(f.getHeight() * most / w); h *= most / w; w = most; }
    juce::GlyphArrangement a; a.addLineOfText(f, t, c.x - w * .5f, c.y + .318f * h); a.draw(g);
}
void Panel::hotText(juce::Graphics &g, const juce::String &t, juce::Point<float> c, float h, float kern, float level, float most) const
{
    const float w0 = juce::GlyphArrangement::getStringWidth(font(h, kern), t) - kern * h; if (w0 > most) h *= most / w0; const float w = juce::jmin(w0, most);
    /* its glow: the writing twice out of focus, kept until it says something else */
    const float k = juce::jlimit(.5f, 1.5f, (float)px * .5f), rim = 18; const juce::String key = t + "/" + juce::String(h, 1) + "/" + juce::String(k, 2); auto *at = &glows[0]; for (auto &q : glows) { if (q.key == key) { at = &q; break; } if (q.used < at->used) at = &q; }
    if (at->key != key) {
        const int gw = juce::roundToInt((w + 2 * rim) * k), gh = juce::roundToInt((h + 2 * rim) * k); auto soft = pics::blank(gw, gh); { juce::Graphics q(soft); q.addTransform(juce::AffineTransform::scale(k)); q.setColour(juce::Colours::white); write(q, t, { (float)gw / k * .5f, (float)gh / k * .5f }, h, kern); }
        const size_t n = (size_t)(gw * gh); std::vector<float> a(n), sum(n); juce::Image::BitmapData b(soft, juce::Image::BitmapData::readWrite); for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++) a[(size_t)(y * gw + x)] = (float)b.getPixelPointer(x, y)[juce::PixelARGB::indexA];
        auto blur = [&](float sigma) { std::vector<float> o((size_t)(2 * (int)(3 * sigma) + 1)), z(n); const int R = (int)o.size() / 2; float all = 0; for (int i = -R; i <= R; i++) all += o[(size_t)(i + R)] = std::exp(-.5f * (float)(i * i) / (sigma * sigma)); for (auto &v : o) v /= all;
            for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++) { float v = 0; for (int i = juce::jmax(-R, -x); i <= juce::jmin(R, gw - 1 - x); i++) v += o[(size_t)(i + R)] * a[(size_t)(y * gw + x + i)]; z[(size_t)(y * gw + x)] = v; }
            for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++) { float v = 0; for (int i = juce::jmax(-R, -y); i <= juce::jmin(R, gh - 1 - y); i++) v += o[(size_t)(i + R)] * z[(size_t)((y + i) * gw + x)]; sum[(size_t)(y * gw + x)] += v * (sigma < 3 * k ? .60f : .85f); } }; blur(1.8f * k); blur(5.2f * k);
        for (int y = 0; y < gh; y++) for (int x = 0; x < gw; x++) { const int v = (int)(255.0f * std::pow(juce::jmin(1.0f, sum[(size_t)(y * gw + x)] * .0042f), .62f) * .92f); ((juce::PixelARGB *)b.getPixelPointer(x, y))->setARGB((uint8_t)v, (uint8_t)(v * 226 / 255), (uint8_t)(v * 78 / 255), (uint8_t)(v * 5 / 255)); }
        at->key = key; at->im = pics::finished(soft); }
    at->used = ++glowClock; g.setOpacity(level); g.drawImage(at->im, juce::Rectangle<float>((float)at->im.getWidth() / k, (float)at->im.getHeight() / k).withCentre(c));
    g.setColour(HOT.withAlpha(level)); write(g, t, c, h, kern, w + 1);
}
void Panel::paint(juce::Graphics &g)
{
    if (!back.isValid()) { g.fillAll(NIGHT); return; }
    g.setImageResamplingQuality(juce::Graphics::mediumResamplingQuality); exact(g, back, {}, W, 1);
    if (!g.getClipBounds().intersects(DISPLAY)) return;
    hotText(g, shown >= 0 ? juce::String(DEF[shown].name) + "   " + shownAs(shown, proc.value(shown)) : note.isNotEmpty() ? note : soundName(), NAME.toFloat().getCentre(), 24, 0.06f, 1, (float)NAME.getWidth() - 4);
    auto arrow = [&](juce::Rectangle<int> b, float d) { const auto c = b.getCentre().toFloat(); juce::Path p; p.addTriangle(c.x - d * 5, c.y - 7, c.x - d * 5, c.y + 7, c.x + d * 6, c.y); g.setColour(AMBER.withAlpha(.040f)); for (float w = 1.5f; w < 17; w += 1.5f) g.strokePath(p, juce::PathStrokeType(w, juce::PathStrokeType::curved)); g.setColour(HOT); g.fillPath(p); };
    arrow(PREV, -1); arrow(NEXT, 1); hotText(g, entry.isVisible() ? "OK" : "SAVE", SAVE.toFloat().getCentre().translated(-3, 0), 17, 0.03f, .95f);
}
void Panel::show(int p) { shown = p; repaint(DISPLAY.expanded(2)); }
void Panel::say(const juce::String &t, double ms) { note = t; noteEnd = juce::Time::getMillisecondCounterHiRes() + ms; repaint(DISPLAY.expanded(2)); }
void Panel::choose(int pr, int v)
{
    auto *p = proc.param(pr); const float to = p->convertTo0to1((float)v); if (std::abs(to - p->getValue()) > 1e-6f) { swtd::gestureTouch(this, p); p->setValueNotifyingHost(to); }
    say(juce::String(DEF[pr].name) + "   " + shownAs(pr, (float)v));
}
/* a scale needs a key: without one it takes the tone the left hand has heard, else the simplest */
/* the player holds the chords: some rhythm has to be there for them */
void Panel::own() { if (!proc.playsAlong()) choose(LEFT, L_LEGATO); choose(MINE, 1); say("CHORDS   MINE"); }
void Panel::chooseScale(int v) { if (proc.mine() && proc.whole(KEY) == 0) { choose(KIND, v); return; } if (proc.whole(KEY) == 0) choose(KEY, 1 + (proc.heardKey() >= 0 ? proc.heardKey() % 12 : v == scales::MAJOR ? 0 : 9)); choose(KIND, v); say(juce::String(toneName(proc.whole(KEY) - 1)) + "   " + shownAs(KIND, (float)v)); }
/* the row: the built-in sounds, then the player's own */
void Panel::step(int d)
{
    done(false); const auto own = userpresets::names(); const int f = proc.getNumPrograms(), n = f + own.size(); const auto u = proc.userName(); const int at = u.isNotEmpty() && own.contains(u) ? f + own.indexOf(u) : proc.program.load(), to = (at + d + n) % n;
    if (to < f) proc.setCurrentProgram(to); else userpresets::load(proc, own[to - f]);
}
void Panel::askName() { entry.setText(proc.userName(), false); entry.setVisible(true); entry.grabKeyboardFocus(); repaint(DISPLAY); }
void Panel::done(bool keep)
{
    if (!entry.isVisible()) return;
    const auto t = entry.getText(); if (keep && t.trim().isEmpty()) return;
    entry.setVisible(false); repaint(DISPLAY);
    if (keep) { note = userpresets::save(proc, t, proc.userName()).isNotEmpty() ? "SAVED" : "NOT SAVED"; noteEnd = juce::Time::getMillisecondCounterHiRes() + 1300; }
}
void Panel::menu()
{
    enum { ASK = 1, OVER, DEL, OPEN, FACTORY = 100, OWN = 1000 }; const auto u = proc.userName(); const auto own = userpresets::names(); juce::PopupMenu m;
    for (int i = 0; i < proc.getNumPrograms(); i++) m.addItem(FACTORY + i, proc.getProgramName(i), true, u.isEmpty() && i == proc.program);
    if (!own.isEmpty()) { m.addSectionHeader("YOUR SOUNDS"); for (int i = 0; i < own.size(); i++) m.addItem(OWN + i, own[i], true, own[i] == u); }
    m.addSeparator(); if (u.isNotEmpty()) m.addItem(OVER, "Save \"" + u + "\""); m.addItem(ASK, "Save as..."); if (u.isNotEmpty() && own.contains(u)) { juce::PopupMenu d; d.addItem(DEL, "Yes, delete it"); m.addSubMenu("Delete \"" + u + "\"", d); } m.addItem(OPEN, "Open the folder");
    juce::Component::SafePointer<Panel> me(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withTargetScreenArea(localAreaToGlobal(DISPLAY)), [me, own, u](int r) {
        if (me == nullptr || r == 0) return;
        auto &p = me->proc;
        if (r >= OWN) userpresets::load(p, own[r - OWN]);
        else if (r >= FACTORY) p.setCurrentProgram(r - FACTORY);
        else if (r == ASK) me->askName();
        else if (r == OVER) { me->note = userpresets::save(p, u, u).isNotEmpty() ? "SAVED" : "NOT SAVED"; me->noteEnd = juce::Time::getMillisecondCounterHiRes() + 1300; me->repaint(DISPLAY); }
        else if (r == DEL) { userpresets::file(u).moveToTrash(); p.setCurrentProgram(p.program); }
        else if (r == OPEN) { userpresets::folder().createDirectory(); userpresets::folder().startAsProcess(); }
    });
}
juce::String Panel::at(juce::Point<int> p) const { return SAVE.contains(p) ? "SAVE" : NAME.contains(p) ? "THE DISPLAY" : ""; }
void Panel::mouseDown(const juce::MouseEvent &e)
{
    const auto at = e.getPosition();
    if (SAVE.contains(at)) { if (entry.isVisible()) done(true); else askName(); }
    else if (PREV.contains(at)) step(-1);
    else if (NEXT.contains(at)) step(1);
    else if (DISPLAY.contains(at)) menu();
    else done(false);
}
/* the two helpers are stamped like the writing */
void Help::paint(juce::Graphics &g)
{
    const auto c = getLocalBounds().toFloat().reduced(1.5f); if (isMouseOver()) { g.setColour(AMBER.withAlpha(.30f)); g.fillEllipse(c); }
    auto *p = dynamic_cast<Panel *>(getParentComponent()); g.setColour(FOIL.withAlpha(.92f)); g.drawEllipse(c.reduced(.8f), 1.8f); if (p) p->write(g, "?", c.getCentre(), 18, 0);
}
void Cup::paint(juce::Graphics &g)
{
    const auto c = getLocalBounds().toFloat().reduced(1.5f); if (isMouseOver()) { g.setColour(AMBER.withAlpha(.30f)); g.fillEllipse(c); } g.setColour(FOIL.withAlpha(.92f)); g.drawEllipse(c.reduced(.8f), 1.9f);
    const float w = c.getWidth() * .54f, h = w * 14 / 16; const auto b = c.withSizeKeepingCentre(w, h).translated(.6f, .6f); const auto tf = juce::AffineTransform::scale(w / 16, h / 14).translated(b.getX(), b.getY()); juce::Path cup, handle;
    cup.startNewSubPath(1.2f, 3.6f); cup.lineTo(11.8f, 3.6f); cup.lineTo(11.8f, 8.0f); cup.quadraticTo(11.8f, 12.2f, 8.0f, 12.2f); cup.lineTo(5.0f, 12.2f); cup.quadraticTo(1.2f, 12.2f, 1.2f, 8.0f); cup.closeSubPath(); cup.addRoundedRectangle(0.4f, 2.4f, 12.2f, 1.5f, 0.75f);
    handle.startNewSubPath(12, 4.8f); handle.lineTo(13.2f, 4.8f); handle.quadraticTo(15.0f, 4.8f, 15.0f, 6.4f); handle.quadraticTo(15.0f, 8.1f, 13.2f, 8.1f); handle.lineTo(12, 8.1f); g.fillPath(cup, tf); g.strokePath(handle, juce::PathStrokeType(1.7f * w / 16), tf);
}
void Panel::tick(float dt)
{
    if (const int c = proc.gripNow(); c != chordSeen) { chordSeen = c; if (c >= 0) say(juce::String(toneName(c & 255)) + ((c >> 8) == 255 ? "" : wb::Grip::name(c >> 8)), 2500); }
    scene.step(dt); key.step(); kind.step(); for (auto *w : words) w->step(dt); for (auto *b : beads) b->step(dt);
    for (auto *c : controls) { auto *p = proc.param(c->param); if (std::abs(p->getValue() - c->drawn) > 1e-5f) { c->repaint(); if (c->param == shown) repaint(DISPLAY); } else if (proc.midiLearn.isLearning(p->getParameterIndex())) c->repaint(); }
    if (note.isNotEmpty() && juce::Time::getMillisecondCounterHiRes() > noteEnd) { note = {}; repaint(DISPLAY); }
    if (seen != soundName()) { seen = soundName(); repaint(DISPLAY); }
}
void Panel::timerCallback() { const double now = juce::Time::getMillisecondCounterHiRes(); const float dt = last > 0 ? (float)juce::jlimit(0.001, 0.05, (now - last) * 0.001) : 0.016f; last = now; tick(dt); }

WindbeutelEditor::WindbeutelEditor(WindbeutelProcessor &p) : AudioProcessorEditor(p), panel(p), zoom(*this, panel, Panel::W, Panel::H, HOT, NIGHT), proc(p)
{
    addAndMakeVisible(panel); zoom.setSections(Panel::sections());
    setResizable(true, true); setResizeLimits(Panel::W * 2 / 5, Panel::H * 2 / 5, Panel::W * 2, Panel::H * 2); getConstrainer()->setFixedAspectRatio((double)Panel::W / Panel::H);
    const bool kept = proc.uiScale > 0.1; double s = kept ? proc.uiScale : winsize::last(0);
    if (auto *d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()) { const auto a = d->userArea; const double part = s > 0.1 ? 0.92 : 0.70, most = juce::jmin(a.getWidth() * part / Panel::W, a.getHeight() * part / Panel::H); s = s > 0.1 ? juce::jmin(s, most) : juce::jmin(1.0, most); }
    if (s <= 0.1) s = 0.8;
    s = juce::jlimit(0.4, 2.0, s); setSize(juce::roundToInt(Panel::W * s), juce::roundToInt(Panel::H * s)); ready = true; sharp();
    tips = std::make_unique<swtd::Tips>(this, "windbeutel", kTips);
    tips->setFinder([this](juce::Component &c, juce::Point<int> at) {
        swtd::Found f; if (auto *k = dynamic_cast<wb_ui::Control *>(&c)) { f.param = proc.param(k->param); f.label = DEF[k->param].name; }
        else if (auto *b = dynamic_cast<wb_ui::Bead *>(&c)) f.label = DEF[b->param].name;
        else if (auto *w = dynamic_cast<wb_ui::Word *>(&c)) f.label = DEF[w->param].name;
        else if (auto *q = dynamic_cast<wb_ui::Slot *>(&c)) f.label = DEF[q->param].name;
        else if (&c == &panel) f.label = panel.at(at);
        return f; });
    values = std::make_unique<swtd::ValueEntry>(this, *tips);
    welcome::firstRun("WINDBEUTEL", false);
    if (welcome::pending("WINDBEUTEL")) {
        welcome::Card::Info i; i.plugin = "WINDBEUTEL"; i.title = "WINDBEUTEL"; i.signature = { "DARK TANGO", "LAST METRO", "DEEP SEINE" }; i.glow = AMBER;
        card = std::make_unique<welcome::Card>(i); card->onClose = [me = juce::Component::SafePointer<WindbeutelEditor>(this)] { if (me != nullptr) me->card.reset(); }; addAndMakeVisible(*card); card->setBounds(getLocalBounds());
    }
}
WindbeutelEditor::~WindbeutelEditor() { stopTimer(); if (proc.uiScale > 0.1) winsize::remember(proc.uiScale); }
double WindbeutelEditor::wanted() const
{
    double screen = 1; if (auto *d = juce::Desktop::getInstance().getDisplays().getDisplayForRect(getScreenBounds())) screen = d->scale;
    return juce::jlimit(0.3, 2.5, (double)getWidth() / Panel::W * screen * (double)juce::jmax(0.1f, juce::Component::getApproximateScaleFactorForComponent(this)));
}
void WindbeutelEditor::timerCallback()      /* also when the window moves to a screen with other pixels; under a section zoom the pictures are made larger, once it has arrived */
{
    const double s = wanted(), at = zoom.zoomedSection() < 0 ? s : juce::jlimit(s, juce::jmax(s, 2.0), s * panel.getTransform().mat00 * Panel::W / juce::jmax(1, getWidth()));
    if (std::abs(at - nearBefore) < 1e-4 || nearBefore <= 0) panel.fit(at);
    nearBefore = at; startTimer(150);
}
void WindbeutelEditor::resized()
{
    const float s = (float)getWidth() / (float)Panel::W; panel.setTopLeftPosition(0, 0); zoom.resized(); if (card != nullptr) card->setBounds(getLocalBounds());
    if (ready) { proc.uiScale = s; startTimer(160); }       /* while it is drawn larger the pictures only stretch */
}
