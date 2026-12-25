// Exciter d'aigus.
//
// Modes « Doux » et « Présence » (v3) : bande haute isolée -> bandes étroites (1/6 d'octave) en
// signal analytique (complexe) -> élévation au carré bande par bande. Le carré d'un signal
// analytique ne contient que le double de chaque fréquence, jamais les différences, et des bandes
// étroites empêchent deux sons différents de se mélanger : ce qui est ajouté est fait de vraies
// harmoniques, même sur un accord ou un mix entier. (La v2 élevait toute la bande au carré d'un
// coup : sur un mix, 90 % de l'ajout était des mélanges de fréquences, entendus comme du bruit.)
// Chaque harmonique suit le niveau de sa bande ; sous -80 dBFS environ, le souffle n'est pas excité.
// « Présence » ajoute un peu d'harmonique 3 (le cube).
//
// Mode « Classique » (v1) : saturation dynamique dissymétrique + déphaseurs,
// conservé pour comparaison.
#pragma once
#include "Filters.h"

struct AuraDsp
{
    enum Mode { Doux = 0, Presence = 1, Classique = 2 };

    struct Params
    {
        double tune = 4500.0, mix = 0.15;
        int mode = Doux;
        double color = 0.35;      // dissymétrie, mode Classique uniquement
    };

    static constexpr int maxBands = 24;
    static constexpr double topHz = 11500.0;   // au-delà, l'harmonique 2 sort de l'audible

    struct Band { double r1 = 0, i1 = 0, r2 = 0, i2 = 0, e = 0; };   // deux résonateurs complexes, puissance suivie
    struct Coef { double re = 0, im = 0, g = 0, h3 = 0; };

    struct Channel
    {
        Butter4 hpIn, hpOut;
        Band bands[maxBands];
        AllPass1 ap1, ap2;        // Classique
        double env = 0.0;         // Classique : enveloppe crête rapide
        void reset() { hpIn.reset(); hpOut.reset(); ap1.reset(); ap2.reset(); env = 0.0; for (auto& b : bands) b = Band(); }
    };

    double fs = 88200.0, atk = 0.0, rel = 0.0, msCoef = 0.0;
    Params p;
    Channel ch[2];

    void prepare (double rate)
    {
        fs     = rate;
        atk    = std::exp (-1.0 / (0.0005 * fs));
        rel    = std::exp (-1.0 / (0.040  * fs));
        msCoef = 1.0 - std::exp (-1.0 / (0.008 * fs));   // ~8 ms : suit la dynamique sans moduler le son
        designed = -1.0;
        for (auto& c : ch) c.reset();
        update (p);
    }

    void update (const Params& np)
    {
        p = np;
        for (auto& c : ch)
        {
            c.hpIn.setHighpass  (fs, p.tune);
            c.hpOut.setHighpass (fs, p.tune);
            c.ap1.set (fs, p.tune * 0.7);
            c.ap2.set (fs, p.tune * 1.6);
        }
        if (p.tune != designed) designBands();
    }

    // Ce qui est ajouté au signal (sans le mix)
    double generate (Channel& c, double hf)
    {
        if (p.mode == Classique)
        {
            const double a = std::abs (hf);
            c.env = (a > c.env) ? atk * c.env + (1.0 - atk) * a
                                : rel * c.env + (1.0 - rel) * a;
            const double gain = 1.0 + 6.0 / (1.0 + 8.0 * c.env);   // ancien réglage Harmonics à 50 %
            const double bias = p.color * 0.6;
            double y = std::tanh (hf * gain + bias) - std::tanh (bias);
            y = c.hpOut.process (y);
            return 0.7 * c.ap2.process (c.ap1.process (y));
        }

        double y = 0.0;
        const bool presence = p.mode == Presence;
        for (int b = 0; b < numBands; ++b)
        {
            const Coef& k = coef[b];
            Band& s = c.bands[b];
            const double r1 = k.g * hf + k.re * s.r1 - k.im * s.i1, i1 = k.re * s.i1 + k.im * s.r1;
            const double r2 = r1 + k.re * s.r2 - k.im * s.i2,       i2 = i1 + k.re * s.i2 + k.im * s.r2;
            s.r1 = r1; s.i1 = i1; s.r2 = r2; s.i2 = i2;
            const double a = r2 * r2 + i2 * i2;
            s.e += (a - s.e) * msCoef;
            // niveau : puissance lente ; la valeur instantanée évite un pic sur une attaque après un silence
            const double pw = std::max (s.e, 0.25 * a) + 1.0e-16, amp = std::sqrt (pw), open = pw / (pw + 1.0e-8);
            const double re2 = r2 * r2 - i2 * i2;
            double v = re2 / amp;                                        // harmonique 2
            if (presence) v += k.h3 * (re2 * r2 - 2.0 * r2 * i2 * i2) / pw;   // harmonique 3
            y += open * v;
        }
        // Le niveau est fixé ici une fois pour toutes : seul Mix dose l'effet
        // (à Mix 100 %, l'harmonique 2 sort ~3 dB sous la bande traitée).
        return level * y;
    }

    // Ce qui est ajouté au canal i (le signal sec reste intact)
    double added (int i, double x)
    {
        auto& c = ch[i];
        const double hf = c.hpIn.process (x);
        return p.mix * generate (c, hf);
    }

private:
    static constexpr double level = 0.85;
    Coef coef[maxBands];
    int numBands = 0;
    double designed = -1.0;

    void designBands()
    {
        designed = p.tune;
        const double step = std::pow (2.0, 1.0 / 6.0), width = std::pow (2.0, 1.0 / 12.0) - std::pow (2.0, -1.0 / 12.0);
        numBands = 0;
        for (double f = p.tune * 0.85; f < topHz && numBands < maxBands; f *= step)
        {
            const double r = std::exp (-dsp_util::kPi * f * width / fs), w = 2.0 * dsp_util::kPi * f / fs;
            coef[numBands++] = { r * std::cos (w), r * std::sin (w), 2.0 * (1.0 - r) * (1.0 - r), f < 7000.0 ? 0.35 : 0.0 };
        }
    }
};
