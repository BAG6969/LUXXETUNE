#pragma once
#include <vector>
#include <cmath>
#include <cstdint>
#include <algorithm>

namespace luxx
{
// Pitch-synchronous overlap-add (PSOLA style) pitch + formant shifter.
// Grains are two pitch periods long, so spectral envelope (formants) is preserved when
// the pitch ratio changes; the formant ratio resamples each grain to move formants independently.
class PsolaEngine
{
public:
    static constexpr int kSize = 32768;
    static constexpr int kMask = kSize - 1;

    void prepare (double sr, int latencySamples)
    {
        sampleRate = sr; D = latencySamples;
        for (int c = 0; c < 2; ++c) { inRing[c].assign (kSize, 0.f); outRing[c].assign (kSize, 0.f); }
        n = 0; ts = 0.0; mark = 0.0;
        t0 = t0Target = 0.008 * sr;
        ratio = ratioTarget = 1.0; fs = fsTarget = 1.0;
        t0Coef    = 1.0 - std::exp (-1.0 / (0.005  * sr));
        ratioCoef = 1.0 - std::exp (-1.0 / (0.0015 * sr));
    }

    void setTargets (double periodSamples, double pitchRatio, double formantRatio)
    {
        t0Target    = std::clamp (periodSamples, 0.001 * sampleRate, sampleRate / 65.0);
        ratioTarget = std::clamp (pitchRatio, 0.5, 2.0);
        fsTarget    = std::clamp (formantRatio, 0.5, 2.0);
    }

    // x: 2 input samples. Outputs wet (shifted) and dry (latency-aligned) samples.
    void tick (const float* x, float* wet, float* dry)
    {
        for (int c = 0; c < 2; ++c) inRing[c][(size_t) (n & kMask)] = x[c];

        t0    += (t0Target    - t0)    * t0Coef;
        ratio += (ratioTarget - ratio) * ratioCoef;
        fs    += (fsTarget    - fs)    * ratioCoef;

        const int64_t readT = n - D;
        int guard = 0;
        while (ts - t0 <= (double) readT && guard++ < 8) makeGrain (readT);

        const size_t idx = (size_t) (readT & kMask);
        for (int c = 0; c < 2; ++c)
        {
            wet[c] = outRing[c][idx];
            outRing[c][idx] = 0.f;
            dry[c] = inRing[c][idx];
        }
        ++n;
    }

private:
    float readCubic (const std::vector<float>& b, double pos) const
    {
        pos = std::min (pos, (double) (n - 2));
        const int64_t i = (int64_t) std::floor (pos);
        const float f = (float) (pos - (double) i);
        const float y0 = b[(size_t) ((i - 1) & kMask)], y1 = b[(size_t) (i & kMask)],
                    y2 = b[(size_t) ((i + 1) & kMask)], y3 = b[(size_t) ((i + 2) & kMask)];
        const float c1 = 0.5f * (y2 - y0);
        const float c2 = y0 - 2.5f * y1 + 2.f * y2 - 0.5f * y3;
        const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
        return ((c3 * f + c2) * f + c1) * f + y1;
    }

    void makeGrain (int64_t readT)
    {
        const double Ts = t0 / ratio;                   // synthesis spacing
        int it = 0;
        while (mark + t0 <= ts && it++ < 64) mark += t0; // advance analysis mark (one period per step)
        if (ts - mark > 4.0 * t0 || mark > ts) mark = ts;

        const double W = t0;
        const float norm = (float) (Ts / W);
        const int64_t o0 = (int64_t) std::ceil (ts - W), o1 = (int64_t) std::floor (ts + W);
        const double pi = 3.14159265358979323846;

        for (int64_t o = std::max (o0, readT); o <= o1; ++o)
        {
            const double x = (double) o - ts;
            const float win = 0.5f * (1.f + (float) std::cos (pi * x / W));
            const double src = mark + x * fs;
            for (int c = 0; c < 2; ++c)
                outRing[c][(size_t) (o & kMask)] += win * norm * readCubic (inRing[c], src);
        }
        ts += Ts;
    }

    double sampleRate = 44100.0;
    int D = 1000;
    int64_t n = 0;
    double ts = 0.0, mark = 0.0, t0 = 400.0, t0Target = 400.0, ratio = 1.0, ratioTarget = 1.0, fs = 1.0, fsTarget = 1.0;
    double t0Coef = 0.01, ratioCoef = 0.01;
    std::vector<float> inRing[2], outRing[2];
};
}
