// Tune quality check on a synthetic vowel (glottal pulses through 3 formants): pitch accuracy, pitch flutter, level wobble.
#include "../Source/PitchCorrect.h"
#include <cstdio>
#include <cstdlib>
static const double FS = 48000;
struct Res { double a1, a2, g, y1 = 0, y2 = 0; Res(double f, double bw) { double r = std::exp(-M_PI * bw / FS); a1 = 2 * r * std::cos(2 * M_PI * f / FS); a2 = -r * r; g = 1 - r; }
    double run(double x) { double y = g * x + a1 * y1 + a2 * y2; y2 = y1; y1 = y; return y; } };
static std::vector<float> vowel(double f0, double vibCents, double sec) {
    srand(1); size_t N = (size_t) (FS * sec); std::vector<float> x(N); Res r1(700, 80), r2(1220, 90), r3(2600, 120); double ph = 0, prev = 0;
    for (size_t i = 0; i < N; ++i) { double f = f0 * std::pow(2.0, vibCents / 1200.0 * std::sin(2 * M_PI * 5.0 * i / FS)) * (1.0 + 0.0015 * ((rand() / (double) RAND_MAX) - 0.5));
        ph += f / FS; double pulse = 0; if (ph >= 1.0) { ph -= 1.0; pulse = 1.0; } double src = pulse - 0.97 * prev; prev = pulse; x[i] = (float) (r1.run(src) + 0.6 * r2.run(src) + 0.3 * r3.run(src)); }
    float pk = 0; for (float v : x) pk = std::max(pk, std::fabs(v)); for (auto& v : x) v *= 0.5f / pk; return x;
}
static double rms(const std::vector<float>& y, size_t a, size_t b) { double s = 0; for (size_t i = a; i < b; ++i) s += (double) y[i] * y[i]; return std::sqrt(s / (b - a)); }
int main() {
    const size_t N = (size_t) (FS * 3), A = (size_t) FS, B = (size_t) (FS * 2.8); int fails = 0;
    struct C { double f, vib; int key, scale; double target; const char* name; } cs[] = {
        { 215, 0, 0, 1, 220.0, "steady 215 Hz -> A3 (C major)" }, { 215, 30, 0, 1, 220.0, "vibrato 215 Hz -> A3" },
        { 232, 20, 0, 0, 233.08, "232 Hz vibrato -> A#3 (chromatic)" }, { 148, 25, 0, 2, 146.83, "148 Hz vibrato -> D3 (C minor)" } };
    for (auto& c : cs) {
        auto x = vowel(c.f, c.vib, 3.0); syrup::PitchCorrector pc; pc.prepare(FS); syrup::TuneParams tp; tp.key = c.key; tp.scale = c.scale; tp.speedMs = 0;
        std::vector<float> y(N); for (size_t i = 0; i < N; ++i) { float l = x[i], r = x[i]; pc.processStereo(l, r, tp); y[i] = l; }
        syrup::YinDetector d; d.prepare(FS); std::vector<double> cents;
        for (size_t i = 0; i < N; ++i) if (d.push(y[i]) && i >= A && i < B && d.confidence > 0.8f) cents.push_back(1200 * std::log2(d.f0 / c.target));
        double m = 0; for (double v : cents) m += v; m /= std::max<size_t>(1, cents.size()); double s = 0; for (double v : cents) s += (v - m) * (v - m); s = std::sqrt(s / std::max<size_t>(1, cents.size()));
        std::vector<double> lv; for (size_t i = A; i + 480 < B; i += 480) lv.push_back(20 * std::log10(rms(y, i, i + 480) + 1e-9));
        double lm = 0; for (double v : lv) lm += v; lm /= lv.size(); double ls = 0; for (double v : lv) ls += (v - lm) * (v - lm); ls = std::sqrt(ls / lv.size());
        bool ok = std::fabs(m) < 5.0 && s < 5.0 && ls < 1.5; if (!ok) ++fails;
        printf("%-36s pitch offset %+5.1f cents, flutter %4.1f cents, level wobble %.2f dB  %s\n", c.name, m, s, ls, ok ? "OK" : "FAIL");
    }
    printf("latency %d samples (%.1f ms)\n", syrup::PitchCorrector().latency(), 1000.0 * syrup::PitchCorrector().latency() / FS);
    return fails;
}
