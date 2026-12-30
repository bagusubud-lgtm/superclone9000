#pragma once
#include <cmath>
#include <algorithm>

namespace super9000
{

/**
 * Dual-mode Preamp modeled after the SSL Super 9000 input stage:
 *  - SuperAnalogue mode: Ultra-clean, wide-bandwidth, gentle soft clipping only near extreme peaks.
 *  - VHD (Variable Harmonic Drive) mode: Continuously blends 2nd-order (even, valve-like warmth)
 *    and 3rd-order (odd, transistor-style edge) harmonic saturation.
 */
class PreampVHD
{
public:
    void prepare(double sampleRate)
    {
        sr = (sampleRate > 0.0) ? sampleRate : 44100.0;
        // One-pole DC blocker coefficient (~12 Hz)
        dcCoeff = std::exp(-2.0 * 3.14159265358979323846 * 12.0 / sr);
        reset();
    }

    void reset()
    {
        dcX1[0] = dcX1[1] = 0.0;
        dcY1[0] = dcY1[1] = 0.0;
    }

    void setParameters(float inputGainDb, bool pad20dB, bool polarityInvert,
                       bool vhdEnabled, float vhdBlend2ndTo3rd, float hiZMode)
    {
        const float effectiveGainDb = inputGainDb - (pad20dB ? 20.0f : 0.0f);
        inGainLin = std::pow(10.0f, effectiveGainDb / 20.0f);
        polSign = polarityInvert ? -1.0f : 1.0f;
        vhdOn = vhdEnabled;
        vhdBlend = std::clamp(vhdBlend2ndTo3rd, 0.0f, 1.0f); // 0 = 2nd harmonic, 1 = 3rd harmonic
        // Subtle tonal/headroom shift between 1.3k and 11k impedance
        impedGain = hiZMode > 0.5f ? 1.04f : 1.0f;
    }

    inline float processSample(float x, int ch)
    {
        const int c = std::clamp(ch, 0, 1);
        double s = static_cast<double>(x * inGainLin * polSign * impedGain);

        if (vhdOn)
        {
            // Drive factor based on VHD harmonic saturation blend
            const double drive = 1.0 + static_cast<double>(std::abs(inGainLin - 1.0f)) * 0.25;
            const double driven = s * std::clamp(drive, 1.0, 4.0);

            // 2nd-order asymmetric (valve-like) component
            const double x2 = std::clamp(driven, -2.5, 2.5);
            const double evenSat = std::tanh(x2 + 0.18 * x2 * x2) - std::tanh(0.0);

            // 3rd-order symmetric (transistor-like) component
            const double oddSat = std::tanh(x2 * 1.15);

            // Blend between 2nd and 3rd harmonics
            const double b = static_cast<double>(vhdBlend);
            s = (1.0 - b) * evenSat + b * oddSat;

            // Undo excess drive scaling slightly so loudness remains manageable
            s *= (1.0 / std::clamp(drive * 0.65, 1.0, 2.4));

            // DC block after asymmetric 2nd-order saturation
            double y = s - dcX1[c] + dcCoeff * dcY1[c];
            dcX1[c] = s;
            dcY1[c] = y;
            s = y;
        }
        else
        {
            // SuperAnalogue ultra-clean stage with transparent safety soft ceiling above +12 dBFS
            constexpr double knee = 3.98;
            if (std::abs(s) > knee)
                s = (s > 0.0 ? 1.0 : -1.0) * (knee + std::tanh(std::abs(s) - knee));
        }

        return static_cast<float>(s);
    }

private:
    double sr = 44100.0;
    double dcCoeff = 0.998;
    double dcX1[2] { 0.0, 0.0 };
    double dcY1[2] { 0.0, 0.0 };

    float inGainLin = 1.0f;
    float polSign = 1.0f;
    bool vhdOn = false;
    float vhdBlend = 0.0f;
    float impedGain = 1.0f;
};

} // namespace super9000
