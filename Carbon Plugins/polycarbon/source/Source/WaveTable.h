// PolyCarbon - wavetable della manopola WAVES (ex GROWL). Nessuna dipendenza da JUCE.
// 42 frame (un ciclo ciascuno) in 7 famiglie da 6, pensati per i suoni "gracchianti" che cambiano molto:
//   SYNC (saw con sync, 1x -> 7x), FM (seno con modulazione di fase, indice crescente), VOCALI (picchi di formante sulle armoniche),
//   FOLD (triangolo ripiegato), PWM (impulso sempre piu' stretto), RING (saw x saw a multipli) e METALLO (ampiezze e fasi irregolari).
// WAVES scorre i frame con crossfade lineare (come il morph "crossfade" di Serum). Ogni frame ha 15 versioni a banda limitata
// (da 128 armoniche a 1): si sceglie quella che sta sotto Nyquist per la nota che suona, quindi niente aliasing.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace cp
{
class WaveTable
{
public:
    static constexpr int kTab = 2048;
    static constexpr int kFrames = 42;
    static constexpr int kMips = 15;
    static constexpr int kMaxH = 128;

    static const WaveTable& get() { static const WaveTable w; return w; }

    // ph in [0,1), f0 = frequenza dell'oscillatore, pos = 0..1 (manopola)
    float read (float ph, float f0, float sr, float pos) const
    {
        static constexpr int kH[kMips] = { 128, 96, 64, 48, 32, 24, 16, 12, 10, 8, 6, 4, 3, 2, 1 };
        const int nh = (int) (0.45f * sr / std::max (1.0f, f0));
        int m = 0;
        while (m < kMips - 1 && kH[m] > nh) ++m;
        const float fp = std::clamp (pos, 0.0f, 1.0f) * (float) (kFrames - 1);
        const int i0 = std::min (kFrames - 2, (int) fp);
        const float t = fp - (float) i0;
        const float x = ph * (float) kTab;
        const int i = std::min (kTab - 1, (int) x);
        const float fr = x - (float) i;
        const float* a = &data[((size_t) i0 * kMips + (size_t) m) * (kTab + 1)];
        const float* b = a + (size_t) kMips * (kTab + 1);
        const float va = a[i] + fr * (a[i + 1] - a[i]);
        const float vb = b[i] + fr * (b[i + 1] - b[i]);
        return va + t * (vb - va);
    }

private:
    WaveTable() { build(); }

    std::vector<float> data;

    static float frac (double x) { return (float) (x - std::floor (x)); }
    static float saw (double x) { return 2.0f * frac (x) - 1.0f; }
    static double hash01 (int k, int salt)
    {
        uint32_t h = (uint32_t) (k * 2654435761u) ^ (uint32_t) (salt * 40503u + 12345u);
        h ^= h >> 15; h *= 2246822519u; h ^= h >> 13; h *= 3266489917u; h ^= h >> 16;
        return (double) (h & 0xFFFFFF) / 16777216.0;
    }

    // frame nel dominio del tempo (famiglie 0, 1, 3, 4, 5)
    static double timeFrame (int fam, int j, double x)
    {
        const double pi2 = 6.283185307179586;
        const double u = (double) j / 5.0;
        switch (fam)
        {
            case 0: { const double m = 1.0 + 6.0 * u * u * (0.6 + 0.4 * u) + 0.0; return saw (m * x); }                       // SYNC
            case 1: { static const double I[6] = { 0.9, 1.8, 3.0, 4.2, 5.6, 7.2 }; static const int r[6] = { 1, 1, 2, 2, 3, 3 };
                      return std::sin (pi2 * x + I[j] * std::sin (pi2 * r[j] * x)); }                                          // FM
            case 3: { static const double g[6] = { 1.0, 2.0, 3.2, 4.6, 6.5, 9.0 };
                      const double tri = 1.0 - 4.0 * std::fabs (frac (x + 0.25) - 0.5); return std::sin (1.5707963 * g[j] * tri); }   // FOLD
            case 4: { static const double d[6] = { 0.5, 0.38, 0.27, 0.18, 0.10, 0.05 };
                      return saw (x) - saw (x + d[j]); }                                                                      // PWM
            default: { static const int m[6] = { 2, 3, 4, 5, 6, 8 };
                      return 0.8 * saw (x) * saw (m[j] * x) + 0.5 * saw (x); }                                                // RING (famiglia 6 usa questo indice 5 sotto)
        }
    }

    // frame spettrali (vocali e metallo): riempie a[k], b[k] (coefficienti di seno e coseno)
    static void spectralFrame (int fam, int j, double* a, double* b)
    {
        for (int k = 1; k <= kMaxH; ++k) { a[k] = 0.0; b[k] = 0.0; }
        if (fam == 2)
        {   // VOCALI: centri dei formanti in numero di armonica (OO, OH, AH, EH, EE, di nuovo AH piu' aperta)
            static const double c1[6] = { 2.0, 3.0, 5.0, 7.0, 3.0, 9.0 }, c2[6] = { 4.0, 6.0, 10.0, 16.0, 24.0, 14.0 };
            for (int k = 1; k <= kMaxH; ++k)
            {
                const double w1 = 1.2 + 0.25 * c1[j], w2 = 1.5 + 0.25 * c2[j];
                const double e1 = (k - c1[j]) / w1, e2 = (k - c2[j]) / w2;
                a[k] = 1.0 * std::exp (-e1 * e1) + 0.8 * std::exp (-e2 * e2) + 0.10 / k;
            }
        }
        else
        {   // METALLO: ampiezze irregolari e fasi sparse, sempre piu' marcate
            const double s = 0.25 + 0.15 * j;
            for (int k = 1; k <= 64; ++k)
            {
                const double amp = std::pow ((double) k, -0.45) * (0.25 + 1.5 * hash01 (k, 7 + j / 2)) ;
                const double th = 6.283185307179586 * s * hash01 (k, 91);
                a[k] = amp * std::cos (th); b[k] = amp * std::sin (th);
            }
        }
    }

    void build()
    {
        static constexpr int kH[kMips] = { 128, 96, 64, 48, 32, 24, 16, 12, 10, 8, 6, 4, 3, 2, 1 };
        data.assign ((size_t) kFrames * kMips * (kTab + 1), 0.0f);
        const int M = 8192;                           // sovracampionamento per analizzare i frame nel tempo
        std::vector<double> sn (kTab), cs (kTab);
        for (int i = 0; i < kTab; ++i) { sn[(size_t) i] = std::sin (6.283185307179586 * i / kTab); cs[(size_t) i] = std::cos (6.283185307179586 * i / kTab); }
        std::vector<double> y ((size_t) M);
        double a[kMaxH + 1], b[kMaxH + 1];
        for (int f = 0; f < kFrames; ++f)
        {
            const int fam = f / 6, j = f % 6;
            if (fam == 2 || fam == 6)
                spectralFrame (fam == 6 ? 6 : 2, j, a, b);
            else
            {
                const int tf = fam == 6 ? 5 : fam;
                for (int i = 0; i < M; ++i) y[(size_t) i] = timeFrame (tf, j, (double) i / M);
                for (int k = 1; k <= kMaxH; ++k)
                {
                    double sa = 0.0, sb = 0.0;
                    for (int i = 0; i < M; ++i)
                    {
                        const size_t idx = (size_t) (((long long) k * i * (kTab / 8)) % (long long) kTab) ;   // M = 4 * kTab: posizione nella tabella dei seni
                        (void) idx;
                        const double ph = 6.283185307179586 * (double) ((long long) k * i % M) / (double) M;
                        sa += y[(size_t) i] * std::sin (ph); sb += y[(size_t) i] * std::cos (ph);
                    }
                    a[k] = 2.0 * sa / M; b[k] = 2.0 * sb / M;
                }
            }
            // normalizza a RMS 0,577 (come una sawtooth) sulle 128 armoniche
            double e = 0.0; for (int k = 1; k <= kMaxH; ++k) e += 0.5 * (a[k] * a[k] + b[k] * b[k]);
            const double g = 0.5774 / std::sqrt (std::max (1.0e-12, e));
            for (int mi = 0; mi < kMips; ++mi)
            {
                float* t = &data[((size_t) f * kMips + (size_t) mi) * (kTab + 1)];
                for (int i = 0; i < kTab; ++i)
                {
                    double s = 0.0;
                    for (int k = 1; k <= kH[mi]; ++k)
                    {
                        const size_t idx = (size_t) ((long long) k * i % kTab);
                        s += a[k] * sn[idx] + b[k] * cs[idx];
                    }
                    t[i] = (float) (g * s);
                }
                t[kTab] = t[0];
            }
        }
    }
};
}
