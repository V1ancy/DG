// Phoenix II : port C++ fidèle de JClones_Phoenix.jsfx (v1.1.3), plus l'ACM.
// (Le premier Phoenix, Source/Phoenix.h, dose le traitement plus fort que l'original ; il est conservé tel quel.)
// JSFX original : Copyright (c) JClones — licence MIT
// https://github.com/JClones/JSFXClones
#pragma once
#include <cmath>
#include <algorithm>

struct Phoenix2Channel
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
            x = std::clamp (x, -1.0, 1.0);
            const double u = x * x;
            return x * (2.82737254 + u * (-11.48811209 + u * (19.63551823 + u * (-17.94890349 + u * (8.81099628 - 1.88055085 * u)))))
                     / (1.0 + u * (-2.59099730 + u * (2.99525518 + u * (-1.75878112 + u * (0.49020670 - 0.04465847 * u)))));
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

        double y = p * (s - x * p24);
        if (modelType == 3) y *= 0.5;
        y += x;
        if (useAutoGain) y *= autoGain;
        return y;
    }
};

// ACM : deux canaux légèrement différents, comme sur une machine analogique (ajout Dietcoke audio).
// Gauche et droite reçoivent des écarts opposés sur la saturation et ses filtres : leur moyenne reste
// sur le modèle d'origine. Un passe-haut (150 Hz en discret) sur la différence garde le sub centré.
// Off, la sortie est exactement celle du modèle d'origine ; sans Process, l'ACM ne fait rien.
// Dose de chaque mode de l'ACM : off, discret, vivant, ample
inline double acmDepth (int mode) { static const double d[4] = { 0.0, 1.0, 2.0, 3.5 }; return d[std::clamp (mode, 0, 3)]; }

struct Phoenix2Stereo
{
    Phoenix2Channel main[2], dev[2];

    void prepare (double sr)
    {
        rate = sr; cut = 150.0;
        for (int c = 0; c < 2; ++c)
        {
            main[c].setSampleRate (sr); main[c].reset();
            dev[c].setSampleRate (sr);  dev[c].reset();
            hp[c].prepare (150.0, sr);
        }
    }

    // process : 0..1 ; acm : voir acmDepth
    void set (int brightness, int type, double process, bool autoGain, double acm)
    {
        // plus les écarts sont grands, plus le passe-haut monte (150, 212, 281 Hz) : le sub reste centré dans tous les modes
        const double f = 150.0 * std::sqrt (std::max (1.0, acm));
        if (f != cut) { cut = f; for (auto& h : hp) h.tune (f, rate); }
        for (int c = 0; c < 2; ++c)
        {
            for (auto* p : { &main[c], &dev[c] })
            {
                p->setMode (brightness, type);
                p->setProcessing (process);
                p->useAutoGain = autoGain;
            }
            auto& d = dev[c];
            const double t = c == 0 ? acm : -acm;
            d.processing *= 1.0 + 0.03 * t;
            d.f1         *= 1.0 + 0.03 * t;
            d.hpfK       *= 1.0 + 0.10 * t;
            d.lpfK       *= 1.0 - 0.10 * t;
            d.p20        *= 1.0 - 0.08 * t;
        }
    }

    double process (int c, double x)
    {
        const double y = main[c].process (x);
        return y + hp[c].process (dev[c].process (x) - y);
    }

private:
    // passe-haut Butterworth du 2e ordre (TPT)
    struct HighPass
    {
        double k = 1.4142135623730951, a1 = 1, a2 = 0, a3 = 0, ic1 = 0, ic2 = 0;
        void prepare (double freq, double sr) { tune (freq, sr); ic1 = ic2 = 0.0; }
        void tune (double freq, double sr)
        {
            const double g = std::tan (3.14159265358979323846 * freq / sr);
            a1 = 1.0 / (1.0 + g * (g + k)); a2 = g * a1; a3 = g * a2;
        }
        double process (double x)
        {
            const double v3 = x - ic2;
            const double v1 = a1 * ic1 + a2 * v3;
            const double v2 = ic2 + a2 * ic1 + a3 * v3;
            ic1 = 2.0 * v1 - ic1; ic2 = 2.0 * v2 - ic2;
            return x - k * v1 - v2;
        }
    };
    HighPass hp[2];
    double rate = 44100.0, cut = 150.0;
};

// Canaux : stéréo (l'original), Mid et Side traités chacun par sa propre machine, ou l'un des deux seulement.
// Mid = (G + D) / 2 : un son centré entre au même niveau qu'en stéréo et sort identique. Chaque machine garde ses deux canaux,
// l'un pour la sortie gauche, l'autre pour la droite : l'ACM reste un écart entre gauche et droite, pas entre Mid et Side.
struct Phoenix2MidSide
{
    enum Mode { stereo, both, midOnly, sideOnly };
    Phoenix2Stereo main, side;        // main : gauche et droite, ou Mid

    void prepare (double sr) { main.prepare (sr); side.prepare (sr); }
    void set (int brightness, int type, double process, bool autoGain, double acm)
    {
        main.set (brightness, type, process, autoGain, acm);
        side.set (brightness, type, process, autoGain, acm);
    }
    void process (int mode, double& l, double& r)
    {
        if (mode == stereo) { l = main.process (0, l); r = main.process (1, r); return; }
        const double m = 0.5 * (l + r), s = 0.5 * (l - r);
        double ml = m, mr = m, sl = s, sr = s;
        if (mode != sideOnly) { ml = main.process (0, m); mr = main.process (1, m); }
        if (mode != midOnly)  { sl = side.process (0, s); sr = side.process (1, s); }
        l = ml + sl;
        r = mr - sr;
    }
};
