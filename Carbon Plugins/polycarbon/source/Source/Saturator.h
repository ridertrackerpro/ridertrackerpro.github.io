// Saturatore di armoniche (jack 7). Stile "valvola calda": curva tanh asimmetrica (armoniche pari + dispari), drive indipendente dal
// livello (il segnale e' normalizzato col proprio inviluppo prima della curva e riportato al livello dopo), livello compensato
// automaticamente come fa il Drive di FabFilter Saturn, 4x oversampling contro l'aliasing, taglio degli alti generati (~10 kHz).
// amount 0 = trasparente (uscita == ingresso), 1 = saturazione piena.
#pragma once
#include "Dist.h"
#include <algorithm>
#include <cmath>

namespace cp
{
class Saturator
{
public:
    void prepare (double sampleRate)
    {
        sr = (float) sampleRate;
        upLp.setup (0.43 * sampleRate, sampleRate * 4.0);
        downLp.setup (0.43 * sampleRate, sampleRate * 4.0);
        dec = (float) std::exp (-1.0 / (0.08 * sampleRate));   // inseguitore di picco: rilascio ~80 ms
        lpA = 1.0f - (float) std::exp (-2.0 * 3.14159265358979 * 10000.0 / sampleRate); // taglia gli alti generati sopra ~10 kHz
        for (int i = 0; i <= kTab; ++i) comp[i] = computeComp ((float) i / (float) kTab);
        reset();
    }
    void reset() { upLp.reset(); downLp.reset(); x1 = y1 = env = lp = 0.0f; }

    static float driveOf (float a) { return 14.0f * a * a; }  // 0 .. 14 (da lineare a quasi onda quadra)
    static float biasOf (float a)  { return 0.5f * std::min (1.0f, a * 2.0f); } // asimmetria: armoniche pari
    // curva su segnale normalizzato (picco ~1); guadagno piccolo-segnale 1, cosi' a amount 0 non cambia nulla
    static float shape (float u, float g, float b)
    {
        const float tb = std::tanh (b), s2 = 1.0f - tb * tb;
        if (g < 0.02f) return u;
        return (std::tanh (g * u + b) - tb) / (g * s2);
    }

    float process (float x, float a)
    {
        if (a < 0.0005f) { reset(); return x; }
        const float g = driveOf (a), b = biasOf (a), makeup = compAt (a);
        env = std::max (std::fabs (x), env * dec);
        const float e = std::max (env, 0.01f);
        float y = 0.0f;
        for (int j = 0; j < 4; ++j)
        {
            const float in = upLp.process (j == 0 ? x * 4.0f : 0.0f);
            y = downLp.process (e * shape (in / e, g, b) * makeup);
        }
        lp += lpA * (y - lp);                                  // alti generati addolciti
        const float hp = lp - x1 + 0.995f * y1;                // toglie la continua dell'asimmetria
        x1 = lp; y1 = hp;
        return hp;
    }

private:
    static constexpr int kTab = 32;
    float comp[kTab + 1] = {};
    float compAt (float a) const
    {
        const float p = std::min (1.0f, a) * (float) kTab;
        const int i = std::min (kTab - 1, (int) p);
        return comp[i] + (comp[i + 1] - comp[i]) * (p - (float) i);
    }
    // makeup che riporta il livello RMS di una sinusoide uguale a quello d'ingresso (compensazione automatica del drive)
    static float computeComp (float a)
    {
        const float g = driveOf (a), b = biasOf (a);
        double s = 0.0, m = 0.0; const int N = 2048;
        for (int i = 0; i < N; ++i)
        {
            const float u = std::sin (6.283185307f * (float) i / (float) N);
            const float y = shape (u, g, b);
            s += y; m += (double) y * y;
        }
        s /= N; m = m / N - s * s;                               // senza continua
        return m > 1.0e-9 ? (float) std::sqrt (0.5 / m) : 1.0f;
    }

    dsp::Lowpass8 upLp, downLp;
    float sr = 44100.0f, dec = 0.999f, lpA = 0.5f;
    float x1 = 0.0f, y1 = 0.0f, env = 0.0f, lp = 0.0f;
};
} // namespace cp
