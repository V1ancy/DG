#pragma once
#include <cmath>
#include <algorithm>

namespace dsp_util
{
    constexpr double kPi = 3.14159265358979323846;
    inline double clampFreq (double f, double fs) { return std::clamp (f, 5.0, fs * 0.45); }
}

struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;

    void reset() { z1 = z2 = 0; }

    void setLowpass (double fs, double f, double q)
    {
        const double w0 = 2.0 * dsp_util::kPi * dsp_util::clampFreq (f, fs) / fs;
        const double cw = std::cos (w0), alpha = std::sin (w0) / (2.0 * q), a0 = 1.0 + alpha;
        b0 = (1.0 - cw) * 0.5 / a0; b1 = (1.0 - cw) / a0; b2 = b0;
        a1 = -2.0 * cw / a0;        a2 = (1.0 - alpha) / a0;
    }

    void setHighpass (double fs, double f, double q)
    {
        const double w0 = 2.0 * dsp_util::kPi * dsp_util::clampFreq (f, fs) / fs;
        const double cw = std::cos (w0), alpha = std::sin (w0) / (2.0 * q), a0 = 1.0 + alpha;
        b0 = (1.0 + cw) * 0.5 / a0; b1 = -(1.0 + cw) / a0; b2 = b0;
        a1 = -2.0 * cw / a0;         a2 = (1.0 - alpha) / a0;
    }

    double process (double x)
    {
        const double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
};

// Butterworth 4e ordre (2 biquads en cascade)
struct Butter4
{
    Biquad a, b;
    void reset() { a.reset(); b.reset(); }
    void setLowpass  (double fs, double f) { a.setLowpass  (fs, f, 0.5411961); b.setLowpass  (fs, f, 1.3065630); }
    void setHighpass (double fs, double f) { a.setHighpass (fs, f, 0.5411961); b.setHighpass (fs, f, 1.3065630); }
    double process (double x) { return b.process (a.process (x)); }
};

// All-pass du 1er ordre (déphasage progressif)
struct AllPass1
{
    double a = 0, x1 = 0, y1 = 0;
    void reset() { x1 = y1 = 0; }
    void set (double fs, double f)
    {
        const double t = std::tan (dsp_util::kPi * dsp_util::clampFreq (f, fs) / fs);
        a = (t - 1.0) / (t + 1.0);
    }
    double process (double x)
    {
        const double y = a * x + x1 - a * y1;
        x1 = x; y1 = y;
        return y;
    }
};
