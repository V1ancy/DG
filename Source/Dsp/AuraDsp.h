// Exciter d'aigus, sur le principe de l'« aural exciter » :
// bande haute isolée -> saturation dynamique (plus de gain sur les passages faibles) -> déphasage
// -> filtre -> ajout discret au signal d'origine, qui passe intact.
//
// Ce qui est ajouté reste donc l'aigu du morceau, densifié et un peu enrichi. Deux essais (v2 et v3) n'ajoutaient
// que des harmoniques fabriquées à l'octave : écoutées seules, c'étaient des notes étrangères au son. Abandonnés.
#pragma once
#include "Filters.h"

struct AuraDsp
{
    struct Params { double tune = 4500.0, mix = 0.25; };

    struct Channel
    {
        Biquad hpIn, hpOut;
        AllPass1 ap;
        double env = 0.0;         // enveloppe crête rapide
        void reset() { hpIn.reset(); hpOut.reset(); ap.reset(); env = 0.0; }
    };

    static constexpr double level = 0.35;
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
            c.hpIn.setHighpass  (fs, p.tune, 0.7071);
            c.hpOut.setHighpass (fs, p.tune, 0.7071);
            // La v1 (filtres d'ordre 4, deux déphaseurs) arrivait en opposition de phase au-dessus de 13 kHz et y
            // retirait jusqu'à 6 dB. Ce réglage-ci s'additionne sur tout le haut du spectre.
            c.ap.set (fs, std::max (3.0 * p.tune, 13500.0));
        }
    }

    // Ce qui est ajouté au canal i (le signal sec reste intact)
    double added (int i, double x)
    {
        auto& c = ch[i];
        const double hf = c.hpIn.process (x), a = std::abs (hf);
        c.env = (a > c.env) ? atk * c.env + (1.0 - atk) * a
                            : rel * c.env + (1.0 - rel) * a;
        const double gain = 1.0 + 6.0 / (1.0 + 8.0 * c.env);
        constexpr double bias = 0.18;                                    // un peu d'harmoniques paires
        double y = std::tanh (hf * gain + bias) - std::tanh (bias);
        y = c.hpOut.process (y);
        return p.mix * level * c.ap.process (y);
    }
};
