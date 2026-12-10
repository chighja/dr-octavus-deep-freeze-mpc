// DrOctavus - BIG1990 polyphonic octave generator for the Akai MPC.
// Two octaves down, two octaves up, each with its own level; Filter on the octave signals, Attack swell, Detune, Smooth/Tight modes.
// SPDX-License-Identifier: MIT
#include "mpc_plugin.h"
#include "octave_shifter.h"
#include "freeze.h"
#include <cmath>

class DrOctavus : public mpc::Plugin
{
public:
    enum Params { kDry, kSub2, kSub1, kUp1, kUp2, kFilter, kAttack, kDetune, kMode, kOut, kFreeze, kFzMode, kRelease, kFzLevel, kNumParams };

    static mpc::PluginInfo makeInfo()
    {
        mpc::PluginInfo i;
        i.name = "Dr. Octavus"; i.vendor = "BIG1990";
        i.uniqueId = MPC_FOURCC('B', 'O', 'c', 't');           // == "uid" in plugin.json
        i.version = 1100; i.isInstrument = false; i.numInputs = 2; i.numOutputs = 2; i.tailSamples = 4096;
        return i;
    }

    DrOctavus() : mpc::Plugin(makeInfo())
    {
        using namespace mpc;
        addParam(floatParam ("dry",    "Dry",      0.0f, 100.0f, 100.0f, "%", 0));
        addParam(floatParam ("sub2",   "-2 Oct",   0.0f, 100.0f, 0.0f, "%", 0));
        addParam(floatParam ("sub1",   "-1 Oct",   0.0f, 100.0f, 60.0f, "%", 0));
        addParam(floatParam ("up1",    "+1 Oct",   0.0f, 100.0f, 0.0f, "%", 0));
        addParam(floatParam ("up2",    "+2 Oct",   0.0f, 100.0f, 0.0f, "%", 0));
        addParam(logParam   ("filter", "Filter",   150.0f, 12000.0f, 12000.0f, "Hz", 0));
        addParam(floatParam ("attack", "Attack",   0.0f, 100.0f, 0.0f, "%", 0));
        addParam(floatParam ("detune", "Detune",   0.0f, 50.0f, 0.0f, "cents", 0));
        addParam(choiceParam("mode",   "Mode",     {"Smooth", "Tight"}, 0));
        addParam(floatParam ("out",    "Output",   -24.0f, 12.0f, 0.0f, "dB", 1));
        addParam(boolParam  ("freeze", "Freeze",   false));
        addParam(choiceParam("fzmode", "Freeze Mode", {"Latch", "Momentary"}, 0));
        addParam(logParam   ("release","Release",  50.0f, 6000.0f, 600.0f, "ms", 0));
        addParam(floatParam ("fzlevel","Frz Level",0.0f, 100.0f, 80.0f, "%", 0));
        if (numParams() != kNumParams) mpc::log("DrOctavus: parameter count mismatch");

        auto program = [this](const char* name, std::initializer_list<std::pair<int, float>> o)
        {
            std::vector<float> v((size_t)numParams());
            for (int i = 0; i < numParams(); ++i) v[(size_t)i] = param(i).def;
            for (const auto& p : o) v[(size_t)p.first] = p.second;
            addProgram(name, std::move(v));
        };
        program("Sub Layer",       {{kSub1, 60}});
        program("Deep Sub",        {{kSub1, 0}, {kSub2, 75}, {kFilter, 900}});
        program("Sub Stack",       {{kSub1, 55}, {kSub2, 55}, {kFilter, 2400}});
        program("Octave Up",       {{kUp1, 55}, {kSub1, 0}});
        program("Classic 3 Oct",   {{kSub1, 60}, {kUp1, 50}});
        program("Big Lead",        {{kSub1, 65}, {kUp1, 28}, {kDetune, 8}, {kMode, 1}});
        program("Huge Chords",     {{kSub1, 55}, {kUp1, 40}, {kSub2, 30}, {kFilter, 5200}, {kDetune, 6}});
        program("Organ Shimmer",   {{kDry, 90}, {kSub1, 0}, {kUp1, 55}, {kUp2, 40}, {kAttack, 45}, {kFilter, 6500}});
        program("Sky High",        {{kDry, 70}, {kSub1, 0}, {kUp1, 50}, {kUp2, 60}, {kAttack, 60}, {kDetune, 10}});
        program("EP Doubler",      {{kSub1, 40}, {kUp1, 35}, {kFilter, 4200}, {kAttack, 15}});
        program("Slow Swell Pad",  {{kDry, 80}, {kSub1, 60}, {kUp1, 55}, {kAttack, 85}, {kDetune, 7}});
        program("Sub Only",        {{kDry, 0}, {kSub1, 85}, {kFilter, 1500}});
        program("Wide Detuned",    {{kSub1, 50}, {kUp1, 50}, {kDetune, 22}});
        program("Frozen Choir",    {{kSub1, 50}, {kUp1, 45}, {kRelease, 2500}, {kFzLevel, 90}, {kDetune, 9}});
        program("Freeze Hold",    {{kSub1, 40}, {kFzMode, 1}, {kRelease, 350}, {kFzLevel, 100}});
    }

    void prepare(double sampleRate, int) override { sr_ = (float)sampleRate; for (auto& s : sh_) s.reset(); setupShifters(); reset(); }
    void reset() override
    {
        for (auto& s : sh_) s.reset();
        fz_.reset(); pedal_ = false; lastOn_ = false;
        z1_ = z2_ = 0.0f; env_ = 0.0f; octG_ = 0.0f; lastCut_ = -1.0f;
        for (int i = 0; i < 5; ++i) gS_[i] = target(i);
    }

    void process(mpc::ProcessContext& ctx) override
    {
        const float* inL = ctx.inputs[0];
        const float* inR = ctx.numInputs > 1 ? ctx.inputs[1] : ctx.inputs[0];
        float* outL = ctx.outputs[0];
        float* outR = ctx.numOutputs > 1 ? ctx.outputs[1] : ctx.outputs[0];

        const bool fzOn = get(kFreeze) > 0.5f;
        fz_.setFreeze(fzOn, sr_, get(kRelease));
        const float fzLvl = get(kFzLevel) * 0.01f;

        setupShifters();
        const float tg[5] = {target(kDry), target(kSub2), target(kSub1), target(kUp1), target(kUp2)};
        const float outG = std::pow(10.0f, get(kOut) / 20.0f);
        setFilter(get(kFilter));
        const float atkMs = 3.0f + get(kAttack) * 0.01f * get(kAttack) * 0.01f * 1500.0f;      // 3 ms .. 1.5 s, eased
        const float cA = 1.0f - std::exp(-1.0f / (atkMs * 0.001f * sr_)), cR = 1.0f - std::exp(-1.0f / (0.03f * sr_));
        const float sm = 1.0f - std::exp(-1.0f / (0.015f * sr_));
        const float eA = 1.0f - std::exp(-1.0f / (0.001f * sr_)), eR = 1.0f - std::exp(-1.0f / (0.12f * sr_));

        for (int i = 0; i < ctx.numFrames; ++i)
        {
            const float l = inL[i], r = inR[i], m = 0.5f * (l + r);
            fz_.push(m);
            const float f = fz_.active() ? fz_.next() : 0.0f;
            const float mi = m + f;
            for (int k = 0; k < 5; ++k) gS_[k] += (tg[k] - gS_[k]) * sm;
            const float a = std::fabs(m); env_ += (a - env_) * (a > env_ ? eA : eR);
            const bool on = env_ > 0.0025f || fz_.level() > 0.01f;
            octG_ += ((on ? 1.0f : 0.0f) - octG_) * (on ? cA : cR);

            float o = 0.0f;
            o += sh_[0].process(mi) * gS_[1];
            o += sh_[1].process(mi) * gS_[2];
            o += sh_[2].process(mi) * gS_[3];
            o += sh_[3].process(mi) * gS_[4];
            // 2-pole low-pass on the octave signals
            const float y = b0_ * o + z1_; z1_ = b1_ * o - a1_ * y + z2_; z2_ = b2_ * o - a2_ * y;
            o = (std::fabs(y) < 1e-20f ? 0.0f : y) * octG_ + f * fzLvl * 1.5f;

            outL[i] = soft((l * gS_[0] + o) * outG);
            if (outR != outL) outR[i] = soft((r * gS_[0] + o) * outG);
        }
    }

private:
    float sr_ = 44100.0f;
    frz::Freezer fz_; bool pedal_ = false, lastOn_ = false;
    oct::Shifter sh_[4];                      // -2, -1, +1, +2
    float gS_[5] = {};
    float b0_ = 1, b1_ = 0, b2_ = 0, a1_ = 0, a2_ = 0, z1_ = 0, z2_ = 0, lastCut_ = -1.0f, env_ = 0.0f, octG_ = 0.0f;

    float target(int idx) const { const float v = get(idx) * 0.01f; return v * std::sqrt(v) * 1.5f; }   // 0..100% -> 0..1.5, eased
    void setupShifters()
    {
        const float c = get(kDetune), t = (float)getInt(kMode);
        static const float base[4] = {0.25f, 0.5f, 2.0f, 4.0f};
        for (int k = 0; k < 4; ++k)
        {
            const float cents = (k < 2 ? -c : c);
            sh_[k].setRatio(base[k] * std::pow(2.0f, cents / 1200.0f));
            sh_[k].setTight(t > 0.5f);
        }
    }
    void setFilter(float fc)
    {
        if (std::fabs(fc - lastCut_) < 0.5f) return; lastCut_ = fc;
        fc = std::min(fc, 0.45f * sr_);
        const float w = 6.2831853f * fc / sr_, cw = std::cos(w), al = std::sin(w) / (2.0f * 0.7071f), a0 = 1.0f + al;
        b0_ = (1.0f - cw) * 0.5f / a0; b1_ = (1.0f - cw) / a0; b2_ = b0_; a1_ = -2.0f * cw / a0; a2_ = (1.0f - al) / a0;
    }
    static float soft(float x)
    {
        const float a = std::fabs(x); if (!(a == a)) return 0.0f; if (a <= 0.9f) return x;
        return (x < 0.0f ? -1.0f : 1.0f) * (0.9f + 0.1f * std::tanh((a - 0.9f) * 10.0f));
    }
};

MPC_PLUGIN_ENTRY(DrOctavus)
