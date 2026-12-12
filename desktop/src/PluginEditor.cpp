#include "PluginEditor.h"

namespace
{
const juce::Colour kAmber(255, 168, 56), kIce(90, 210, 235), kCream(236, 230, 216), kDim(150, 150, 156);
const juce::Colour cDry(235, 235, 238), cM2(255, 70, 60), cM1(255, 150, 40), cP1(250, 214, 70), cFx(190, 190, 198);
constexpr float DW = 1280.f, DH = 628.f;

juce::Font boldFont(float h) { return juce::FontOptions(h, juce::Font::bold); }
juce::Font medFont(float h) { return juce::FontOptions(h, juce::Font::plain); }
void tracked(juce::Graphics& g, const juce::String& t, juce::Rectangle<float> r, juce::Font f, juce::Colour c, float spacing, juce::Justification j)
{
    g.setColour(c); f.setExtraKerningFactor(spacing); g.setFont(f); g.drawText(t, r, j, false);
}
}

void PanelLook::drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&)
{
    const float d = (float)std::min(w, h) - 4.0f, cx = x + w * 0.5f, cy = y + h * 0.5f, r = d * 0.5f;
    g.setColour(juce::Colours::black.withAlpha(0.55f)); g.fillEllipse(cx - r - 2, cy - r + 3, d + 4, d + 4);          // shadow
    g.setGradientFill(juce::ColourGradient(juce::Colour(70, 72, 78), cx - r * 0.4f, cy - r * 0.6f, juce::Colour(14, 14, 16), cx + r * 0.5f, cy + r * 0.7f, true));
    g.fillEllipse(cx - r, cy - r, d, d);
    g.setColour(juce::Colour(110, 112, 120)); g.drawEllipse(cx - r, cy - r, d, d, 1.5f);
    g.setGradientFill(juce::ColourGradient(juce::Colour(58, 60, 66), cx, cy - r * 0.7f, juce::Colour(22, 22, 25), cx, cy + r * 0.8f, false));
    g.fillEllipse(cx - r * 0.82f, cy - r * 0.82f, d * 0.82f, d * 0.82f);
    const float a = a0 + pos * (a1 - a0);
    juce::Path p; p.addRoundedRectangle(-d * 0.028f, -r * 0.78f, d * 0.056f, r * 0.42f, d * 0.02f);
    g.setColour(juce::Colours::white); g.fillPath(p, juce::AffineTransform::rotation(a).translated(cx, cy));
}

void StompButton::paintButton(juce::Graphics& g, bool over, bool)
{
    const auto b = getLocalBounds().toFloat().reduced(4); const float cx = b.getCentreX(), cy = b.getCentreY(), r = std::min(b.getWidth(), b.getHeight()) * 0.5f;
    const bool on = getToggleState();
    if (on) { g.setColour(juce::Colour(110, 200, 255).withAlpha(0.35f)); g.fillEllipse(cx - r * 1.12f, cy - r * 1.12f, r * 2.24f, r * 2.24f); }
    g.setColour(juce::Colour(14, 14, 16)); g.fillEllipse(cx - r, cy - r, r * 2, r * 2);
    g.setColour(juce::Colour(120, 122, 130)); g.drawEllipse(cx - r, cy - r, r * 2, r * 2, 2.0f);
    const float ri = r * 0.84f;
    g.setGradientFill(on ? juce::ColourGradient(juce::Colour(120, 215, 255), cx, cy + ri, juce::Colour(60, 140, 255), cx, cy - ri, false)
                         : juce::ColourGradient(juce::Colour(150, 152, 160), cx, cy + ri, juce::Colour(70, 72, 78), cx, cy - ri, false));
    g.fillEllipse(cx - ri, cy - ri, ri * 2, ri * 2);
    g.setColour(juce::Colours::white.withAlpha(over ? 0.35f : 0.22f)); g.fillEllipse(cx - ri * 0.5f, cy - ri * 0.75f, ri * 0.6f, ri * 0.35f);
}

Segmented::Segmented(juce::RangedAudioParameter& p, juce::StringArray names)
    : names_(std::move(names)), att_(p, [this](float v) { sel_ = (int)std::lround(v); repaint(); })
{
    att_.sendInitialUpdate();
}
void Segmented::paint(juce::Graphics& g)
{
    const int n = names_.size(); const float w = (float)getWidth() / (float)n;
    for (int i = 0; i < n; ++i)
    {
        auto r = juce::Rectangle<float>(i * w, 0, w, (float)getHeight()).reduced(2.0f);
        const bool on = i == sel_;
        g.setColour(on ? juce::Colour(238, 232, 218) : juce::Colour(36, 36, 38)); g.fillRoundedRectangle(r, 5.0f);
        g.setColour(on ? juce::Colours::white : juce::Colour(96, 96, 100)); g.drawRoundedRectangle(r, 5.0f, 1.2f);
        g.setColour(on ? juce::Colour(30, 20, 10) : juce::Colour(205, 202, 192)); g.setFont(medFont(r.getHeight() * 0.36f)); g.drawText(names_[i], r, juce::Justification::centred);
    }
}
void Segmented::mouseDown(const juce::MouseEvent& e)
{
    const int i = juce::jlimit(0, names_.size() - 1, (int)(e.position.x / ((float)getWidth() / (float)names_.size())));
    att_.setValueAsCompleteGesture((float)i);
}

juce::Rectangle<float> OctavusEditor::D(float x, float y, float w, float h) const
{
    const float s = (float)getWidth() / DW; return {x * s, y * s, w * s, h * s};
}

void OctavusEditor::addKnob(const char* id, float x, float y, float size, const char* label, const char* sub, juce::Colour c)
{
    Knob k; k.s = std::make_unique<juce::Slider>(juce::Slider::RotaryVerticalDrag, juce::Slider::NoTextBox);
    k.s->setLookAndFeel(&look_); k.s->setRotaryParameters(juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    k.s->setPopupDisplayEnabled(true, true, this); k.s->setScrollWheelEnabled(true);
    k.a = std::make_unique<juce::SliderParameterAttachment>(*proc_.apvts.getParameter(id), *k.s);
    k.label = label; k.sub = sub; k.col = c; k.x = x; k.y = y; k.size = size;
    addAndMakeVisible(*k.s); knobs_.push_back(std::move(k));
}

OctavusEditor::OctavusEditor(OctavusProcessor& p) : juce::AudioProcessorEditor(p), proc_(p)
{
    addKnob("dry", 200, 240, 96, "DRY", "ORIGINAL", cDry);
    addKnob("sub2", 430, 240, 108, "-2 OCT", "TWO DOWN", cM2);
    addKnob("sub1", 650, 240, 108, "-1 OCT", "ONE DOWN", cM1);
    addKnob("up1", 870, 240, 108, "+1 OCT", "ONE UP", cP1);
    addKnob("up2", 1090, 240, 108, "+2 OCT", "TWO UP", kIce);
    addKnob("filter", 150, 508, 64, "FILTER", "", cFx);
    addKnob("release", 540, 508, 64, "RELEASE", "", cFx);
    addKnob("fzlevel", 660, 508, 64, "FRZ LEVEL", "", cFx);
    addKnob("attack", 800, 508, 64, "ATTACK", "", cFx);
    addKnob("detune", 910, 508, 64, "DETUNE", "", cFx);
    addKnob("out", 1130, 508, 64, "OUTPUT", "", cFx);
    addAndMakeVisible(stomp_);
    stompAtt_ = std::make_unique<juce::ButtonParameterAttachment>(*p.apvts.getParameter("freeze"), stomp_);
    mode_ = std::make_unique<Segmented>(*p.apvts.getParameter("mode"), juce::StringArray{"Smooth", "Tight"});
    addAndMakeVisible(*mode_);
    setResizeLimits(640, 314, 1920, 942);
    getConstrainer()->setFixedAspectRatio(DW / DH);
    setSize(960, 471);
}
OctavusEditor::~OctavusEditor() { for (auto& k : knobs_) k.s->setLookAndFeel(nullptr); }

void OctavusEditor::resized()
{
    for (auto& k : knobs_) k.s->setBounds(D(k.x - k.size * 0.5f - 6, k.y - k.size * 0.5f - 6, k.size + 12, k.size + 12).toNearestInt());
    stomp_.setBounds(D(270 - 46, 496 - 46, 92, 92).toNearestInt());
    mode_->setBounds(D(1018 - 62, 500 - 22, 124, 44).toNearestInt());
    bg_ = juce::Image();
}

void OctavusEditor::paint(juce::Graphics& g)
{
    const float s = (float)getWidth() / DW;
    if (!bg_.isValid() || bgW_ != getWidth())                                 // brushed-metal panel, cached
    {
        bg_ = juce::Image(juce::Image::RGB, getWidth(), getHeight(), false); bgW_ = getWidth();
        juce::Graphics b(bg_); juce::Random rnd(7);
        b.fillAll(juce::Colour(40, 41, 45));
        for (int y = 0; y < getHeight(); ++y)
        {
            const float t = (float)y / (float)getHeight(); const float v = 46.0f - 12.0f * t + rnd.nextFloat() * 5.0f - 2.5f;
            b.setColour(juce::Colour((juce::uint8)(v * 0.98f), (juce::uint8)v, (juce::uint8)(v * 1.06f))); b.drawHorizontalLine(y, 0, (float)getWidth());
        }
    }
    g.drawImageAt(bg_, 0, 0);
    g.setColour(juce::Colour(12, 12, 14)); g.drawRoundedRectangle(D(16, 16, DW - 32, DH - 32), 22 * s, 4 * s);
    g.setColour(juce::Colour(90, 92, 100)); g.drawRoundedRectangle(D(22, 22, DW - 44, DH - 44), 18 * s, 1.0f);
    for (auto pt : {juce::Point<float>(40, 40), {DW - 40, 40}, {40, DH - 40}, {DW - 40, DH - 40}})
    {
        g.setColour(juce::Colour(70, 72, 78)); g.fillEllipse(D(pt.x - 9, pt.y - 9, 18, 18)); g.setColour(juce::Colour(14, 14, 16)); g.drawEllipse(D(pt.x - 9, pt.y - 9, 18, 18), 2.0f);
        const auto l1 = D(pt.x - 6, pt.y - 2, 0, 0), l2 = D(pt.x + 6, pt.y + 2, 0, 0); g.drawLine(l1.getX(), l1.getY(), l2.getX(), l2.getY(), 2.0f);
    }
    // title
    tracked(g, "DR. OCTAVUS", D(80 + 1, 62 + 1 - 30, 420, 60), boldFont(44 * s), juce::Colour(12, 12, 14), 0.0f, juce::Justification::centredLeft);
    tracked(g, "DR. OCTAVUS", D(80, 62 - 30, 420, 60), boldFont(44 * s), kAmber, 0.0f, juce::Justification::centredLeft);
    tracked(g, "DEEP FREEZE", D(592 - 150 + 1, 63 - 20, 300, 40), boldFont(28 * s), juce::Colour(6, 14, 24), 0.22f, juce::Justification::centred);
    tracked(g, "DEEP FREEZE", D(591 - 150, 62 - 20, 300, 40), boldFont(28 * s), kIce, 0.22f, juce::Justification::centred);
    tracked(g, "POLYPHONIC OCTAVE GENERATOR", D(640, 42, 560, 40), medFont(15 * s), kCream, 0.32f, juce::Justification::centredRight);
    auto line = [&](float x0, float y0, float x1, float y1, juce::Colour c, float w) { const auto a = D(x0, y0, 0, 0), b = D(x1, y1, 0, 0); g.setColour(c); g.drawLine(a.getX(), a.getY(), b.getX(), b.getY(), w); };
    line(80, 100, DW - 80, 100, kAmber.withAlpha(0.8f), 2.0f * s);
    line(300, 150, 300, 400, juce::Colour(90, 92, 100), 2.0f * s);
    line(80, 424, DW - 80, 424, juce::Colour(90, 92, 100), 1.0f);
    // knob dot rings and labels
    for (auto& k : knobs_)
    {
        for (int i = 0; i < 21; ++i)
        {
            const float a = juce::degreesToRadians(135.0f + 270.0f * (float)i / 20.0f), r = k.size * 0.5f + 9.0f, rr = (i % 5 == 0 ? 2.6f : 1.7f);
            g.setColour(k.col); g.fillEllipse(D(k.x + std::cos(a) * r - rr, k.y + std::sin(a) * r - rr, rr * 2, rr * 2));
        }
        tracked(g, k.label, D(k.x - 90, k.y + k.size * 0.5f + 24, 180, 26), boldFont(19 * s), k.col, 0.12f, juce::Justification::centred);
        if (k.sub.isNotEmpty()) tracked(g, k.sub, D(k.x - 90, k.y + k.size * 0.5f + 48, 180, 20), medFont(11 * s), kDim, 0.25f, juce::Justification::centred);
    }
    // Deep Freeze group
    line(205, 446, 235, 446, kIce, 1.0f); line(385, 446, 710, 446, kIce, 1.0f); line(205, 446, 205, 454, kIce, 1.0f); line(710, 446, 710, 454, kIce, 1.0f);
    tracked(g, "DEEP FREEZE", D(235, 436, 150, 20), boldFont(12 * s), kIce, 0.3f, juce::Justification::centred);
    tracked(g, "FREEZE", D(270 - 80, 546, 160, 28), boldFont(19 * s), kIce, 0.12f, juce::Justification::centred);
    tracked(g, "MODE", D(1018 - 60, 538, 120, 20), boldFont(12 * s), cFx, 0.12f, juce::Justification::centred);
    tracked(g, "BIG1990", D(DW * 0.5f - 80, 590, 160, 20), boldFont(14 * s), juce::Colour(235, 235, 238).withAlpha(0.45f), 0.1f, juce::Justification::centred);
}
