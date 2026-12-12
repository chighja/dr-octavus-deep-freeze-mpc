// Dr. Octavus Deep Freeze - JUCE plugin processor (AU / VST3). SPDX-License-Identifier: MIT
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "OctavusCore.h"

class OctavusProcessor : public juce::AudioProcessor
{
public:
    OctavusProcessor();
    const juce::String getName() const override { return "Dr. Octavus Deep Freeze"; }
    void prepareToPlay(double sampleRate, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }
    int getNumPrograms() override;
    int getCurrentProgram() override { return program_; }
    void setCurrentProgram(int i) override;
    const juce::String getProgramName(int i) override;
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    octcore::Engine engine_;
    int program_ = 0;
    std::atomic<float>* pr_[13] = {};
};
