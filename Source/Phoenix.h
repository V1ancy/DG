// Port C++ de JClones_Phoenix.jsfx (v1.1.0)
// JSFX original : Copyright (c) JClones — licence MIT
// https://github.com/JClones/JSFXClones
#pragma once
#include <cmath>
#include <algorithm>

struct PhoenixChannel
{
    // ---- état ----
    double s = 0.0, prevX = 0.0;

    // ---- paramètres du mode ----
    double srScale = 1.0;
    double hpfK = 0, lpfK = 0, a3 = 0, f1 = 0, p20 = 0, p24 = 0;
    int g0 = 0, satType = 0, modelType = 0;
    double autoA1 = 0, autoA2 = 0;
    double processing = 0, autoGain = 1;
    bool useAutoGain = false;

    void setSampleRate (double sr)
    {
        // l'original : 1 / floor(srate / 44100)  (garde-fou si sr < 44100)
        srScale = 1.0 / std::max (1.0, std::floor (sr / 44100.0));
    }

    void reset() { s = 0.0; prevX = 0.0; }

    // brightness : 0 Opal, 1 Gold, 2 Sapphire
    // type : 0 Luminescent, 1 Iridescent, 2 Radiant, 3 Luster, 4 Dark Essence
    void setMode (int brightness, int type)
    {
        static const double hpf[5][3] = {
            { 0.625, 0.4375,     0.1875 },
            { 0.625, 0.375,      0.3125 },
            { 0.75,  0.45629901, 0.375  },
            { 0.75,  0.45629901, 0.375  },
            { 0.75,  0.45629901, 0.375  } };
        static const double lpf[5][3] = {
            { 0.1875, 0.3125, 0.375  },
            { 0.1875, 0.3125, 0.5    },
            { 0.125,  0.375,  0.5    },
            { 0.125,  0.375,  0.5625 },
            { 0.125,  0.375,  0.5625 } };

        //                 a3     f1      p20         p24        g0 sat  ag1     ag2
        static const struct { double a3, f1, p20, p24; int g0, sat; double ag1, ag2; } m[5] = {
            { 0.25,  0.75,   0.3125,     0.0625,    1, 0, -0.416, 0.092 },
            { 0.25,  0.875,  0.3125,     0.0625,    1, 0, -0.393, 0.082 },
            { 0.375, 0.75,   0.1875,     0.0125,    0, 1, -0.441, 0.103 },
            { 1.0,   0.6875, 0.27343899, 0.1171875, 0, 2, -0.712, 0.172 },
            { 0.375, 0.75,   0.5625,     0.0125,    0, 2, -0.636, 0.17  } };

        type = std::clamp (type, 0, 4);
        brightness = std::clamp (brightness, 0, 2);

        hpfK = hpf[type][brightness] * srScale;
        lpfK = lpf[type][brightness] * srScale;
        a3 = m[type].a3;  f1 = m[type].f1;
        p20 = m[type].p20; p24 = m[type].p24;
        g0 = m[type].g0;  satType = m[type].sat;
        autoA1 = m[type].ag1; autoA2 = m[type].ag2;
        modelType = type;
    }

    // processing : 0..1
    void setProcessing (double p)
    {
        processing = p;
        autoGain = 1.0 + p * autoA1 + p * p * autoA2;
    }

    double sat (double x) const
    {
        if (satType == 0)
        {
            // polynôme (Horner), coefficients de x^1 à x^15
            static const double c[16] = {
                0.0, 2.827568855, 0.0003903798913, -4.17220229, -0.0001107320401,
                0.523459874, 0.0002768079893, -0.423546883, -0.001448632,
                3.224580615, 0.002728704, -5.495344862, -0.002846356,
                5.449768693, 0.001310366, -2.414078731 };
            x = std::clamp (x, -1.0, 1.0);
            double y = 0.0;
            for (int i = 15; i >= 0; --i) y = y * x + c[i];
            return y;
        }
        if (satType == 1)
        {
            x = std::clamp (x, -1.0, 1.0);
            const double hp = 1.5707963267948966; // pi/2
            return  0.479960539 * std::sin (hp * x)
                  + 0.325640796 * std::sin (3.0 * hp * x)
                  - 0.132427442 * std::sin (5.0 * hp * x)
                  + 0.022275243 * std::sin (7.0 * hp * x);
        }
        // satType 2
        const double a = 2.052, b = 1.350;
        return x * a / std::exp (std::abs (std::pow (x * b, 5.0)));
    }

    double process (double x)
    {
        const double p = processing * a3;

        const double x1 = hpfK * x + (x - prevX);
        const double x2 = x1 * f1 + x1;
        const double x3 = g0 ? x2 : x;
        const double x4 = (modelType == 3) ? sat (x2 * p) : sat (x2);
        const double x5 = sat (x4 * p * p20 + x3);

        prevX = x;
        s += (x5 - s) * lpfK;

        double y = processing * (s - x * p24);
        if (modelType == 3) y *= 0.5;
        y += x;
        if (useAutoGain) y *= autoGain;
        return y;
    }
};
