#pragma once
// DRUMS: kit di 8 suoni nello stile del TR-606 / Behringer RD-6 (cassa, rullante, tom basso, tom alto, hi-hat chiuso, hi-hat aperto,
// piatto, clap), sintetizzati come sul circuito originale (oscillatori che risuonano + rumore), senza campioni.
// Se nella cartella dei campioni c'e' un WAV con il nome del suono, quello sostituisce la sintesi (setSample).
// Nessuna dipendenza da JUCE.
#include <algorithm>
#include <array>
#include <cmath>
#include <atomic>
#include <cstdint>
#include <vector>

namespace cp
{
class DrumKit
{
public:
    enum Id { BD = 0, SD, LT, HT, CH, OH, CY, CP, kSynth, kNum = 40 };   // 0..7 = suoni sintetizzati; 0..39 = posti dei campioni (uno per tasto, 37 tasti)
    static const char* name (int id) { static const char* n[kSynth] = { "BD", "SD", "LT", "HT", "CH", "OH", "CY", "CP" }; return id >= 0 && id < kSynth ? n[id] : ""; }

    // kit: 0 = TR-606 (RD-6), 1 = TR-808, 2 = TR-909, 3 = SAMPLER, 4 = CR-78 (m208)
    static constexpr int kSampler = 3, kCR78 = 4, kKits = 5;
    void setKit (int k) { kitSel = std::clamp (k, 0, kKits - 1); }   // 3 = SAMPLER (solo campioni dell'utente, posto vuoto = muto)
    int getKit() const { return kitSel; }
    void prepare (double sampleRate) { sr = sampleRate; for (auto& v : voice) v = Voice(); for (auto& k : sample) for (auto& s : k) s.clear(); for (auto& k : kickSrc) k.fill (false); kitHas = { false, false, false, false, false }; }
    bool sounding() const { for (const auto& v : voice) if (v.on) return true; return false; }
    void stopAll() { for (auto& v : voice) v.on = false; }

    // un suono suonato da un campione (WAV letto altrove): mono, alla sua frequenza; viene portato a quella del plugin
    void setSample (int kitIx, int id, const std::vector<float>& mono, double srcRate)
    {
        if (id < 0 || id >= kNum || kitIx < 0 || kitIx >= kKits) return;
        std::vector<float> s;
        if (! mono.empty() && srcRate > 0.0)
        {
            const double ratio = srcRate / sr;
            const size_t n = (size_t) std::max (1.0, std::floor ((double) mono.size() / ratio));
            s.resize (n);
            for (size_t i = 0; i < n; ++i)
            {
                const double p = (double) i * ratio; const size_t i0 = (size_t) p; const double f = p - (double) i0;
                const float a = mono[std::min (i0, mono.size() - 1)], b = mono[std::min (i0 + 1, mono.size() - 1)];
                s[i] = a + (float) f * (b - a);
            }
        }
        {   // livello uniforme: ogni campione porta il suo picco a 0.9 (i file caricati hanno volumi molto diversi e di solito piu' bassi del synth)
            float pk = 0.0f;
            for (float v : s) pk = std::max (pk, std::fabs (v));
            if (pk > 1.0e-4f) { const float g = 0.9f / pk; for (float& v : s) v *= g; }
        }
        while (! tryLock()) {}   // dal thread dell'interfaccia: aspetta il suo turno (pochi microsecondi)
        sample[(size_t) kitIx][(size_t) id].swap (s);
        for (auto& v : voice) if (v.kit == kitIx) v.on = false;
        kitHas[(size_t) kitIx] = false;
        for (const auto& x : sample[(size_t) kitIx]) if (! x.empty()) kitHas[(size_t) kitIx] = true;
        unlock();
    }
    // kit SAMPLER: rilasciando il tasto il campione si ferma (sfumatura di 40 ms); gli altri kit restano a colpo singolo
    void releaseGate (int id)
    {
        if (id < 0 || id >= kNum || ! tryLock()) return;
        Voice& v = voice[(size_t) id];
        if (v.on && v.kit == 3) v.gateOff = true;
        unlock();
    }
    bool kitHasSamples (int kitIx) const { return kitIx >= 0 && kitIx < kKits && kitHas[(size_t) kitIx]; }
    // comandi della manopola: attacco, decadimento (s), sustain 0..1, rilascio (s), cutoff 0..1 (0,7 = tutto aperto), intonazione in semitoni
    void setControls (float a, float d, float sus, float r, float cutoff, float semis, float hpf = 0.0f)
    {
        hpCoef (hpf, hpA, hpOpen);   // m197: passa-alto della manopola HPF: 0 = aperto, a fondo corsa ~8 kHz (taglia la cassa, poi il resto)
        atk = std::max (0.0005f, a); dec = std::max (0.005f, d); sust = std::clamp (sus, 0.0f, 1.0f); rel = std::max (0.002f, r);
        pr = std::exp2 (std::clamp (semis, -24.0f, 24.0f) / 12.0f);
        lpCoef (cutoff, lpA, lpOpen);
    }
    // m210: controlli di UN SOLO suono (posto del campione). which: 0 attacco (s), 1 decadimento (s), 2 sustain 0..1, 3 rilascio (s), 4 cutoff 0..1, 5 HPF 0..1.
    // Un suono con un controllo suo ignora il valore generale di quella manopola; gli altri suoni non cambiano.
    void setSlotControl (int id, int which, float v)
    {
        if (id < 0 || id >= kNum || which < 0 || which > 5) return;
        SlotCtl& c = slotCtl[(size_t) id];
        c.set[(size_t) which] = true;
        switch (which)
        {
            case 0: c.atk = std::max (0.0005f, v); break;
            case 1: c.dec = std::max (0.005f, v); break;
            case 2: c.sust = std::clamp (v, 0.0f, 1.0f); break;
            case 3: c.rel = std::max (0.002f, v); break;
            case 4: lpCoef (v, c.lpA, c.lpOpen); break;
            default: hpCoef (v, c.hpA, c.hpOpen); break;
        }
    }
    void clearSlotControls() { for (auto& c : slotCtl) c = SlotCtl(); }
    void setSlotSidechain (int id, float v) { if (id >= 0 && id < kNum) slotCtl[(size_t) id].sc = std::clamp (v, 0.0f, 1.0f); }   // m226
    float slotSidechain (int id) const { return id >= 0 && id < kNum ? slotCtl[(size_t) id].sc : 0.0f; }
    void setVolume (int id, float g) { if (id >= 0 && id < kNum) vol[(size_t) id] = std::clamp (g, 0.0f, 1.5f); }
    float volume (int id) const { return id >= 0 && id < kNum ? vol[(size_t) id] : 1.0f; }
    bool hasSample (int kitIx, int id) const { return id >= 0 && id < kNum && kitIx >= 0 && kitIx < kKits && ! sample[(size_t) kitIx][(size_t) id].empty(); }
    // sidechain: il campione di questo posto ha "kick" nel nome (lo decide chi lo carica)
    void setKickSource (int kitIx, int id, bool on) { if (id >= 0 && id < kNum && kitIx >= 0 && kitIx < kKits) kickSrc[(size_t) kitIx][(size_t) id] = on; }

    // level 0..1 (accento incluso); kitOverride >= 0 = prova di un altro kit dall'interfaccia
    static constexpr int kFx = 6;   // mandate per colpo: riverbero, delay, saturazione, phaser, flanger, wider
    void trigger (int id, float level, int kitOverride = -1, const float* w = nullptr)
    {
        if (id < 0 || id >= kNum) return;
        if (! tryLock()) return;
        const int kt = kitOverride >= 0 ? std::clamp (kitOverride, 0, kKits - 1) : kitSel;
        if (id == CH && ! kitHas[(size_t) kt]) voice[OH].on = false;   // come sul 606: l'hi-hat chiuso spegne quello aperto
        Voice& v = voice[(size_t) id];
        v = Voice();
        v.on = true; v.level = std::clamp (level, 0.0f, 1.4f); v.kit = kt;
        for (int e = 0; e < kFx; ++e) v.w[e] = w != nullptr ? w[e] : 0.0f;
        v.sync = (std::uint32_t) (0x9E3779B9u + (std::uint32_t) id * 7919u + rnd);
        unlock();
    }

    // somma n campioni mono in out, moltiplicati per gain
    // bus (facoltativo) = kFx segnali per gli effetti: ogni suono pesato con le mandate con cui e' stato suonato
    // kickOut (facoltativo) = solo i colpi di campioni "kick" (sorgente del sidechain), prima di filtri e volumi
    void process (float* out, int n, float gain, float (*bus)[32] = nullptr, float* kickOut = nullptr, float duck = 1.0f)
    {
        if (! tryLock()) return;
        for (int i = 0; i < n; ++i)
        {
            float s = 0.0f, ss[kFx] = {}, ky = 0.0f;
            for (int k = 0; k < kNum; ++k)
                if (voice[(size_t) k].on)
                {
                    const int vk = voice[(size_t) k].kit;
                    float y = tick (k);
                    const bool isKick = kickSrc[(size_t) vk][(size_t) k] || (k == BD && sample[(size_t) vk][(size_t) k].empty());
                    if (isKick) { if (kickOut != nullptr) ky += y; }
                    else y *= 1.0f - slotCtl[(size_t) k].sc * (1.0f - duck);   // m226: sidechain PER SUONO: solo i suoni della batteria con la manopola SIDECHAIN (pagina DRUMS) si abbassano sotto la cassa; la cassa e gli altri suoni no
                    s += y;   // m226: sorgente = campioni col nome "kick" + la cassa sintetizzata (BD) di ogni kit
                    for (int e = 0; e < kFx; ++e) ss[e] += y * voice[(size_t) k].w[e];
                }
            if (kickOut != nullptr) kickOut[i] += ky;
            out[i] += s * gain;
            if (bus != nullptr) for (int e = 0; e < kFx; ++e) bus[e][i] += ss[e] * gain;
        }
        unlock();
    }

private:
    struct Voice
    {
        bool on = false;
        double t = 0.0;                       // tempo interno del suono (rallenta quando sustain/release sono lunghi)
        double tw = 0.0;                      // secondi reali dall'attacco
        double ph = 0.0, ph2 = 0.0;           // fasi degli oscillatori
        double sq[6] = { 0, 0, 0, 0, 0, 0 };  // fasi degli oscillatori quadri (hat, piatto)
        float level = 1.0f;
        float hp = 0.0f, lp = 0.0f, bp = 0.0f, nz = 0.0f;   // filtri
        std::uint32_t sync = 1;
        int kit = 0;                          // il kit con cui e' stato suonato
        float w[6] = { 0, 0, 0, 0, 0, 0 };    // mandate agli effetti con cui e' stato suonato
        double fpos = 0.0;                    // posizione nel campione
        bool gateOff = false; double relT = 0.0;   // SAMPLER: tasto rilasciato, il campione si spegne in 40 ms
        float lp1 = 0.0f, lp2 = 0.0f, hp1 = 0.0f, hp2 = 0.0f;   // m210: filtri passa-basso e passa-alto di ogni suono (due poli)
    };
    struct SlotCtl   // m210: controlli propri di un suono (vedi setSlotControl)
    {
        std::array<bool, 6> set {};
        float atk = 0.001f, dec = 0.3f, sust = 0.7f, rel = 0.3f, lpA = 1.0f, hpA = 0.0f;
        bool lpOpen = true, hpOpen = true;
        float sc = 0.0f;   // m226: quanto questo suono si abbassa sotto la cassa (0 = niente, 1 = tutto)
    };
    void lpCoef (float cutoff, float& a, bool& open) const
    {
        const float f = 80.0f * std::pow (250.0f, std::min (1.0f, std::clamp (cutoff, 0.0f, 1.0f) / 0.7f));
        a = 1.0f - std::exp (-6.283185307f * std::min (f, 20000.0f) / (float) sr);
        open = f >= 19000.0f;
    }
    void hpCoef (float hpf, float& a, bool& open) const
    {
        const float h = std::clamp (hpf, 0.0f, 1.0f);
        open = h < 0.02f;
        const float fh = 20.0f * std::pow (400.0f, h);
        a = 1.0f - std::exp (-6.283185307f * std::min (fh, 12000.0f) / (float) sr);
    }
    float A (int id) const { const auto& c = slotCtl[(size_t) id]; return c.set[0] ? c.atk : atk; }
    float D (int id) const { const auto& c = slotCtl[(size_t) id]; return c.set[1] ? c.dec : dec; }
    float S (int id) const { const auto& c = slotCtl[(size_t) id]; return c.set[2] ? c.sust : sust; }
    float R (int id) const { const auto& c = slotCtl[(size_t) id]; return c.set[3] ? c.rel : rel; }

    // 606, 808, 909: cassa {f base, caduta, tempo caduta, decadimento, click}; rullante {tono1, tono2, decad. rumore, livello rumore}
    static constexpr double kBd[3][5] = { { 52.0, 95.0, 0.012, 0.17, 0.25 }, { 46.0, 70.0, 0.030, 0.50, 0.05 }, { 50.0, 150.0, 0.010, 0.30, 0.55 } };
    static constexpr double kSd[3][4] = { { 185.0, 330.0, 0.11, 0.75 }, { 175.0, 330.0, 0.14, 0.55 }, { 190.0, 330.0, 0.19, 1.00 } };
    static constexpr double kTomScale[3] = { 1.0, 0.8, 1.15 }, kTomDec[3] = { 1.0, 1.7, 1.1 };
    static constexpr double kHatScale[3] = { 1.0, 1.0, 1.35 }, kHatDec[3] = { 1.0, 1.0, 0.8 };
    float noise (Voice& v) { v.sync = v.sync * 1664525u + 1013904223u; rnd += 3u; return (float) ((std::int32_t) v.sync) * (1.0f / 2147483648.0f); }
    static float softClip (float x) { return std::tanh (x); }

    // m208: CR-78 (Roland CompuRhythm, 1978), approssimato: cassa tonda e morbida senza click, rullante a rumore sabbioso con un tono,
    // bonghi/conga al posto dei tom (LT = conga bassa, HT = bongo alto), charleston e piatto metallici e sottili, claves al posto del clap.
    float cr78 (int id, Voice& v, double t, bool& alive)
    {
        const double twoPi = 6.283185307179586, dt = 1.0 / sr;
        float y = 0.0f;
        switch (id)
        {
            case BD:
            {
                const double f = 56.0 + 22.0 * std::exp (-t / 0.030);
                v.ph += f * dt * pr; if (v.ph >= 1.0) v.ph -= 1.0;
                const float att = std::min (1.0f, (float) (t / 0.002));   // attacco morbido
                y = softClip (1.3f * (float) std::sin (twoPi * v.ph) * (float) std::exp (-t / 0.30) * att) * 0.9f;
                if (t > 1.5) alive = false;
                break;
            }
            case SD:
            {
                v.ph += (230.0 + 20.0 * std::exp (-t / 0.015)) * dt * pr; if (v.ph >= 1.0) v.ph -= 1.0;
                const float tone = 0.5f * (float) std::sin (twoPi * v.ph) * (float) std::exp (-t / 0.060);
                const float n = noise (v);
                v.hp += 0.20f * (n - v.hp);                 // taglia il basso del rumore
                v.lp += 0.55f * ((n - v.hp) - v.lp);        // e un po' di alto: rumore "sabbioso" a 1,5-5 kHz
                const float snap = v.lp * (float) std::exp (-t / 0.16) * 1.4f;
                y = softClip (1.3f * (tone + snap)) * 0.85f;
                if (t > 0.8) alive = false;
                break;
            }
            case LT: case HT:
            {
                const double f = (id == LT ? 172.0 : 335.0) * (1.0 + 0.22 * std::exp (-t / 0.012));
                v.ph += f * dt * pr; if (v.ph >= 1.0) v.ph -= 1.0;
                const float body = (float) std::sin (twoPi * v.ph) * (float) std::exp (-t / (id == LT ? 0.17 : 0.11));
                const float click = noise (v) * (float) std::exp (-t / 0.0015) * 0.12f;   // colpo di pelle
                y = softClip (1.3f * (body + click)) * 0.85f;
                if (t > 0.7) alive = false;
                break;
            }
            case CH: case OH: case CY:
            {
                static const double fr[6] = { 330.0, 487.0, 592.0, 836.0, 864.0, 1280.0 };   // sei quadre piu' acute di quelle del 606/808: suono secco e sottile
                float m = 0.0f;
                for (int k = 0; k < 6; ++k)
                {
                    v.sq[k] += fr[k] * dt * pr; if (v.sq[k] >= 1.0) v.sq[k] -= 1.0;
                    m += v.sq[k] < 0.5 ? 1.0f : -1.0f;
                }
                m *= (1.0f / 6.0f);
                v.hp += (id == CY ? 0.30f : 0.55f) * (m - v.hp);
                v.lp += 0.6f * ((m - v.hp) - v.lp);
                const double dec = id == CH ? 0.028 : id == OH ? 0.20 : 0.70;
                y = softClip (1.2f * v.lp * 1.5f) * (float) std::exp (-t / dec) * (id == CY ? 0.5f : 0.45f);
                if (t > (id == CY ? 2.0 : 0.9)) alive = false;
                break;
            }
            case CP:
            {   // claves: legno secco, sinusoide acuta e brevissima
                v.ph += 2450.0 * dt * pr; if (v.ph >= 1.0) v.ph -= 1.0;
                const float body = (float) std::sin (twoPi * v.ph) * (float) std::exp (-t / 0.022);
                const float click = noise (v) * (float) std::exp (-t / 0.0008) * 0.25f;
                y = softClip (1.5f * (body + click)) * 0.8f;
                if (t > 0.25) alive = false;
                break;
            }
            default: alive = false; break;
        }
        return y;
    }

    float tick (int id)
    {
        const float y = tickRaw (id);
        Voice& v = voice[(size_t) id];
        const auto& c = slotCtl[(size_t) id];
        const bool lpO = c.set[4] ? c.lpOpen : lpOpen, hpO = c.set[5] ? c.hpOpen : hpOpen;
        const float la = c.set[4] ? c.lpA : lpA, ha = c.set[5] ? c.hpA : hpA;
        float s = y;
        if (! lpO) { v.lp1 += la * (s - v.lp1); v.lp2 += la * (v.lp1 - v.lp2); s = v.lp2; }
        if (! hpO) { v.hp1 += ha * (s - v.hp1); const float s1 = s - v.hp1; v.hp2 += ha * (s1 - v.hp2); s = s1 - v.hp2; }
        return s;
    }

    float tickRaw (int id)
    {
        Voice& v = voice[(size_t) id];
        const int kit = v.kit;
        const double dt = 1.0 / sr;
        float y = 0.0f;
        const auto& smp = sample[(size_t) kit][(size_t) id];
        if (smp.empty() && (kitHas[(size_t) kit] || id >= kSynth || kit == 3)) { v.on = false; return 0.0f; }   // kit a campioni: il posto vuoto tace
        if (! smp.empty())
        {
            if (v.fpos >= (double) smp.size() - 1.0) { v.on = false; return 0.0f; }
            const size_t i0 = (size_t) v.fpos; const float fr = (float) (v.fpos - (double) i0);
            y = smp[i0] + fr * (smp[i0 + 1] - smp[i0]);   // l'intonazione sposta la velocita' di lettura: il tono cambia
            v.fpos += pr;
            float g = env (id, v.tw, (double) smp.size() / sr / std::max (0.05f, pr));   // il campione suona intero, poi la coda
            if (v.gateOff) { g *= std::max (0.0f, 1.0f - (float) (v.relT / 0.04)); v.relT += dt; if (v.relT >= 0.04) { v.on = false; return 0.0f; } }   // tasto rilasciato (kit SAMPLER)
            v.tw += dt;
            return y * v.level * vol[(size_t) id] * g;
        }
        const double t = v.t;
        const double twoPi = 6.283185307179586;
        if (kit == kCR78) { bool alive = true; y = cr78 (id, v, t, alive); if (! alive) v.on = false; }   // m208: kit CR-78 sintetizzato
        else switch (id)
        {
            case BD:
            {   // sinusoide con caduta d'intonazione veloce + click d'attacco, decadimento ~0,25 s
                const double f = kBd[kit][0] + kBd[kit][1] * std::exp (-t / kBd[kit][2]);
                v.ph += f * dt * pr; if (v.ph >= 1.0) v.ph -= 1.0;
                const float body = (float) std::sin (twoPi * v.ph) * (float) std::exp (-t / kBd[kit][3]);
                const float click = noise (v) * (float) std::exp (-t / 0.0015) * kBd[kit][4];
                y = softClip (1.6f * (body + click)) * 0.9f;
                if (t > 1.6) v.on = false;
                break;
            }
            case SD:
            {   // due toni (circa 185 e 330 Hz) + rumore filtrato che schiocca
                v.ph += (kSd[kit][0] + 25.0 * std::exp (-t / 0.012)) * dt * pr; if (v.ph >= 1.0) v.ph -= 1.0;
                v.ph2 += (kSd[kit][1] + 40.0 * std::exp (-t / 0.010)) * dt * pr; if (v.ph2 >= 1.0) v.ph2 -= 1.0;
                const float tone = 0.55f * (float) std::sin (twoPi * v.ph) * (float) std::exp (-t / 0.075)
                                 + 0.35f * (float) std::sin (twoPi * v.ph2) * (float) std::exp (-t / 0.045);
                const float n = noise (v);
                v.hp += 0.55f * (n - v.hp);              // passa-alto: tolgo il basso dal rumore
                const float hpN = n - v.hp;
                const float snap = hpN * (float) std::exp (-t / kSd[kit][2]) * kSd[kit][3];
                y = softClip (1.3f * (tone + snap)) * 0.85f;
                if (t > 0.6) v.on = false;
                break;
            }
            case LT: case HT:
            {   // tom: sinusoide che scende, piu' un breve colpetto
                const double f0 = (id == LT ? 98.0 : 165.0) * kTomScale[kit];
                const double f = f0 * (1.0 + 0.55 * std::exp (-t / 0.028));
                v.ph += f * dt * pr; if (v.ph >= 1.0) v.ph -= 1.0;
                const float body = (float) std::sin (twoPi * v.ph) * (float) std::exp (-t / (id == LT ? 0.26 : 0.20) * kTomDec[kit]);
                const float click = noise (v) * (float) std::exp (-t / 0.002) * 0.15f;
                y = softClip (1.4f * (body + click)) * 0.85f;
                if (t > 0.9) v.on = false;
                break;
            }
            case CH: case OH: case CY:
            {   // sei oscillatori quadri non armonici -> passa-alto -> inviluppo: cosi' suonano gli hat del 606/808
                static const double fr[6] = { 205.3, 304.4, 369.6, 522.7, 540.0, 800.0 };
                const double sc = kHatScale[kit];
                float m = 0.0f;
                for (int k = 0; k < 6; ++k)
                {
                    v.sq[k] += fr[k] * sc * dt * pr; if (v.sq[k] >= 1.0) v.sq[k] -= 1.0;
                    m += v.sq[k] < 0.5 ? 1.0f : -1.0f;
                }
                m *= (1.0f / 6.0f);
                const float a = id == CY ? 0.22f : 0.32f;   // passa-alto di primo ordine, piu' basso per il piatto
                v.hp += (id == CY ? 0.28f : 0.45f) * (m - v.hp);
                float h = m - v.hp;
                v.lp += 0.5f * (h - v.lp);                   // un po' di smussatura
                h = v.lp * 1.6f;
                const double dec = (id == CH ? 0.040 : id == OH ? 0.26 : 0.85) * kHatDec[kit];
                const float env = (float) std::exp (-t / dec);
                y = softClip (1.2f * h) * env * (id == CY ? 0.55f : 0.5f) + a * 0.0f;
                if (t > (id == CY ? 2.2 : 1.0)) v.on = false;
                break;
            }
            case CP:
            {   // clap: quattro scoppi di rumore a ~10 ms l'uno dall'altro + coda, filtrati attorno a 1,2 kHz
                const double b[4] = { 0.0, 0.011, 0.022, 0.033 };
                float env = 0.0f;
                for (int k = 0; k < 4; ++k)
                    if (t >= b[k] && (k == 3 || t < b[k + 1] + 0.004)) env = std::max (env, (float) std::exp (-(t - b[k]) / (k == 3 ? 0.075 : 0.004)));
                const float n = noise (v);
                const float f = 0.19f, q = 0.45f;            // filtro a variabili di stato (passa-banda ~1,2 kHz)
                v.lp += f * v.bp;
                const float hpv = n - v.lp - q * v.bp;
                v.bp += f * hpv;
                y = softClip (2.2f * v.bp) * env * 0.9f;
                if (t > 0.6) v.on = false;
                break;
            }
            default: v.on = false; break;
        }
        // la lunghezza del suono la decidono le manopole: con sustain alto il corpo del suono resta in vita (il tempo interno rallenta
        // dopo l'attacco), col release lungo si spegne piano. Dopo 12 s il suono finisce comunque.
        const double gateK = std::max (gateOf (id), (double) D (id));
        const double rate = v.tw < gateK ? (v.t < 0.02 ? 1.0 : 1.0 - 0.95 * (double) S (id)) : 1.0 / (1.0 + 3.0 * (double) R (id));
        const float g = env (id, v.tw, gateK);
        v.tw += dt; v.t += dt * rate;
        if (v.tw > 12.0) v.on = false;
        return y * v.level * vol[(size_t) id] * g;
    }

    std::array<bool, 5> kitHas { false, false, false, false, false };
    int kitSel = 0;
    std::atomic_flag lk = ATOMIC_FLAG_INIT;   // blocco breve tra audio e interfaccia (caricare/suonare un campione dal mouse)
    bool tryLock() { for (int i = 0; i < 2000; ++i) if (! lk.test_and_set (std::memory_order_acquire)) return true; return false; }
    void unlock() { lk.clear (std::memory_order_release); }
    double sr = 48000.0;
    std::array<Voice, kNum> voice {};
    std::array<std::array<std::vector<float>, kNum>, 5> sample {};   // [kit][suono]: se c'e' il campione suona quello, altrimenti la sintesi
    std::array<std::array<bool, kNum>, 5> kickSrc {};                // [kit][suono]: campione "kick" = sorgente del sidechain
    float atk = 0.001f, dec = 0.3f, sust = 0.7f, rel = 0.3f, pr = 1.0f, lpA = 1.0f;
    std::array<SlotCtl, kNum> slotCtl {};
    bool lpOpen = true;
    float hpA = 0.0f;
    bool hpOpen = true;
    static double gateOf (int id) { static const double gate[kSynth] = { 0.25, 0.15, 0.25, 0.2, 0.04, 0.26, 0.85, 0.15 }; return id >= 0 && id < kSynth ? gate[id] : 0.5; }
    float env (int id, double t, double gateTime) const
    {
        const double gate[1] = { gateTime };
        const float sus = S (id);
        const float a = (float) std::min (1.0, t / A (id));
        const float d = sus + (1.0f - sus) * (float) std::exp (-t / D (id));
        const float r = t > gate[0] ? (float) std::exp (-(t - gate[0]) / R (id)) : 1.0f;
        return a * d * r;
    }
    std::array<float, kNum> vol = [] { std::array<float, kNum> a {}; a.fill (1.0f); return a; }();
    std::uint32_t rnd = 1;
};
}
