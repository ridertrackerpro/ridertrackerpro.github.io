// PolyCarbon - motore sonoro (nessuna dipendenza da JUCE, testabile da solo)
// 8 voci, 2 VCO, HPF -> LPF, EG1 (delay-attack-release), EG2 (hold-attack-decay-sustain-release),
// MG, delay a stile BBD. Struttura dei controlli ricavata dal manuale di Twenty Engine.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>
#include "Dist.h"

namespace cp
{
constexpr float kPi = 3.14159265358979323846f;
constexpr float kTwoPi = 6.28318530717958647692f;
constexpr int kNumVoices = 8;

// Tutti i valori "knob" sono 0..1, come i potenziometri del pannello.
struct EngineParams
{
    // VCO 1
    int vco1Wave = 0;       // 0 saw, 1 sine, 2 super saw, 3 saw + sub
    float vco1Pw = 0.0f;
    int vco1Scale = 2;      // 0..3 = 32', 16', 8', 4'
    float porta = 0.0f;
    // VCO 2
    int vco2Wave = 1;       // 0 triangolo, 1 sawtooth, 2 pulse (PW), 3 pulse + saw
    float vco2Pitch = 0.5f; // 0.5 = intonato, estremi = +-5 semitoni
    int vco2Scale = 2;      // 0..3 = 32', 16', 8', 4'
    float tune = 0.5f;      // 0.5 = centro, +-100 cent
    // Mixer
    float mixVco1 = 0.8f;
    float mixVco2 = 0.5f;
    // Filtri
    float hpfCut = 0.0f, hpfPeak = 0.0f;
    float lpfCut = 0.7f, lpfPeak = 0.2f;
    // Modulazioni
    float fmMg = 0.0f, fmEg1 = 0.0f;
    float hpfModMg = 0.0f, hpfModEg2 = 0.0f;
    float lpfModMg = 0.0f, lpfModEg2 = 0.3f;
    // MG
    float mgWave = 0.0f, mgFreq = 0.3f;
    // EG 1
    float eg1Delay = 0.0f, eg1Attack = 0.1f, eg1Release = 0.3f;
    // EG 2
    float eg2Hold = 0.0f, eg2Attack = 0.02f, eg2Decay = 0.5f, eg2Sustain = 0.7f, eg2Release = 0.3f;
    // Master
    float volume = 0.7f;
    // Delay
    float delayTime = 0.4f, delayFb = 0.3f, delayWow = 0.2f, delayTone = 0.6f, delayAmt = 0.0f;
    // Distorsione stile Boss DS-1 (prima del delay)
    int distOn = 0;
    float distAmt = 1.0f;   // quanta distorsione entra (il master effetti la apre piano piano)
    float distDrive = 0.5f, distTone = 0.5f, distLevel = 0.5f;
    // Riverbero (gestito dal processore, il motore lo ignora)
    float reverbDecay = 0.5f, reverbDamp = 0.5f, reverbAmt = 0.0f;
    // ESP del Korg: potenziometro 5 = master degli effetti (0 = chiusi), pagina dei potenziometri 1-4
    float espFx = 0.0f;
    int espPage = 0;
    // Accordi e arpeggiatore (gestiti dal processore, il motore li ignora)
    int chordMode = 0;      // 0 off, 1 on: un tasto = un accordo
    int chordType = 1;      // vedi Chords.h
    int chordSpread = 2;    // 0..3 = apertura su 1..4 ottave
    int chordOct = 3;       // posizione dell'accordo: indice 0..6 = -3..+3 ottave (3 = nessuno spostamento)
    int arpShift = 3;       // posizione dell'arpeggio: indice 0..6 = -3..+3 ottave (3 = nessuno spostamento)
    int playMode = 0;       // 0 poly, 1 arp, 2 latch
    int arpOrder = 3;       // 0 pedal, 1 pedal walk, 2 variant, 3 phrase
    int arpOct = 1;         // 0..3 = 1..4 ottave di estensione
    int arpLen = 2;         // indice in arpLenFromIndex: 0..9 = 3,4,5,6,7,8,9,10,12,16 passi (2 = 5, come 4ware)
    int arpSeq = 0;         // variazione dell'ordine delle note (0 = originale)
    int arpDiv = 1;         // 0 1/8, 1 1/16, 2 1/16T, 3 1/32
    int arpSync = 1;        // 0 free, 1 host
    int arpTarget = 0;      // 0 entrambi i VCO, 1 arpeggio su VCO2 + accordo su VCO1
    float arpTempo = 0.44f; // BPM liberi (quando sync = free): 40 + 200 * x
};

inline float knobTime (float x, float tmin, float tmax)
{
    x = std::clamp (x, 0.0f, 1.0f);
    return tmin * std::pow (tmax / tmin, x);
}

inline float scaleMult (int s)
{
    static const float m[4] = { 0.25f, 0.5f, 1.0f, 2.0f }; // 32', 16', 8', 4'
    return m[std::clamp (s, 0, 3)];
}

// Zona "intonata" al centro, poi pochi cent di battimento, estremi esattamente +-5 semitoni.
inline float vco2PitchSemitones (float x)
{
    const float u = (std::clamp (x, 0.0f, 1.0f) - 0.5f) * 2.0f;
    const float a = std::fabs (u);
    const float dz = 0.06f;
    if (a < dz)
        return 0.0f;
    const float v = (a - dz) / (1.0f - dz);
    const float cents = 500.0f * v * v * v;
    return (u < 0.0f ? -1.0f : 1.0f) * cents / 100.0f;
}

inline float polyBlep (float t, float dt)
{
    if (t < dt)
    {
        t /= dt;
        return t + t - t * t - 1.0f;
    }
    if (t > 1.0f - dt)
    {
        t = (t - 1.0f) / dt;
        return t * t + t + t + 1.0f;
    }
    return 0.0f;
}

inline float triAligned (float ph) // 0 a fase 0, sale, come un seno
{
    if (ph < 0.25f) return 4.0f * ph;
    if (ph < 0.75f) return 2.0f - 4.0f * ph;
    return 4.0f * ph - 4.0f;
}

struct Rng
{
    uint32_t s = 2463534242u;
    float next() // -1..1
    {
        s ^= s << 13;
        s ^= s >> 17;
        s ^= s << 5;
        return (float) (s & 0xFFFFFFu) / 8388608.0f - 1.0f;
    }
};

// Filtro a variabile di stato (TPT) con saturazione sugli stati: a PEAK massimo
// autooscilla ma resta limitato.
struct SVF
{
    float s1 = 0.0f, s2 = 0.0f;
    inline void process (float x, float g, float k, float& lp, float& hp)
    {
        const float hpv = (x - (k + g) * s1 - s2) / (1.0f + g * (g + k));
        const float bp = g * hpv + s1;
        constexpr float T = 4.0f; // soglia di saturazione degli stati: lascia salire la risonanza
        s1 = T * std::tanh ((g * hpv + bp) / T);
        const float lpv = g * bp + s2;
        s2 = T * std::tanh ((g * bp + lpv) / T);
        lp = lpv;
        hp = hpv;
    }
    void reset() { s1 = s2 = 0.0f; }
};

// EG 1: delay - attack - (sustain a livello pieno) - release
struct Env1
{
    enum Stage { Idle, Delay, Attack, Sustain, Release };
    Stage st = Idle;
    float level = 0.0f, timer = 0.0f;

    void gateOn() { st = Delay; timer = 0.0f; }
    void gateOff() { if (st != Idle) st = Release; }

    float process (float delayS, float attackS, float releaseS, float sr)
    {
        switch (st)
        {
            case Idle: return 0.0f;
            case Delay:
                timer += 1.0f / sr;
                if (timer >= delayS) st = Attack;
                break;
            case Attack:
                level += 1.0f / (attackS * sr);
                if (level >= 1.0f) { level = 1.0f; st = Sustain; }
                break;
            case Sustain: level = 1.0f; break;
            case Release:
                level *= std::exp (-1.0f / ((releaseS * 0.25f) * sr));
                if (level < 1.0e-4f) { level = 0.0f; st = Idle; }
                break;
        }
        return level;
    }
};

// EG 2: attack - decay - sustain - release (comanda il VCA e i filtri).
// L'HOLD non e' uno stadio dell'inviluppo: estende il gate dopo il rilascio del tasto (vedi Voice/noteOff).
struct Env2
{
    enum Stage { Idle, Attack, Decay, Sustain, Release };
    Stage st = Idle;
    float level = 0.0f;

    void gateOn() { st = Attack; }
    void gateOff() { if (st != Idle) st = Release; }

    float process (float attackS, float decayS, float sus, float releaseS, float sr)
    {
        switch (st)
        {
            case Idle: return 0.0f;
            case Attack:
                level += 1.0f / (attackS * sr);
                if (level >= 1.0f) { level = 1.0f; st = Decay; }
                break;
            case Decay:
                level += (sus - level) * (1.0f - std::exp (-1.0f / ((decayS * 0.25f) * sr)));
                if (std::fabs (level - sus) < 1.0e-4f) st = Sustain;
                break;
            case Sustain:
                level += (sus - level) * 0.01f; // segue la manopola senza scatti
                break;
            case Release:
                level *= std::exp (-1.0f / ((releaseS * 0.25f) * sr));
                if (level < 1.0e-4f) { level = 0.0f; st = Idle; }
                break;
        }
        return level;
    }
};

struct Voice
{
    bool active = false, gate = false;
    int mask = 3;             // bit0 = VCO1, bit1 = VCO2
    int tag = 0;              // 0 = nota normale; altrimenti proprietario (tasto accordo / arpeggio)
    bool ignoreHold = false;  // le note dell'arpeggio non seguono HOLD
    bool holding = false, latched = false; // gate EG2 esteso dopo il rilascio del tasto
    float holdLeft = 0.0f;
    float glideSec = 0.0f;                     // Multibend: durata della piega verso il nuovo pitch
    float drift1 = 0.0f, drift2 = 0.0f;        // deriva lenta dei due VCO (cent)
    float driftT1 = 0.0f, driftT2 = 0.0f, driftTimer = 0.0f;
    int note = -1;
    uint64_t age = 0;
    float freq = 440.0f, target = 440.0f;
    float ph1 = 0.0f, ph2 = 0.0f;
    Env1 e1;
    Env2 e2;
    SVF hpf, lpf;
    std::array<float, 4> ssPh {};  // fasi delle 4 saw scordate della Super Saw
    float subPh = 0.0f;            // fase del sub (un'ottava sotto) di Saw + Sub
    Rng rng;
};

class SynthEngine
{
public:
    void prepare (double sampleRate)
    {
        sr = (float) sampleRate;
        dist.prepare (sampleRate);
        delayBuf.assign ((size_t) (sr * 2.0f) + 8, 0.0f);
        delayWrite = 0;
        allSoundOff();
        for (size_t i = 0; i < voices.size(); ++i)
            voices[i].rng.s = 2463534242u + (uint32_t) i * 7919u;
    }

    void setParams (const EngineParams& p) { params = p; }

    // HOLD: come un release in piu': 0 = nessuna estensione, fino a ~20 s dopo il rilascio del tasto;
    // manopola al massimo = come se il tasto restasse premuto: il suono non si ferma mai
    // (si sciolgono solo abbassando HOLD, con All Notes Off o quando le 8 voci servono per nuove note).
    static constexpr float kLatchAt = 0.98f;
    static float holdSeconds (float k)
    {
        const float x = std::clamp (k / kLatchAt, 0.0f, 1.0f);
        const float t = 20.0f * x * x;
        return t < 0.005f ? 0.0f : t;
    }
    static void releaseHeld (Voice& v)
    {
        v.holding = v.latched = false;
        v.holdLeft = 0.0f;
        v.e2.gateOff();
    }

    void noteOn (int note, float velocity, int mask = 3, int tag = 0, bool ignoreHold = false)
    {

        const float f = 440.0f * std::exp2 ((float) (note - 69) / 12.0f);

        // HOLD al massimo: la nota resta per sempre. Se la stessa nota e' gia' tenuta, si riusa la sua voce.
        for (auto& o : voices)
            if (tag == 0 && o.active && o.latched && o.tag == 0 && o.note == note)
            {
                o.holding = o.latched = false;
                o.gate = true;
                o.target = o.freq = f;
                o.glideSec = 0.0f;
                o.age = ++counter;
                o.e1.gateOn();
                o.e2.gateOn();
                return;
            }

        // Multibend (come pedal steel): con PORTAMENTO alzato, un tasto suonato legato entro 2 semitoni
        // da una nota tenuta non apre una voce nuova: la nota tenuta si piega verso il nuovo pitch.
        // Tasto morbido = piega lenta (fino a 2.5 s), tasto duro = piega veloce.
        if (tag == 0 && mask == 3 && params.porta > 0.001f)
            for (auto& o : voices)
                if (o.active && o.gate && o.tag == 0 && o.note != note && std::abs (o.note - note) <= 2)
                {
                    o.note = note;
                    o.target = f;
                    o.glideSec = std::max (0.005f, 2.5f * (1.0f - std::clamp (velocity, 0.0f, 1.0f)) * params.porta);
                    return;
                }

        Voice* v = allocate();
        const bool stolen = v->active;
        v->note = note;
        v->mask = mask;
        v->tag = tag;
        v->ignoreHold = ignoreHold;
        v->gate = true;
        v->holding = v->latched = false;
        v->age = ++counter;
        v->target = f;
        v->freq = f;
        v->glideSec = 0.0f;
        if (! stolen)
        {
            v->ph1 = v->ph2 = 0.0f;
            v->hpf.reset();
            v->lpf.reset();
            v->ssPh = { 0.13f, 0.37f, 0.61f, 0.83f };
            v->subPh = 0.0f;
            v->e1.level = 0.0f;
            v->e2.level = 0.0f;
        }
        v->e1.gateOn();
        v->e2.gateOn();
        v->active = true;
    }

    void noteOff (int note, int tag = 0)
    {
        for (auto& v : voices)
            if (v.active && v.gate && v.note == note && v.tag == tag)
                releaseVoice (v);
    }

    // Rilascia tutte le note di un proprietario (tasto accordo, arpeggio...)
    void releaseTag (int tag)
    {
        for (auto& v : voices)
            if (v.active && v.gate && v.tag == tag)
                releaseVoice (v);
    }

    void releaseVoice (Voice& v)
    {
        v.gate = false;
        v.e1.gateOff();
        if (v.ignoreHold)
            v.e2.gateOff();
        else if (params.eg2Hold >= kLatchAt)
            v.holding = v.latched = true;
        else if (const float h = holdSeconds (params.eg2Hold); h > 0.0f)
        {
            v.holding = true;
            v.holdLeft = h;
        }
        else
            v.e2.gateOff();
    }

    void allNotesOff()
    {
        for (auto& v : voices)
            if (v.active)
            {
                v.gate = false;
                v.e1.gateOff();
                releaseHeld (v);
            }
    }

    void allSoundOff()
    {
        for (size_t i = 0; i < voices.size(); ++i)
        {
            voices[i] = Voice();
            voices[i].rng.s = 2463534242u + (uint32_t) i * 7919u;
        }
        std::fill (delayBuf.begin(), delayBuf.end(), 0.0f);
        delayLp = 0.0f;
    }

    int activeVoices() const
    {
        int n = 0;
        for (auto& v : voices) n += v.active ? 1 : 0;
        return n;
    }

    // Scrive (somma) n campioni mono in out.
    void render (float* out, int n)
    {
        for (int i = 0; i < n; ++i)
        {
            const float mg = processMg();
            float sum = 0.0f;
            for (auto& v : voices)
                if (v.active)
                    sum += processVoice (v, mg);
            sum = dist.process (sum, params.distOn != 0, params.distDrive, params.distTone, params.distLevel, params.distAmt);
            sum = processDelay (sum);
            const float g = params.volume * params.volume * 2.0f;
            out[i] += std::tanh (sum * g);
        }
    }

private:
    float sr = 44100.0f;
    EngineParams params;
    std::array<Voice, kNumVoices> voices;
    uint64_t counter = 0;

    // MG
    float mgPhase = 0.0f, mgRandA = 0.0f, mgRandB = 0.0f;
    Rng mgRng;

    Ds1 dist;

    // Delay
    std::vector<float> delayBuf;
    int delayWrite = 0;
    float delayLp = 0.0f;
    float wowPhase = 0.0f, flutterState = 0.0f;
    Rng delayRng;

    Voice* allocate()
    {
        for (auto& v : voices)
            if (! v.active) return &v;
        Voice* best = nullptr;
        for (auto& v : voices)
            if (v.e2.st == Env2::Release && (best == nullptr || v.e2.level < best->e2.level))
                best = &v;
        if (best != nullptr) return best;
        best = &voices[0];
        for (auto& v : voices)
            if (v.age < best->age) best = &v;
        return best;
    }

    float processMg()
    {
        const float hz = 0.1f * std::pow (200.0f, params.mgFreq); // 0.1 - 20 Hz
        mgPhase += hz / sr;
        if (mgPhase >= 1.0f)
        {
            mgPhase -= 1.0f;
            mgRandA = mgRandB;
            mgRandB = mgRng.next();
        }
        const float tri = 1.0f - 4.0f * std::fabs (mgPhase - 0.5f);
        const float sq = std::tanh (5.0f * tri);
        const float mu = (1.0f - std::cos (kPi * mgPhase)) * 0.5f;
        const float rnd = mgRandA * (1.0f - mu) + mgRandB * mu;
        const float w = params.mgWave;
        if (w < 0.5f)
            return tri + (sq - tri) * (w / 0.5f);
        return sq + (rnd - sq) * ((w - 0.5f) / 0.5f);
    }

    float processVoice (Voice& v, float mg)
    {
        // Multibend: la piega parte solo quando una nota legata la richiede
        if (v.glideSec > 0.0f && std::fabs (v.freq - v.target) > 1.0e-4f * v.target)
        {
            const float coef = 1.0f - std::exp (-3.0f / (v.glideSec * sr));
            v.freq += (v.target - v.freq) * coef;
        }
        else
            v.freq = v.target;

        // deriva lenta: ogni VCO vaga di pochi cent, ogni voce per conto suo
        if ((v.driftTimer -= 1.0f) <= 0.0f)
        {
            v.driftT1 = v.rng.next();
            v.driftT2 = v.rng.next();
            v.driftTimer = sr * (0.7f + 0.3f * (v.rng.next() + 1.0f));
        }
        v.drift1 += (v.driftT1 - v.drift1) * (1.0f / (sr * 0.9f));
        v.drift2 += (v.driftT2 - v.drift2) * (1.0f / (sr * 0.9f));

        const float e1 = v.e1.process (params.eg1Delay * params.eg1Delay * 2.0f,
                                       knobTime (params.eg1Attack, 0.001f, 10.0f),
                                       knobTime (params.eg1Release, 0.002f, 10.0f), sr);
        if (v.holding)
        {
            if (v.latched && params.eg2Hold < kLatchAt)
                releaseHeld (v); // HOLD abbassato: il latch si scioglie
            else if (! v.latched)
            {
                v.holdLeft -= 1.0f / sr;
                if (v.holdLeft <= 0.0f)
                    releaseHeld (v);
            }
        }
        const float e2 = v.e2.process (knobTime (params.eg2Attack, 0.001f, 10.0f),
                                       knobTime (params.eg2Decay, 0.005f, 10.0f),
                                       params.eg2Sustain,
                                       knobTime (params.eg2Release, 0.002f, 10.0f), sr);
        if (v.e2.st == Env2::Idle)
        {
            v.active = false;
            return 0.0f;
        }

        const float tuneSemis = (params.tune - 0.5f) * 2.0f; // +-1 semitono = +-100 cent
        const float semis = params.fmMg * 12.0f * mg + params.fmEg1 * 24.0f * e1 + tuneSemis;
        const float pitchMul = std::exp2 (semis / 12.0f);
        const float fMax = 0.45f * sr;
        const float f1 = std::min (v.freq * scaleMult (params.vco1Scale) * pitchMul
                                       * std::exp2 (v.drift1 * 3.0f / 1200.0f), fMax);
        const float f2 = std::min (v.freq * scaleMult (params.vco2Scale) * pitchMul
                                       * std::exp2 ((vco2PitchSemitones (params.vco2Pitch) + v.drift2 * 0.03f) / 12.0f),
                                   fMax);
        const float dt1 = f1 / sr, dt2 = f2 / sr;
        v.ph1 += dt1; if (v.ph1 >= 1.0f) v.ph1 -= 1.0f;
        v.ph2 += dt2; if (v.ph2 >= 1.0f) v.ph2 -= 1.0f;

        // VCO 1
        float o1 = 0.0f;
        switch (params.vco1Wave)
        {
            case 0: // SAW. PULSE WIDTH: da saw a square (sottrae una copia sfasata di mezzo ciclo)
            {
                float t2 = v.ph1 + 0.5f;
                if (t2 >= 1.0f) t2 -= 1.0f;
                const float saw = 2.0f * v.ph1 - 1.0f - polyBlep (v.ph1, dt1);
                const float saw2 = 2.0f * t2 - 1.0f - polyBlep (t2, dt1);
                o1 = saw - params.vco1Pw * saw2;
                break;
            }
            case 1: // SINE. PULSE WIDTH: da seno puro verso triangolo
            {
                const float s = std::sin (kTwoPi * v.ph1);
                o1 = (1.0f - params.vco1Pw) * s + params.vco1Pw * triAligned (v.ph1);
                break;
            }
            case 2: // SUPER SAW: 5 saw scordate. PULSE WIDTH = apertura dello scordamento (8..50 cent)
            {
                static constexpr float kOff[4] = { -1.0f, -0.37f, 0.43f, 1.0f };
                const float spread = 8.0f + 42.0f * params.vco1Pw;
                float sum = 2.0f * v.ph1 - 1.0f - polyBlep (v.ph1, dt1);
                for (int k = 0; k < 4; ++k)
                {
                    const float d = std::min (dt1 * std::exp2 (kOff[k] * spread / 1200.0f), 0.45f);
                    float& ph = v.ssPh[(size_t) k];
                    ph += d; if (ph >= 1.0f) ph -= 1.0f;
                    sum += 0.85f * (2.0f * ph - 1.0f - polyBlep (ph, d));
                }
                o1 = 0.44f * sum;
                break;
            }
            default: // SAW + SUB: saw con un'onda quadra un'ottava sotto. PULSE WIDTH = livello del sub
            {
                const float saw = 2.0f * v.ph1 - 1.0f - polyBlep (v.ph1, dt1);
                const float ds = 0.5f * dt1;
                v.subPh += ds; if (v.subPh >= 1.0f) v.subPh -= 1.0f;
                float t2 = v.subPh + 0.5f;
                if (t2 >= 1.0f) t2 -= 1.0f;
                const float sub = (v.subPh < 0.5f ? 1.0f : -1.0f) + polyBlep (v.subPh, ds) - polyBlep (t2, ds);
                const float level = 0.4f + 0.6f * params.vco1Pw;
                o1 = (saw + level * sub) / (1.0f + 0.5f * level);
                break;
            }
        }

        // VCO 2
        float o2 = 0.0f;
        switch (params.vco2Wave)
        {
            case 0: o2 = triAligned (v.ph2); break;
            case 1: o2 = 2.0f * v.ph2 - 1.0f - polyBlep (v.ph2, dt2); break;
            default: // 2 = PULSE (larghezza dal controllo PW), 3 = PULSE + SAW sommate
            {
                const float duty = 0.5f - 0.45f * std::clamp (params.vco1Pw, 0.0f, 1.0f);
                float t2 = v.ph2 - duty;
                if (t2 < 0.0f) t2 += 1.0f;
                const float pulse = (v.ph2 < duty ? 1.0f : -1.0f) + polyBlep (v.ph2, dt2) - polyBlep (t2, dt2);
                if (params.vco2Wave == 2)
                    o2 = pulse;
                else
                {
                    const float saw = 2.0f * v.ph2 - 1.0f - polyBlep (v.ph2, dt2);
                    o2 = 0.6f * (saw + pulse);
                }
                break;
            }
        }

        float x = ((v.mask & 1) != 0 ? params.mixVco1 * o1 : 0.0f) + ((v.mask & 2) != 0 ? params.mixVco2 * o2 : 0.0f);

        // HPF -> LPF
        const float hpfOct = params.hpfModMg * 4.0f * mg + params.hpfModEg2 * 5.0f * e2;
        const float lpfOct = params.lpfModMg * 4.0f * mg + params.lpfModEg2 * 5.0f * e2;
        const float hpfHz = std::clamp (50.0f * std::exp2 (params.hpfCut * 8.229f + hpfOct), 20.0f, fMax);
        const float lpfHz = std::clamp (50.0f * std::exp2 (params.lpfCut * 8.229f + lpfOct), 20.0f, fMax); // 50 Hz - 15 kHz
        const float gH = std::tan (kPi * hpfHz / sr);
        const float gL = std::tan (kPi * lpfHz / sr);
        // Q esponenziale: 0.5 a PEAK=0, ~12 a meta' corsa; da circa 85% in su smorzamento negativo = autooscillazione.
        const float kH = 2.0f * std::pow (0.002f, params.hpfPeak) - 0.012f * params.hpfPeak;
        const float kL = 2.0f * std::pow (0.002f, params.lpfPeak) - 0.012f * params.lpfPeak;
        float lp = 0.0f, hp = 0.0f, dummy = 0.0f;
        v.hpf.process (x, gH, kH, dummy, hp);
        v.lpf.process (hp, gL, kL, lp, dummy);

        return lp * e2 * 0.3f;
    }

    float processDelay (float in)
    {
        const float amt = params.delayAmt;
        const float tSec = knobTime (params.delayTime, 0.04f, 0.9f);
        wowPhase += 0.6f / sr;
        if (wowPhase >= 1.0f) wowPhase -= 1.0f;
        flutterState += (delayRng.next() - flutterState) * (40.0f / sr);
        const float mod = params.delayWow * (0.004f * std::sin (kTwoPi * wowPhase) + 0.0008f * flutterState);
        const float dSamples = std::clamp ((tSec + mod) * sr, 2.0f, (float) delayBuf.size() - 4.0f);

        const int size = (int) delayBuf.size();
        float rp = (float) delayWrite - dSamples;
        while (rp < 0.0f) rp += (float) size;
        const int i0 = (int) rp;
        const float fr = rp - (float) i0;
        const int i1 = (i0 + 1) % size;
        const float delayed = delayBuf[(size_t) i0] * (1.0f - fr) + delayBuf[(size_t) i1] * fr;

        const float toneHz = 800.0f * std::pow (15.0f, params.delayTone);
        const float a = std::exp (-kTwoPi * toneHz / sr);
        delayLp = (1.0f - a) * delayed + a * delayLp;

        delayBuf[(size_t) delayWrite] = std::tanh (in * amt + delayLp * params.delayFb * 1.1f);
        delayWrite = (delayWrite + 1) % size;

        return in + delayed; // AMOUNT = quanto entra nel delay; il secco resta sempre al massimo
    }
};

} // namespace cp
