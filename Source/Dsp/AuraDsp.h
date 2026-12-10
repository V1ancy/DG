// Exciter d'aigus.
//
// Modes « Doux » et « Présence » (v2) : bande haute isolée -> harmonique 2 propre
// (élévation au carré, principe de Sweeten d'Airwindows) normalisée par le niveau
// RMS lent de la bande -> filtrage après coup qui retire les produits graves
// (différences entre fréquences) -> mélange. « Présence » ajoute un peu d'harmonique 3.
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

    struct Channel
    {
        Butter4 hpIn, hpOut;
        Biquad lpCubic;           // limite la bande avant l'harmonique 3 (anti-repliement)
        AllPass1 ap1, ap2;        // Classique
        double env = 0.0;         // Classique : enveloppe crête rapide
        double ms = 0.0;          // v2 : moyenne lente de hf² (puissance)
        double pk = 0.0;          // v2 : crête instantanée maintenue (protège des attaques après un silence)
        void reset() { hpIn.reset(); hpOut.reset(); lpCubic.reset(); ap1.reset(); ap2.reset(); env = 0.0; ms = 0.0; pk = 0.0; }
    };

    double fs = 88200.0, atk = 0.0, rel = 0.0, msCoef = 0.0;
    Params p;
    Channel ch[2];

    void prepare (double rate)
    {
        fs     = rate;
        atk    = std::exp (-1.0 / (0.0005 * fs));
        rel    = std::exp (-1.0 / (0.040  * fs));
        msCoef = 1.0 - std::exp (-1.0 / (0.015 * fs));   // ~15 ms : suit la dynamique sans moduler le son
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
            c.lpCubic.setLowpass (fs, std::min (14000.0, fs * 0.16), 0.7071);
            c.ap1.set (fs, p.tune * 0.7);
            c.ap2.set (fs, p.tune * 1.6);
        }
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

        // Harmonique 2 : hf² moins sa moyenne lente (retire le continu), divisé par le RMS
        // lent pour que le niveau ajouté suive le niveau de la bande (pas son carré).
        const double sq = hf * hf;
        c.ms += (sq - c.ms) * msCoef;
        c.pk = std::max (std::abs (hf), c.pk * rel);
        // Le RMS lent fixe le niveau en régime stable ; la crête évite qu'une attaque
        // brutale (RMS encore bas) ne produise un pic : |ajout| reste de l'ordre de |hf|.
        const double rms = std::max (std::sqrt (c.ms), 0.5 * c.pk) + 1.0e-5;
        double y = (c.ms - sq) / rms;        // sinus d'amplitude A -> harmonique 2 d'amplitude ~0,7 A

        if (p.mode == Presence)
        {
            // Harmonique 3 discrète (Tchebychev T3, normalisée), sur une bande limitée
            const double h = std::clamp (c.lpCubic.process (hf) / (1.41421356 * rms), -1.5, 1.5);
            y += 0.35 * rms * (4.0 * h * h * h - 3.0 * h) * 0.5;
        }

        // Le niveau est fixé ici une fois pour toutes : seul Mix dose l'effet
        // (à Mix 100 %, l'harmonique 2 sort ~3 dB sous la bande traitée).
        return c.hpOut.process (y);          // retire les différences de fréquences (graves)
    }

    // Ce qui est ajouté au canal i (le signal sec reste intact)
    double added (int i, double x)
    {
        auto& c = ch[i];
        const double hf = c.hpIn.process (x);
        return p.mix * generate (c, hf);
    }
};
