#pragma once
#include <vector>
#include <algorithm>
#include <cmath>

namespace luxx
{
// YIN pitch detector (de Cheveigne & Kawahara) running on a decimated signal.
class PitchDetector
{
public:
    struct Result { bool voiced = false; float f0 = 0.f; float confidence = 0.f; };

    void prepare (double sampleRate)
    {
        decim   = std::max (1, (int) std::lround (sampleRate / 16000.0));
        sd      = sampleRate / decim;
        tauMin  = std::max (2, (int) (sd / 1000.0));   // 1 kHz upper limit
        tauMax  = (int) (sd / 70.0);                   // 70 Hz lower limit
        winLen  = (int) (sd * 0.026);
        bufLen  = winLen + tauMax + 2;
        hop     = std::max (8, (int) (sd * 0.004));    // ~4 ms analysis rate
        ring.assign ((size_t) bufLen, 0.f);
        lin.assign ((size_t) bufLen, 0.f);
        diff.assign ((size_t) tauMax + 2, 0.0);
        cmnd.assign ((size_t) tauMax + 2, 0.0);
        wr = 0; accum = 0.f; accCount = 0; sinceHop = 0; histCount = 0; hasNew = false;
    }

    int getHopSamplesHost() const { return hop * decim; }

    void push (float x)
    {
        accum += x;
        if (++accCount < decim) return;
        ring[(size_t) wr] = accum / (float) decim;
        wr = (wr + 1) % bufLen;
        accum = 0.f; accCount = 0;
        if (++sinceHop >= hop) { sinceHop = 0; analyse(); }
    }

    bool consumeResult (Result& r)
    {
        if (! hasNew) return false;
        hasNew = false; r = last; return true;
    }

private:
    void analyse()
    {
        for (int i = 0; i < bufLen; ++i) lin[(size_t) i] = ring[(size_t) ((wr + i) % bufLen)];

        double energy = 0.0;
        for (float v : lin) energy += (double) v * v;
        const double rms = std::sqrt (energy / bufLen);

        Result r;
        if (rms < 0.003) { histCount = 0; last = r; hasNew = true; return; }

        for (int tau = 1; tau <= tauMax; ++tau)
        {
            double s = 0.0;
            const float* a = lin.data();
            const float* b = lin.data() + tau;
            for (int j = 0; j < winLen; ++j) { const double d = (double) a[j] - b[j]; s += d * d; }
            diff[(size_t) tau] = s;
        }

        cmnd[0] = 1.0;
        double run = 0.0;
        for (int tau = 1; tau <= tauMax; ++tau)
        {
            run += diff[(size_t) tau];
            cmnd[(size_t) tau] = run > 1e-12 ? diff[(size_t) tau] * tau / run : 1.0;
        }

        const double thr = 0.15;
        int est = -1;
        for (int t = tauMin; t <= tauMax; ++t)
        {
            if (cmnd[(size_t) t] < thr)
            {
                while (t + 1 <= tauMax && cmnd[(size_t) t + 1] < cmnd[(size_t) t]) ++t;
                est = t; break;
            }
        }
        if (est < 0)
        {
            int best = tauMin;
            for (int t = tauMin; t <= tauMax; ++t) if (cmnd[(size_t) t] < cmnd[(size_t) best]) best = t;
            if (cmnd[(size_t) best] < 0.30) est = best;
        }
        if (est < 0) { histCount = 0; last = r; hasNew = true; return; }

        double tauF = est;
        if (est > 1 && est < tauMax)
        {
            const double s0 = cmnd[(size_t) est - 1], s1 = cmnd[(size_t) est], s2 = cmnd[(size_t) est + 1];
            const double den = 2.0 * (s0 + s2 - 2.0 * s1);
            if (std::abs (den) > 1e-12) tauF += std::max (-1.0, std::min (1.0, (s0 - s2) / den));
        }

        float f = (float) (sd / tauF);
        // median of last 3 voiced estimates to reject single-frame glitches
        if (histCount < 3) hist[histCount++] = f;
        else { hist[0] = hist[1]; hist[1] = hist[2]; hist[2] = f; }
        if (histCount == 3)
        {
            float a = hist[0], b = hist[1], c = hist[2];
            f = std::max (std::min (a, b), std::min (std::max (a, b), c));
        }

        r.voiced = true; r.f0 = f; r.confidence = (float) (1.0 - cmnd[(size_t) est]);
        last = r; hasNew = true;
    }

    int decim = 3, tauMin = 16, tauMax = 200, winLen = 400, bufLen = 700, hop = 64;
    double sd = 16000.0;
    std::vector<float> ring, lin;
    std::vector<double> diff, cmnd;
    int wr = 0, accCount = 0, sinceHop = 0, histCount = 0;
    float accum = 0.f, hist[3] = { 0, 0, 0 };
    bool hasNew = false;
    Result last;
};
}
