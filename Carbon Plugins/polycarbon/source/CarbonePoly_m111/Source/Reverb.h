// Riverbero stereo: ingresso mono, 4 diffusori (allpass) e una rete di 8 linee di ritardo con
// matrice di mescolamento di Hadamard (FDN), smorzamento delle alte frequenze in ogni linea e
// leggera modulazione dei ritardi contro le risonanze metalliche. Nessuna dipendenza da JUCE.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace cp
{
class Reverb
{
public:
    static constexpr int kLines = 8;

    void prepare (double sampleRate)
    {
        sr = (float) sampleRate;
        const float scale = sr / 48000.0f;

        static const int base[kLines] = { 1429, 1777, 1973, 2099, 2557, 2963, 3229, 3803 }; // 30..80 ms a 48 kHz
        for (int i = 0; i < kLines; ++i)
        {
            len[(size_t) i] = std::max (16, (int) std::lround ((float) base[i] * scale));
            line[(size_t) i].assign ((size_t) (len[(size_t) i] + 64), 0.0f);
            wr[(size_t) i] = 0;
            lp[(size_t) i] = 0.0f;
            lfoPhase[(size_t) i] = (float) i / (float) kLines;
            lfoRate[(size_t) i] = 0.07f + 0.031f * (float) i;
        }

        static const int apBase[4] = { 142, 107, 379, 277 };
        for (int i = 0; i < 4; ++i)
        {
            apLen[(size_t) i] = std::max (4, (int) std::lround ((float) apBase[i] * scale * 1.5f));
            ap[(size_t) i].assign ((size_t) apLen[(size_t) i], 0.0f);
            apPos[(size_t) i] = 0;
        }
        hpA = 1.0f - std::exp (-6.28318530718f * kLowCutHz / sr);
        hpLp1 = hpLp2 = 0.0f;
        setParams (0.5f, 0.5f);
    }

    void reset()
    {
        for (auto& l : line) std::fill (l.begin(), l.end(), 0.0f);
        for (auto& a : ap) std::fill (a.begin(), a.end(), 0.0f);
        lp.fill (0.0f);
        hpLp1 = hpLp2 = 0.0f;
    }

    // decay: 0..1 -> tempo di riverbero (RT60) da 0,3 s a 12 s; damp: 0..1 -> tagli alle alte da 18 kHz a circa 1,4 kHz
    void setParams (float decay, float damp)
    {
        const float rt = 0.3f * std::pow (40.0f, std::clamp (decay, 0.0f, 1.0f));
        for (int i = 0; i < kLines; ++i)
            gain[(size_t) i] = std::pow (10.0f, -3.0f * (float) len[(size_t) i] / (rt * sr));
        const float fc = 18000.0f * std::pow (0.08f, std::clamp (damp, 0.0f, 1.0f));
        dampA = 1.0f - std::exp (-6.28318530718f * std::min (fc, 0.45f * sr) / sr);
    }

    // un campione mono dentro, due campioni (solo riverbero) fuori
    void process (float in, float& outL, float& outR)
    {
        // taglio delle basse frequenze all'ingresso (12 dB/ottava): il riverbero non fa fango sul basso
        hpLp1 += hpA * (in - hpLp1);
        const float h1 = in - hpLp1;
        hpLp2 += hpA * (h1 - hpLp2);

        // diffusione d'ingresso
        float x = h1 - hpLp2;
        for (int i = 0; i < 4; ++i)
        {
            auto& buf = ap[(size_t) i];
            int& pos = apPos[(size_t) i];
            const float d = buf[(size_t) pos];
            const float y = d - 0.6f * x;
            buf[(size_t) pos] = x + 0.6f * y;
            if (++pos >= apLen[(size_t) i]) pos = 0;
            x = y;
        }

        // lettura delle 8 linee (con piccola modulazione del ritardo)
        std::array<float, kLines> d {};
        for (int i = 0; i < kLines; ++i)
        {
            lfoPhase[(size_t) i] += lfoRate[(size_t) i] / sr;
            if (lfoPhase[(size_t) i] >= 1.0f) lfoPhase[(size_t) i] -= 1.0f;
            const float mod = 6.0f * std::sin (6.28318530718f * lfoPhase[(size_t) i]);
            const int size = (int) line[(size_t) i].size();
            float rp = (float) wr[(size_t) i] - ((float) len[(size_t) i] + mod);
            while (rp < 0.0f) rp += (float) size;
            const int i0 = (int) rp;
            const float fr = rp - (float) i0;
            const int i1 = (i0 + 1) % size;
            d[(size_t) i] = line[(size_t) i][(size_t) i0] * (1.0f - fr) + line[(size_t) i][(size_t) i1] * fr;

            // smorzamento delle alte nel giro di reazione
            lp[(size_t) i] += dampA * (d[(size_t) i] * gain[(size_t) i] - lp[(size_t) i]);
            d[(size_t) i] = lp[(size_t) i];
        }

        // uscita stereo: linee pari a sinistra, dispari a destra
        outL = 0.35f * (d[0] + d[2] - d[4] - d[6]);
        outR = 0.35f * (d[1] + d[3] - d[5] - d[7]);

        // matrice di Hadamard 8x8 (ortogonale: nessun guadagno oltre quello delle linee)
        float a0 = d[0] + d[1], a1 = d[0] - d[1], a2 = d[2] + d[3], a3 = d[2] - d[3];
        float a4 = d[4] + d[5], a5 = d[4] - d[5], a6 = d[6] + d[7], a7 = d[6] - d[7];
        float b0 = a0 + a2, b1 = a1 + a3, b2 = a0 - a2, b3 = a1 - a3;
        float b4 = a4 + a6, b5 = a5 + a7, b6 = a4 - a6, b7 = a5 - a7;
        const float k = 0.35355339f; // 1/sqrt(8)
        const std::array<float, kLines> mixed = { (b0 + b4) * k, (b1 + b5) * k, (b2 + b6) * k, (b3 + b7) * k,
                                                  (b0 - b4) * k, (b1 - b5) * k, (b2 - b6) * k, (b3 - b7) * k };

        for (int i = 0; i < kLines; ++i)
        {
            auto& l = line[(size_t) i];
            l[(size_t) wr[(size_t) i]] = mixed[(size_t) i] + 0.25f * x;
            if (++wr[(size_t) i] >= (int) l.size()) wr[(size_t) i] = 0;
        }
    }

private:
    static constexpr float kLowCutHz = 200.0f;
    float sr = 48000.0f, dampA = 0.5f, hpA = 0.02f, hpLp1 = 0.0f, hpLp2 = 0.0f;
    std::array<int, kLines> len {}, wr {};
    std::array<std::vector<float>, kLines> line;
    std::array<float, kLines> lp {}, gain {}, lfoPhase {}, lfoRate {};
    std::array<int, 4> apLen {}, apPos {};
    std::array<std::vector<float>, 4> ap;
};
} // namespace cp
