// Low Bloom : renfort de graves par harmoniques (« virtual bass » / big bottom).
//
// v2 : générateur d'harmoniques sans fondamentale. La bande grave (mono) est normalisée
// par son enveloppe crête, puis passée dans des polynômes de Tchebychev : T_n(cos θ) = cos (nθ),
// donc chaque polynôme produit exactement l'harmonique n, sans recopier la note d'origine.
// Le résultat est remultiplié par l'enveloppe : la quantité d'harmoniques suit le niveau de
// la basse (même principe de normalisation que l'Aura Exciter), puis filtré entre Tune et
// 5 x Tune. Rien n'est ajouté sur la fondamentale : pas de creux ni de bosse autour de Tune.
// Références : systèmes « virtual bass » à NLD (normalisation -> non-linéarité -> filtrage),
// contrôle de dureté par Tchebychev comme dans Subhoofer (idée seulement, pas de code repris).
//
// Sous-octave (« Sub ») inspirée de BassKit d'Airwindows (MIT) : pas d'oscillateur.
// La bande grave est redressée puis inversée une période sur deux, comme une pédale
// d'octave analogique : le sub garde la forme et l'enveloppe de la basse et s'arrête avec elle.
#pragma once
#include "Filters.h"

struct LowDsp
{
    enum Mode { Serre = 0, Mixte = 1, Octave = 2 };
    struct Params { double tune = 80.0, hardness = 0.4, mix = 0.3, sub = 0.0; int mode = Mixte; };

    struct SubOctave
    {
        Biquad detLp;              // ne garder que la fondamentale pour la détection
        Butter4 outLp;             // lisse la sous-octave
        Biquad outHp;              // retire l'infra-grave inutile
        double env = 0.0, prev = 0.0;
        bool armed = false;
        double polarity = 1.0;
        void reset() { detLp.reset(); outLp.reset(); outHp.reset(); env = prev = 0.0; armed = false; polarity = 1.0; }
    };

    double fs = 88200.0, envRel = 0.0, pkRel = 0.0;
    Params p;
    Butter4 bandLp, postHp;
    Biquad postLp;
    double pk = 0.0;
    double w[7] {};                // poids des harmoniques 2..6 (normalisés)
    SubOctave so;

    void prepare (double rate)
    {
        fs = rate;
        envRel = std::exp (-1.0 / (0.060 * fs));
        pkRel  = std::exp (-1.0 / (0.200 * fs));   // > une période à 30 Hz : |h| reste <= 1 sans hacher la forme
        bandLp.reset(); postHp.reset(); postLp.reset(); pk = 0.0;
        so.reset();
        update (p);
    }

    void update (const Params& np)
    {
        p = np;
        bandLp.setLowpass (fs, p.tune);
        postHp.setHighpass (fs, p.tune);                     // retire tout reste de fondamentale
        postLp.setLowpass (fs, p.tune * 5.0, 0.7071);        // harmoniques utiles jusqu'à ~5 x Tune
        so.detLp.setLowpass (fs, p.tune * 0.8, 0.7071);
        so.outLp.setLowpass (fs, std::max (30.0, p.tune * 0.6));
        so.outHp.setHighpass (fs, 22.0, 0.7071);

        // Poids des harmoniques selon le caractère ; Dureté renforce les rangs élevés
        const double d = std::clamp (p.hardness, 0.0, 1.0);
        for (auto& x : w) x = 0.0;
        if (p.mode == Serre)       { w[3] = 1.0; w[5] = 0.15 + 0.60 * d; }
        else if (p.mode == Octave) { w[2] = 1.0; w[4] = 0.10 + 0.50 * d; w[6] = 0.30 * d; }
        else                       { w[2] = 0.8; w[3] = 0.6; w[4] = 0.10 + 0.40 * d; w[5] = 0.05 + 0.30 * d; }
        double n = 0.0;
        for (auto x : w) n += x * x;
        n = std::sqrt (n);
        for (auto& x : w) x /= n;   // même niveau global quel que soit le caractère

        // Signe des harmoniques : choisi pour monter le moins possible les crêtes, en moyenne sur les
        // notes de 30 à 80 Hz et sur de la musique (toutes positives, elles s'empilent sur le sommet
        // de l'onde). Le contenu harmonique et son niveau ne changent pas. Serré : aucun gain, inchangé.
        if (p.mode == Octave) { w[4] = -w[4]; w[6] = -w[6]; }
        if (p.mode == Mixte)  { w[3] = -w[3]; w[4] = -w[4]; w[5] = -w[5]; }
    }

    // Harmoniques (mono) de la bande grave, sans la fondamentale
    double harmonics (double band)
    {
        pk = std::max (std::abs (band), pk * pkRel);
        const double env = pk + 1.0e-6;
        const double h = std::clamp (band / env, -1.0, 1.0);

        // T2..T6 par récurrence : T(n+1) = 2h T(n) - T(n-1)
        double t0 = 1.0, t1 = h, y = 0.0;
        for (int k = 2; k <= 6; ++k)
        {
            const double t2 = 2.0 * h * t1 - t0;
            y += w[k] * t2;
            t0 = t1; t1 = t2;
        }
        return postLp.process (postHp.process (y * env));
    }

    // Sous-octave mono à partir de la bande grave
    double subOctave (double band)
    {
        const double det = so.detLp.process (band);
        const double a = std::abs (det);
        so.env = std::max (a, so.env * envRel);

        const double thr = 0.25 * so.env + 1.0e-6;
        if (det < -thr) so.armed = true;                       // la demi-période négative est bien réelle
        if (so.armed && so.prev <= 0.0 && det > 0.0)           // passage par zéro montant : nouvelle période
        {
            so.polarity = -so.polarity;                        // une période sur deux : octave en dessous
            so.armed = false;
        }
        so.prev = det;

        double y = a * so.polarity;
        y = so.outHp.process (so.outLp.process (y));
        return y * 1.6;
    }

    // À 100 %, le sub sort environ 7 dB sous la note (mesuré sur un sinus)
    double subGain() const { return 0.5 * p.sub; }

    // Ce qui est ajouté (identique sur les deux canaux : grave mono)
    double added (double l, double r)
    {
        const double band = bandLp.process (0.5 * (l + r));
        const double h = harmonics (band);
        const double s = subOctave (band);   // toujours calculé : pas de saut à l'activation
        return p.mix * h + subGain() * s;
    }
};
