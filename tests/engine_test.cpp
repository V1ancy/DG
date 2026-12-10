// Tests des moteurs DSP (sans JUCE) : vérifie ce que promettent l'interface et les manuels.
// c++ -O2 -std=c++17 tests/engine_test.cpp -o engine_test && ./engine_test
#include "../Source/Dsp/LowDsp.h"
#include "../Source/Dsp/AuraDsp.h"
#include <cstdio>
#include <vector>
#include <functional>

static const double fs = 96000.0;   // fréquence suréchantillonnée typique (48 kHz x 2)
static int failures = 0;

static double amp (const std::vector<double>& y, double f)
{
    const int N = (int) y.size() / 2;
    double re = 0, im = 0;
    for (int n = (int) y.size() - N; n < (int) y.size(); ++n)
    {
        const double w = 2.0 * dsp_util::kPi * f * n / fs;
        re += y[(size_t) n] * std::cos (w); im += y[(size_t) n] * std::sin (w);
    }
    return 2.0 * std::sqrt (re * re + im * im) / N;
}
static double db (double a) { return 20.0 * std::log10 (a + 1e-12); }
static void check (bool ok, const char* what, double v)
{
    std::printf ("%s %-62s %7.1f\n", ok ? "ok  " : "FAIL", what, v);
    if (! ok) ++failures;
}
static std::vector<double> run (double seconds, const std::function<double (double)>& f)
{
    std::vector<double> y;
    for (int n = 0; n < (int) (seconds * fs); ++n) y.push_back (f (n / fs));
    return y;
}

int main()
{
    const double A = 0.3, note = 55.0, tw = 2.0 * dsp_util::kPi;

    // ---- Low Bloom : la note n'est jamais modifiée (dry + ajout), quel que soit le caractère
    for (int mode = 0; mode < 3; ++mode)
        for (double f : { 30.0, 50.0, 80.0, 120.0 })
        {
            LowDsp d; LowDsp::Params p; p.mode = mode; p.mix = 1.0; p.hardness = 1.0; d.p = p; d.prepare (fs);
            auto y = run (2.0, [&] (double t) { const double x = A * std::sin (tw * f * t); return x + d.added (x, x); });
            char s[96]; std::snprintf (s, sizeof s, "Low Bloom caractere %d : niveau de la note a %g Hz (dB)", mode, f);
            check (std::abs (db (amp (y, f) / A)) < 0.75, s, db (amp (y, f) / A));
        }

    // ---- Low Bloom : harmoniques annoncées par caractère (Tune = 1,5 x la note)
    auto low = [&] (int mode) {
        LowDsp d; LowDsp::Params p; p.mode = mode; p.mix = 1.0; p.tune = 1.5 * note; d.p = p; d.prepare (fs);
        return run (2.0, [&] (double t) { const double x = A * std::sin (tw * note * t); return d.added (x, x); });
    };
    { auto y = low (LowDsp::Serre);
      check (db (amp (y, 3 * note) / A) > -3.0, "Serre : harmonique 3 presente (dB / note)", db (amp (y, 3 * note) / A));
      check (db (amp (y, 2 * note) / A) < -60.0, "Serre : pas d'harmonique paire (dB / note)", db (amp (y, 2 * note) / A)); }
    { auto y = low (LowDsp::Octave);
      check (db (amp (y, 2 * note) / A) > -3.0, "Octave : harmonique 2 presente (dB / note)", db (amp (y, 2 * note) / A));
      check (db (amp (y, 3 * note) / A) < -60.0, "Octave : pas d'harmonique impaire (dB / note)", db (amp (y, 3 * note) / A)); }
    { auto y = low (LowDsp::Mixte);
      check (db (amp (y, 2 * note) / A) > -6.0 && db (amp (y, 3 * note) / A) > -8.0, "Mixte : harmoniques 2 et 3 (dB / note, h2)", db (amp (y, 2 * note) / A)); }

    // ---- Low Bloom : Sub à 100 % ~7 dB sous la note
    { LowDsp d; LowDsp::Params p; p.tune = 1.5 * note; p.sub = 1.0; p.mix = 0.0; d.p = p; d.prepare (fs);
      auto y = run (3.0, [&] (double t) { const double x = A * std::sin (tw * note * t); return d.added (x, x); });
      const double v = db (amp (y, note / 2) / A);
      check (v > -9.0 && v < -5.0, "Sub 100 % : sous-octave (dB / note)", v); }

    // ---- Aura : Doux = harmonique 2 seule ; Mix pilote seul le niveau
    for (int mode = 0; mode < 2; ++mode)
    {
        AuraDsp d; AuraDsp::Params p; p.mode = mode; p.mix = 1.0; d.p = p; d.prepare (fs);
        auto y = run (1.0, [&] (double t) { return d.added (0, 0.2 * std::sin (tw * 6000.0 * t)); });
        char s[96];
        std::snprintf (s, sizeof s, "Aura caractere %d : harmonique 2 a Mix 100 %% (dB)", mode);
        check (std::abs (db (amp (y, 12000.0) / 0.2) + 3.4) < 1.0, s, db (amp (y, 12000.0) / 0.2));
        std::snprintf (s, sizeof s, "Aura caractere %d : fondamentale ajoutee (dB)", mode);
        check (db (amp (y, 6000.0) / 0.2) < -35.0, s, db (amp (y, 6000.0) / 0.2));
        if (mode == 0) check (db (amp (y, 18000.0) / 0.2) < -60.0, "Aura Doux : pas d'harmonique 3 (dB)", db (amp (y, 18000.0) / 0.2));
        else check (db (amp (y, 18000.0) / 0.2) > -25.0, "Aura Presence : touche d'harmonique 3 (dB)", db (amp (y, 18000.0) / 0.2));
    }

    std::printf (failures == 0 ? "\nTous les tests passent.\n" : "\n%d echec(s).\n", failures);
    return failures == 0 ? 0 : 1;
}
