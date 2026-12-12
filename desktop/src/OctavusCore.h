// Dr. Octavus Deep Freeze - desktop DSP core (same engine as the MPC plugin; shares ../../plugin/src/*.h). No JUCE dependency.
// SPDX-License-Identifier: MIT
#pragma once
#include "octave_shifter.h"
#include "freeze.h"
#include <cmath>
#include <algorithm>

namespace octcore
{
struct Params
{
    float dry = 100, sub2 = 0, sub1 = 60, up1 = 0, up2 = 0;       // levels, percent
    float filterHz = 12000, attack = 0, detune = 0;                // Hz, percent, cents
    bool  tight = false;
    float outDb = 0;
    bool  freeze = false;
    float releaseMs = 600, fzLevel = 80;                           // ms, percent
};

class Engine
{
public:
    void prepare(double sampleRate) { sr_ = (float)sampleRate; reset(); }
    void reset()
    {
        for (auto& s : sh_) s.reset();
        fz_.reset(); z1_ = z2_ = 0.0f; env_ = 0.0f; octG_ = 0.0f; lastCut_ = -1.0f; init_ = true;
    }
    // inR/outR may equal inL/outL for mono; buffers may be processed in place.
    void process(const float* inL, const float* inR, float* outL, float* outR, int n, const Params& p)
    {
        setupShifters(p);
        float tg[5] = {target(p.dry), target(p.sub2), target(p.sub1), target(p.up1), target(p.up2)};
        if (init_) { for (int k = 0; k < 5; ++k) gS_[k] = tg[k]; init_ = false; }
        const float outG = std::pow(10.0f, p.outDb / 20.0f);
        setFilter(p.filterHz);
        const float a01 = p.attack * 0.01f;
        const float atkMs = 3.0f + a01 * a01 * 1500.0f;
        const float cA = 1.0f - std::exp(-1.0f / (atkMs * 0.001f * sr_)), cR = 1.0f - std::exp(-1.0f / (0.03f * sr_));
        const float sm = 1.0f - std::exp(-1.0f / (0.015f * sr_));
        const float eA = 1.0f - std::exp(-1.0f / (0.001f * sr_)), eR = 1.0f - std::exp(-1.0f / (0.12f * sr_));
        fz_.setFreeze(p.freeze, sr_, p.releaseMs);
        const float fzLvl = p.fzLevel * 0.01f;
        const bool stereo = outR != outL;

        for (int i = 0; i < n; ++i)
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
            const float y = b0_ * o + z1_; z1_ = b1_ * o - a1_ * y + z2_; z2_ = b2_ * o - a2_ * y;
            o = (std::fabs(y) < 1e-20f ? 0.0f : y) * octG_ + f * fzLvl * 1.5f;

            outL[i] = soft((l * gS_[0] + o) * outG);
            if (stereo) outR[i] = soft((r * gS_[0] + o) * outG);
        }
    }

private:
    float sr_ = 44100.0f;
    frz::Freezer fz_;
    oct::Shifter sh_[4];
    float gS_[5] = {};
    float b0_ = 1, b1_ = 0, b2_ = 0, a1_ = 0, a2_ = 0, z1_ = 0, z2_ = 0, lastCut_ = -1.0f, env_ = 0.0f, octG_ = 0.0f;
    bool init_ = true;

    static float target(float pct) { const float v = pct * 0.01f; return v * std::sqrt(v) * 1.5f; }
    void setupShifters(const Params& p)
    {
        static const float base[4] = {0.25f, 0.5f, 2.0f, 4.0f};
        for (int k = 0; k < 4; ++k)
        {
            const float cents = (k < 2 ? -p.detune : p.detune);
            sh_[k].setRatio(base[k] * std::pow(2.0f, cents / 1200.0f));
            sh_[k].setTight(p.tight);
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
}
