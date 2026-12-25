// Exciter d'aigus, sur le principe de l'« aural exciter » :
// bande haute isolée -> saturation tenue au niveau du son -> filtre -> déphasage
// -> ajout discret au signal d'origine, qui passe intact.
//
// La saturation suit l'enveloppe : les harmoniques gardent la même proportion sur un passage faible ou fort (rang 2 à
// environ -18 dB, rang 3 à -23 dB), au lieu de disparaître dès que le son baisse, et le souffle n'est pas plus relevé que la
// musique. L'idée d'un générateur commandé par une enveloppe d'environ 50 ms vient du modèle de l'Aphex Type B de Jatin
// Chowdhury (github.com/jatinchowdhury18/Aphex_Exciter, BSD 3-Clause) ; aucun code n'en est repris. Le circuit complet, essayé
// sur de la musique, ajoute surtout de l'intermodulation et s'annule en partie avec l'aigu d'origine.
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

    static constexpr double level = 1.9, bias = 0.3;   // bias : harmoniques paires
    double fs = 88200.0, atk = 0.0, rel = 0.0, offset = 0.0;
    Params p;
    Channel ch[2];

    void prepare (double rate)
    {
        fs  = rate;
        atk = std::exp (-1.0 / (0.0005 * fs));
        rel = std::exp (-1.0 / (0.040  * fs));
        offset = std::tanh (bias);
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
        const double e = c.env + 1.0e-9, open = e * e / (e * e + 1.0e-7);   // sous -70 dBFS environ, rien n'est ajouté
        const double y = c.hpOut.process (e * open * (std::tanh (hf / e + bias) - offset));
        return p.mix * level * c.ap.process (y);
    }
};
