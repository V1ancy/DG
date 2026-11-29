// Renfort de graves inspiré du principe du « big bottom » :
// bande basse isolée -> harmoniques paires (redressement, octave au-dessus)
// et impaires (saturation) -> filtrées -> mélangées au signal d'origine.
#pragma once
#include "Filters.h"

struct LowDsp
{
    struct Params { double tune = 80.0, drive = 0.4, octave = 0.5, mix = 0.3; bool listen = false; };
    struct Channel { Butter4 lp; Biquad dc, postLp, postHp;
                     void reset() { lp.reset(); dc.reset(); postLp.reset(); postHp.reset(); } };

    double fs = 88200.0;
    Params p;
    Channel ch[2];

    void prepare (double rate) { fs = rate; for (auto& c : ch) c.reset(); update (p); }

    void update (const Params& np)
    {
        p = np;
        for (auto& c : ch)
        {
            c.lp.setLowpass (fs, p.tune);
            c.dc.setHighpass (fs, 25.0, 0.7071);
            c.postLp.setLowpass (fs, p.tune * 3.0, 0.7071);
            c.postHp.setHighpass (fs, 28.0, 0.7071);
        }
    }

    double process (int i, double x)
    {
        auto& c = ch[i];
        const double b   = c.lp.process (x);
        const double drv = 1.0 + p.drive * 6.0;

        const double odd  = std::tanh (b * drv) - b;                 // harmoniques impaires
        const double even = c.dc.process (std::tanh (std::abs (b) * drv)); // octave (harmoniques paires)

        double h = (1.0 - p.octave) * odd + p.octave * even * 0.8;
        h = c.postHp.process (c.postLp.process (h));
        const double added = p.mix * h;
        return p.listen ? added : x + added;    // écoute : seulement ce qui est ajouté
    }
};
