#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

// m119: WIDER (jack in basso, fila WHITE). Apre o chiude l'immagine stereo del suono che passa dal master (arpeggio, sequenza, accordi, riverbero):
// 0 = completamente mono, aperto = molto largo. Il basso della tastiera divisa e il sub non passano da qui: arrivano a parte e restano centrali.
// Tecnica M/S: il centro M non cambia mai (la somma mono resta identica, nessun annullamento di fase); il laterale S = stereo gia' presente
// (phaser, flanger, riverbero) piu' un laterale sintetico ottenuto dal centro con un ritardo breve e due passa-tutto. Il laterale sintetico e'
// passa-alto (circa 250 Hz): i bassi restano sempre al centro.
namespace cp
{
class Wider
{
public:
    void prepare (double sr)
    {
        sampleRate = (float) sr;
        dly.assign ((size_t) (0.030 * sr) + 8, 0.0f);
        ap1.assign ((size_t) (0.0043 * sr) + 4, 0.0f);
        ap2.assign ((size_t) (0.0079 * sr) + 4, 0.0f);
        dlyLen = (int) (0.0113 * sr);
        ap1Len = (int) (0.0043 * sr);
        ap2Len = (int) (0.0079 * sr);
        hpA = std::exp (-6.2831853f * 250.0f / sampleRate);
        smoothK = 1.0f - std::exp (-1.0f / (0.015f * sampleRate));
        reset();
    }

    void reset()
    {
        std::fill (dly.begin(), dly.end(), 0.0f);
        std::fill (ap1.begin(), ap1.end(), 0.0f);
        std::fill (ap2.begin(), ap2.end(), 0.0f);
        wi = i1 = i2 = 0; hpX = hpY = 0.0f; wS = 1.0f; wasOn = false;
    }

    // wide < 0: spento (passa tutto invariato). 0..1: apertura.
    void process (float& l, float& r, float wide)
    {
        if (wide < 0.0f && ! wasOn) return;
        const float target = wide < 0.0f ? 1.0f : std::clamp (wide, 0.0f, 1.0f);
        if (wide >= 0.0f && ! wasOn) { wS = target; wasOn = true; }
        wS += (target - wS) * smoothK;
        const bool fading = wide < 0.0f;   // appena tolto il cavo: torna piano all'immagine di prima
        if (fading && std::fabs (wS - 1.0f) < 0.0005f) { wasOn = false; return; }
        if (dly.empty()) return;

        const float m = 0.5f * (l + r), se = 0.5f * (l - r);
        // passa-alto del centro
        const float hpOut = hpA * (hpY + m - hpX);
        hpX = m; hpY = hpOut;
        // ritardo breve + due passa-tutto: decorrelazione
        dly[(size_t) wi] = hpOut;
        int ri = wi - dlyLen; if (ri < 0) ri += (int) dly.size();
        float d = dly[(size_t) ri];
        wi = (wi + 1) % (int) dly.size();
        d = allpass (d, ap1, i1, ap1Len, 0.55f);
        d = allpass (d, ap2, i2, ap2Len, -0.55f);

        const float gExist = std::min (1.0f, 2.0f * wS);   // 0..50%: dal mono all'immagine di prima; oltre: stereo in piu'
        const float gSyn = 0.9f * wS;                      // laterale sintetico
        const float s = gExist * se + gSyn * d;
        const float norm = 1.0f / std::sqrt (1.0f + 0.5f * gSyn * gSyn);   // livello per canale costante
        l = norm * (m + s);
        r = norm * (m - s);
    }

private:
    static float allpass (float x, std::vector<float>& buf, int& idx, int len, float g)
    {
        const float z = buf[(size_t) idx];
        const float y = -g * x + z;
        buf[(size_t) idx] = x + g * y;
        idx = (idx + 1) % std::max (1, len);
        return y;
    }

    std::vector<float> dly, ap1, ap2;
    int wi = 0, i1 = 0, i2 = 0, dlyLen = 1, ap1Len = 1, ap2Len = 1;
    float sampleRate = 44100.0f, hpA = 0.97f, smoothK = 0.002f;
    float hpX = 0.0f, hpY = 0.0f, wS = 1.0f;
    bool wasOn = false;
};
}
