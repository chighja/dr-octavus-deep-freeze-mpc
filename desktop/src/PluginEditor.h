// Dr. Octavus Deep Freeze - editor (same layout as the MPC panel). SPDX-License-Identifier: MIT
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

class PanelLook : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider(juce::Graphics&, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider&) override;
};

class StompButton : public juce::Button
{
public:
    StompButton() : juce::Button("Freeze") { setClickingTogglesState(true); }
    void paintButton(juce::Graphics&, bool over, bool down) override;
};

// two-state / n-state pill selector bound to a choice parameter
class Segmented : public juce::Component
{
public:
    Segmented(juce::RangedAudioParameter& p, juce::StringArray names);
    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;
private:
    juce::StringArray names_; int sel_ = 0; juce::ParameterAttachment att_;
};

class OctavusEditor : public juce::AudioProcessorEditor
{
public:
    explicit OctavusEditor(OctavusProcessor&);
    ~OctavusEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    struct Knob { std::unique_ptr<juce::Slider> s; std::unique_ptr<juce::SliderParameterAttachment> a; juce::String label, sub; juce::Colour col; float x, y, size; };
    std::vector<Knob> knobs_;
    PanelLook look_;
    StompButton stomp_;
    std::unique_ptr<juce::ButtonParameterAttachment> stompAtt_;
    std::unique_ptr<Segmented> mode_;
    juce::Image bg_; int bgW_ = 0;
    juce::Rectangle<float> D(float x, float y, float w, float h) const;
    void addKnob(const char* id, float x, float y, float size, const char* label, const char* sub, juce::Colour c);
    OctavusProcessor& proc_;
};
