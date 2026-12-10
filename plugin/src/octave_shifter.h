// Octavius pitch shifter: a jumping delay line (SOLA style). The read point moves at `ratio` times the write speed; when the delay
// reaches a limit, the read point jumps to the position where the waveform lines up best (cross-correlation), with a short
// crossfade. Works on chords because the alignment is found on the whole signal, not on one tracked pitch.
// SPDX-License-Identifier: MIT
#pragma once
#include <cmath>
#include <cstring>
#include <algorithm>

namespace oct
{
class Shifter
{
public:
    static constexpr int N = 8192, M = N - 1;

    void reset()
    {
        std::memset(buf_, 0, sizeof buf_); w_ = 0; fading_ = false;
        d_ = ratio_ < 1.0f ? kLo : kHi;                       // start in the middle of the allowed range
        d_ = 0.5 * (kLo + hiLimit());
    }
    void setRatio(float r) { ratio_ = std::max(0.2f, std::min(5.0f, r)); }
    void setTight(bool t) { tight_ = t; }

    float process(float x)
    {
        w_ = (w_ + 1) & M; buf_[w_] = x;
        float y = read(d_);
        if (fading_)
        {
            const float g = g_ * g_ * (3.0f - 2.0f * g_);
            y = y * (1.0f - g) + read(db_) * g;
            g_ += gStep_; db_ += 1.0 - ratio_;
            if (g_ >= 1.0f) { d_ = db_; fading_ = false; }
        }
        d_ += 1.0 - ratio_;
        if (!fading_)
        {
            if (ratio_ < 1.0f ? d_ >= hiLimit() : d_ <= kLo) jump();
        }
        if (d_ > N - 16) d_ = N - 16; if (d_ < 4) d_ = 4;
        return y;
    }

private:
    static constexpr double kLo = 360.0;                         // minimum delay before an upward shift jumps
    int win() const { return tight_ ? 512 : 1024; }
    int srch() const { return tight_ ? 280 : 340; }
    double hiLimit() const { return win() + srch() + 280.0; }
    double kHi = 0;

    float at(int i) const { return buf_[i & M]; }
    float read(double d) const
    {
        const double p = (double)w_ - d; const int i = (int)std::floor(p); const float f = (float)(p - i);
        const float a = at(i - 1), b = at(i), c = at(i + 1), e = at(i + 2);
        return b + 0.5f * f * (c - a + f * (2.0f * a - 5.0f * b + 4.0f * c - e + f * (3.0f * (b - c) + e - a)));
    }

    void jump()
    {
        const double drift = std::fabs(1.0 - (double)ratio_);
        int tx = (int)std::max(48.0, std::min(400.0, 288.0 / std::max(0.25, drift)));
        int cin = (int)std::max(128.0f, tx * ratio_); cin = std::min(cin, (int)(d_) - 40); cin = std::max(cin, 64);
        const int S = srch();
        const double d0 = ratio_ < 1.0f ? d_ - win() : d_ + win();
        const int da = (int)d_;
        const int posA = w_ - da;
        float best = -2.0f; int bestS = 0;
        // energy of the old segment
        double ea = 0; for (int j = 0; j < cin; j += 2) { const float a = at(posA + j); ea += (double)a * a; }
        for (int s = -S; s <= S; s += 2)
        {
            const int dn = (int)d0 + s;
            if (dn < cin + 8 || dn > N - 600) continue;
            const int posB = w_ - dn;
            double ab = 0, eb = 1e-9;
            for (int j = 0; j < cin; j += 2) { const float a = at(posA + j), b = at(posB + j); ab += (double)a * b; eb += (double)b * b; }
            float sc = (float)(ab / std::sqrt(ea * eb + 1e-12));
            sc -= 0.02f * std::fabs((float)s) / (float)S;       // slight preference for the nominal jump
            if (sc > best) { best = sc; bestS = s; }
        }
        db_ = d0 + bestS; g_ = 0.0f; gStep_ = 1.0f / (float)tx; fading_ = true;
    }

    float buf_[N] = {};
    int w_ = 0; double d_ = 700, db_ = 0; float g_ = 0, gStep_ = 0.01f; bool fading_ = false;
    float ratio_ = 0.5f; bool tight_ = false;
};
}
