// Analyse des graves : spectre moyenné dans le temps, détection de la note grave
// dominante (somme harmonique pour limiter les erreurs d'octave) et part de sub.
// Indépendant de JUCE pour pouvoir être testé seul.
#pragma once
#include <cmath>
#include <complex>
#include <vector>
#include <algorithm>
#include <string>

class BassAnalyzer
{
public:
    struct Result
    {
        bool   valid = false;
        double freq = 0.0;        // note grave dominante (Hz)
        double subShare = 0.0;    // part d'énergie sous 60 Hz dans la bande 25-250 Hz (0..1)
        double levelDb = -200.0;  // niveau moyen de la bande 25-250 Hz
        int    frames = 0;
    };

    void prepare (double sampleRate)
    {
        fs = sampleRate;
        order = fs > 60000.0 ? 16 : 15;          // ~1,3 à 1,5 Hz de résolution
        n = 1 << order;
        hop = n / 4;
        ring.assign ((size_t) n, 0.0f);
        window.resize ((size_t) n);
        for (int i = 0; i < n; ++i)
            window[(size_t) i] = 0.5 - 0.5 * std::cos (2.0 * kPi * i / (n - 1));
        work.resize ((size_t) n);
        reset();
    }

    void reset()
    {
        std::fill (ring.begin(), ring.end(), 0.0f);
        power.assign ((size_t) n / 2 + 1, 0.0);
        writePos = 0; filled = 0; sinceLast = 0; frames = 0;
    }

    void addSamples (const float* x, int count)
    {
        for (int i = 0; i < count; ++i)
        {
            ring[(size_t) writePos] = x[i];
            writePos = (writePos + 1) & (n - 1);
            filled = std::min (filled + 1, n);
            if (++sinceLast >= hop && filled == n)
            {
                sinceLast = 0;
                analyseFrame();
            }
        }
    }

    double binHz() const { return fs / n; }
    int    numFrames() const { return frames; }

    // Puissance moyenne d'une fréquence (interpolée), pour l'affichage
    double powerAt (double hz) const
    {
        if (frames == 0) return 0.0;
        const double k = hz / binHz();
        const int k0 = (int) k;
        if (k0 < 1 || k0 + 1 >= (int) power.size()) return 0.0;
        const double t = k - k0;
        return ((1.0 - t) * power[(size_t) k0] + t * power[(size_t) k0 + 1]) / frames;
    }

    Result result() const
    {
        Result r;
        r.frames = frames;
        if (frames < 3) return r;

        const double bw = binHz();
        auto bin = [&] (double hz) { return std::clamp ((int) std::lround (hz / bw), 1, (int) power.size() - 2); };
        auto P = [&] (int k) {   // max local sur ±1 bin, moyenné sur les trames
            k = std::clamp (k, 1, (int) power.size() - 2);
            return std::max ({ power[(size_t) k - 1], power[(size_t) k], power[(size_t) k + 1] }) / frames;
        };

        double total = 0.0, sub = 0.0;
        for (int k = bin (25.0); k <= bin (250.0); ++k)
        {
            const double p = power[(size_t) k] / frames;
            total += p;
            if (k * bw < 60.0) sub += p;
        }
        r.levelDb = 10.0 * std::log10 (total + 1e-30);
        r.subShare = total > 0.0 ? sub / total : 0.0;
        if (r.levelDb < kMinLevelDb) return r;   // pas assez de graves pour conclure

        // Somme harmonique : favorise une fondamentale accompagnée de ses harmoniques
        int best = -1; double bestScore = 0.0;
        for (int k = bin (30.0); k <= bin (200.0); ++k)
        {
            const bool isPeak = power[(size_t) k] >= power[(size_t) k - 1] && power[(size_t) k] >= power[(size_t) k + 1];
            if (! isPeak) continue;
            const double score = P (k) + 0.5 * P (2 * k) + 0.25 * P (3 * k);
            if (score > bestScore) { bestScore = score; best = k; }
        }
        if (best < 0) return r;

        // Correction d'octave : si une raie nette existe une octave plus bas (fondamentale
        // plus faible que son harmonique 2, fréquent sur une basse), c'est elle la note
        for (int pass = 0; pass < 2; ++pass)
        {
            const int half = (int) std::lround (best / 2.0);
            if (half * bw < 30.0) break;
            int k = half;   // pic le plus proche autour de la moitié
            for (int d = -1; d <= 1; ++d)
                if (power[(size_t) (half + d)] > power[(size_t) k]) k = half + d;
            const bool isPeak = power[(size_t) k] >= power[(size_t) k - 1] && power[(size_t) k] >= power[(size_t) k + 1];
            const double floorAround = 0.5 * (power[(size_t) std::max (1, k - 4)] + power[(size_t) k + 4]);
            if (isPeak && power[(size_t) k] > 0.06 * power[(size_t) best] && power[(size_t) k] > 8.0 * floorAround)
                best = k;
            else
                break;
        }

        // Affinage parabolique sur le pic (en log)
        const double a = std::log (power[(size_t) best - 1] + 1e-30);
        const double b = std::log (power[(size_t) best]     + 1e-30);
        const double c = std::log (power[(size_t) best + 1] + 1e-30);
        const double den = a - 2.0 * b + c;
        const double delta = std::abs (den) > 1e-12 ? std::clamp (0.5 * (a - c) / den, -0.5, 0.5) : 0.0;

        r.freq = (best + delta) * bw;
        r.valid = true;
        return r;
    }

    // Nom de note anglo-saxon (A1 = 55 Hz)
    static std::string noteName (double hz)
    {
        static const char* names[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        if (hz <= 0.0) return "-";
        const int midi = (int) std::lround (69.0 + 12.0 * std::log2 (hz / 440.0));
        return std::string (names[((midi % 12) + 12) % 12]) + std::to_string (midi / 12 - 1);
    }

    // Tune conseillé pour Low Bloom : un peu au-dessus de la note, pour l'inclure entièrement
    static double suggestedTune (double hz) { return std::clamp (hz * 1.5, 30.0, 200.0); }

private:
    static constexpr double kPi = 3.14159265358979323846;
    static constexpr double kMinLevelDb = -75.0;

    void analyseFrame()
    {
        for (int i = 0; i < n; ++i)
            work[(size_t) i] = { (double) ring[(size_t) ((writePos + i) & (n - 1))] * window[(size_t) i], 0.0 };
        fft (work);
        const double norm = 4.0 / ((double) n * n);   // fenêtre de Hann : gain cohérent 0,5
        for (size_t k = 0; k < power.size(); ++k)
            power[k] += std::norm (work[k]) * norm;
        ++frames;
    }

    static void fft (std::vector<std::complex<double>>& a)
    {
        const size_t N = a.size();
        for (size_t i = 1, j = 0; i < N; ++i)
        {
            size_t bit = N >> 1;
            for (; j & bit; bit >>= 1) j ^= bit;
            j ^= bit;
            if (i < j) std::swap (a[i], a[j]);
        }
        for (size_t len = 2; len <= N; len <<= 1)
        {
            const double ang = -2.0 * kPi / (double) len;
            const std::complex<double> wl (std::cos (ang), std::sin (ang));
            for (size_t i = 0; i < N; i += len)
            {
                std::complex<double> w (1.0, 0.0);
                for (size_t j = 0; j < len / 2; ++j)
                {
                    const auto u = a[i + j], v = a[i + j + len / 2] * w;
                    a[i + j] = u + v;
                    a[i + j + len / 2] = u - v;
                    w *= wl;
                }
            }
        }
    }

    double fs = 48000.0;
    int order = 15, n = 1 << 15, hop = (1 << 15) / 4;
    std::vector<float> ring;
    std::vector<double> window, power;
    std::vector<std::complex<double>> work;
    int writePos = 0, filled = 0, sinceLast = 0, frames = 0;
};
