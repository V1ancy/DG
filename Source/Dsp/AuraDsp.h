// Excitation d'aigus inspirée du principe de l'« aural exciter » :
// bande haute isolée -> saturation dynamique (plus de gain sur les passages faibles)
// -> harmoniques déphasées -> mélangées au signal d'origine.
#pragma once
#include "Filters.h"

struct AuraDsp
{
    struct Params { double tune = 4500.0, harmonics = 0.5, color = 0.3, mix = 0.25; bool listen = false; };
    struct Channel { Butter4 hpIn, hpOut; AllPass1 ap1, ap2; double env = 0.0;
                     void reset() { hpIn.reset(); hpOut.reset(); ap1.reset(); ap2.reset(); env = 0.0; } };

    double fs = 88200.0, atk = 0.0, rel = 0.0;
    Params p;
    Channel ch[2];

    void prepare (double rate)
    {
        fs  = rate;
        atk = std::exp (-1.0 / (0.0005 * fs));
        rel = std::exp (-1.0 / (0.040  * fs));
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
    }

    double process (int i, double x)
    {
        auto& c = ch[i];
        const double hf = c.hpIn.process (x);

        const double a = std::abs (hf);
        c.env = (a > c.env) ? atk * c.env + (1.0 - atk) * a
                            : rel * c.env + (1.0 - rel) * a;

        const double gain = 1.0 + p.harmonics * 12.0 / (1.0 + 8.0 * c.env);
        const double bias = p.color * 0.6;
        double y = std::tanh (hf * gain + bias) - std::tanh (bias);

        y = c.hpOut.process (y);
        y = c.ap2.process (c.ap1.process (y));
        const double added = p.mix * 0.7 * y;
        return p.listen ? added : x + added;    // écoute : seulement ce qui est ajouté
    }
};
