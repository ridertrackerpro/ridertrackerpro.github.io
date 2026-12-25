// Phaser a 6 stadi (due istanze con LFO opposti = stereo) allpass del primo ordine, LFO sinusoidale lento che spazza 250 Hz - 2,5 kHz, con retroazione.
// amount 0 = escluso; verso 1 crescono insieme la miscela con il segnale a fase ruotata e la retroazione (notch piu' profondi).
#pragma once

#include <algorithm>
#include <cmath>

namespace cp
{
class Phaser
{
public:
    void prepare (double sampleRate, float lfoOffset = 0.0f) // lfoOffset 0..1: sfasamento dell'LFO (0,5 = opposto, per lo stereo)
    {
        sr = (float) sampleRate;
        for (auto& z : zs) z = 0.0f;
        fbState = 0.0f;
        phase = lfoOffset;
        step = 0;
        a = -0.5f;
    }

    void setAmount (float amt) { amount = std::clamp (amt, 0.0f, 1.0f); }
    bool active() const { return amount > 0.0005f; }

    float process (float x)
    {
        if ((step++ & 15) == 0)
        {
            phase += 16.0f * 0.35f / sr;                       // 0,35 Hz
            if (phase >= 1.0f) phase -= 1.0f;
            const float l = 0.5f - 0.5f * std::cos (6.2831853f * phase);   // 0..1, parte dal minimo
            const float f = 250.0f * std::pow (10.0f, l);                  // 250 Hz .. 2,5 kHz
            const float t = std::tan (3.14159265f * std::min (f, 0.45f * sr) / sr);
            a = (t - 1.0f) / (t + 1.0f);
        }
        float s = x + fbState * (0.75f * amount);
        for (auto& z : zs)
        {
            const float y = a * s + z;
            z = s - a * y;
            s = y;
        }
        fbState = s;
        const float mix = 0.5f * amount;
        return (1.0f - mix) * x + mix * s;
    }

private:
    float sr = 48000.0f, amount = 0.0f, a = -0.5f, fbState = 0.0f, phase = 0.0f;
    float zs[6] {};
    unsigned step = 0;
};
} // namespace cp
