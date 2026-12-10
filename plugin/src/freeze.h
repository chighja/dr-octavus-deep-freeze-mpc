// Deep Freeze: snapshot-and-loop sustain for Dr. Octavus (BIG1990, MIT).
// Always records the last moments of input; on freeze it copies them, evens out the level, finds two clean loop points
// of different lengths and plays them as slowly beating crossfaded loops.
#pragma once
#include <cmath>
#include <cstring>
#include <algorithm>

namespace frz
{
constexpr int kRing = 16384, kSnap = 14000, kX = 2048;

struct Slot
{
    float buf[kSnap];
    int sA = 0, eA = 0, sB = 0, eB = 0, pA = 0, pB = 0;
    float g = 0.0f, t = 0.0f, c = 0.0f;       // gain, target, per-sample smoothing coefficient
    bool live() const { return g > 1e-4f || t > 0.0f; }
    float next()
    {
        g += (t - g) * c;
        if (g < 1e-6f && t == 0.0f) { g = 0.0f; return 0.0f; }
        return (loop(pA, sA, eA) + loop(pB, sB, eB)) * 0.5f * g;
    }
private:
    float loop(int& p, int s, int e)
    {
        const int L = e - s; float v = buf[p];
        if (p >= e - kX) { float w = (float)(p - (e - kX)) / (float)kX; w = w * w * (3.0f - 2.0f * w); v = v * (1.0f - w) + buf[p - L] * w; }
        if (++p >= e) p = s;
        return v;
    }
};

class Freezer
{
public:
    void reset() { std::memset(ring_, 0, sizeof ring_); w_ = 0; for (auto& s : slot_) { s.g = 0; s.t = 0; } cur_ = 0; on_ = false; }
    void push(float x) { ring_[w_] = x; w_ = (w_ + 1) & (kRing - 1); }
    // fs: sample rate, relMs: release time
    void setFreeze(bool on, float fs, float relMs)
    {
        if (on == on_) { slot_[cur_].c = coef(on ? 10.0f : relMs, fs); return; }
        on_ = on;
        if (on)
        {
            Slot& old = slot_[cur_]; old.t = 0.0f; old.c = coef(25.0f, fs);
            cur_ ^= 1; capture(slot_[cur_]);
            slot_[cur_].t = 1.0f; slot_[cur_].c = coef(10.0f, fs);
        }
        else { slot_[cur_].t = 0.0f; slot_[cur_].c = coef(relMs, fs); }
    }
    bool active() const { return slot_[0].live() || slot_[1].live(); }
    float level() const { return std::max(slot_[0].g, slot_[1].g); }
    float next() { return slot_[0].next() + slot_[1].next(); }

private:
    float ring_[kRing] = {};
    int w_ = 0, cur_ = 0; bool on_ = false;
    Slot slot_[2];
    static float coef(float ms, float fs) { return 1.0f - std::exp(-1.0f / (std::max(ms, 1.0f) * 0.001f * fs)); }

    void capture(Slot& s)
    {
        float* b = s.buf;
        for (int i = 0; i < kSnap; ++i) b[i] = ring_[(w_ - kSnap + i) & (kRing - 1)];
        // flatten the amplitude envelope towards the level of the most recent part
        double tail = 0; for (int i = kSnap - 2048; i < kSnap; ++i) tail += (double)b[i] * b[i];
        const float target = std::sqrt((float)(tail / 2048.0)) + 1e-6f;
        float gs = 1.0f;
        for (int k = 0; k < kSnap; k += 256)
        {
            double e = 0; const int n = std::min(512, kSnap - k); for (int i = 0; i < n; ++i) e += (double)b[k + i] * b[k + i];
            float want = std::min(4.0f, std::max(0.5f, target / (std::sqrt((float)(e / n)) + 1e-6f)));
            for (int i = 0; i < 256 && k + i < kSnap; ++i) { gs += (want - gs) * 0.01f; b[k + i] *= gs; }
        }
        float pk = 0; for (int i = 0; i < kSnap; ++i) pk = std::max(pk, std::fabs(b[i]));
        if (pk > 2.0f) for (int i = 0; i < kSnap; ++i) b[i] *= 2.0f / pk;
        findLoop(b, kSnap, 7500, 11800, s.sA, s.eA);
        findLoop(b, kSnap - 1700, 6000, 8800, s.sB, s.eB);
        s.pA = s.sA; s.pB = s.sB + 1500 < s.eB - kX ? s.sB + 1500 : s.sB;
    }
    // best start s for a loop ending at e: tail [e-X,e) should resemble [s-X,s)
    static void findLoop(const float* b, int e, int lmin, int lmax, int& s, int& eo)
    {
        double best = -1e30; int bs = e - (lmin + lmax) / 2;
        const float* t = b + e - kX;
        for (int L = lmin; L <= lmax; L += 3)
        {
            const int st = e - L; if (st - kX < 0) continue;
            const float* c = b + st - kX; double xy = 0, yy = 1e-9;
            for (int i = 0; i < kX; i += 4) { xy += (double)t[i] * c[i]; yy += (double)c[i] * c[i]; }
            const double sc = xy / std::sqrt(yy);
            if (sc > best) { best = sc; bs = st; }
        }
        s = bs; eo = e;
    }
};
}
