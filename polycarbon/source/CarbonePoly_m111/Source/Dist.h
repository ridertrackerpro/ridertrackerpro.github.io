// Distorsione in stile Boss DS-1, modellata sul circuito (analisi ElectroSmash del DS-1):
//   1. passa-alto d'ingresso 33 Hz (C3 47 nF / R5 100 kΩ)
//   2. booster a transistor: guadagno circa 35 dB (56x), saturazione morbida
//   3. stadio op-amp non invertente: guadagno 1 + VR1/R13 (R13 = 4,7 kΩ, VR1 = 100 kΩ = DIST),
//      con C8 = 0,47 µF in serie a R13: la funzione di trasferimento e' (1 + s·C8·(R13+VR1)) / (1 + s·C8·R13),
//      quindi piu' DIST = piu' guadagno anche sui bassi (a DIST minimo i bassi non vengono amplificati)
//   4. R14 = 2,2 kΩ + C10 = 10 nF (circa 7,2 kHz) con due diodi 1N4148 in antiparallelo verso massa:
//      clipping duro, risolto campione per campione con il metodo di Newton (equazione del diodo)
//   5. tono "alla Big Muff": passa-basso 234 Hz e passa-alto 1063 Hz mescolati dal potenziometro TONE
//   6. LEVEL: attenuatore d'uscita
// Il tutto gira a 4x la frequenza di campionamento per evitare aliasing.
// Nessuna dipendenza da JUCE.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>

namespace cp
{
namespace dsp
{
// Biquad passa-basso Butterworth (forma diretta trasposta 2)
struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;

    void setLowpass (double fc, double fs, double q)
    {
        const double w0 = 2.0 * 3.14159265358979323846 * fc / fs;
        const double cw = std::cos (w0), alpha = std::sin (w0) / (2.0 * q);
        const double a0 = 1.0 + alpha;
        b0 = (float) (((1.0 - cw) * 0.5) / a0);
        b1 = (float) ((1.0 - cw) / a0);
        b2 = b0;
        a1 = (float) ((-2.0 * cw) / a0);
        a2 = (float) ((1.0 - alpha) / a0);
    }

    float process (float x)
    {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }
    void reset() { z1 = z2 = 0.0f; }
};

// filtro passa-basso di 8 ordine (4 biquad Butterworth), per sovracampionamento
struct Lowpass8
{
    std::array<Biquad, 4> s;
    void setup (double fc, double fs)
    {
        static const double q[4] = { 0.5097, 0.6013, 0.9000, 2.5629 }; // Butterworth ordine 8
        for (size_t i = 0; i < 4; ++i) s[i].setLowpass (fc, fs, q[i]);
    }
    float process (float x)
    {
        for (auto& b : s) x = b.process (x);
        return x;
    }
    void reset() { for (auto& b : s) b.reset(); }
};
} // namespace dsp

class Ds1
{
public:
    void prepare (double sampleRate)
    {
        sr = (float) sampleRate;
        fs = sr * (float) kOver;
        dt = 1.0f / fs;
        upLp.setup (0.43 * sampleRate, (double) fs);
        downLp.setup (0.43 * sampleRate, (double) fs);

        // costanti del circuito
        const float c8 = 0.47e-6f, r13 = 4.7e3f;
        tauPole = c8 * r13;
        hpA = 1.0f / (1.0f + 2.0f * 3.14159265f * 33.0f * dt);       // passa-alto 33 Hz (approssimazione 1 polo)
        lpToneA = onePoleCoef (234.0f);
        hpToneRc = 1.0f / (2.0f * 3.14159265f * 1063.0f);
        reset();
    }

    void reset()
    {
        upLp.reset(); downLp.reset();
        hpX1 = hpY1 = 0.0f;
        opX1 = opY1 = 0.0f;
        vc = 0.0f;
        toneLp = toneHpX1 = toneHpY1 = 0.0f;
        mix = 0.0f;
    }

    // dist, tone, level: manopole 0..1. on: interruttore.
    float process (float x, bool on, float dist, float tone, float level, float amount = 1.0f)
    {
        // dissolvenza dell'interruttore (5 ms), a CPU zero quando e' spento e silenzioso
        const float target = on ? std::clamp (amount, 0.0f, 1.0f) : 0.0f;
        mix += (target - mix) * (1.0f / (0.005f * sr));
        if (! on && mix < 1.0e-4f)
        {
            mix = 0.0f;
            return x;
        }

        setControls (dist, tone);

        // 4x: zero stuffing + filtro passa-basso, elaborazione, filtro e decimazione
        float out = 0.0f;
        for (int k = 0; k < kOver; ++k)
        {
            const float in = upLp.process (k == 0 ? x * (float) kOver : 0.0f);
            out = downLp.process (core (in, level));
        }

        return x * (1.0f - mix) + out * mix;
    }

    // Guadagno di calibrazione tra segnale del synth e volt del pedale, e ritorno ai livelli del synth.
    static constexpr float kInTrim = 0.006f;   // il fondo scala del synth (1.0) = 6 mV al pedale
    static constexpr float kOutMakeup = 8.0f;  // compensa la perdita di circa 12 dB del controllo di tono

private:
    static constexpr int kOver = 4;

    float onePoleCoef (float hz) const { const float w = 2.0f * 3.14159265f * hz * dt; return w / (1.0f + w); }

    void setControls (float dist, float tone)
    {
        // curva audio del potenziometro (approssimata): corsa progressiva
        const float vr1 = 100.0e3f * dist * dist;
        const float c8 = 0.47e-6f;
        tauZero = c8 * (4.7e3f + vr1);
        toneMix = tone;
    }

    float core (float in, float level)
    {
        // 1. passa-alto d'ingresso
        float v = in * kInTrim;
        {
            const float y = hpA * (hpY1 + v - hpX1);
            hpX1 = v; hpY1 = y;
            v = y;
        }

        // 2. booster a transistor: ~35 dB, saturazione morbida attorno a +-3,5 V
        v = 3.5f * std::tanh (56.0f * v / 3.5f);

        // 3. stadio op-amp: (1 + s*tz) / (1 + s*tp), trasformazione bilineare
        {
            const float kk = 2.0f / dt; // trasformazione bilineare: s = kk (z-1)/(z+1)
            const float n0 = 1.0f + tauZero * kk, n1 = 1.0f - tauZero * kk;
            const float d0 = 1.0f + tauPole * kk, d1 = 1.0f - tauPole * kk;
            const float y = (n0 * v + n1 * opX1 - d1 * opY1) / d0;
            opX1 = v; opY1 = y;
            v = std::clamp (y, -4.0f, 4.0f); // l'op-amp non esce dalla alimentazione
        }

        // 4. R14 + C10 con diodi 1N4148 in antiparallelo (backward Euler + Newton)
        {
            constexpr float r = 2.2e3f, c = 10.0e-9f;
            constexpr float is = 2.52e-9f, nvt = 1.752f * 0.02585f;
            const float gc = c / dt;
            float x = vc;
            for (int it = 0; it < 6; ++it)
            {
                const float e = std::exp (std::clamp (x / nvt, -30.0f, 30.0f));
                const float ei = 1.0f / e;
                const float f = gc * (x - vc) - (v - x) / r + is * (e - ei);
                const float df = gc + 1.0f / r + is / nvt * (e + ei);
                x -= f / df;
            }
            vc = x;
            v = x;
        }

        // 5. tono: LP 234 Hz e HP 1063 Hz mescolati
        {
            toneLp += lpToneA * (v - toneLp);
            const float a = hpToneRc / (hpToneRc + dt);
            const float hp = a * (toneHpY1 + v - toneHpX1);
            toneHpX1 = v; toneHpY1 = hp;
            v = (1.0f - toneMix) * toneLp + toneMix * hp;
        }

        // 6. livello e ritorno ai livelli del synth
        const float lv = 2.0f * level * level;
        return v * lv * kOutMakeup;
    }

    float sr = 44100.0f, fs = 176400.0f, dt = 1.0f / 176400.0f;
    float mix = 0.0f;
    dsp::Lowpass8 upLp, downLp;
    float tauPole = 2.2e-3f, tauZero = 2.2e-3f, hpA = 1.0f, lpToneA = 0.0f, hpToneRc = 1.0e-4f, toneMix = 0.5f;
    float hpX1 = 0, hpY1 = 0, opX1 = 0, opY1 = 0, vc = 0, toneLp = 0, toneHpX1 = 0, toneHpY1 = 0;
};
} // namespace cp
