// PolyCarbon - motore sonoro (nessuna dipendenza da JUCE, testabile da solo)
// 32 voci, 2 VCO, HPF -> LPF, EG1 (delay-attack-release), EG2 (attack-decay-sustain-release),
// MG, delay a stile BBD. Struttura dei controlli ricavata dal manuale di Twenty Engine.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <functional>
#include <vector>
#include "Dist.h"
#include "Saturator.h"

namespace cp
{
constexpr float kPi = 3.14159265358979323846f;
constexpr float kTwoPi = 6.28318530717958647692f;
constexpr int kNumVoices = 32;

// Tutti i valori "knob" sono 0..1, come i potenziometri del pannello.
struct EngineParams
{
    // VCO 1
    int vco1Wave = 1;       // 0 triangolo, 1 sawtooth, 2 PW-square, 3 white noise
    float vco1Pw = 0.0f;
    int vco1Scale = 2;      // 0..3 = 32', 16', 8', 4'
    float porta = 0.0f;
    // VCO 2
    int vco2Wave = 1;       // 0 triangolo, 1 sawtooth, 2 square, 3 ring modulator
    float vco2Pitch = 0.5f; // 0.5 = intonato, estremi = +-5 semitoni
    int vco2Scale = 2;      // 0..3 = 32', 16', 8', 4'
    float tune = 0.5f;      // 0.5 = centro, +-100 cent
    // Mixer
    float mixVco1 = 0.8f;
    float mixVco2 = 0.5f;
    // Filtri
    float hpfCut = 0.0f, hpfPeak = 0.0f;
    float lpfCut = 0.7f, lpfPeak = 0.2f;
    float lpfPeak1 = 0.2f;   // risonanza del VCO1 (Shift + PEAK); PEAK da solo = VCO2
    float lpfCut1 = 0.7f;    // cutoff del VCO1 (Shift + CUTOFF); CUTOFF da solo = VCO2
    // Modulazioni
    float fmMg = 0.0f, fmEg1 = 0.0f;
    float ringAmt = 1.0f;     // quanto ring modulator sul VCO2 quando la forma e' RING (1 = pieno; il jack RING lo regola)
    float hpfModMg = 0.0f, hpfModEg2 = 0.0f;
    float lpfModMg = 0.0f, lpfModEg2 = 0.3f;
    // MG
    float mgWave = 0.0f, mgFreq = 0.3f;
    // EG 1
    float eg1Delay = 0.0f, eg1Attack = 0.1f, eg1Release = 0.3f;
    // EG 2
    float eg2Attack = 0.02f, eg2Decay = 0.5f, eg2Sustain = 0.7f, eg2Release = 0.3f;   // EG2 del VCO2 (manopole da sole)
    float eg2Attack1 = 0.02f, eg2Decay1 = 0.5f, eg2Sustain1 = 0.7f, eg2Release1 = 0.3f;             // EG2 del VCO1 (Shift + manopole)
    // Master
    float volume = 0.7f;
    int octShift = 0;         // jack 0: trasposizione della tastiera in ottave (-2..+2), con VOL/LVL
    float satAmt = 0.0f;      // jack 7: saturatore di armoniche sul suono totale (anche basso e sub), prima degli effetti; 0 = spento
    float subLevel = 0.0f;    // jack 24: sub (seno un'ottava sotto il VCO1) su ogni voce con VCO1; 0 = spento
    float splitGain = 1.0f;   // compensazione di livello in split/arpeggio (le voci suonano su un solo VCO invece di due)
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
    int arpOrder = 20;      // 0 pedal, 1 pedal walk, 2 variant, 3 phrase, 4..19 sequenze, 20 as played
    int arpOct = 1;         // 0..3 = 1..4 ottave di estensione
    int arpLen = 2;         // indice in arpLenFromIndex: 0..9 = 3,4,5,6,7,8,9,10,12,16 passi (2 = 5, come 4ware)
    int arpSeq = 0;         // variazione dell'ordine delle note (0 = originale)
    int arpDiv = 1;         // 0 1/8, 1 1/16, 2 1/16T, 3 1/32
    int arpSync = 1;        // 0 free, 1 host
    int arpTarget = 0;      // 0 entrambi i VCO, 1 arpeggio su VCO2 + accordo su VCO1
    float arpTempo = 0.445f; // BPM liberi (quando sync = free): scala esponenziale 3..12000 (0.445 = 120 BPM)
    // Cavi patch (m23)
    float growlLevel = 0.5f;  // VOL/LVL quando GROWL e' l'ultima manopola mossa: volume dei due oscillatori extra dello sweep (0 = muti, 0.5 = come prima, 1 = +6 dB)
    float phaser = 0.0f;      // MOD WHEEL: quantita' di phaser sul suono master (0 = escluso)
    float morph = 0.0f;       // non piu' comandato (era il PEAK di GROWL): resta 0
    float vco2Attack = 0.02f; // attacco del solo VCO2 (Shift + manopola ATTACK di EG2); VCO1 usa eg2Attack
    float noiseAdd = 0.0f;  // rumore bianco sommato al mixer
    int eg1Loop = 0;        // 1 = EG1 ripete attacco/rilascio finche' il tasto e' premuto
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
    bool held = false;

    void gateOn() { st = Delay; timer = 0.0f; held = true; }
    void gateOff() { held = false; if (st != Idle) st = Release; }

    float process (float delayS, float attackS, float releaseS, float sr, bool loop = false)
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
            case Sustain: level = 1.0f; if (loop && held) st = Release; break;
            case Release:
                level *= std::exp (-1.0f / ((releaseS * 0.25f) * sr));
                if (level < 1.0e-4f) { level = 0.0f; st = (loop && held) ? Attack : Idle; }
                break;
        }
        return level;
    }
};

// EG 2: attack - decay - sustain - release (comanda il VCA e i filtri).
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
    float fb1 = 0.0f, fb2 = 0.0f;   // GROWL: uscita precedente dei due VCO (auto-modulazione)
    SVF fmtA, fmtB;                 // GROWL: due formanti
    float tl1 = 0.0f, tl2 = 0.0f;   // GROWL: passa-basso che segue la nota (2 poli)
    bool active = false, gate = false;
    int mask = 3;             // bit0 = VCO1, bit1 = VCO2
    int tag = 0;              // 0 = nota normale; altrimenti proprietario (tasto accordo / arpeggio)
    bool bass = false;        // basso della tastiera divisa: nessun effetto (GROWL, distorsione, delay), esce su un bus separato
    float glideSec = 0.0f;                     // Multibend: durata della piega verso il nuovo pitch
    float drift1 = 0.0f, drift2 = 0.0f;        // deriva lenta dei due VCO (cent)
    float driftT1 = 0.0f, driftT2 = 0.0f, driftTimer = 0.0f;
    int note = -1;
    uint64_t age = 0;
    float freq = 440.0f, target = 440.0f;
    float ph1 = 0.0f, ph2 = 0.0f;
    float phA = 0.0f, phB = 0.0f; // oscillatori extra dello sweep GROWL (4 oscillatori per voce)
    Env1 e1;
    Env2 e2;                       // inviluppo EG2 del VCO2 (manopole da sole)
    Env2 eo;                       // inviluppo EG2 del VCO1 (Shift + manopole)
    float a1 = 0.0f, a2 = 0.0f;    // rampe di attacco dei due VCO (VCO1 = EG2 attack, VCO2 = vco2Attack)
    SVF hpf, lpf;
    SVF hpf2, lpf2;                // percorsi separati VCO1 / VCO2
    SVF hpfS, lpfS;                // percorso unico                // secondo percorso di filtro (VCO2), cutoff indipendente dal VCO1
    std::array<float, 4> ssPh {};  // fasi delle 4 saw scordate della Super Saw
    float subPh = 0.0f;            // fase del sub (un'ottava sotto il VCO1)
    float subOut = 0.0f;           // uscita del sub nell'ultimo campione: va sul bus secco (mono, senza effetti)
    Rng rng;
};

class SynthEngine
{
public:
    void prepare (double sampleRate)
    {
        sr = (float) sampleRate;
        dist.prepare (sampleRate);
        distSub.prepare (sampleRate);
        satV.prepare (sampleRate); satB.prepare (sampleRate); satS.prepare (sampleRate);
        delayBuf.assign ((size_t) (sr * 2.0f) + 8, 0.0f);
        delayWrite = 0;
        allSoundOff();
        for (size_t i = 0; i < voices.size(); ++i)
            voices[i].rng.s = 2463534242u + (uint32_t) i * 7919u;
    }

    void setParams (const EngineParams& p) { params = p; }

    // chiamata a ogni nota che parte o si spegne (per il MIDI in uscita); solo dal thread audio
    std::function<void (bool on, int note, float vel, int tag, bool bass)> noteTap;

    void noteOn (int note, float velocity, int mask = 3, int tag = 0, bool bass = false)
    {
        const float f = 440.0f * std::exp2 ((float) (note - 69) / 12.0f);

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
        if (stolen && v->gate && noteTap) noteTap (false, v->note, 0.0f, v->tag, v->bass);   // la voce rubata smette di suonare
        v->note = note;
        v->mask = mask;
        v->tag = tag;
        v->bass = bass;
        v->gate = true;
        v->age = ++counter;
        v->target = f;
        v->freq = f;
        v->glideSec = 0.0f;
        if (! stolen)
        {
            v->ph1 = v->ph2 = 0.0f;
            v->phA = v->phB = 0.0f;
            v->hpf.reset();
            v->lpf.reset();
            v->hpf2.reset();
            v->hpfS.reset();
            v->lpfS.reset();
            v->lpf2.reset();
            v->ssPh = { 0.13f, 0.37f, 0.61f, 0.83f };
            v->subPh = 0.0f;
            v->e1.level = 0.0f;
            v->e2.level = 0.0f;
            v->eo.level = 0.0f;
            v->a1 = v->a2 = 0.0f;
        }
        v->e1.gateOn();
        v->e2.gateOn(); v->eo.gateOn();
        v->active = true;
        if (noteTap) noteTap (true, note, velocity, tag, bass);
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
        if (v.gate && noteTap) noteTap (false, v.note, 0.0f, v.tag, v.bass);
        v.gate = false;
        v.e1.gateOff();
        v.e2.gateOff(); v.eo.gateOff();
    }

    void allNotesOff()
    {
        for (auto& v : voices)
            if (v.active)
            {
                if (v.gate && noteTap) noteTap (false, v.note, 0.0f, v.tag, v.bass);
                v.gate = false;
                v.e1.gateOff();
                v.e2.gateOff(); v.eo.gateOff();
            }
    }

    void allSoundOff()
    {
        if (noteTap)
            for (auto& v : voices)
                if (v.active && v.gate) noteTap (false, v.note, 0.0f, v.tag, v.bass);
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

    // Scrive (somma) n campioni mono in out. Con dryOut escono a parte il basso della tastiera divisa (senza effetti) e il sub (solo
    // distorsione): il chiamante li somma dopo gli altri effetti, uguali su L e R; senza dryOut passano dagli effetti come le altre voci.
    void render (float* out, int n, float* dryOut = nullptr)
    {
        const float g = params.volume * params.volume * 2.0f * params.splitGain;
        for (int i = 0; i < n; ++i)
        {
            const float mg = processMg();
            float sum = 0.0f, drySum = 0.0f, subSum = 0.0f;
            for (auto& v : voices)
                if (v.active)
                {
                    const float y = processVoice (v, mg);
                    if (v.bass && dryOut != nullptr) drySum += y; else sum += y;
                    subSum += v.subOut;
                }
            sum = satV.process (sum, params.satAmt);
            drySum = satB.process (drySum, params.satAmt);
            subSum = satS.process (subSum, params.satAmt);
            sum = dist.process (sum, params.distOn != 0, params.distDrive, params.distTone, params.distLevel, params.distAmt);
            sum = processDelay (sum);
            // il sub e' solo sub: l'unico effetto che puo' ricevere e' la distorsione (la stessa del master), mai delay, GROWL, phaser o riverbero
            subSum = distSub.process (subSum, params.distOn != 0, params.distDrive, params.distTone, params.distLevel, params.distAmt);
            out[i] += std::tanh (sum * g);
            if (dryOut != nullptr) dryOut[i] += std::tanh ((drySum + subSum) * g);
            else out[i] += subSum * g + drySum * g;
        }
    }

private:
    Saturator satV, satB, satS; // voci, basso, sub (ognuno con la sua continua e il suo inviluppo)

    float sr = 44100.0f;
    static constexpr float kDual = 1.4f;   // compensazione di livello dei due percorsi rispetto a quello unico
    float bassA = 0.0f, bassD = 0.5f, bassS = 1.0f, bassR = 0.15f;   // basso dello split: attacco al minimo, nota continua (sustain pieno)
    EngineParams params;
    std::array<Voice, kNumVoices> voices;
    uint64_t counter = 0;

    // MG
    float mgPhase = 0.0f, mgRandA = 0.0f, mgRandB = 0.0f;
    Rng mgRng;

    Ds1 dist;
    Ds1 distSub; // distorsione dedicata al sub (stesse regolazioni della distorsione generale)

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
        v.subOut = 0.0f;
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
                                       knobTime (params.eg1Release, 0.002f, 10.0f), sr, params.eg1Loop != 0);
        const float e2 = v.e2.process (knobTime (v.bass ? bassA : params.eg2Attack, 0.001f, 10.0f),
                                       knobTime (v.bass ? bassD : params.eg2Decay, 0.005f, 10.0f),
                                       v.bass ? bassS : params.eg2Sustain,
                                       knobTime (v.bass ? bassR : params.eg2Release, 0.002f, 10.0f), sr);
        const float eo = v.eo.process (knobTime (v.bass ? bassA : params.eg2Attack1, 0.001f, 10.0f),
                                       knobTime (v.bass ? bassD : params.eg2Decay1, 0.005f, 10.0f),
                                       v.bass ? bassS : params.eg2Sustain1,
                                       knobTime (v.bass ? bassR : params.eg2Release1, 0.002f, 10.0f), sr);
        if (v.e2.st == Env2::Idle && v.eo.st == Env2::Idle)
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
        v.ph1 += dt1; bool wrap1 = false; if (v.ph1 >= 1.0f) { v.ph1 -= 1.0f; wrap1 = true; }
        v.ph2 += dt2; if (v.ph2 >= 1.0f) v.ph2 -= 1.0f;

        // GROWL (manopola ex PW). 0-55%: SWEEP stile Dreadbox Typhon fatto da DUE OSCILLATORI EXTRA (A e B) che si sommano ai due VCO senza toccarli
        // (FM saw/tri -> tri B -> sq+tri -> sq con PWM -> sq+saw -> saw B -> saw+saw); 55-100%: stadi GROWL (risonanza CZ, auto-modulazione + mirror,
        // fold + formanti) sui VCO e sulla somma. Shift + GROWL = posizione del picco.
        auto ss = [] (float u) { u = std::clamp (u, 0.0f, 1.0f); return u * u * (3.0f - 2.0f * u); };
        const float wp = v.bass ? 0.0f : params.vco1Pw;     // il basso della tastiera divisa non prende il GROWL
        const float u  = std::clamp (wp / 0.55f, 0.0f, 1.0f);              // posizione nello sweep
        // livello GROWL (VOL/LVL): da meta' in su gli stadi sono pieni come sempre, sotto la meta' si attenuano fino ad annullarsi a 0
        const float wg = std::clamp ((wp - 0.55f) / 0.45f, 0.0f, 1.0f) * std::min (1.0f, 2.0f * params.growlLevel);   // posizione negli stadi GROWL
        const float rw = std::min (0.85f, 0.65f * ss (wg / 0.25f) * (1.0f + 0.4f * params.morph));                  // peso della risonanza CZ
        const float g2 = ss ((wg - 0.30f) / 0.40f);                // auto-modulazione + mirror
        const float g3 = ss ((wg - 0.65f) / 0.35f);                // fold + formanti
        const float pk = (1.0f + 6.0f * wg) * (1.0f + 3.0f * params.morph); // armonica del picco di risonanza
        const float pwE = 0.0f;

        auto wave1 = [&] (float ph, float dt) -> float
        {
            switch (params.vco1Wave)
            {
                case 0: return triAligned (ph);                                          // triangolo
                case 1: return 2.0f * ph - 1.0f - polyBlep (ph, dt);                      // sawtooth
                case 2: // PW-square: PW da 1:1 (quadra) verso impulso stretto, senza componente continua
                {
                    const float d = 0.5f * (1.0f - 0.94f * pwE);
                    float t2 = ph + 1.0f - d;
                    if (t2 >= 1.0f) t2 -= 1.0f;
                    return (ph < d ? 1.0f : -1.0f) + polyBlep (ph, dt) - polyBlep (t2, dt) - (2.0f * d - 1.0f);
                }
                default: return v.rng.next();                                            // white noise
            }
        };
        auto wave2 = [&] (float ph, float dt, float ringBase) -> float
        {
            switch (params.vco2Wave)
            {
                case 0: return triAligned (ph);
                case 1: return 2.0f * ph - 1.0f - polyBlep (ph, dt);
                case 2:
                {
                    float t2 = ph + 0.5f;
                    if (t2 >= 1.0f) t2 -= 1.0f;
                    return (ph < 0.5f ? 1.0f : -1.0f) + polyBlep (ph, dt) - polyBlep (t2, dt);
                }
                default: { const float t = triAligned (ph); return t + params.ringAmt * (ringBase * t - t); } // ring modulator (con quantita')
            }
        };

        const float r1 = wave1 (v.ph1, dt1);                          // VCO1 normale: serve come base del ring del VCO2
        float o1 = r1, o2 = wave2 (v.ph2, dt2, r1);
        if (wg > 0.0005f)
        {
            // fase deformata: mirror (l'onda va avanti e poi indietro) + modulazione incrociata fra i due VCO (nessuna retroazione: niente fruscio)
            auto bend = [&] (float ph, float cross) -> float
            {
                const float tri = 1.0f - std::fabs (2.0f * ph - 1.0f);
                float q = ph + 0.6f * g2 * (tri - ph) + 0.3f * g2 * cross;
                return q - std::floor (q);
            };
            // onda con risonanza (stile Casio CZ): finestra a dente di sega per un seno all'armonica pk, continua e sempre sul fondamentale
            auto res = [&] (float ph) -> float { return 1.3f * (1.0f - ph) * std::sin (kTwoPi * pk * ph); };
            const float q1 = bend (v.ph1, o2), q2 = bend (v.ph2, o1);
            const float n1 = wave1 (q1, dt1), n2 = wave2 (q2, dt2, r1);
            o1 = n1 + rw * (res (q1) - n1);
            o2 = n2 + rw * (res (q2) - n2);
        }

        // oscillatori extra A e B (sweep Typhon), intonati come VCO1 e VCO2 con un minimo di detune (+-5 cent); a manopola 0 sono silenziosi
        float layA = 0.0f, layB = 0.0f;
        const float lay = ss (u / 0.05f);
        if (lay > 0.0005f)
        {
            static constexpr float kKnot[7] = { 0.07f, 0.20f, 0.33f, 0.45f, 0.58f, 0.71f, 0.84f };
            static constexpr float kW[7][5] = { { 1, 0, 0, 0, 0 }, { 0, 0, 0, 1, 0 }, { 0, 1, 0, 1, 0 }, { 0, 1, 0, 0, 0 },
                                                { 0, 1, 0, 0, 1 }, { 0, 0, 0, 0, 1 }, { 0, 0, 1, 0, 1 } };   // {FM saw A, square A, saw A, tri B, saw B}
            float sw[5];
            int seg = 0;
            while (seg < 5 && u >= kKnot[seg + 1]) ++seg;
            if (u <= kKnot[0]) { for (int k = 0; k < 5; ++k) sw[k] = kW[0][k]; }
            else if (u >= kKnot[6]) { for (int k = 0; k < 5; ++k) sw[k] = kW[6][k]; }
            else
            {
                const float t = ss ((u - kKnot[seg]) / (kKnot[seg + 1] - kKnot[seg]));
                for (int k = 0; k < 5; ++k) sw[k] = kW[seg][k] + t * (kW[seg + 1][k] - kW[seg][k]);
            }
            const float fmIdx = 0.35f * ss (u / 0.07f) * (1.0f - ss ((u - 0.07f) / 0.13f));   // indice FM: sale fino al nodo FM e si dissolve nel triangolo
            const float sqD = 0.5f - 0.30f * ss (std::fabs (u - 0.45f) / 0.05f);              // PWM: quadra al centro, impulso piu' stretto ai lati
            const float dtA = dt1 * 1.0029f, dtB = dt2 * 0.9971f;                              // +-5 cent
            v.phA += dtA; if (v.phA >= 1.0f) v.phA -= 1.0f;
            v.phB += dtB; if (v.phB >= 1.0f) v.phB -= 1.0f;
            const float w1t = sw[0] + sw[1] + sw[2], w2t = sw[3] + sw[4];
            const float mk = 1.0f / std::sqrt (std::max (0.35f, 0.5f * (w1t * w1t + w2t * w2t)));
            auto sq = [&] (float ph, float dt) -> float
            {
                float t2 = ph + 1.0f - sqD;
                if (t2 >= 1.0f) t2 -= 1.0f;
                return 0.6f * ((ph < sqD ? 1.0f : -1.0f) + polyBlep (ph, dt) - polyBlep (t2, dt) - (2.0f * sqD - 1.0f));
            };
            auto sawf = [&] (float ph, float dt) { return 2.0f * ph - 1.0f - polyBlep (ph, dt); };
            auto fmSaw = [&] (float ph, float dt, float modPh) -> float
            {
                float q = ph + fmIdx * triAligned (modPh);
                q -= std::floor (q);
                return sawf (q, dt);
            };
            if ((v.mask & 3) == 3)
            {
                layA = mk * (sw[0] * fmSaw (v.phA, dtA, v.phB) + sw[1] * sq (v.phA, dtA) + sw[2] * sawf (v.phA, dtA));
                layB = mk * (sw[3] * triAligned (v.phB) + sw[4] * sawf (v.phB, dtB));
            }
            else
            {   // un solo VCO attivo (es. arpeggio su VCO2): tutta la combinazione suona sull'oscillatore extra di quel VCO (modulatore a 2x)
                auto solo = [&] (float ph, float dt)
                {
                    float m = 2.0f * ph; m -= std::floor (m);
                    const float tot = std::max (0.5f, w1t + w2t);
                    // saw in polarita' opposta: sulla stessa fase la sua fondamentale e' in controfase con tri/square
                    return (-sw[0] * fmSaw (ph, dt, m) + sw[1] * sq (ph, dt) - (sw[2] + sw[4]) * sawf (ph, dt) + sw[3] * triAligned (ph)) / tot;
                };
                layA = solo (v.phA, dtA); layB = solo (v.phB, dtB);
            }
            const float layGain = lay * 1.4f * params.growlLevel;
            layA *= layGain; layB *= layGain;
        }

        // ogni VCO ha il suo inviluppo EG2 e la sua rampa di attacco: VCO2 = manopole da sole, VCO1 = Shift + manopole
        v.a1 = std::min (1.0f, v.a1 + 1.0f / (knobTime (v.bass ? bassA : params.eg2Attack1, 0.001f, 10.0f) * sr));
        v.a2 = std::min (1.0f, v.a2 + 1.0f / (knobTime (v.bass ? bassA : params.eg2Attack, 0.001f, 10.0f) * sr));
        float x1 = (v.mask & 1) != 0 ? params.mixVco1 * (o1 + layA) * v.a1 : 0.0f;
        float x2 = (v.mask & 2) != 0 ? params.mixVco2 * (o2 + layB) * v.a2 : 0.0f;
        float x = x1 + x2;
        if (g3 > 0.0005f)
        {
            // fold sinusoidale (morbido) sulla somma, guadagno fino a 8x e un po' di asimmetria
            const float gain = 1.0f + 3.5f * g3;
            const float z = std::sin (1.5708f * gain * (x + 0.2f * g3));
            x += g3 * (z - x);
            // due formanti vocali (da "a" verso "o"), fissi in frequenza nel medio-basso
            const float fA = 800.0f - 400.0f * g3, fB = 1250.0f - 450.0f * g3;
            const float kF = 0.3f;
            float lA = 0.0f, hA = 0.0f, lB = 0.0f, hB = 0.0f;
            v.fmtA.process (x, std::tan (kPi * fA / sr), kF, lA, hA);
            v.fmtB.process (x, std::tan (kPi * fB / sr), kF, lB, hB);
            x += 0.9f * g3 * ((x - lA - hA) + (x - lB - hB));    // x - lp - hp = banda passante a guadagno 1
        }
        if (wg > 0.0005f)
        {
            // passa-basso a 2 poli che segue la nota: dolce fino a 12x il tasto (minimo 1,8 kHz) a manopola al massimo
            const float fcEnd = std::max (16.0f * f1, 2500.0f);
            const float fc = std::min (fMax, fMax * std::pow (fcEnd / fMax, ss (wg / 0.8f)));
            const float a = 1.0f - std::exp (-kTwoPi * fc / sr);
            v.tl1 += a * (x - v.tl1);
            v.tl2 += a * (v.tl1 - v.tl2);
            x = v.tl2 * (1.0f + 1.2f * ss (wg / 0.7f));       // compensazione del livello
        }
        const float nz = params.noiseAdd > 0.0f ? params.noiseAdd * v.rng.next() : 0.0f;
        x += nz;
        // due percorsi di filtro: VCO1 e VCO2 hanno cutoff indipendenti. Con fold/formanti/passa-basso GROWL i due sono gia' mischiati: tutto passa dal percorso 1 con il cutoff base
        const bool mixed = g3 > 0.0005f || wg > 0.0005f;
        if (! mixed) x2 += nz;

        // HPF -> LPF: due percorsi, VCO1 (inviluppo e cutoff 1) e VCO2 (inviluppo e cutoff 2). Con fold/formanti/passa-basso GROWL i due VCO sono gia' mischiati: tutto passa dal percorso del VCO2
        const float hpfBase = params.hpfCut * 8.229f, lpfRange = 9.57f;
        const auto path = [&] (SVF& hpfF, SVF& lpfF, float in, float cut, float env, float peak, float& out)
        {
            const float hpfOct = params.hpfModMg * 4.0f * mg + params.hpfModEg2 * 5.0f * env;
            const float lpfOct = params.lpfModMg * 4.0f * mg + params.lpfModEg2 * 5.0f * env;
            const float hpfHz = std::clamp (50.0f * std::exp2 (hpfBase + hpfOct), 20.0f, fMax);
            const float lpfHz = std::clamp (20.0f * std::exp2 (cut * lpfRange + lpfOct), 10.0f, fMax); // 20 Hz - 15 kHz
            const float gH = std::tan (kPi * hpfHz / sr);
            const float gL = std::tan (kPi * lpfHz / sr);
            // Q esponenziale: 0.5 a PEAK=0, ~12 a meta' corsa; da circa 85% in su smorzamento negativo = autooscillazione.
            const float kH = 2.0f * std::pow (0.002f, params.hpfPeak) - 0.012f * params.hpfPeak;
            const float kL = 2.0f * std::pow (0.002f, peak) - 0.012f * peak;
            float lp = 0.0f, hp = 0.0f, dummy = 0.0f;
            hpfF.process (in, gH, kH, dummy, hp);
            lpfF.process (hp, gL, kL, lp, dummy);
            out = lp;
        };
        float out1 = 0.0f, out2 = 0.0f, outS = 0.0f;
        // percorso unico (come prima): serve quando i due VCO hanno gli stessi valori, cosi' il suono dei preset non cambia
        const float diff = std::max ({ std::fabs (params.lpfCut1 - params.lpfCut), std::fabs (params.lpfPeak1 - params.lpfPeak), std::fabs (params.eg2Attack1 - params.eg2Attack), std::fabs (params.eg2Decay1 - params.eg2Decay),
                                       std::fabs (params.eg2Sustain1 - params.eg2Sustain), std::fabs (params.eg2Release1 - params.eg2Release) });
        const float alpha = mixed ? 0.0f : std::clamp (diff / 0.04f, 0.0f, 1.0f);   // 0 = percorso unico, 1 = due percorsi; passaggio morbido
        path (v.hpfS, v.lpfS, x, params.lpfCut, e2, params.lpfPeak, outS);
        if (alpha > 0.0f)
        {
            path (v.hpf, v.lpf, x1, params.lpfCut1, eo, params.lpfPeak1, out1);
            path (v.hpf2, v.lpf2, x2, params.lpfCut, e2, params.lpfPeak, out2);
        }

        // sub (jack 24): seno un'ottava sotto il VCO1, segue livello e attacco del VCO1 e il VCA. Esce a parte: mono, senza filtri ne' effetti
        if ((v.mask & 1) != 0 && params.subLevel > 0.0005f)
        {
            float subDt = 0.5f * dt1;                       // un'ottava sotto il VCO1
            const float subMax = 130.0f / sr;               // tetto del sub: resta sempre nella zona dei bassi (circa Do2), qualunque nota, scala o trasposizione
            const float subMin = 32.0f / sr;                // sotto circa 32 Hz (Do1) il sub non si sente: lo alzo di ottave
            for (int i = 0; i < 8 && subDt > subMax; ++i) subDt *= 0.5f;
            for (int i = 0; i < 8 && subDt < subMin; ++i) subDt *= 2.0f;
            v.subPh += subDt; if (v.subPh >= 1.0f) v.subPh -= 1.0f;
            v.subOut = params.subLevel * params.mixVco1 * std::sin (kTwoPi * v.subPh) * v.a1 * eo * 0.9f;   // sub: 0.3 -> 0.9 (x3)
        }

        return ((1.0f - alpha) * outS * e2 + alpha * kDual * (out1 * eo + out2 * e2)) * 0.3f;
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
