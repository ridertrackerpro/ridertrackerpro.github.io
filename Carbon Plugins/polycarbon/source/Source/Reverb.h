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
        inG = inGT = modG = 1.0f; freeze = false;
    }

    // decay: 0..1 -> tempo di riverbero (RT60) continuo da 0,3 s a 30 s (esponenziale: 0,3 * 100^x); damp: 0..1 -> tagli alle alte da 18 kHz a circa 1,4 kHz
    void setParams (float decay, float damp)
    {
        const float x = std::clamp (decay, 0.0f, 1.0f);
        const float rt = 0.3f * std::pow (100.0f, x);
        for (int i = 0; i < kLines; ++i)
            gain[(size_t) i] = std::pow (10.0f, -3.0f * (float) len[(size_t) i] / (rt * sr));
        const float fc = 18000.0f * std::pow (0.08f, std::clamp (damp, 0.0f, 1.0f));
        dampA = 1.0f - std::exp (-6.28318530718f * std::min (fc, 0.45f * sr) / sr);
    }

    // FREEZE (copia congelata del riverbero): guadagno 1, nessuno smorzamento ne' modulazione, ingresso chiuso. Si usa su una copia dello stato
    // (reverbF = reverb) e non si chiama piu' setParams: la coda gira per sempre.
    void holdForever()
    {
        freeze = true; inGT = 0.0f;
        gain.fill (1.0f);
        dampA = 1.0f;
    }

    // un campione mono dentro, due campioni (solo riverbero) fuori
    void process (float in, float& outL, float& outR)
    {
        inG += (inGT - inG) * (1.0f / (0.02f * sr));   // freeze: l'ingresso si chiude in 20 ms
        modG += ((freeze ? 0.0f : 1.0f) - modG) * (1.0f / (0.15f * sr));   // freeze: la modulazione dei ritardi si spegne (l'interpolazione farebbe perdere gli alti)
        if (modG < 1.0e-4f) modG = 0.0f;
        in *= inG;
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
            const float mod = modG * 6.0f * std::sin (6.28318530718f * lfoPhase[(size_t) i]);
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

    // PRESET: stato completo (serve a salvare un riverbero congelato)
    void exportState (std::vector<float>& o) const
    {
        o.push_back (sr); o.push_back (dampA); o.push_back (hpA); o.push_back (hpLp1); o.push_back (hpLp2); o.push_back (freeze ? 1.0f : 0.0f);
        o.push_back (inG); o.push_back (inGT); o.push_back (modG);
        for (int i = 0; i < kLines; ++i)
        {
            o.push_back ((float) len[(size_t) i]); o.push_back ((float) wr[(size_t) i]); o.push_back (lp[(size_t) i]); o.push_back (gain[(size_t) i]);
            o.push_back (lfoPhase[(size_t) i]); o.push_back (lfoRate[(size_t) i]); o.push_back ((float) line[(size_t) i].size());
            o.insert (o.end(), line[(size_t) i].begin(), line[(size_t) i].end());
        }
        for (int i = 0; i < 4; ++i)
        {
            o.push_back ((float) apLen[(size_t) i]); o.push_back ((float) apPos[(size_t) i]); o.push_back ((float) ap[(size_t) i].size());
            o.insert (o.end(), ap[(size_t) i].begin(), ap[(size_t) i].end());
        }
    }
    bool importState (const std::vector<float>& s, size_t& i)
    {
        auto get = [&] (float& v) { if (i >= s.size()) return false; v = s[i++]; return true; };
        float t = 0.0f;
        if (! get (sr) || ! get (dampA) || ! get (hpA) || ! get (hpLp1) || ! get (hpLp2) || ! get (t)) return false;
        freeze = t > 0.5f;
        if (! get (inG) || ! get (inGT) || ! get (modG)) return false;
        for (int k = 0; k < kLines; ++k)
        {
            float a = 0, b = 0, n = 0;
            if (! get (a) || ! get (b) || ! get (lp[(size_t) k]) || ! get (gain[(size_t) k]) || ! get (lfoPhase[(size_t) k]) || ! get (lfoRate[(size_t) k]) || ! get (n)) return false;
            len[(size_t) k] = (int) a; wr[(size_t) k] = (int) b;
            if (i + (size_t) n > s.size()) return false;
            line[(size_t) k].assign (s.begin() + (std::ptrdiff_t) i, s.begin() + (std::ptrdiff_t) (i + (size_t) n)); i += (size_t) n;
        }
        for (int k = 0; k < 4; ++k)
        {
            float a = 0, b = 0, n = 0;
            if (! get (a) || ! get (b) || ! get (n)) return false;
            apLen[(size_t) k] = (int) a; apPos[(size_t) k] = (int) b;
            if (i + (size_t) n > s.size()) return false;
            ap[(size_t) k].assign (s.begin() + (std::ptrdiff_t) i, s.begin() + (std::ptrdiff_t) (i + (size_t) n)); i += (size_t) n;
        }
        return true;
    }

private:
    static constexpr float kLowCutHz = 200.0f;
    float sr = 48000.0f, dampA = 0.5f, hpA = 0.02f, hpLp1 = 0.0f, hpLp2 = 0.0f;
    bool freeze = false;
    float inG = 1.0f, inGT = 1.0f, modG = 1.0f;
    std::array<int, kLines> len {}, wr {};
    std::array<std::vector<float>, kLines> line;
    std::array<float, kLines> lp {}, gain {}, lfoPhase {}, lfoRate {};
    std::array<int, 4> apLen {}, apPos {};
    std::array<std::vector<float>, 4> ap;
};
} // namespace cp
