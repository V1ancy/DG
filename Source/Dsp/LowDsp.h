// Renfort de graves inspiré du principe du « big bottom » :
// bande basse isolée -> harmoniques paires (redressement, octave au-dessus)
// et impaires (saturation) -> filtrées -> mélangées au signal d'origine.
//
// Sous-octave (option « Sub ») inspirée de BassKit d'Airwindows (MIT) : pas d'oscillateur.
// La bande grave (mono) est redressée puis inversée une période sur deux, comme une pédale
// d'octave analogique : le sub garde la forme et l'enveloppe de la basse et s'arrête avec elle.
// Améliorations : bascule à l'instant exact du passage par zéro (pas de clic) et seuil
// relatif au niveau (pas de bascule parasite sur les harmoniques ou le bruit).
#pragma once
#include "Filters.h"

struct LowDsp
{
    struct Params { double tune = 80.0, drive = 0.4, octave = 0.5, mix = 0.3, sub = 0.0; bool listen = false; };
    struct Channel { Butter4 lp; Biquad dc, postLp, postHp;
                     void reset() { lp.reset(); dc.reset(); postLp.reset(); postHp.reset(); } };

    struct SubOctave
    {
        Biquad detLp;              // filtrage supplémentaire : ne garder que la fondamentale
        Butter4 outLp;             // lisse la sous-octave
        Biquad outHp;              // retire l'infra-grave inutile
        double env = 0.0, prev = 0.0;
        bool armed = false;
        double polarity = 1.0;
        void reset() { detLp.reset(); outLp.reset(); outHp.reset(); env = prev = 0.0; armed = false; polarity = 1.0; }
    };

    double fs = 88200.0, envRel = 0.0;
    Params p;
    Channel ch[2];
    SubOctave so;
    double lastBand[2] = { 0.0, 0.0 };

    void prepare (double rate)
    {
        fs = rate;
        envRel = std::exp (-1.0 / (0.060 * fs));
        for (auto& c : ch) c.reset();
        so.reset();
        update (p);
    }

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
        so.detLp.setLowpass (fs, p.tune * 0.8, 0.7071);
        so.outLp.setLowpass (fs, std::max (30.0, p.tune * 0.6));
        so.outHp.setHighpass (fs, 22.0, 0.7071);
    }

    // Harmoniques au-dessus de la bande (traitement d'origine), par canal
    double harmonics (int i, double x)
    {
        auto& c = ch[i];
        const double b   = c.lp.process (x);
        lastBand[i] = b;
        const double drv = 1.0 + p.drive * 6.0;

        const double odd  = std::tanh (b * drv) - b;                       // harmoniques impaires
        const double even = c.dc.process (std::tanh (std::abs (b) * drv)); // octave (harmoniques paires)

        double h = (1.0 - p.octave) * odd + p.octave * even * 0.8;
        return c.postHp.process (c.postLp.process (h));
    }

    // Sous-octave mono à partir de la bande grave des deux canaux
    double subOctave (double bandMono)
    {
        const double det = so.detLp.process (bandMono);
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

        double y = a * so.polarity;                            // forme d'onde de la basse, à la moitié de sa fréquence
        y = so.outHp.process (so.outLp.process (y));
        return y * 1.6;                                        // sous-octave ≈ niveau de la fondamentale à 100 %
    }

    // Le niveau maximal du sub reste discret : -6 dB sous la fondamentale à 100 %
    double subGain() const { return 0.5 * p.sub; }

    double mixOut (double x, double h, double sub) const
    {
        const double added = p.mix * h + subGain() * sub;
        return p.listen ? added : x + added;    // écoute : seulement ce qui est ajouté
    }

    double process (int i, double x)            // mono / compatibilité
    {
        const double h = harmonics (i, x);
        const double s = p.sub > 0.0 ? subOctave (lastBand[i]) : 0.0;
        return mixOut (x, h, s);
    }

    void processStereo (double& l, double& r)
    {
        const double hl = harmonics (0, l);
        const double hr = harmonics (1, r);
        const double s  = subOctave (0.5 * (lastBand[0] + lastBand[1]));   // toujours calculé : pas de saut à l'activation
        l = mixOut (l, hl, s);
        r = mixOut (r, hr, s);
    }
};
