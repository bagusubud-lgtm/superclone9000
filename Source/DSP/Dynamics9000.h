#pragma once
#include <cmath>
#include <algorithm>

namespace super9000
{

/**
 * SSL Super 9000 Dynamics Section (modeled after 9000 / Duality THAT 2181A VCA):
 *  - Compressor/Limiter: Threshold, Ratio (1:1 to inf), Fast Attack, Release,
 *    Peak vs RMS detection, Soft/Hard knee, Makeup gain.
 *  - Expander/Gate: Threshold with hysteresis, Range, Hold, Fast Attack, Release,
 *    Gate vs 2:1 downward Expander mode.
 */
class Dynamics9000
{
public:
    struct Params
    {
        bool compEnabled = true;
        float compThreshDb = -12.0f;  // -20..+20 dB
        float compRatio = 4.0f;       // 1..20 (20 acts as limiter)
        bool compFastAttack = false;  // false = 30 ms auto-style, true = 3 ms
        float compReleaseSec = 0.4f;  // 0.1..4.0 s
        bool compPeakMode = false;    // false = RMS, true = Peak
        bool compHardKnee = false;    // false = over-easy soft knee, true = hard knee
        float compMakeupDb = 0.0f;    // 0..24 dB

        bool gateEnabled = false;
        float gateThreshDb = -30.0f;  // -50..+10 dB
        float gateRangeDb = 24.0f;    // 0..40 dB
        float gateHoldSec = 0.1f;     // 0.01..4.0 s
        bool gateFastAttack = true;   // true = 0.1 ms, false = 1.5 ms
        float gateReleaseSec = 0.35f; // 0.1..4.0 s
        bool gateExpMode = false;     // false = Gate, true = Expander (2:1)
    };

    void prepare(double sampleRate)
    {
        sr = (sampleRate > 0.0) ? sampleRate : 44100.0;
        reset();
    }

    void reset()
    {
        compEnvDb = -90.0;
        compGrDb = 0.0;
        gateEnvDb = -90.0;
        gateGrDb = 0.0;
        gateHoldCounter = 0;
        gateOpen = false;
    }

    void setParameters(const Params& p)
    {
        params = p;
        compMakeupLin = std::pow(10.0f, p.compMakeupDb / 20.0f);

        const double compAtkSec = p.compFastAttack ? 0.003 : 0.030;
        compAtkCoeff = std::exp(-1.0 / (compAtkSec * sr));
        compRelCoeff = std::exp(-1.0 / (std::max(0.05f, p.compReleaseSec) * sr));

        const double gateAtkSec = p.gateFastAttack ? 0.0002 : 0.002;
        gateAtkCoeff = std::exp(-1.0 / (gateAtkSec * sr));
        gateRelCoeff = std::exp(-1.0 / (std::max(0.05f, p.gateReleaseSec) * sr));
        gateHoldSamples = static_cast<int>(std::clamp(p.gateHoldSec, 0.0f, 4.0f) * sr);
    }

    // Call once per stereo frame using the (optionally filtered/EQ'd) sidechain sample pair
    void processStereoFrame(float& left, float& right, float scLeft, float scRight)
    {
        const double absL = std::abs(static_cast<double>(scLeft));
        const double absR = std::abs(static_cast<double>(scRight));
        const double peakLin = std::max(absL, absR);
        const double rmsLin = std::sqrt(0.5 * (absL * absL + absR * absR));

        const double detLin = params.compPeakMode ? peakLin : rmsLin;
        const double detDb = (detLin > 1.0e-7) ? 20.0 * std::log10(detLin) : -140.0;

        // --- Compressor ---
        double targetCompGr = 0.0;
        if (params.compEnabled && params.compRatio > 1.01f)
        {
            // Detector smoothing
            if (detDb > compEnvDb)
                compEnvDb = compAtkCoeff * compEnvDb + (1.0 - compAtkCoeff) * detDb;
            else
                compEnvDb = compRelCoeff * compEnvDb + (1.0 - compRelCoeff) * detDb;

            const double T = static_cast<double>(params.compThreshDb);
            const double R = static_cast<double>(params.compRatio >= 19.5f ? 100.0f : params.compRatio);
            const double W = params.compHardKnee ? 0.0 : 6.0;
            const double over = compEnvDb - T;

            if (W <= 0.0)
            {
                if (over > 0.0)
                    targetCompGr = over * (1.0 - 1.0 / R);
            }
            else
            {
                if (2.0 * over < -W)
                    targetCompGr = 0.0;
                else if (2.0 * std::abs(over) <= W)
                    targetCompGr = ((1.0 / R - 1.0) * std::pow(over + W * 0.5, 2.0)) / (-2.0 * W);
                else
                    targetCompGr = over * (1.0 - 1.0 / R);
            }
        }
        else
        {
            compEnvDb = -90.0;
        }
        compGrDb = targetCompGr;

        // --- Gate / Expander with built-in 3 dB hysteresis ---
        double targetGateGr = 0.0;
        if (params.gateEnabled && params.gateRangeDb > 0.1f)
        {
            const double gateDetDb = (peakLin > 1.0e-7) ? 20.0 * std::log10(peakLin) : -140.0;
            const double openT = static_cast<double>(params.gateThreshDb);
            const double closeT = openT - 3.0; // hysteresis

            if (gateDetDb >= openT)
            {
                gateOpen = true;
                gateHoldCounter = gateHoldSamples;
            }
            else if (gateOpen)
            {
                if (gateDetDb < closeT)
                {
                    if (gateHoldCounter > 0)
                        --gateHoldCounter;
                    else
                        gateOpen = false;
                }
                else
                {
                    gateHoldCounter = gateHoldSamples;
                }
            }

            if (params.gateExpMode)
            {
                // 2:1 downward expander capped by range
                const double under = openT - gateDetDb;
                if (under > 0.0)
                    targetGateGr = std::min(static_cast<double>(params.gateRangeDb), under * 1.0);
            }
            else
            {
                targetGateGr = gateOpen ? 0.0 : static_cast<double>(params.gateRangeDb);
            }

            const double coeff = (targetGateGr < gateGrDb) ? gateAtkCoeff : gateRelCoeff;
            gateGrDb = coeff * gateGrDb + (1.0 - coeff) * targetGateGr;
        }
        else
        {
            gateGrDb = 0.0;
            gateOpen = true;
        }

        const double totalGrDb = -(compGrDb + gateGrDb);
        const float gainLin = static_cast<float>(std::pow(10.0, totalGrDb / 20.0))
                            * (params.compEnabled ? compMakeupLin : 1.0f);

        left *= gainLin;
        right *= gainLin;
    }

    float getCompGrDb() const { return static_cast<float>(compGrDb); }
    float getGateGrDb() const { return static_cast<float>(gateGrDb); }

private:
    double sr = 44100.0;
    Params params;

    double compEnvDb = -90.0;
    double compGrDb = 0.0;
    double compAtkCoeff = 0.99;
    double compRelCoeff = 0.999;
    float compMakeupLin = 1.0f;

    double gateEnvDb = -90.0;
    double gateGrDb = 0.0;
    double gateAtkCoeff = 0.99;
    double gateRelCoeff = 0.999;
    int gateHoldSamples = 0;
    int gateHoldCounter = 0;
    bool gateOpen = true;
};

} // namespace super9000
