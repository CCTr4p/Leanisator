#include "PluginEditor.h"
using juce::Colour;

namespace {
const Colour kVio(0xff7b2cff), kPink(0xffff4fd8), kLav(0xfff1e6ff), kMut(0xff9d82c9);
constexpr float kW = 1040.f, kH = 800.f;

struct Preset { const char* name; std::vector<std::pair<const char*, float>> v; };
const std::vector<Preset>& presets() {
    static const std::vector<Preset> p = {
        { "Codeine Dream", { { "tune_speed", 25 }, { "tune_scale", 2 }, { "eq_low", 3 }, { "eq_mid", -2 }, { "eq_air", -4 }, { "comp_amt", 60 }, { "drive_on", 1 }, { "drive_mix", 30 },
            { "double_mix", 55 }, { "chorus_on", 1 }, { "chorus_mix", 30 }, { "delay_mix", 30 }, { "delay_fb", 45 }, { "verb_mix", 35 }, { "verb_size", 70 },
            { "haze_on", 1 }, { "haze_mix", 40 }, { "haze_dark", 1800 } } },
        { "Hard Tune", { { "tune_speed", 0 }, { "tune_scale", 2 }, { "eq_air", 3 }, { "comp_amt", 55 }, { "delay_mix", 15 }, { "verb_mix", 18 } } },
        { "Dark Trap", { { "tune_speed", 12 }, { "tune_scale", 2 }, { "eq_low", 4 }, { "eq_mid", -3 }, { "eq_air", -6 }, { "comp_amt", 55 }, { "drive_on", 1 }, { "drive_drv", 14 },
            { "drive_mix", 35 }, { "double_mix", 35 }, { "delay_mix", 20 }, { "verb_mix", 18 } } },
        { "Wide Pluto", { { "tune_speed", 6 }, { "tune_scale", 4 }, { "eq_low", -1 }, { "eq_air", 6 }, { "double_mix", 70 }, { "double_w", 100 }, { "chorus_on", 1 }, { "chorus_mix", 45 },
            { "chorus_rate", 1.2f }, { "delay_mix", 22 }, { "verb_mix", 25 }, { "verb_size", 55 } } },
        { "Drowned Lean", { { "tune_speed", 35 }, { "tune_scale", 2 }, { "eq_low", 5 }, { "eq_mid", -4 }, { "eq_air", -9 }, { "comp_amt", 70 }, { "drive_on", 1 }, { "drive_drv", 10 },
            { "drive_mix", 40 }, { "double_mix", 60 }, { "chorus_on", 1 }, { "chorus_mix", 40 }, { "chorus_rate", 0.4f }, { "delay_mix", 38 }, { "delay_fb", 60 }, { "delay_bpm", 100 },
            { "verb_mix", 45 }, { "verb_size", 90 }, { "haze_on", 1 }, { "haze_mix", 60 }, { "haze_dark", 1200 } } } };
    return p;
}
juce::Font fnt(float h, bool boldItalic = true) { return juce::Font(juce::FontOptions(h, boldItalic ? (juce::Font::bold | juce::Font::italic) : juce::Font::bold)); }

// Letter-spaced single line of text (align: 0 left, 1 centre, 2 right). Uses the Graphics' current font.
void spaced(juce::Graphics& g, const juce::String& s, float x, float baseline, float spacing, int align) {
    const auto f = g.getCurrentFont(); std::vector<float> w; float total = 0.f;
    for (auto ch : s) {
        juce::GlyphArrangement ga; ga.addLineOfText(f, juce::String::charToString(ch), 0.f, 0.f);
        float cw = ga.getNumGlyphs() > 0 ? ga.getBoundingBox(0, -1, true).getWidth() : 0.f; if (cw <= 0.f) cw = f.getHeight() * 0.3f;
        w.push_back(cw); total += cw + spacing; }
    total -= spacing; float px = align == 2 ? x - total : (align == 1 ? x - total * 0.5f : x); size_t i = 0;
    for (auto ch : s) { g.drawSingleLineText(juce::String::charToString(ch), (int) std::round(px), (int) std::round(baseline)); px += w[i++] + spacing; }
}

// Frosted-glass panel with gradient border (pink -> violet when active)
void glass(juce::Graphics& g, juce::Rectangle<float> r, float corner, bool on, bool hero) {
    g.setGradientFill(juce::ColourGradient(Colour(on ? 0xd72a0f55 : 0x962a0f55), 0.f, r.getY(), Colour(on ? 0xe1120526 : 0xaa120526), 0.f, r.getBottom(), false));
    g.fillRoundedRectangle(r, corner);
    g.setGradientFill(juce::ColourGradient(Colour(0x1effffff), 0.f, r.getY(), Colour(0x00ffffff), 0.f, r.getY() + 34.f, false));
    g.fillRoundedRectangle(r.reduced(1.f), corner);
    if (on) { g.setColour(Colour(0x328a3cff)); g.drawRoundedRectangle(r.expanded(2.f), corner + 2.f, 3.f); }
    g.setGradientFill(juce::ColourGradient(on ? kPink : Colour(0xff4a2a85), r.getX(), 0.f, on ? kVio : Colour(0xff2a1450), r.getRight(), 0.f, false));
    g.drawRoundedRectangle(r, corner, hero ? 2.f : 1.5f);
}
}

// ------------------------------------------------------------------ look and feel
LeanisatorLNF::LeanisatorLNF() {
    setColour(juce::ComboBox::textColourId, kLav);
    setColour(juce::PopupMenu::backgroundColourId, Colour(0xff1a0a30)); setColour(juce::PopupMenu::textColourId, kLav);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, kVio); setColour(juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
}
juce::Font LeanisatorLNF::getComboBoxFont(juce::ComboBox&) { return fnt(13.f, false); }

void LeanisatorLNF::drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) {
    const juce::Rectangle<float> b((float) x, (float) y, (float) w, (float) h); const auto c = b.getCentre();
    const float r = std::min(b.getWidth(), b.getHeight()) / 2.f - 9.f, a = a0 + pos * (a1 - a0), ra = r + 1.5f;
    for (int i = 0; i <= 10; ++i) {                                                  // scale ticks
        const float ta = a0 + (a1 - a0) * (float) i / 10.f, r0 = r + 4.f, r1 = r + (i % 5 == 0 ? 8.f : 6.f);
        g.setColour(Colour(0xffb79bff).withAlpha(.27f));
        g.drawLine(c.x + r0 * std::sin(ta), c.y - r0 * std::cos(ta), c.x + r1 * std::sin(ta), c.y - r1 * std::cos(ta), 1.f); }
    g.setGradientFill(juce::ColourGradient(Colour(0xff7a45d6), c.x - r * .35f, c.y - r * .45f, Colour(0xff170733), c.x + r * .6f, c.y + r * .75f, true));
    g.fillEllipse(c.x - r, c.y - r, 2.f * r, 2.f * r);                               // body
    g.setColour(Colour(0x28ffffff)); g.drawEllipse(c.x - r, c.y - r, 2.f * r, 2.f * r, 1.f);
    const float ri = r * .62f; g.setColour(Colour(0x960c031c)); g.fillEllipse(c.x - ri, c.y - ri, 2.f * ri, 2.f * ri);
    g.setColour(Colour(0x5a7b2cff)); g.drawEllipse(c.x - ri, c.y - ri, 2.f * ri, 2.f * ri, 1.f);
    juce::Path track; track.addCentredArc(c.x, c.y, ra, ra, 0.f, a0, a1, true);
    g.setColour(Colour(0xff3a1a6e)); g.strokePath(track, juce::PathStrokeType(3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    if (pos > 0.001f) {                                                              // value arc with glow
        juce::Path v; v.addCentredArc(c.x, c.y, ra, ra, 0.f, a0, a, true);
        g.setColour(kPink.withAlpha(.16f)); g.strokePath(v, juce::PathStrokeType(8.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(kPink.withAlpha(.27f)); g.strokePath(v, juce::PathStrokeType(5.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setGradientFill(juce::ColourGradient(kVio, c.x - ra, 0.f, kPink, c.x + ra, 0.f, false));
        g.strokePath(v, juce::PathStrokeType(3.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }
    const auto tf = juce::AffineTransform::rotation(a).translated(c.x, c.y);       // pointer
    juce::Path glow; glow.addRoundedRectangle(-3.f, -r * .80f, 6.f, r * .52f, 3.f); g.setColour(kPink.withAlpha(.35f)); g.fillPath(glow, tf);
    juce::Path ptr; ptr.addRoundedRectangle(-1.2f, -r * .80f, 2.4f, r * .52f, 1.f); g.setColour(Colour(0xffffd6f6)); g.fillPath(ptr, tf);
}
void LeanisatorLNF::drawToggleButton(juce::Graphics& g, juce::ToggleButton& b, bool, bool) {
    const auto bb = b.getLocalBounds().toFloat(); const auto c = bb.getCentre(); const float r = std::min(bb.getWidth(), bb.getHeight()) / 2.f - 3.f;
    if (b.getToggleState()) {
        g.setColour(kPink.withAlpha(.12f)); g.fillEllipse(c.x - r - 7.f, c.y - r - 7.f, 2.f * (r + 7.f), 2.f * (r + 7.f));
        g.setColour(kPink.withAlpha(.22f)); g.fillEllipse(c.x - r - 4.f, c.y - r - 4.f, 2.f * (r + 4.f), 2.f * (r + 4.f));
        g.setColour(Colour(0xffff6fe0)); g.fillEllipse(c.x - r, c.y - r, 2.f * r, 2.f * r);
        g.setColour(Colour(0xffffd0f5)); g.drawEllipse(c.x - r, c.y - r, 2.f * r, 2.f * r, 1.f);
        g.setColour(Colour(0xa0ffffff)); g.fillEllipse(c.x - 3.f, c.y - 5.f, 3.f, 3.f);
    } else {
        g.setColour(Colour(0xff12062a)); g.fillEllipse(c.x - r, c.y - r, 2.f * r, 2.f * r);
        g.setColour(Colour(0xff5b2aa8)); g.drawEllipse(c.x - r, c.y - r, 2.f * r, 2.f * r, 2.f); }
}
void LeanisatorLNF::drawComboBox(juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&) {
    const auto r = juce::Rectangle<float>(0.f, 0.f, (float) w, (float) h).reduced(.5f);
    g.setColour(Colour(0xe624093f)); g.fillRoundedRectangle(r, 9.f); g.setColour(Colour(0xb47b2cff)); g.drawRoundedRectangle(r, 9.f, 1.f);
    juce::Path arrow; const float ax = (float) w - 16.f, ay = (float) h * .5f; arrow.addTriangle(ax - 4.f, ay - 2.f, ax + 4.f, ay - 2.f, ax, ay + 3.f);
    g.setColour(kPink); g.fillPath(arrow);
}

// ------------------------------------------------------------------ editor
LeanisatorEditor::LeanisatorEditor(LeanisatorProcessor& p) : juce::AudioProcessorEditor(&p), proc(p) {
    setLookAndFeel(&lnf);
    for (auto& m : syrup::modules()) {
        auto c = std::make_unique<Card>(); c->name = m.name; c->onId = juce::String(m.id) + "_on";
        c->led.setClickingTogglesState(true); addAndMakeVisible(c->led);
        c->la = std::make_unique<BA>(proc.apvts, c->onId, c->led);
        for (auto& k : m.knobs) {
            auto kn = std::make_unique<Knob>(); kn->label = juce::String(k.label).toUpperCase();
            kn->s.setSliderStyle(juce::Slider::RotaryVerticalDrag); kn->s.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
            kn->s.setTextValueSuffix(k.unit); kn->s.setMouseDragSensitivity(200);
            addAndMakeVisible(kn->s);
            kn->a = std::make_unique<SA>(proc.apvts, juce::String(m.id) + "_" + k.key, kn->s);
            kn->s.setNumDecimalPlacesToDisplay(k.decimals);        // after the attachment, which resets the range
            kn->s.setDoubleClickReturnValue(true, k.def);
            c->knobs.push_back(std::move(kn));
        }
        cards.push_back(std::move(c));
    }
    keyBox.addItemList(syrup::keyNames(), 1); scaleBox.addItemList(syrup::scaleNames(), 1);
    addAndMakeVisible(keyBox); addAndMakeVisible(scaleBox);
    keyA = std::make_unique<CA>(proc.apvts, "tune_key", keyBox); scaleA = std::make_unique<CA>(proc.apvts, "tune_scale", scaleBox);
    presetBox.setTextWhenNothingSelected("Presets"); int id = 1; for (auto& pr : presets()) presetBox.addItem(pr.name, id++);
    presetBox.onChange = [this] { int i = presetBox.getSelectedId() - 1; if (i >= 0) applyPreset(i); };
    addAndMakeVisible(presetBox);
    juce::Random rnd; for (int i = 0; i < 38; ++i) bubbles.push_back({ rnd.nextFloat(), rnd.nextFloat(), 2.f + rnd.nextFloat() * 6.f, 0.0004f + rnd.nextFloat() * 0.0012f });
    juce::GlyphArrangement ga; ga.addLineOfText(fnt(60.f), "LEANISATOR", 30.f, 88.f); ga.createPath(logoPath);
    setSize((int) kW, (int) kH);   // last: triggers resized(), which needs the cards
    startTimerHz(30);
}
LeanisatorEditor::~LeanisatorEditor() { stopTimer(); setLookAndFeel(nullptr); }

void LeanisatorEditor::applyPreset(int index) {
    for (auto* prm : proc.getParameters())
        if (auto* r = dynamic_cast<juce::RangedAudioParameter*>(prm)) { r->beginChangeGesture(); r->setValueNotifyingHost(r->getDefaultValue()); r->endChangeGesture(); }
    for (auto& kv : presets()[(size_t) index].v)
        if (auto* r = proc.apvts.getParameter(kv.first)) { r->beginChangeGesture(); r->setValueNotifyingHost(r->convertTo0to1(kv.second)); r->endChangeGesture(); }
}

void LeanisatorEditor::timerCallback() {
    t += 0.033f; lvl += (std::min(1.f, proc.outLevel.load() * 1.2f) - lvl) * 0.2f;
    for (auto& b : bubbles) { b.y -= b.s * (1.f + lvl * 4.f); if (b.y < -0.02f) { b.y = 1.02f; b.x = juce::Random::getSystemRandom().nextFloat(); } }
    const float no = proc.noteOut.load(), ni = proc.noteIn.load();                  // note display
    if (no > 0.f) { shownOut = no; shownIn = ni; noteGlow += (1.f - noteGlow) * 0.35f; } else noteGlow *= 0.88f;
    for (auto& cp : cards) { const bool on = proc.apvts.getRawParameterValue(cp->onId)->load() > .5f; for (auto& k : cp->knobs) k->s.setAlpha(on ? 1.f : .45f); }
    repaint();
}

void LeanisatorEditor::resized() {
    if (cards.empty()) return;
    presetBox.setBounds(808, 56, 208, 28);
    auto& tune = *cards[0]; tune.r = { 24.f, 116.f, 992.f, 214.f };
    tune.led.setBounds(256, 136, 24, 24);
    keyBox.setBounds(270, 302, 70, 22); scaleBox.setBounds(352, 302, 150, 22);
    tune.knobs[0]->centre = { 700.f, 208.f }; tune.knobs[1]->centre = { 870.f, 208.f };
    for (auto& k : tune.knobs) { k->diameter = 96.f; k->big = true; const float s = k->diameter + 18.f; k->s.setBounds((int) (k->centre.x - s / 2), (int) (k->centre.y - s / 2), (int) s, (int) s); }
    const float cw = 239.f, ch = 136.f, gap = 12.f;
    for (size_t i = 1; i < cards.size(); ++i) {
        auto& c = *cards[i]; const int col = (int) (i - 1) % 4, row = (int) (i - 1) / 4;
        c.r = { 24.f + (float) col * (cw + gap), 344.f + (float) row * (ch + gap), cw, ch };
        c.led.setBounds((int) (c.r.getRight() - 38.f), (int) (c.r.getY() + 10.f), 24, 24);
        const int n = (int) c.knobs.size(); const float cell = (cw - 16.f) / (float) n; const bool isOut = (i + 1 == cards.size());
        for (int k = 0; k < n; ++k) {
            auto& kn = *c.knobs[(size_t) k]; kn.diameter = 50.f;
            kn.centre = { isOut ? c.r.getX() + cw * .36f : c.r.getX() + 8.f + cell * ((float) k + .5f), c.r.getY() + 86.f };
            const float s = kn.diameter + 18.f; kn.s.setBounds((int) (kn.centre.x - s / 2), (int) (kn.centre.y - s / 2), (int) s, (int) s);
        }
    }
}

// ------------------------------------------------------------------ painting
void LeanisatorEditor::paint(juce::Graphics& g) {
    paintBackground(g); paintHeader(g); paintHero(g); paintCards(g);
}

void LeanisatorEditor::paintBackground(juce::Graphics& g) {
    g.setGradientFill(juce::ColourGradient(Colour(0xff16062f), 0.f, 0.f, Colour(0xff05010c), 0.f, kH, false)); g.fillAll();
    g.setGradientFill(juce::ColourGradient(Colour(0x468a2cff), 520.f, 40.f, Colour(0x008a2cff), 520.f, 660.f, true)); g.fillAll();
    g.setGradientFill(juce::ColourGradient(Colour(0x26ff3df0), 900.f, 760.f, Colour(0x00ff3df0), 900.f, 1180.f, true)); g.fillAll();
    for (auto& b : bubbles) {
        const float bx = b.x * kW + std::sin(t + b.r) * 8.f, by = b.y * kH;
        g.setColour(Colour(0x20c890ff)); g.fillEllipse(bx - b.r, by - b.r, 2.f * b.r, 2.f * b.r);
        g.setColour(Colour(0x3cffa0ff)); g.drawEllipse(bx - b.r, by - b.r, 2.f * b.r, 2.f * b.r, 1.f); }
    for (int j = 0; j < 2; ++j) {                                                    // liquid level follows the audio
        juce::Path p; const float base = kH * (.935f - lvl * .07f - (float) j * .012f); p.startNewSubPath(0.f, kH);
        for (float x = 0.f; x <= kW; x += 8.f) p.lineTo(x, base + std::sin(x * .012f * (j ? 1.7f : 1.f) + t * (j ? -.8f : 1.2f) + (float) j * 2.f) * 8.f + std::sin(x * .027f - t * .8f) * 4.f);
        p.lineTo(kW, kH); p.closeSubPath();
        g.setGradientFill(juce::ColourGradient(Colour(j ? 0x5a8a3cff : 0x78c45bff), 0.f, base, Colour(0x783a0a8c), 0.f, kH, false)); g.fillPath(p); }
    g.setColour(Colour(0xff5a14c4)); g.fillRect(0.f, 0.f, kW, 14.f);                // syrup dripping from the top
    g.setColour(Colour(0x32ffffff)); g.fillRect(0.f, 3.f, kW, 2.f);
    static const float xs[11] = { 40, 128, 215, 330, 445, 540, 640, 735, 845, 930, 1000 }, ls[11] = { 34, 58, 28, 46, 64, 30, 52, 40, 24, 20, 26 };
    for (int i = 0; i < 11; ++i) {
        const float len = ls[i] * (.78f + .22f * std::sin(t * .5f + (float) i * 1.7f)), x = xs[i];
        g.setColour(Colour(0xff7b25e6)); g.fillRoundedRectangle(x - 6.f, 0.f, 12.f, len - 4.f, 6.f);
        g.setColour(Colour(0xffc25bff)); g.fillEllipse(x - 9.f, len - 14.f, 18.f, 18.f);
        g.setColour(Colour(0x5affffff)); g.fillEllipse(x - 4.f, len - 10.f, 4.f, 5.f); }
}

void LeanisatorEditor::paintHeader(juce::Graphics& g) {
    g.setColour(Colour(0xffb45bff).withAlpha(.10f)); g.strokePath(logoPath, juce::PathStrokeType(10.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour(Colour(0xffb45bff).withAlpha(.16f)); g.strokePath(logoPath, juce::PathStrokeType(6.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour(Colour(0xffb45bff).withAlpha(.27f)); g.strokePath(logoPath, juce::PathStrokeType(3.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setGradientFill(juce::ColourGradient(juce::Colours::white, 0.f, 36.f, Colour(0xff9a4dff), 0.f, 92.f, false)); g.fillPath(logoPath);
    g.setColour(kMut); g.setFont(fnt(11.f, false)); spaced(g, "VOCAL CHAIN   /   HARD TUNE   /   v1.0", 34.f, 114.f, 1.6f, 0);
    spaced(g, "PRESET", 808.f, 50.f, 1.4f, 0);
}

void LeanisatorEditor::paintCup(juce::Graphics& g, float ox) {
    const float top = 150.f, bot = 312.f, tw = 60.f, bw = 42.f, level = .18f + .72f * std::sqrt(lvl);
    g.setGradientFill(juce::ColourGradient(Colour(0x3cb44bff), ox, 230.f, Colour(0x00b44bff), ox + 120.f, 230.f, true)); g.fillEllipse(ox - 120.f, 110.f, 240.f, 240.f);
    juce::Path body; body.startNewSubPath(ox - tw, top); body.lineTo(ox + tw, top); body.lineTo(ox + bw, bot - 8.f); body.lineTo(ox + bw - 6.f, bot);
    body.lineTo(ox - bw + 6.f, bot); body.lineTo(ox - bw, bot - 8.f); body.closeSubPath();
    g.setGradientFill(juce::ColourGradient(Colour(0x22ffffff), 0.f, top, Colour(0x0affffff), 0.f, bot, false)); g.fillPath(body);
    {
        juce::Graphics::ScopedSaveState ss(g); g.reduceClipRegion(body);
        const float ly = bot - (bot - top - 14.f) * level;
        juce::Path liq; liq.startNewSubPath(ox - 80.f, bot + 4.f);
        for (float x = ox - 80.f; x <= ox + 80.f; x += 4.f) liq.lineTo(x, ly + std::sin(x * .09f + t * 3.f) * 3.f);
        liq.lineTo(ox + 80.f, bot + 4.f); liq.closeSubPath();
        g.setGradientFill(juce::ColourGradient(Colour(0xffd65cff), 0.f, ly, Colour(0xff5a14c4), 0.f, bot, false)); g.fillPath(liq);
        const float wd = tw - (tw - bw) * ((ly - top) / (bot - top)); g.setColour(Colour(0x96ff9cf0)); g.fillEllipse(ox - wd, ly - 6.f, 2.f * wd, 12.f);
        for (int i = 0; i < 5; ++i) {                                                // bubbles rising inside the liquid
            const float span = std::max(10.f, bot - ly), by = bot - std::fmod(t * (14.f + (float) i * 5.f) + (float) i * 37.f, span), bx = ox + std::sin((float) i * 2.3f + t) * 24.f, br = 2.f + (float) (i % 3);
            if (by > ly + 4.f) { g.setColour(Colour(0x96ffd6ff)); g.drawEllipse(bx - br, by - br, 2.f * br, 2.f * br, 1.f); } }
    }
    juce::Path gloss; gloss.startNewSubPath(ox - tw + 10.f, top + 8.f); gloss.lineTo(ox - tw + 22.f, top + 8.f); gloss.lineTo(ox - bw + 16.f, bot - 6.f); gloss.lineTo(ox - bw + 8.f, bot - 6.f); gloss.closeSubPath();
    g.setColour(Colour(0x2effffff)); g.fillPath(gloss);
    g.setColour(Colour(0x78ffffff)); g.strokePath(body, juce::PathStrokeType(2.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour(Colour(0xaaffffff)); g.drawEllipse(ox - tw, top - 9.f, 2.f * tw, 18.f, 2.f);                  // rim
    juce::Path straw; straw.startNewSubPath(ox + 10.f, top + 4.f); straw.lineTo(ox + 44.f, top - 34.f);
    g.setColour(kPink); g.strokePath(straw, juce::PathStrokeType(9.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour(Colour(0x46ffffff)); g.strokePath(straw, juce::PathStrokeType(2.f));
    for (int i = 1; i < 5; ++i) { const float u = (float) i / 5.f, px = ox + 10.f + 34.f * u, py = top + 4.f - 38.f * u; g.setColour(Colour(0x96ffffff)); g.drawLine(px - 3.f, py + 3.f, px + 3.f, py - 3.f, 2.f); }
    g.setColour(Colour(0xebf6ecff)); g.fillRoundedRectangle(ox - 28.f, 215.f, 56.f, 37.f, 6.f);                   // sticker
    g.setColour(Colour(0xff4a12a8)); g.setFont(fnt(15.f)); g.drawText("LEAN", juce::Rectangle<float>(ox - 28.f, 217.f, 56.f, 20.f), juce::Justification::centred, false);
    g.setColour(Colour(0xff7a45d6)); g.setFont(fnt(6.f)); g.drawText("EXTRA STRENGTH", juce::Rectangle<float>(ox - 28.f, 237.f, 56.f, 10.f), juce::Justification::centred, false);
    const float dl = 30.f + 14.f * (.5f + .5f * std::sin(t * .8f));                                              // drip on the side of the cup
    g.setColour(Colour(0xe6d65cff)); g.fillRoundedRectangle(ox - tw + 3.f, top + 4.f, 6.f, dl, 3.f); g.setColour(Colour(0xffff7be6)); g.fillEllipse(ox - tw, top + dl - 4.f, 12.f, 14.f);
}

void LeanisatorEditor::paintNote(juce::Graphics& g) {
    static const char* names[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    const int m = juce::roundToInt(shownOut); const juce::String nm = juce::String(names[((m % 12) + 12) % 12]) + juce::String(m / 12 - 1);
    const float x0 = 270.f, x1 = 530.f, yb = 262.f, mid = (x0 + x1) * .5f;
    g.beginTransparencyLayer(std::max(.18f, noteGlow));
    juce::GlyphArrangement ga; ga.addJustifiedText(fnt(92.f), nm, 250.f, 236.f, 300.f, juce::Justification::centred); juce::Path np; ga.createPath(np);
    g.setColour(kPink.withAlpha(.09f)); g.strokePath(np, juce::PathStrokeType(14.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour(kPink.withAlpha(.16f)); g.strokePath(np, juce::PathStrokeType(8.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour(kPink.withAlpha(.27f)); g.strokePath(np, juce::PathStrokeType(4.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setGradientFill(juce::ColourGradient(juce::Colours::white, 0.f, 170.f, Colour(0xffff9ae9), 0.f, 240.f, false)); g.fillPath(np);
    g.endTransparencyLayer();
    g.setColour(Colour(0xff2a0f55)); g.fillRoundedRectangle(x0, yb - 3.f, x1 - x0, 6.f, 3.f);                       // correction bar: how far the singer is from the target
    for (int i = -5; i <= 5; ++i) { const float xx = mid + (float) i * (x1 - x0) / 10.f; g.setColour(Colour(0xffb79bff).withAlpha(i % 5 == 0 ? .43f : .24f)); g.drawLine(xx, yb - (i % 5 == 0 ? 9.f : 7.f), xx, yb - 4.f, 1.f); }
    const float dev = juce::jlimit(-50.f, 50.f, (shownIn - shownOut) * 100.f), xn = mid + dev / 50.f * (x1 - x0) * .5f;
    g.setColour(kPink.withAlpha(.8f * std::max(.18f, noteGlow))); g.fillRoundedRectangle(std::min(xn, mid), yb - 3.f, std::abs(xn - mid), 6.f, 3.f);
    juce::Path tri; tri.addTriangle(xn, yb + 8.f, xn - 6.f, yb + 17.f, xn + 6.f, yb + 17.f); g.setColour(Colour(0xffffd6f6).withAlpha(std::max(.18f, noteGlow))); g.fillPath(tri);
    const int cents = juce::roundToInt((shownIn - shownOut) * 100.f);
    g.setColour(kMut); g.setFont(fnt(10.f, false));
    spaced(g, noteGlow > .3f ? juce::String::formatted("IN  %+d CENTS", cents) : juce::String("IN  --"), 270.f, 282.f, 1.f, 0);
}

void LeanisatorEditor::paintHero(juce::Graphics& g) {
    auto& tune = *cards[0]; glass(g, tune.r, 22.f, true, true);
    paintCup(g, 118.f);
    g.setColour(kLav); g.setFont(fnt(18.f)); g.drawText("TUNE", juce::Rectangle<float>(286.f, 136.f, 100.f, 24.f), juce::Justification::centredLeft, false);
    g.setColour(kMut); g.setFont(fnt(10.f, false)); spaced(g, "TARGET NOTE", 530.f, 152.f, 1.4f, 2);
    paintNote(g);
    spaced(g, "KEY", 270.f, 299.f, 1.2f, 0); spaced(g, "SCALE", 352.f, 299.f, 1.2f, 0);
}

void LeanisatorEditor::paintCards(juce::Graphics& g) {
    for (size_t i = 0; i < cards.size(); ++i) {
        auto& cp = *cards[i]; const bool on = proc.apvts.getRawParameterValue(cp.onId)->load() > .5f;
        if (i > 0) { glass(g, cp.r, 16.f, on, false); g.setColour(on ? kLav : Colour(0xff8b73b0)); g.setFont(fnt(18.f)); g.drawText(cp.name, juce::Rectangle<float>(cp.r.getX() + 14.f, cp.r.getY() + 8.f, 150.f, 24.f), juce::Justification::centredLeft, false); }
        for (auto& k : cp.knobs) {
            const float r = k->diameter * .5f; g.setColour(kMut); g.setFont(fnt(k->big ? 11.f : 10.f, false));
            spaced(g, k->label, k->centre.x, k->centre.y - r - (k->big ? 14.f : 11.f), 1.2f, 1);
            g.setColour(kLav); g.setFont(fnt(k->big ? 14.f : 12.f, false));
            g.drawText(k->s.getTextFromValue(k->s.getValue()), juce::Rectangle<float>(k->centre.x - 45.f, k->centre.y + r + (k->big ? 6.f : 4.f), 90.f, 18.f), juce::Justification::centred, false);
        }
        if (i + 1 == cards.size()) {                                                 // Output card: level meter
            const float mx = cp.r.getRight() - 52.f, my = cp.r.getY() + 124.f; const int lit = juce::roundToInt(std::pow(std::min(1.f, lvl), .6f) * 10.f);
            for (int q = 0; q < 10; ++q) {
                const bool isLit = on && q < lit; Colour col = Colour(0xff2a0f55); if (isLit) col = q >= 8 ? kPink : Colour(0xffb44bff);
                g.setColour(col); g.fillRoundedRectangle(mx, my - (float) q * 8.f - 5.f, 18.f, 5.f, 2.f); }
            g.setColour(kMut); g.setFont(fnt(10.f, false)); spaced(g, "LEVEL", mx + 9.f, cp.r.getY() + 50.f, 1.2f, 1);
        }
    }
}
