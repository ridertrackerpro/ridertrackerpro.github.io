// Flanger: linea di ritardo corta (0,3 - 4,5 ms) modulata da un LFO lento, con retroazione. Due istanze con LFO opposti = stereo.
// amount 0 = escluso; verso 1 crescono insieme la miscela e la retroazione (comb piu' profondo).
#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace cp
{
class Flanger
{
public:
    void prepare (double sampleRate, float lfoOffset = 0.0f)
    {
        sr = (float) sampleRate;
        buf.assign ((size_t) 1024 + (size_t) (0.006 * sampleRate), 0.0f);
        mask = 0; pos = 0; phase = lfoOffset; fb = 0.0f; amt = 0.0f;
    }

    void setAmount (float a) { target = std::clamp (a, 0.0f, 1.0f); }
    bool active() const { return target > 0.0005f || amt > 0.0005f; }

    float process (float x)
    {
        amt += (target - amt) * 0.002f;                  // passaggio morbido: niente scatti con la mod wheel
        phase += 0.22f / sr;                             // 0,22 Hz
        if (phase >= 1.0f) phase -= 1.0f;
        const float l = 0.5f - 0.5f * std::cos (6.2831853f * phase);
        const float d = (0.0003f + 0.0042f * l) * sr;    // ritardo in campioni
        const int n = (int) buf.size();
        buf[(size_t) pos] = x + fb * (0.7f * amt);
        float rp = (float) pos - d;
        while (rp < 0.0f) rp += (float) n;
        const int i0 = (int) rp;
        const int i1 = (i0 + 1) % n;
        const float fr = rp - (float) i0;
        const float y = buf[(size_t) i0] * (1.0f - fr) + buf[(size_t) i1] * fr;
        fb = y;
        pos = (pos + 1) % n;
        const float mix = 0.5f * amt;
        return (1.0f - mix) * x + mix * y;
    }

private:
    std::vector<float> buf;
    float sr = 48000.0f, target = 0.0f, amt = 0.0f, phase = 0.0f, fb = 0.0f;
    int mask = 0, pos = 0;
};
} // namespace cp
