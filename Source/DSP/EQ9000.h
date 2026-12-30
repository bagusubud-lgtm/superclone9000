#pragma once
#include "Filters9000.h"
#include <cmath>
#include <algorithm>

namespace super9000
{

/**
 * SSL Super 9000 4-Band Equalizer:
 *  - Mode 0: 292 G-Series ("Pink Knob") — proportional-Q mid bands (Q narrows with gain),
 *            plus LMF ÷3 and HMF ×3 frequency range switches.
 *  - Mode 1: 242 E-Series ("Black Knob") — constant-Q mid bands for surgical boost/cut.
 */
class EQ9000
{
public:
    struct Params
    {
        bool enabled = true;
        bool isBlack242 = false; // false = 292 Pink, true = 242 Black

        float lfGain = 0.0f;     // -15..+15 dB
        float lfFreq = 100.0f;   // 30..450 Hz
        bool lfBell = false;

        float lmfGain = 0.0f;    // -15..+15 dB
        float lmfFreq = 600.0f;  // 200..2500 Hz (÷3 in 292 mode)
        float lmfQ = 1.2f;       // 0.5..5.0
        bool lmfDiv3 = false;

        float hmfGain = 0.0f;    // -15..+15 dB
        float hmfFreq = 3000.0f; // 600..7000 Hz (×3 in 292 mode)
        float hmfQ = 1.2f;       // 0.5..5.0
        bool hmfMul3 = false;

        float hfGain = 0.0f;     // -15..+15 dB
        float hfFreq = 8000.0f;  // 1500..16000 Hz
        bool hfBell = false;
    };

    void prepare(double sampleRate)
    {
        sr = (sampleRate > 0.0) ? sampleRate : 44100.0;
        reset();
        updateAll();
    }

    void reset()
    {
        lf.reset();
        lmf.reset();
        hmf.reset();
        hf.reset();
    }

    void setParameters(const Params& p)
    {
        params = p;
        updateAll();
    }

    inline float processSample(float x, int ch)
    {
        if (!params.enabled)
            return x;

        const int c = std::clamp(ch, 0, 1);
        double s = static_cast<double>(x);
        s = lf.process(s, c);
        s = lmf.process(s, c);
        s = hmf.process(s, c);
        s = hf.process(s, c);
        return static_cast<float>(s);
    }

private:
    static constexpr double kPi = 3.14159265358979323846;

    // Proportional-Q curve for 292 G-Series ("Pink Knob"): gentle when subtle, tighter at heavy boost/cut
    static double compute292Q(double userQ, double gainDb)
    {
        const double mag = std::abs(gainDb);
        const double propFactor = 0.55 + 0.14 * mag;
        return std::clamp(userQ * propFactor, 0.35, 8.0);
    }

    void makePeak(Biquad& bq, double freqHz, double q, double gainDb)
    {
        if (std::abs(gainDb) < 0.02)
        {
            bq.setBypass();
            return;
        }
        const double f = std::clamp(freqHz, 20.0, sr * 0.45);
        const double A = std::pow(10.0, gainDb / 40.0);
        const double w0 = 2.0 * kPi * f / sr;
        const double cosW = std::cos(w0);
        const double sinW = std::sin(w0);
        const double alpha = sinW / (2.0 * std::max(0.2, q));

        const double a0 = 1.0 + alpha / A;
        bq.b0 = (1.0 + alpha * A) / a0;
        bq.b1 = (-2.0 * cosW) / a0;
        bq.b2 = (1.0 - alpha * A) / a0;
        bq.a1 = (-2.0 * cosW) / a0;
        bq.a2 = (1.0 - alpha / A) / a0;
    }

    void makeLowShelf(Biquad& bq, double freqHz, double gainDb, double slopeS)
    {
        if (std::abs(gainDb) < 0.02)
        {
            bq.setBypass();
            return;
        }
        const double f = std::clamp(freqHz, 20.0, sr * 0.45);
        const double A = std::pow(10.0, gainDb / 40.0);
        const double w0 = 2.0 * kPi * f / sr;
        const double cosW = std::cos(w0);
        const double sinW = std::sin(w0);
        const double sqrtA = std::sqrt(A);
        const double alpha = (sinW * 0.5) * std::sqrt(std::max(0.01, (A + 1.0 / A) * (1.0 / slopeS - 1.0) + 2.0));

        const double a0 = (A + 1.0) + (A - 1.0) * cosW + 2.0 * sqrtA * alpha;
        bq.b0 = (A * ((A + 1.0) - (A - 1.0) * cosW + 2.0 * sqrtA * alpha)) / a0;
        bq.b1 = (2.0 * A * ((A - 1.0) - (A + 1.0) * cosW)) / a0;
        bq.b2 = (A * ((A + 1.0) - (A - 1.0) * cosW - 2.0 * sqrtA * alpha)) / a0;
        bq.a1 = (-2.0 * ((A - 1.0) + (A + 1.0) * cosW)) / a0;
        bq.a2 = ((A + 1.0) + (A - 1.0) * cosW - 2.0 * sqrtA * alpha) / a0;
    }

    void makeHighShelf(Biquad& bq, double freqHz, double gainDb, double slopeS)
    {
        if (std::abs(gainDb) < 0.02)
        {
            bq.setBypass();
            return;
        }
        const double f = std::clamp(freqHz, 200.0, sr * 0.45);
        const double A = std::pow(10.0, gainDb / 40.0);
        const double w0 = 2.0 * kPi * f / sr;
        const double cosW = std::cos(w0);
        const double sinW = std::sin(w0);
        const double sqrtA = std::sqrt(A);
        const double alpha = (sinW * 0.5) * std::sqrt(std::max(0.01, (A + 1.0 / A) * (1.0 / slopeS - 1.0) + 2.0));

        const double a0 = (A + 1.0) - (A - 1.0) * cosW + 2.0 * sqrtA * alpha;
        bq.b0 = (A * ((A + 1.0) + (A - 1.0) * cosW + 2.0 * sqrtA * alpha)) / a0;
        bq.b1 = (-2.0 * A * ((A - 1.0) + (A + 1.0) * cosW)) / a0;
        bq.b2 = (A * ((A + 1.0) + (A - 1.0) * cosW - 2.0 * sqrtA * alpha)) / a0;
        bq.a1 = (2.0 * ((A - 1.0) - (A + 1.0) * cosW)) / a0;
        bq.a2 = ((A + 1.0) - (A - 1.0) * cosW - 2.0 * sqrtA * alpha) / a0;
    }

    void updateAll()
    {
        // Slight shelf slope overshoot/undershoot difference between 292 Pink & 242 Black
        const double shelfSlope = params.isBlack242 ? 0.88 : 1.08;

        if (params.lfBell)
            makePeak(lf, params.lfFreq, params.isBlack242 ? 1.2 : 0.85, params.lfGain);
        else
            makeLowShelf(lf, params.lfFreq, params.lfGain, shelfSlope);

        double lmfFreqActual = params.lmfFreq;
        if (!params.isBlack242 && params.lmfDiv3)
            lmfFreqActual /= 3.0;
        const double lmfQActual = params.isBlack242
            ? static_cast<double>(params.lmfQ)
            : compute292Q(params.lmfQ, params.lmfGain);
        makePeak(lmf, lmfFreqActual, lmfQActual, params.lmfGain);

        double hmfFreqActual = params.hmfFreq;
        if (!params.isBlack242 && params.hmfMul3)
            hmfFreqActual *= 3.0;
        const double hmfQActual = params.isBlack242
            ? static_cast<double>(params.hmfQ)
            : compute292Q(params.hmfQ, params.hmfGain);
        makePeak(hmf, hmfFreqActual, hmfQActual, params.hmfGain);

        if (params.hfBell)
            makePeak(hf, params.hfFreq, params.isBlack242 ? 1.25 : 0.85, params.hfGain);
        else
            makeHighShelf(hf, params.hfFreq, params.hfGain, shelfSlope);
    }

    double sr = 44100.0;
    Params params;
    Biquad lf, lmf, hmf, hf;
};

} // namespace super9000
