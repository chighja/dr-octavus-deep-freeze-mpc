#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <vector>
#include <utility>

namespace
{
enum { kDry, kSub2, kSub1, kUp1, kUp2, kFilter, kAttack, kDetune, kMode, kOut, kFreeze, kRelease, kFzLevel, kCount };
const char* const kIds[kCount] = {"dry", "sub2", "sub1", "up1", "up2", "filter", "attack", "detune", "mode", "out", "freeze", "release", "fzlevel"};

struct Preset { const char* name; std::vector<std::pair<int, float>> v; };
const std::vector<Preset>& presets()
{
    static const std::vector<Preset> p = {
        {"Sub Layer", {{kSub1, 60}}},
        {"Deep Sub", {{kSub1, 0}, {kSub2, 75}, {kFilter, 900}}},
        {"Sub Stack", {{kSub1, 55}, {kSub2, 55}, {kFilter, 2400}}},
        {"Octave Up", {{kUp1, 55}, {kSub1, 0}}},
        {"Classic 3 Oct", {{kSub1, 60}, {kUp1, 50}}},
        {"Big Lead", {{kSub1, 65}, {kUp1, 28}, {kDetune, 8}, {kMode, 1}}},
        {"Huge Chords", {{kSub1, 55}, {kUp1, 40}, {kSub2, 30}, {kFilter, 5200}, {kDetune, 6}}},
        {"Organ Shimmer", {{kDry, 90}, {kSub1, 0}, {kUp1, 55}, {kUp2, 40}, {kAttack, 45}, {kFilter, 6500}}},
        {"Sky High", {{kDry, 70}, {kSub1, 0}, {kUp1, 50}, {kUp2, 60}, {kAttack, 60}, {kDetune, 10}}},
        {"EP Doubler", {{kSub1, 40}, {kUp1, 35}, {kFilter, 4200}, {kAttack, 15}}},
        {"Slow Swell Pad", {{kDry, 80}, {kSub1, 60}, {kUp1, 55}, {kAttack, 85}, {kDetune, 7}}},
        {"Sub Only", {{kDry, 0}, {kSub1, 85}, {kFilter, 1500}}},
        {"Wide Detuned", {{kSub1, 50}, {kUp1, 50}, {kDetune, 22}}},
        {"Frozen Choir", {{kSub1, 50}, {kUp1, 45}, {kRelease, 2500}, {kFzLevel, 90}, {kDetune, 9}}},
        {"Freeze Hold", {{kSub1, 40}, {kRelease, 350}, {kFzLevel, 100}}},
    };
    return p;
}
const float kDefaults[kCount] = {100, 0, 60, 0, 0, 12000, 0, 0, 0, 0, 0, 600, 80};
}

juce::AudioProcessorValueTreeState::ParameterLayout OctavusProcessor::layout()
{
    using namespace juce;
    using P = AudioProcessorValueTreeState;
    std::vector<std::unique_ptr<RangedAudioParameter>> v;
    auto pct = [&](const char* id, const char* name, float def)
    { v.push_back(std::make_unique<AudioParameterFloat>(ParameterID{id, 1}, name, NormalisableRange<float>(0.f, 100.f, 0.1f), def,
                    AudioParameterFloatAttributes().withLabel("%"))); };
    pct("dry", "Dry", 100); pct("sub2", "-2 Oct", 0); pct("sub1", "-1 Oct", 60); pct("up1", "+1 Oct", 0); pct("up2", "+2 Oct", 0);
    NormalisableRange<float> fr(150.f, 12000.f, 1.f); fr.setSkewForCentre(std::sqrt(150.f * 12000.f));
    v.push_back(std::make_unique<AudioParameterFloat>(ParameterID{"filter", 1}, "Filter", fr, 12000.f, AudioParameterFloatAttributes().withLabel("Hz")));
    pct("attack", "Attack", 0);
    v.push_back(std::make_unique<AudioParameterFloat>(ParameterID{"detune", 1}, "Detune", NormalisableRange<float>(0.f, 50.f, 0.1f), 0.f,
                    AudioParameterFloatAttributes().withLabel("cents")));
    v.push_back(std::make_unique<AudioParameterChoice>(ParameterID{"mode", 1}, "Mode", StringArray{"Smooth", "Tight"}, 0));
    v.push_back(std::make_unique<AudioParameterFloat>(ParameterID{"out", 1}, "Output", NormalisableRange<float>(-24.f, 12.f, 0.1f), 0.f,
                    AudioParameterFloatAttributes().withLabel("dB")));
    v.push_back(std::make_unique<AudioParameterBool>(ParameterID{"freeze", 1}, "Freeze", false));
    NormalisableRange<float> rr(50.f, 6000.f, 1.f); rr.setSkewForCentre(std::sqrt(50.f * 6000.f));
    v.push_back(std::make_unique<AudioParameterFloat>(ParameterID{"release", 1}, "Release", rr, 600.f, AudioParameterFloatAttributes().withLabel("ms")));
    pct("fzlevel", "Frz Level", 80);
    return {v.begin(), v.end()};
}

OctavusProcessor::OctavusProcessor()
    : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true).withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "STATE", layout())
{
    for (int i = 0; i < kCount; ++i) pr_[i] = apvts.getRawParameterValue(kIds[i]);
}

bool OctavusProcessor::isBusesLayoutSupported(const BusesLayout& l) const
{
    const auto o = l.getMainOutputChannelSet();
    return (o == juce::AudioChannelSet::mono() || o == juce::AudioChannelSet::stereo()) && o == l.getMainInputChannelSet();
}

void OctavusProcessor::prepareToPlay(double sr, int) { engine_.prepare(sr); }

void OctavusProcessor::processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals nd;
    octcore::Params p;
    p.dry = *pr_[kDry]; p.sub2 = *pr_[kSub2]; p.sub1 = *pr_[kSub1]; p.up1 = *pr_[kUp1]; p.up2 = *pr_[kUp2];
    p.filterHz = *pr_[kFilter]; p.attack = *pr_[kAttack]; p.detune = *pr_[kDetune]; p.tight = *pr_[kMode] > 0.5f;
    p.outDb = *pr_[kOut]; p.freeze = *pr_[kFreeze] > 0.5f; p.releaseMs = *pr_[kRelease]; p.fzLevel = *pr_[kFzLevel];
    const int n = buf.getNumSamples(), ch = buf.getNumChannels();
    if (ch < 1) return;
    float* L = buf.getWritePointer(0);
    float* R = ch > 1 ? buf.getWritePointer(1) : L;
    engine_.process(L, R, L, R, n, p);
}

int OctavusProcessor::getNumPrograms() { return (int)presets().size(); }
const juce::String OctavusProcessor::getProgramName(int i) { return i >= 0 && i < getNumPrograms() ? juce::String(presets()[(size_t)i].name) : juce::String(); }

void OctavusProcessor::setCurrentProgram(int i)
{
    if (i < 0 || i >= getNumPrograms()) return;
    program_ = i;
    float v[kCount]; for (int k = 0; k < kCount; ++k) v[k] = kDefaults[k];
    for (auto& pv : presets()[(size_t)i].v) v[pv.first] = pv.second;
    for (int k = 0; k < kCount; ++k)
    {
        if (k == kFreeze) continue;                                   // a preset change never toggles Freeze
        if (auto* prm = apvts.getParameter(kIds[k])) prm->setValueNotifyingHost(prm->convertTo0to1(v[k]));
    }
}

void OctavusProcessor::getStateInformation(juce::MemoryBlock& d)
{
    auto s = apvts.copyState(); s.setProperty("program", program_, nullptr);
    if (auto xml = s.createXml()) copyXmlToBinary(*xml, d);
}
void OctavusProcessor::setStateInformation(const void* data, int size)
{
    if (auto xml = getXmlFromBinary(data, size))
        if (xml->hasTagName(apvts.state.getType()))
        {
            auto t = juce::ValueTree::fromXml(*xml); program_ = (int)t.getProperty("program", 0); apvts.replaceState(t);
        }
}
juce::AudioProcessorEditor* OctavusProcessor::createEditor() { return new OctavusEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new OctavusProcessor(); }
