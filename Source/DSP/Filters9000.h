#pragma once
#include <cmath>
#include <algorithm>

namespace super9000
{

/**
 * Simple stereo biquad filter helper.
 */
struct Biquad
{
    double b0 = 1.0, b1 = 0.0, b2 = 0.0, a1 = 0.0, a2 = 0.0;
    double z1[2] { 0.0, 0.0 };
    double z2[2] { 0.0, 0.0 };

    void reset()
    {
        z1[0] = z1[1] = 0.0;
        z2[0] = z2[1] = 0.0;
    }

    inline double process(double x, int ch)
    {
        const double y = b0 * x + z1[ch];
        z1[ch] = b1 * x - a1 * y + z2[ch];
        z2[ch] = b2 * x - a2 * y;
        return y;
    }

    void setBypass()
    {
        b0 = 1.0; b1 = 0.0; b2 = 0.0; a1 = 0.0; a2 = 0.0;
    }
};

/**
 * SSL Super 9000 Filters:
 *  - High-Pass Filter: 18 dB/oct (3rd-order Butterworth = 1st-order + 2nd-order Q=1.0)
 *  - Low-Pass Filter:  12 dB/oct (2nd-order Butterworth Q=0.7071)
 */
class Filters9000
{
public:
    void prepare(double sampleRate)
    {
        sr = (sampleRate > 0.0) ? sampleRate : 44100.0;
        reset();
        updateCoefficients(hpfFreq, lpfFreq);
    }

    void reset()
    {
        hpf1.reset();
        hpf2.reset();
        lpf2.reset();
    }

    void setParameters(float newHpfHz, bool hpfEnabled, float newLpfHz, bool lpfEnabled)
    {
        hpfOn = hpfEnabled;
        lpfOn = lpfEnabled;
        const float clampedHpf = std::clamp(newHpfHz, 20.0f, static_cast<float>(sr * 0.4));
        const float clampedLpf = std::clamp(newLpfHz, 1000.0f, static_cast<float>(sr * 0.45));

        if (std::abs(clampedHpf - hpfFreq) > 0.1f || std::abs(clampedLpf - lpfFreq) > 0.5f)
        {
            hpfFreq = clampedHpf;
            lpfFreq = clampedLpf;
            updateCoefficients(hpfFreq, lpfFreq);
        }
    }

    inline float processSample(float x, int ch)
    {
        const int c = std::clamp(ch, 0, 1);
        double s = static_cast<double>(x);
        if (hpfOn)
        {
            s = hpf1.process(s, c);
            s = hpf2.process(s, c);
        }
        if (lpfOn)
        {
            s = lpf2.process(s, c);
        }
        return static_cast<float>(s);
    }

private:
    void updateCoefficients(float hpfHz, float lpfHz)
    {
        constexpr double pi = 3.14159265358979323846;

        // 1st-order HPF (part of 18 dB/oct Butterworth)
        {
            const double w0 = std::tan(pi * static_cast<double>(hpfHz) / sr);
            const double norm = 1.0 / (1.0 + w0);
            hpf1.b0 = norm;
            hpf1.b1 = -norm;
            hpf1.b2 = 0.0;
            hpf1.a1 = (w0 - 1.0) * norm;
            hpf1.a2 = 0.0;
        }

        // 2nd-order HPF with Q = 1.0 (completes 3rd-order Butterworth 18 dB/oct)
        {
            const double w0 = 2.0 * pi * static_cast<double>(hpfHz) / sr;
            const double cosW = std::cos(w0);
            const double sinW = std::sin(w0);
            const double alpha = sinW / (2.0 * 1.0);
            const double a0 = 1.0 + alpha;
            hpf2.b0 = ((1.0 + cosW) * 0.5) / a0;
            hpf2.b1 = (-(1.0 + cosW)) / a0;
            hpf2.b2 = ((1.0 + cosW) * 0.5) / a0;
            hpf2.a1 = (-2.0 * cosW) / a0;
            hpf2.a2 = (1.0 - alpha) / a0;
        }

        // 2nd-order LPF with Q = 0.7071 (12 dB/oct Butterworth)
        {
            const double w0 = 2.0 * pi * static_cast<double>(lpfHz) / sr;
            const double cosW = std::cos(w0);
            const double sinW = std::sin(w0);
            const double alpha = sinW / (2.0 * 0.7071067811865475);
            const double a0 = 1.0 + alpha;
            lpf2.b0 = ((1.0 - cosW) * 0.5) / a0;
            lpf2.b1 = (1.0 - cosW) / a0;
            lpf2.b2 = ((1.0 - cosW) * 0.5) / a0;
            lpf2.a1 = (-2.0 * cosW) / a0;
            lpf2.a2 = (1.0 - alpha) / a0;
        }
    }

    double sr = 44100.0;
    float hpfFreq = 80.0f;
    float lpfFreq = 18000.0f;
    bool hpfOn = false;
    bool lpfOn = false;

    Biquad hpf1, hpf2, lpf2;
};

} // namespace super9000
