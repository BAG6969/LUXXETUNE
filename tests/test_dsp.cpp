// Standalone sanity test for the DSP cores (no JUCE needed): g++ -O2 -std=c++17 -I../Source test_dsp.cpp
#include "PitchDetector.h"
#include "PsolaEngine.h"
#include <cstdio>
#include <random>
using namespace luxx;

static float voice (double& ph, double f, double sr)   // harmonic-rich "voice-like" tone with formant-ish tilt
{
    ph += f / sr; ph -= std::floor (ph);
    double s = 0;
    for (int h = 1; h <= 20; ++h) s += std::sin (2 * M_PI * ph * h) / (h * 0.9) * ((h * f > 400 && h * f < 900) ? 2.0 : 1.0);
    return (float) (0.15 * s);
}

static double detectAvg (const std::vector<float>& sig, double sr, size_t from)
{
    PitchDetector d; d.prepare (sr); PitchDetector::Result r; double sum = 0; int cnt = 0;
    for (size_t i = 0; i < sig.size(); ++i) { d.push (sig[i]); if (d.consumeResult (r) && i > from && r.voiced) { sum += r.f0; ++cnt; } }
    return cnt ? sum / cnt : -1;
}

int main()
{
    for (double sr : { 44100.0, 48000.0 })
    {
        printf ("--- sr %.0f\n", sr);
        for (double f : { 110.0, 165.0, 220.0, 330.0, 440.0, 700.0 })
        {
            std::vector<float> in; double ph = 0;
            for (int i = 0; i < (int) sr; ++i) in.push_back (voice (ph, f, sr));
            double est = detectAvg (in, sr, (size_t) (sr * 0.3));
            printf ("detect %.1f Hz -> %.2f Hz (%.1f cents)\n", f, est, 1200 * std::log2 (est / f));

            for (double semis : { 0.0, 0.7, -1.0, 2.0 })
            {
                PsolaEngine e; int D = (int) (0.022 * sr); e.prepare (sr, D);
                e.setTargets (sr / f, std::pow (2.0, semis / 12), 1.0);
                std::vector<float> out; ph = 0; double eIn = 0, eOut = 0;
                for (int i = 0; i < (int) sr; ++i)
                {
                    float x[2] = { in[(size_t) i], in[(size_t) i] }, w[2], dr[2];
                    e.tick (x, w, dr); out.push_back (w[0]);
                    if (i > sr * 0.4) { eIn += x[0] * x[0]; eOut += w[0] * w[0]; }
                }
                double est2 = detectAvg (out, sr, (size_t) (sr * 0.4));
                double want = f * std::pow (2.0, semis / 12);
                printf ("   shift %+.1f st: out %.2f Hz want %.2f (err %.1f cents) level %.2f dB\n", semis, est2, want,
                        1200 * std::log2 (est2 / want), 10 * std::log10 (eOut / eIn));
            }
        }
    }
}
