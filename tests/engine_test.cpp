#include <complex>
// Tests des moteurs DSP (sans JUCE) : vérifie ce que promettent l'interface et les manuels.
// c++ -O2 -std=c++17 tests/engine_test.cpp -o engine_test && ./engine_test
#include "../Source/Dsp/LowDsp.h"
#include "../Source/Dsp/AuraDsp.h"
#include "../Source/PhoenixII/Phoenix2Dsp.h"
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

    // ---- Low Bloom : hausse de crête en régime établi, moyenne sur 11 notes de 30 à 80 Hz (Mix 30 %, Tune 80 Hz)
    for (int mode = 0; mode < 3; ++mode)
    {
        double mean = 0, worst = 0;
        for (double f = 30.0; f <= 80.0; f += 5.0)
        {
            LowDsp d; LowDsp::Params p; p.mode = mode; p.mix = 0.3; d.p = p; d.prepare (fs);
            auto y = run (1.5, [&] (double t) { const double x = A * std::sin (tw * f * t); return x + d.added (x, x); });
            double pk = 0; for (size_t i = y.size() / 2; i < y.size(); ++i) pk = std::max (pk, std::abs (y[i]));
            mean += db (pk / A) / 11.0; worst = std::max (worst, db (pk / A));
        }
        char s[96]; std::snprintf (s, sizeof s, "Low Bloom caractere %d : hausse de crete moyenne (dB)", mode);
        check (mean < 1.6, s, mean);
        std::snprintf (s, sizeof s, "Low Bloom caractere %d : hausse de crete maximale (dB)", mode);
        check (worst < 2.6, s, worst);
    }

    // ---- Low Bloom : Sub à 100 % ~7 dB sous la note
    { LowDsp d; LowDsp::Params p; p.tune = 1.5 * note; p.sub = 1.0; p.mix = 0.0; d.p = p; d.prepare (fs);
      auto y = run (3.0, [&] (double t) { const double x = A * std::sin (tw * note * t); return d.added (x, x); });
      const double v = db (amp (y, note / 2) / A);
      check (v > -9.0 && v < -5.0, "Sub 100 % : sous-octave (dB / note)", v); }

    // ---- Aura : ce qui est ajouté reste l'aigu du son (pas des notes étrangères), rien sous Tune, et l'air ne s'annule pas
    {
        const double f[5] { 6130, 7010, 8270, 10900, 14300 };
        AuraDsp d; AuraDsp::Params p; p.mix = 1.0; d.p = p; d.prepare (fs);
        auto y = run (2.0, [&] (double t) { double x = 0; for (double q : f) x += 0.03 * std::sin (tw * q * t); return d.added (0, x); });
        double all = 0, own = 0;
        for (size_t i = y.size() / 2; i < y.size(); ++i) all += y[i] * y[i];
        all /= (double) (y.size() - y.size() / 2);
        for (double q : f) { const double a = amp (y, q); own += a * a / 2; }
        check (own / all > 0.90, "Aura accord : part de l'ajout aux frequences du son (%)", 100 * own / all);
        for (double tune : { 2500.0, 4500.0, 8000.0 }) for (double q : { 12000.0, 16000.0 })
        {
            if (q < 1.4 * tune) continue;
            AuraDsp e; AuraDsp::Params pe; pe.tune = tune; pe.mix = 0.25; e.p = pe; e.prepare (fs);
            auto z = run (1.0, [&] (double t) { const double x = 0.05 * std::sin (tw * q * t); return x + e.added (0, x); });
            char s[96]; std::snprintf (s, sizeof s, "Aura Tune %.0f : gain a %.0f Hz (dB)", tune, q);
            check (db (amp (z, q) / 0.05) > 0.4, s, db (amp (z, q) / 0.05));
        }
        for (double lv : { 0.3, 0.03, 0.003 })
        {
            AuraDsp h; h.p = p; h.prepare (fs);
            auto z = run (1.0, [&] (double t) { return h.added (0, lv * std::sin (tw * 6000.0 * t)); });
            char s[96]; std::snprintf (s, sizeof s, "Aura : harmonique 2 constante, entree %.0f dBFS (dB)", db (lv));
            check (std::abs (db (amp (z, 12000.0) / amp (z, 6000.0)) + 18.0) < 3.0, s, db (amp (z, 12000.0) / amp (z, 6000.0)));
        }
        AuraDsp l; l.p = p; l.prepare (fs);
        auto z = run (1.0, [&] (double t) { return l.added (0, 0.2 * std::sin (tw * 500.0 * t)); });
        check (db (amp (z, 500.0) / 0.2) < -40.0, "Aura : rien d'ajoute a 500 Hz (dB)", db (amp (z, 500.0) / 0.2));
    }

    // ---- Phoenix II ACM : transparent sur off et sans Process, sub centré, image droite, somme mono intacte
    {
        double diff0 = 0, diffP = 0, side50 = -200, side1k = 200, lean = 0, mono = 0;
        for (int type = 0; type < 5; ++type) for (int br = 0; br < 3; ++br) for (double sr : { 44100.0, 48000.0, 96000.0 })
        {
            Phoenix2Stereo a, z; Phoenix2Channel o; a.prepare (sr); z.prepare (sr); o.setSampleRate (sr); o.reset();
            a.set (br, type, 0.7, true, 0.0); z.set (br, type, 0.0, false, 1.0);
            o.setMode (br, type); o.setProcessing (0.7); o.useAutoGain = true;
            unsigned s = 1;
            for (int n = 0; n < 8000; ++n)
            {
                s = s * 1664525u + 1013904223u; const double x = s / 4294967296.0 - 0.5;
                const double y = o.process (x);
                for (int c = 0; c < 2; ++c) { diff0 = std::max (diff0, std::abs (a.process (c, x) - y)); diffP = std::max (diffP, std::abs (z.process (c, x) - x)); }
            }
            if (br != 1) continue;
            for (double f : { 50.0, 1000.0, 4000.0, 10000.0 })
            {
                Phoenix2Stereo e, r; e.prepare (sr); r.prepare (sr);
                e.set (br, type, 0.5, false, 1.0); r.set (br, type, 0.5, false, 0.0);
                double L = 0, R = 0, S = 0, M = 0, M0 = 0;
                for (int n = 0; n < (int) sr; ++n)
                {
                    const double x = 0.5 * std::sin (tw * f * n / sr);
                    const double l = e.process (0, x), rr = e.process (1, x), q = r.process (0, x);
                    if (n < (int) sr / 2) continue;
                    L += l * l; R += rr * rr; S += (l - rr) * (l - rr) / 4; M += (l + rr) * (l + rr) / 4; M0 += q * q;
                }
                const double sm = 10 * std::log10 (S / M + 1e-20);
                if (f < 100) side50 = std::max (side50, sm);
                if (f == 1000.0) side1k = std::min (side1k, sm);
                lean = std::max (lean, std::abs (10 * std::log10 (L / R)));
                mono = std::max (mono, std::abs (10 * std::log10 (M / M0)));
            }
        }
        check (diff0 == 0.0, "Phoenix II ACM off : identique a l'original (ecart max)", diff0);
        check (diffP < 1e-12, "Phoenix II Process 0 % : ACM sans effet (ecart max)", diffP);
        check (side50 < -45.0, "Phoenix II ACM discret : Side a 50 Hz (dB / Mid)", side50);
        check (side1k > -50.0, "Phoenix II ACM discret : Side present a 1 kHz (dB / Mid)", side1k);
        check (lean < 0.6, "Phoenix II ACM discret : ecart gauche/droite max (dB)", lean);
        check (mono < 0.1, "Phoenix II ACM discret : variation de la somme mono (dB)", mono);
        std::printf ("     lean %.3f dB, mono %.3f dB\n", lean, mono);
        // chaque mode s'entend plus que le précédent, reste stable à fond et ne vide pas la somme mono
        double before = -200;
        for (int mode = 1; mode < 4; ++mode)
        {
            double side = 0, mid = 0, low = -200, top = 0, sum = 0;
            for (int type = 0; type < 5; ++type) for (double pr : { 0.3, 1.0 }) for (double f : { 50.0, 1000.0, 10000.0 })
            {
                Phoenix2Stereo e, r; e.prepare (44100); r.prepare (44100); e.set (2, type, pr, true, acmDepth (mode)); r.set (2, type, pr, true, 0);
                double S = 0, M = 0, M0 = 0;
                std::complex<double> fs1 = 0, fm1 = 0;                 // la fondamentale seule : les harmoniques du grave, plus haut, ont le droit de s'écarter
                for (int n = 0; n < 44100; ++n)
                {
                    const double x = 0.9 * std::sin (tw * f * n / 44100), l = e.process (0, x), q = e.process (1, x), o = r.process (0, x);
                    top = std::max ({ top, std::abs (l), std::abs (q) });
                    if (n > 22050) { S += (l - q) * (l - q) / 4; M += (l + q) * (l + q) / 4; M0 += o * o; }
                    if (n >= 22050) { const auto w = std::polar (1.0, -tw * f * n / 44100); fs1 += (l - q) * w; fm1 += (l + q) * w; }
                }
                if (f == 50.0) low = std::max (low, 20 * std::log10 (std::abs (fs1) / std::abs (fm1))); else { side += S; mid += M; }
                sum = std::max (sum, std::abs (10 * std::log10 (M / M0)));
            }
            const double w = 10 * std::log10 (side / mid);
            check (w > before + 3.0, "Phoenix II ACM : chaque mode plus large que le precedent (Side dB)", w); before = w;
            check (low < -35.0, "Phoenix II ACM : grave centre dans tous les modes (dB)", low);
            check (top < 2.0 && sum < 0.5, "Phoenix II ACM : stable, somme mono tenue (dB)", sum);
        }
    }

    // ---- Phoenix II, canaux
    {
        double st = 0, center = 0, midS = 0, sideM = 0, leak = 0, p0 = 0, moved = 0; unsigned q = 1;
        auto rnd = [&] { q = q * 1664525u + 1013904223u; return q / 4294967296.0 - 0.5; };
        for (int type = 0; type < 5; ++type) for (double acm : { 0.0, 2.0 })
        {
            Phoenix2MidSide a, b, c, d, e, z; Phoenix2Stereo o;
            for (auto* x : { &a, &b, &c, &d, &e, &z }) { x->prepare (44100); x->set (1, type, x == &z ? 0.0 : 0.6, false, acm); }
            o.prepare (44100); o.set (1, type, 0.6, false, acm);
            for (int n = 0; n < 20000; ++n)
            {
                const double L = 0.8 * rnd(), R = 0.8 * rnd();
                double l = L, r = R; const double ol = o.process (0, L), orr = o.process (1, R);
                a.process (Phoenix2MidSide::stereo, l, r); st = std::max ({ st, std::abs (l - ol), std::abs (r - orr) });
                l = L; r = R; z.process (Phoenix2MidSide::both, l, r); p0 = std::max ({ p0, std::abs (l - L), std::abs (r - R) });
                if (acm > 0) continue;                                       // l'ACM écarte gauche et droite, c'est son rôle
                l = L; r = R; c.process (Phoenix2MidSide::midOnly, l, r); midS = std::max (midS, std::abs ((l - r) - (L - R)));
                moved = std::max (moved, std::abs ((l + r) - (L + R)));
                l = L; r = R; d.process (Phoenix2MidSide::sideOnly, l, r); sideM = std::max (sideM, std::abs ((l + r) - (L + R)));
                l = r = L; e.process (Phoenix2MidSide::both, l, r); center = std::max (center, std::abs (l - ol)); leak = std::max (leak, std::abs (l - r));
            }
        }
        check (st == 0.0, "Phoenix II stereo : identique a avant", st);
        check (p0 < 1e-12, "Phoenix II M/S, Process 0 % : signal intact", p0);
        check (center < 1e-12 && leak < 1e-12, "Phoenix II M/S : un son centre sort comme en stereo", center);
        check (midS < 1e-12 && moved > 0.01, "Phoenix II Mid : cotes intacts, centre traite", midS);
        check (sideM < 1e-12, "Phoenix II Side : centre intact", sideM);
    }

    std::printf (failures == 0 ? "\nTous les tests passent.\n" : "\n%d echec(s).\n", failures);
    return failures == 0 ? 0 : 1;
}
