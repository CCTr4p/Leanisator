// Syrup - pitch correction core (pure C++, no JUCE dependency)
// YIN pitch detection + scale snapping + dual-tap crossfaded pitch shifter.
#pragma once
#include <vector>
#include <cmath>
#include <algorithm>
#include <cstdint>
#include <cstdlib>

namespace syrup {

// ---------------------------------------------------------------- delay line
struct DelayLine {
    std::vector<float> b; int mask = 0, w = 0;
    void prepare(int maxSamples) { int n = 1; while (n < maxSamples + 8) n <<= 1; b.assign((size_t) n, 0.f); mask = n - 1; w = 0; }
    void clear() { std::fill(b.begin(), b.end(), 0.f); w = 0; }
    void push(float x) { b[(size_t) w] = x; w = (w + 1) & mask; }
    // d = 0 -> most recently pushed sample
    float read(float d) const {
        float p = (float) (w - 1) - d; int i0 = (int) std::floor(p); float f = p - (float) i0;
        return b[(size_t) (i0 & mask)] * (1.f - f) + b[(size_t) ((i0 + 1) & mask)] * f;
    }
};

// ---------------------------------------------------------------- YIN detector
class YinDetector {
public:
    float f0 = 0.f, confidence = 0.f;
    void prepare(double sampleRate) {
        decim = std::max(1, (int) std::lround(sampleRate / 12000.0));
        dfs = sampleRate / decim;
        maxTau = (int) (dfs / 70.0); minTau = std::max(2, (int) (dfs / 1000.0));
        total = win + maxTau + 2;
        ring.assign((size_t) total, 0.f); tmp.assign((size_t) total, 0.f);
        d.assign((size_t) maxTau + 2, 0.f); cm.assign((size_t) maxTau + 2, 1.f);
        wr = 0; acc = 0; accN = 0; since = 0; f0 = 0; confidence = 0;
    }
    bool push(float x) {                      // true when a new estimate is ready
        acc += x; if (++accN < decim) return false;
        ring[(size_t) wr] = acc / (float) decim; wr = (wr + 1) % total; acc = 0; accN = 0;
        if (++since < hop) return false;
        since = 0; detect(); return true;
    }
private:
    static constexpr int win = 512, hop = 64;
    int decim = 4, maxTau = 170, minTau = 12, total = 700, wr = 0, accN = 0, since = 0;
    double dfs = 12000.0; float acc = 0.f;
    std::vector<float> ring, tmp, d, cm;
    void detect() {
        for (int i = 0; i < total; ++i) tmp[(size_t) i] = ring[(size_t) ((wr + i) % total)];
        float energy = 0.f; for (int j = 0; j < win; ++j) energy += tmp[(size_t) j] * tmp[(size_t) j];
        if (energy / win < 1e-6f) { confidence = 0.f; f0 = 0.f; return; }          // silence
        for (int t = 1; t <= maxTau; ++t) {
            float s = 0.f; for (int j = 0; j < win; ++j) { float e = tmp[(size_t) j] - tmp[(size_t) (j + t)]; s += e * e; }
            d[(size_t) t] = s;
        }
        float run = 0.f; cm[0] = 1.f;
        for (int t = 1; t <= maxTau; ++t) { run += d[(size_t) t]; cm[(size_t) t] = run > 0.f ? d[(size_t) t] * (float) t / run : 1.f; }
        int best = -1;
        for (int t = minTau; t < maxTau; ++t)
            if (cm[(size_t) t] < 0.15f) { while (t + 1 < maxTau && cm[(size_t) t + 1] < cm[(size_t) t]) ++t; best = t; break; }
        if (best < 0) { float m = 1e9f; for (int t = minTau; t < maxTau; ++t) if (cm[(size_t) t] < m) { m = cm[(size_t) t]; best = t; } }
        float tau = (float) best;
        if (best > 1 && best < maxTau) {                                           // parabolic refinement
            float a = cm[(size_t) best - 1], b = cm[(size_t) best], c = cm[(size_t) best + 1], den = a - 2 * b + c;
            if (std::fabs(den) > 1e-9f) tau += 0.5f * (a - c) / den;
        }
        confidence = 1.f - cm[(size_t) best]; f0 = (float) (dfs / tau);
    }
};

// ---------------------------------------------------------------- PSOLA pitch shifter
// Pitch-synchronous overlap-add: grains of two input periods are cut at waveform peaks and re-laid at the
// desired output period. Time and formants (the vowel colour) stay in place, only the pitch moves.
class PsolaShifter {
public:
    void prepare(double sr) {
        fs = sr; maxT0 = (int) (fs / 90.0); minT0 = std::max(8, (int) (fs / 800.0));
        D = (int) (2.5 * maxT0) + 16;
        int sz = 1; while (sz < 6 * D) sz <<= 1; mask = sz - 1;
        for (auto* v : { &inL, &inR, &lpb, &outL, &outR }) v->assign((size_t) sz, 0.f);
        eIn = eWet = 0.f; gn = 1.f; eA = 1.f - std::exp(-1.f / (0.02f * (float) fs)); vg = 0.f; vgA = 1.f - std::exp(-1.f / (0.004f * (float) fs));
        n = 0; active = false; marks.clear(); nextSynth = predMark = 0.0;
    }
    int latency() const { return D; }
    // T0in / Tout: input and wanted output period in samples (used when wantVoiced).
    void process(float l, float r, bool wantVoiced, float T0in, float Tout, float& oL, float& oR) {
        const int64_t m = n;
        inL[(size_t) (m & mask)] = l; inR[(size_t) (m & mask)] = r;
        lpb[(size_t) (m & mask)] = 0.5f * (l + r);                                     // mono signal used to place the grains
        ++n;
        if (wantVoiced) {
            const float T0 = std::min((float) maxT0, std::max((float) minT0, T0in)), To = std::min((float) maxT0, std::max((float) minT0, Tout));
            if (!active) {
                active = true; marks.clear();
                nextSynth = (double) (m + 1 + (int) std::ceil(std::max(T0, To))); predMark = nextSynth - D - T0;
            }
            while (predMark + 0.25 * T0 + 2.0 < (double) n) {                          // analysis marks: anchored on the strongest pulse of each period
                const int64_t p = std::llround(predMark);
                const int rr = marks.empty() ? (int) (0.5f * T0) + 1 : (int) (0.15f * T0) + 1;   // first mark: search a whole period; later: stay on the pulse train
                int64_t best = p; float bv = -1.f;
                for (int64_t i = p - rr; i <= p + rr; ++i) { float v = std::fabs(lpb[(size_t) (i & mask)]); if (v > bv) { bv = v; best = i; } }
                marks.push_back(best); if (marks.size() > 64) marks.erase(marks.begin());
                predMark = (double) best + T0;
            }
            for (;;) {                                                                   // synthesis: one grain per output period
                const int Hw = (int) std::ceil(std::max(T0, To)); const int64_t s = std::llround(nextSynth);
                if (s - D + (int) (0.5f * T0) + Hw + 2 > n) break;
                const int64_t tc = s - D; int64_t a = tc, bd = (int64_t) 1 << 40;                    // always the nearest mark, never an arbitrary position
                for (auto mk : marks) { int64_t d = std::llabs(mk - tc); if (d < bd) { bd = d; a = mk; } }
                const float g = To / (float) Hw;
                for (int k = -Hw; k <= Hw; ++k) {
                    const float w = g * (0.5f + 0.5f * std::cos(3.14159265f * (float) k / (float) Hw));
                    const size_t io = (size_t) ((s + k) & mask), ii = (size_t) ((a + k) & mask);
                    outL[io] += inL[ii] * w; outR[io] += inR[ii] * w;
                }
                nextSynth += To;
            }
        } else active = false;
        const size_t im = (size_t) (m & mask);
        const float wl = outL[im], wr = outR[im]; outL[im] = 0.f; outR[im] = 0.f;
        const float dl = inL[(size_t) ((m - D) & mask)], dr = inR[(size_t) ((m - D) & mask)];
        eIn += eA * (0.5f * (dl * dl + dr * dr) - eIn); eWet += eA * (0.5f * (wl * wl + wr * wr) - eWet);   // keep the shifted voice as loud as the original
        gn += (active ? std::min(2.f, std::max(0.5f, std::sqrt((eIn + 1e-9f) / (eWet + 1e-9f)))) - gn : 1.f - gn) * eA;
        vg += ((active ? 1.f : 0.f) - vg) * vgA;                                         // crossfade voiced (shifted) <-> unvoiced (dry)
        oL = dl + (wl * gn - dl) * vg; oR = dr + (wr * gn - dr) * vg;
    }
private:
    double fs = 48000; int maxT0 = 533, minT0 = 60, D = 1400, mask = 0; int64_t n = 0;
    std::vector<float> inL, inR, lpb, outL, outR; std::vector<int64_t> marks;
    float vg = 0, vgA = 0.005f, eIn = 0, eWet = 0, gn = 1, eA = 0.001f; bool active = false; double nextSynth = 0, predMark = 0;
};

// ---------------------------------------------------------------- scales
inline int scaleMask(int type) {
    static const int idx[6][12] = {
        {0,1,2,3,4,5,6,7,8,9,10,11}, {0,2,4,5,7,9,11,-1,-1,-1,-1,-1}, {0,2,3,5,7,8,10,-1,-1,-1,-1,-1},
        {0,3,5,7,10,-1,-1,-1,-1,-1,-1,-1}, {0,2,4,7,9,-1,-1,-1,-1,-1,-1,-1}, {0,2,3,5,7,8,11,-1,-1,-1,-1,-1} };
    int m = 0; for (int i = 0; i < 12; ++i) if (idx[type][i] >= 0) m |= 1 << idx[type][i]; return m;
}
inline double snapMidi(double midi, int key, int scaleType) {
    int mask = scaleMask(scaleType); double best = std::round(midi), bd = 1e9;
    for (int n = (int) std::round(midi) - 6; n <= (int) std::round(midi) + 6; ++n) {
        int rel = ((n - key) % 12 + 12) % 12;
        if ((mask >> rel) & 1) { double dd = std::fabs(n - midi); if (dd < bd) { bd = dd; best = n; } }
    }
    return best;
}

// ---------------------------------------------------------------- the corrector
struct TuneParams { bool on = true; int key = 0, scale = 0; float speedMs = 10.f, amount = 1.f; };

class PitchCorrector {
public:
    void prepare(double sr) { fs = sr; yin.prepare(sr); ps.prepare(sr); voiced = false; haveNote = false; hold = 0; hn = 0; jump = 0; logOut = logTarget = lf0s = 0.f; }
    int latency() const { return ps.latency(); }
    float currentRatio() const { return voiced ? std::exp2(lf0s - logOut) : 1.f; }
    bool isVoiced() const { return voiced; }
    float inputMidi() const { return 69.f + 12.f * (lf0s - kLog2A440); }     // what is being sung (smoothed)
    float outputMidi() const { return 69.f + 12.f * (logOut - kLog2A440); }  // what comes out (the target note)
    void processStereo(float& l, float& r, const TuneParams& p) {
        if (yin.push(0.5f * (l + r))) onDetect(p);
        if (!p.on) { voiced = false; haveNote = false; hn = 0; }
        float T0 = 0.f, To = 0.f;
        if (voiced) {
            const float coef = p.speedMs <= 0.5f ? 1.f : 1.f - std::exp(-1.f / (p.speedMs * 0.001f * (float) fs));
            logOut += (logTarget - logOut) * coef;
            T0 = (float) fs / std::exp2(lf0s); To = (float) fs / std::exp2(logOut);
        }
        float ol, orr; ps.process(l, r, voiced, T0, To, ol, orr); l = ol; r = orr;
    }
private:
    static constexpr float kLog2A440 = 8.78135971f;
    double fs = 48000; YinDetector yin; PsolaShifter ps;
    bool voiced = false, haveNote = false; int hold = 0, hn = 0, jump = 0, note = 0; float hist[3] = { 0, 0, 0 }, lf0s = 0, logOut = 0, logTarget = 0;
    static bool inScale(int n, int key, int scale) { return (scaleMask(scale) >> (((n - key) % 12 + 12) % 12)) & 1; }
    void onDetect(const TuneParams& p) {
        const bool ok = p.on && yin.confidence > 0.85f && yin.f0 >= 90.f && yin.f0 <= 800.f;
        if (!ok) { if (--hold <= 0) { voiced = false; haveNote = false; hn = 0; jump = 0; hold = 0; } return; }
        const float l2 = std::log2(yin.f0);
        hist[2] = hist[1]; hist[1] = hist[0]; hist[0] = l2; if (hn < 3) ++hn;
        const float med = hn < 3 ? l2 : std::max(std::min(hist[0], hist[1]), std::min(std::max(hist[0], hist[1]), hist[2]));   // 3-point median kills octave glitches
        if (voiced && std::fabs(med - lf0s) > 0.3f && ++jump < 3) { hold = 20; return; }                                       // big leaps must persist 3 frames
        jump = 0; lf0s = voiced ? lf0s + (med - lf0s) * 0.6f : med;
        const double midi = 69.0 + 12.0 * (double) (lf0s - kLog2A440), cand = snapMidi(midi, p.key, p.scale);
        if (!haveNote || !inScale(note, p.key, p.scale)) { note = (int) cand; haveNote = true; }
        else if ((int) cand != note && std::fabs(midi - cand) + 0.15 < std::fabs(midi - note)) note = (int) cand;               // hysteresis: no flicker at note borders
        const float snapLog = (float) ((note - 69) / 12.0) + kLog2A440;
        logTarget = lf0s + (snapLog - lf0s) * p.amount;
        if (!voiced) { voiced = true; logOut = logTarget; }
        hold = 20;
    }
};

} // namespace syrup
