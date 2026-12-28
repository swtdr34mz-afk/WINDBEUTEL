/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (WINDBEUTEL) */
#include "PluginEditor.h"
#include "SwtdGesture.h"
#include "WindowSize.h"
#include "UserPresets.h"
#include "TipsText.h"
#include "ManualText.h"
#include "Keys.h"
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
bool Bead::on() const { const auto &p = panel.proc; return p.value(param) > .5f && (param == MPE || p.whole(KEY) > 0) && (param != BLACK || p.value(SCALE) > .5f); }      /* a lamp that does nothing is dark */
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
    if (to && param != MPE) { if (panel.proc.whole(KEY) == 0) panel.chooseScale(panel.proc.whole(KIND)); turn(SCALE, true); } turn(param, to); panel.say(juce::String(DEF[param].name) + "   " + (to ? "ON" : "OFF"));
}

Word::Word(Panel &p, int i, int pr, int v) : index(i), param(pr), value(v), panel(p) { setBounds(juce::Rectangle<int>((int)WORD_W[i], 40).withCentre({ (int)WORD_X[i], (int)WORD_Y[i] })); setMouseCursor(juce::MouseCursor::PointingHandCursor); setTitle(juce::String(DEF[pr].name) + " " + shownAs(pr, (float)v)); }
bool Word::on() const { return panel.proc.whole(param) == value; }
void Word::step(float dt) { if (lamp.towards(on() ? 1.0f : 0.0f, dt, 16, 9)) repaint(); }
void Word::paint(juce::Graphics &g)
{
    { juce::Graphics::ScopedSaveState k(g); g.addTransform(juce::AffineTransform::translation((float)-getX(), (float)-getY())); lamp.draw(g, lamp.shown); }
    if (isMouseOver() && !on()) { g.setColour(AMBER.withAlpha(.55f)); g.fillRoundedRectangle(getLocalBounds().toFloat().withSizeKeepingCentre((float)getWidth() - 26, 1.6f).translated(0, 14), .8f); }
    if (panel.proc.midiLearn.isLearning(panel.proc.param(param)->getParameterIndex())) { g.setColour(HOT); g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(4), 6, 2); }
}
void Word::mouseDown(const juce::MouseEvent &e) { if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, panel.proc.param(param)); return; } panel.choose(param, value); if (param == SAG) winsize::keep("sag", value); }

Slot::Slot(Panel &p, int pr, const float *b) : param(pr), panel(p) { setBounds((int)b[0], (int)b[1], (int)b[2], (int)b[3]); setMouseCursor(juce::MouseCursor::PointingHandCursor); setTitle(DEF[pr].name); }
juce::String Slot::text() const
{
    if (param == KIND || panel.proc.whole(KEY) > 0) return shownAs(param, panel.proc.value(param));
    const int h = panel.proc.whole(LEFT) >= L_LEGATO ? panel.proc.heardKey() : -1; return h < 0 ? juce::String("AUTO") : "AUTO  " + juce::String(toneName(h)) + (h >= 12 ? "m" : "");
}
float Slot::level() const { return param == KIND && panel.proc.whole(KEY) == 0 ? .42f : 1; }      /* without a key the scale waits */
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
    juce::PopupMenu m; const int now = panel.proc.whole(param), n = (int)DEF[param].hi; for (int i = 0; i <= n; i++) { m.addItem(i + 1, param == KEY && i == 0 ? juce::String("Auto: every key as it is, the left hand listens") : shownAs(param, (float)i), true, i == now); if (param == KEY && i == 0) m.addSeparator(); }
    juce::Component::SafePointer<Slot> me(this); m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this), [me](int r) { if (me == nullptr || r < 1) return; if (me->param == KIND) me->panel.chooseScale(r - 1); else me->panel.choose(KEY, r - 1); });
}
void Slot::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w)
{
    const int d = swtd::wheelSteps(this, w), n = (int)DEF[param].hi + 1; if (d != 0) { const int to = ((panel.proc.whole(param) - d) % n + n) % n; panel.choose(param, to); }
}

/* ---- the picture */
constexpr int SCENE_H = SCENE_Y1 - SCENE_Y0; constexpr double NATIVE = 1.25;      /* the pictures are 1875 wide: more pixels than that they do not have */
Scene::Scene(Panel &p) : juce::Thread("windbeutel picture"), panel(p) { setInterceptsMouseClicks(false, false); setOpaque(false); }
Scene::Ptr Scene::make(int at, double px)
{
    auto f = std::make_shared<Frame>(); f->at = at; f->px = px; const juce::String n = juce::String(at).paddedLeft('0', 2); const float s = (float)px;
    const auto src = pics::unpack(pics::load("s" + n + "_jpg")); const int w = juce::jmax(4, juce::roundToInt(1500 * px)), h = juce::jmax(4, juce::roundToInt(SCENE_H * px)); pics::Rgb base; base.w = w; base.h = h; base.p.resize((size_t)(w * h * 3)); pics::scale(src.p.data(), src.w, src.h, src.w * 3, base.p.data(), w, h, 3);
    f->base = { pics::image(base), { 0, (float)SCENE_Y0, 1500, (float)h / s } };
    /* a part of the other picture, laid over this one where they differ; `weight` in panel units */
    auto over = [&](const pics::Rgb &o, const float *box, juce::Rectangle<float> r, bool light, auto weight) {
        const auto q = r.getIntersection({ box[0], box[1], box[2], box[3] }).translated(0, -(float)SCENE_Y0).transformedBy(juce::AffineTransform::scale(s)).getSmallestIntegerContainer().getIntersection({ 0, 0, w, h }); Part p; if (q.getWidth() < 1 || q.getHeight() < 1) return p; auto im = pics::blank(q.getWidth(), q.getHeight()); p.box = { (float)q.getX() / s, (float)q.getY() / s + SCENE_Y0, (float)q.getWidth() / s, (float)q.getHeight() / s };
        const float kx = (float)o.w / box[2], ky = (float)o.h / box[3]; const juce::Image::BitmapData bd(im, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < q.getHeight(); y++) for (int x = 0; x < q.getWidth(); x++) { const float X = ((float)(x + q.getX()) + .5f) / s, Y = ((float)(y + q.getY()) + .5f) / s + SCENE_Y0; float a = weight(X, Y); if (a <= .004f) continue; float c[3]; tap(o, (X - box[0]) * kx - .5f, (Y - box[1]) * ky - .5f, c); const uint8_t *B = &base.p[(size_t)(((y + q.getY()) * w + x + q.getX()) * 3)];
            if (light) { const float most = juce::jmax(c[0] - (float)B[0], c[1] - (float)B[1], c[2] - (float)B[2]); a *= sm(6, 24, most); if (a <= .004f) continue; }
            const int A = juce::roundToInt(255 * a); ((juce::PixelARGB *)bd.getPixelPointer(x, y))->setARGB((uint8_t)A, (uint8_t)juce::jmin(A, (int)(c[0] * a + .5f)), (uint8_t)juce::jmin(A, (int)(c[1] * a + .5f)), (uint8_t)juce::jmin(A, (int)(c[2] * a + .5f))); }
        p.im = im; return p; };
    for (int k = 0; k < 2; k++) {
        const juce::String side = k ? "r" : "l"; { const auto o = pics::unpack(pics::load("g" + n + side + "_jpg")); const float *b = CLOTH[at][k]; f->cloth[k] = over(o, b, { b[0], b[1], b[2], b[3] }, true, [b](float X, float Y) { return sm(0, 12, juce::jmin(X - b[0], b[0] + b[2] - X)) * sm(0, 12, juce::jmin(Y - b[1], b[1] + b[3] - Y)); }); }
        const auto o = pics::unpack(pics::load("e" + n + side + "_jpg")); const float *b = ENDS[at][k];
        for (int r = 0; r < 9; r++) { const float *q = ROWS[at][k][r]; const float ex = std::abs(q[2]) * q[4] + std::abs(q[3]) * q[5] + 2, ey = std::abs(q[3]) * q[4] + std::abs(q[2]) * q[5] + 2; f->row[k * 9 + r] = over(o, b, juce::Rectangle<float>(2 * ex, 2 * ey).withCentre({ q[0], q[1] }), false, [q](float X, float Y) { const float dx = X - q[0], dy = Y - q[1], l = std::abs(dx * q[2] + dy * q[3]), t = std::abs(-dx * q[3] + dy * q[2]); return (1 - sm(q[4] - 3, q[4], l)) * (1 - sm(q[5] - 2.6f, q[5], t)); }); }
    }
    return f;
}
Scene::Ptr Scene::find(int at) { for (auto &k : kept) if (k->at == at && std::abs(k->px - wantPx.load()) < 1e-6) return k; return {}; }
void Scene::run()
{
    while (!threadShouldExit()) {
        int todo = -1; const double p = wantPx; { const juce::ScopedLock l(lock); const int w = want, dir = ahead; for (int i : { w, w + 1, w + dir * 2, w + dir * 3, w - 1 }) if (i >= 0 && i < FRAMES && p > 0 && find(i) == nullptr) { todo = i; break; } }
        if (todo < 0) { juce::Thread::wait(-1); continue; }
        auto f = make(todo, p); const juce::ScopedLock l(lock); while (kept.size() > 7) { auto old = kept.begin(); for (auto i = kept.begin(); i != kept.end(); ++i) if (std::abs((*i)->px - p) > 1e-6 || (*i)->used < (*old)->used) old = i; kept.erase(old); } f->used = ++clock; kept.push_back(f);
    }
}
void Scene::fit(double s) { wantPx = juce::jmin(NATIVE, s); shownA = -1; if (!isThreadRunning()) startThread(juce::Thread::Priority::background); notify(); }
void Scene::now() { for (int i = 0; i < 400; i++) { step(.016f); { const juce::ScopedLock l(lock); if (a != nullptr && a->at == want && std::abs(a->px - wantPx.load()) < 1e-6 && (b != nullptr || want >= FRAMES - 1)) return; } juce::Thread::sleep(10); } }
void Scene::step(float dt)
{
    if (const int n = panel.proc.beat(); n != beatSeen) { beatSeen = n; quiet = 0; } else quiet += dt;      /* the host stopped asking for sound in the middle of a tone: nobody plays */
    const bool alive = quiet < .5f; const float to = panel.proc.open(), g = alive ? panel.proc.loud() : 0.0f; if (open < 0) open = to; const float d = to - open; open += d * juce::jmin(1.0f, dt * 7); if (std::abs(d) < .0006f) open = to;      /* where it turns round it swings */
    glow += (g - glow) * juce::jmin(1.0f, dt * (g > glow ? 18 : 3.2f)); if (glow < .004f && g <= 0) glow = 0; time += dt; awake = g > .01f ? 4.0f : juce::jmax(0.0f, awake - dt);
    bool moved = false; const uint32_t r = alive ? panel.proc.rows() : 0; for (int i = 0; i < 18; i++) { const float t = (r >> i & 1) ? 1.0f : 0.0f; if (down[i] != t) { down[i] += (t - down[i]) * juce::jmin(1.0f, dt * (t > down[i] ? 38 : 20)); if (std::abs(down[i] - t) < .02f) down[i] = t; moved = true; } }
    const float full = juce::jlimit(0.0f, 1.0f, open) * (FRAMES - 1), at = still ? std::round(full) : full; const int i = juce::jmin(FRAMES - 2, (int)at); ahead = d >= 0 ? 1 : -1; if (want != i) { want = i; notify(); }
    /* the candle lives as long as somebody plays */
    flame = awake > 0 ? juce::jmin(1.0f, awake) * (.5f + .30f * std::sin(time * 7.1f + 2 * std::sin(time * 2.3f)) + .20f * std::sin(time * 17.0f + std::sin(time * 5.0f))) : 0.0f;
    { const juce::ScopedLock l(lock); auto x = find(i), y = find(i + 1); if (x != nullptr) { a = x; b = y; x->used = ++clock; if (y != nullptr) y->used = ++clock; } }
    if (a == nullptr) return;
    for (auto *f : { a.get(), b.get() }) if (f != nullptr && f->raw) { f->base.im = pics::finished(f->base.im); for (auto &c : f->cloth) if (c.im.isValid()) c.im = pics::finished(c.im); for (auto &c : f->row) if (c.im.isValid()) c.im = pics::finished(c.im); f->raw = false; }
    const float m = a->at == i && b != nullptr ? at - (float)i : 0.0f; wait += dt; const bool turn = a->at != shownA || std::abs(m - shownMix) > .02f || std::abs(glow - shownGlow) > .008f || (glow == 0 && shownGlow != 0) || moved;
    if (turn && (wait > .028f || moved)) { wait = 0; shownA = a->at; shownMix = m; shownGlow = glow; shownFlame = flame; repaint(); } else if (std::abs(flame - shownFlame) > .07f || (flame == 0 && shownFlame != 0)) { shownFlame = flame; repaint(juce::Rectangle<int>(150, 170).withCentre({ (int)FLAME_X, (int)FLAME_Y - SCENE_Y0 })); }
}
void Scene::paint(juce::Graphics &g)
{
    if (a == nullptr) return; g.setImageResamplingQuality(juce::Graphics::mediumResamplingQuality); g.addTransform(juce::AffineTransform::translation((float)-getX(), (float)-getY())); auto lay = [&](const Part &p, float o) { if (o > .004f && p.im.isValid()) exact(g, p.im, p.box.getPosition(), p.box.getWidth(), juce::jmin(1.0f, o)); };
    lay(a->base, 1); if (b != nullptr && shownMix > .01f) lay(b->base, shownMix);
    for (int k = 0; k < 2; k++) { const auto *f = k ? b.get() : a.get(); const float w = b == nullptr ? (k ? 0.0f : 1.0f) : k ? shownMix : 1 - shownMix; if (f == nullptr || w < .01f) continue; const float q = .12f + .88f * std::pow(juce::jlimit(0.0f, 1.0f, shownGlow), .8f); for (auto &c : f->cloth) lay(c, q * w); for (int i = 0; i < 18; i++) lay(f->row[i], down[i] * w); }
    if (shownFlame > .01f) { const float r = 64 + 8 * shownFlame; juce::ColourGradient c(Colour(0xffffb050).withAlpha(.05f + .15f * shownFlame), FLAME_X, FLAME_Y, Colour(0x00ff8020), FLAME_X + r, FLAME_Y, true); g.setGradientFill(c); g.fillEllipse(FLAME_X - r, FLAME_Y - r, 2 * r, 2 * r); }
}

Panel::Panel(WindbeutelProcessor &p) : proc(p), scene(*this), key(*this, KEY, KEYSLOT), kind(*this, KIND, SCALESLOT)
{
    setSize(W, H); setOpaque(true);
    { const auto m = pics::data("AmaranteRegular_ttf"); face = juce::Typeface::createSystemTypefaceFor(m.getData(), m.getSize()); }
    scene.setBounds(0, SCENE_Y0, W, SCENE_H); addAndMakeVisible(scene);
    auto bead = [&](int pr, int w) { addAndMakeVisible(beads.add(new Bead(*this, beads.size(), pr, w))); }; bead(SCALE, 82); bead(BLACK, 118); bead(MPE, 66); addAndMakeVisible(key); addAndMakeVisible(kind);
    for (int i = 0; i < 12; i++) { auto *c = controls.add(new Control(*this, i, rowK[i])); c->setBounds(juce::roundToInt(KNOB_X[i]) - Control::SIDE / 2, juce::roundToInt(KNOB_Y) - Control::SIDE / 2, Control::SIDE, Control::SIDE); addAndMakeVisible(c); }
    { int i = 0; auto row = [&](int pr, int n) { for (int v = 0; v < n; v++) addAndMakeVisible(words.add(new Word(*this, i++, pr, v))); }; row(OCT, 3); row(SAG, 4); row(AGE, 4); row(LEFT, 6); row(SONG, 3); row(PACE, 3); row(LEVEL, 3); jassert(i == WORDS); }
    help.withZoom().withManual(kManual, "WINDBEUTEL"); help.setBounds(HELP_X - 14, HEAD_Y - 14, 28, 28); addAndMakeVisible(help); kofi.setBounds(CUP_X - 14, HEAD_Y - 14, 28, 28); addAndMakeVisible(kofi);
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
void Panel::chooseScale(int v) { if (proc.whole(KEY) == 0) choose(KEY, 1 + (proc.heardKey() >= 0 ? proc.heardKey() % 12 : v == scales::MAJOR ? 0 : 9)); choose(KIND, v); say(juce::String(toneName(proc.whole(KEY) - 1)) + "   " + shownAs(KIND, (float)v)); }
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
