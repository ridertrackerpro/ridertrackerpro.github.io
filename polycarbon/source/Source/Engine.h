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
#include "WaveTable.h"

namespace cp
{
constexpr float kPi = 3.14159265358979323846f;
constexpr float kTwoPi = 6.28318530717958647692f;
constexpr int kMaxUnison = 8;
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
    float delayTime = 63.0f / 127.0f, delayFb = 0.3f, delayWow = 0.2f, delayTone = 0.6f, delayAmt = 0.0f; int delayPP = 0;
    // Distorsione stile Boss DS-1 (prima del delay)
    int distOn = 0;
    int dlyFrzSeq = 0;    // m134: cresce a ogni inserimento del jack DLY FREEZE (anche stacca/attacca veloce): ogni inserimento = un nuovo strato
    int dlyFrzOn = 0; float dlyFrzLevel = 0.0f;   // DLY FREEZE: congela il delay in un loop che gira per sempre; livello con VALUE; indipendente da EFX D/W
    float distAmt = 1.0f;   // quanta distorsione entra (il master effetti la apre piano piano)
    float distDrive = 0.5f, distTone = 0.5f, distLevel = 0.5f;
    // Riverbero (gestito dal processore, il motore lo ignora)
    float reverbDecay = 0.5f, reverbDamp = 0.5f, reverbAmt = 0.0f;
    // ESP del Korg: potenziometro 5 = master degli effetti (0 = chiusi), pagina dei potenziometri 1-4
    float espFx = 0.0f;
    int unison = 1;               // m120: jack UNISON con VALUE: voci per oscillatore, da 1 (spento) a 8
    float unisonDetune = 12.0f;   // m120: jack DETUNE con VALUE: apertura in cent (da -x a +x); senza il cavo DETUNE resta un valore morbido
    float wide = -1.0f;   // m119: jack WIDER con VALUE: 0 = mono, 1 = molto largo; -1 = cavo assente o VALUE non ancora mosso (immagine invariata)
    float fxWet = 1.0f;   // m112: con il cavo EFX D/W inserito = quanto delay e riverbero si sentono (1 = come impostati, 0 = solo secco)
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
    float tempoBpm = 120.0f;         // m193: tempo generale in uso (ESP 5 o Ableton): il delay va a tempo
    float arpTempo = 63.0f / 127.0f; // BPM liberi (sync = free): 57..184, 120 al centro
    // Cavi patch (m23)
    float growlLevel = 0.5f;  // VOL/LVL quando GROWL e' l'ultima manopola mossa: volume dei due oscillatori extra dello sweep (0 = muti, 0.5 = come prima, 1 = +6 dB)
    float phaser = 0.0f;      // MOD WHEEL: quantita' di phaser sul suono master (0 = escluso)
    float morph = 0.0f;       // non piu' comandato (era il PEAK di GROWL): resta 0
    float vco2Attack = 0.02f; // attacco del solo VCO2 (Shift + manopola ATTACK di EG2); VCO1 usa eg2Attack
    float noiseAdd = 0.0f;  // rumore bianco sommato al mixer
    int eg1Loop = 0;        // 1 = EG1 ripete attacco/rilascio finche' il tasto e' premuto (m131: nessun jack lo accende piu')
    // m131/m132 KICK LFO (presa ex EG1 LOOP): il VCO2 diventa un "tac" di cassa che si ripete in loop finche' il tasto e' tenuto.
    // A ogni giro: fase del VCO2 a zero, inviluppo del VCO2 (manopole EG2 senza Shift) ripartito, intonazione che parte alta e crolla.
    int kickOn = 0;
    float kickRate = 0.0f;    // VALUE: 0 = 1 tac ogni 3 s, 1 = 1000 tac al secondo (esponenziale)
    float kickPunch = 0.5f;   // Shift + VALUE: quanto crolla l'intonazione (0 = niente, 1 = 4 ottave)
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

// m119: compensazione del livello della manopola WAVES (ex GROWL). Misurata su una nota tenuta a filtro aperto: dove il suono perdeva volume rispetto a WAVES=0
// (la sostituzione con l'onda a risonanza nella parte alta della corsa, soprattutto con GROWL LEVEL basso) il guadagno in dB riporta il livello a quello di WAVES=0.
// Righe = growl level (0, .125, .25, .375, .5, .75, 1), colonne = WAVES da 0 a 1 a passi di 0,05. Dove il livello gia' sale non si tocca niente.
inline float wavesCompGain (float wp, float gl)
{
    static constexpr float kGl[7] = { 0.0f, 0.125f, 0.25f, 0.375f, 0.5f, 0.75f, 1.0f };
    static constexpr float kDb[7][21] = {
        { 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f },   // growl level 0.000
        { 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.21f, 0.00f, 0.05f, 0.33f, 0.09f, 0.07f, 0.07f, 1.39f, 2.06f, 2.96f, 3.87f, 4.51f, 4.54f, 4.06f, 3.49f, 3.12f },   // growl level 0.125
        { 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.16f, 0.00f, 0.00f, 0.45f, 0.00f, 0.00f, 0.00f, 1.86f, 3.55f, 3.67f, 2.77f, 2.51f, 1.38f, 0.07f, 0.00f, 0.36f },   // growl level 0.250
        { 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.34f, 0.00f, 0.00f, 0.00f, 2.15f, 2.44f, 1.65f, 0.35f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f },   // growl level 0.375
        { 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.02f, 0.00f, 0.00f, 0.00f, 1.74f, 0.40f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f },   // growl level 0.500
        { 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f },   // growl level 0.750
        { 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f, 0.00f },   // growl level 1.000
    };
    const float x = std::clamp (wp, 0.0f, 1.0f) * 20.0f;
    const int c0 = std::min (19, (int) x);
    const float tc = x - (float) c0;
    const float g = std::clamp (gl, 0.0f, 1.0f);
    int r0 = 0;
    while (r0 < 5 && g >= kGl[r0 + 1]) ++r0;
    const float tr = (g - kGl[r0]) / (kGl[r0 + 1] - kGl[r0]);
    auto at = [&] (int r) { return kDb[r][c0] + tc * (kDb[r][c0 + 1] - kDb[r][c0]); };
    const float db = at (r0) + tr * (at (r0 + 1) - at (r0));
    return std::exp2 (db * 0.16609640f);   // 10^(db/20)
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
    float fadeG = 1.0f, fadeInc = 0.0f;   // m204: sfumatura d'uscita (fine di una funzione): fadeInc > 0 = la voce sta sfumando
    int mask = 3;             // bit0 = VCO1, bit1 = VCO2
    int tag = 0;              // 0 = nota normale; altrimenti proprietario (tasto accordo / arpeggio)
    int page = 0;             // pagina di appartenenza: decide la catena di effetti (0 normale, 1 ARP, 2 SEQ, 3 FREE, 4 LIVE LOOP)
    bool bass = false;        // basso della tastiera divisa: nessun effetto (GROWL, distorsione, delay), esce su un bus separato
    float glideSec = 0.0f;                     // Multibend: durata della piega verso il nuovo pitch
    float drift1 = 0.0f, drift2 = 0.0f;        // deriva lenta dei due VCO (cent)
    float driftT1 = 0.0f, driftT2 = 0.0f, driftTimer = 0.0f;
    int note = -1;
    uint64_t age = 0;
    float freq = 440.0f, target = 440.0f;
    float ph1 = 0.0f, ph2 = 0.0f;
    float kickPh = 0.0f, kickT = 0.0f;   // m131 KICK LFO: posizione nel giro e tempo dall'ultimo tac
    std::array<float, 8> uph1 {}, uph2 {};   // m120: fasi delle voci dell'unison (VCO1 e VCO2)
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
        WaveTable::get();   // costruisce la tabella (una volta sola) qui, non nel thread audio
        distSub.prepare (sampleRate);
        distBass.prepare (sampleRate);
        satB.prepare (sampleRate); satS.prepare (sampleRate);
        for (auto& b : bus)
        {   // una catena di effetti per pagina (m191)
            b.dist.prepare (sampleRate);
            b.satV.prepare (sampleRate);
            b.delayBuf.assign ((size_t) (sr * 2.0f) + 8, 0.0f);
            b.delayBuf2.assign (b.delayBuf.size(), 0.0f); b.delayWrite2 = 0; b.delayLp2 = 0.0f; b.tSmooth = 0.0f;
            b.delayWrite = 0;
            for (auto& l : b.dfLay) { l.buf.assign (b.delayBuf.size() + (size_t) (sr * 0.02f) + 8, 0.0f); l.active = false; l.held = false; l.fading = false; l.fade = 0.0f; l.lev = 0.0f; }
            b.dfCur = -1; b.dfAbsent = 0.0f; b.dfSeqSeen = params.dlyFrzSeq;
        }
        allSoundOff();
        for (size_t i = 0; i < voices.size(); ++i)
            voices[i].rng.s = 2463534242u + (uint32_t) i * 7919u;
    }

    // pagine (m191): 0 = synth normale (HOME), 1 = ARP/SPLIT, 2 = SEQ, 3 = FREE, 4 = LIVE LOOP, 5 = BASSO (jack RING). Ogni pagina ha la sua catena di effetti
    static constexpr int kPages = 6;
    static int pageOfTag (int tag, int live) { return tag == 200 ? 1 : tag == 201 ? 2 : tag == 203 ? 3 : tag == 202 ? 4 : (tag == 204 || tag == 205 || (tag >= 206 && tag <= 212)) ? 5 : live; }   // 200 ARP, 201 SEQ, 203 FREE, 202 LIVE LOOP, 204 BASSO; il resto (tasti) = pagina attiva
    int livePage = 0;
    float mixSub = 1.0f;   // m209: volume del SUB in HOME
    std::array<float, kPages> mixGain { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f };   // m205: MIXER di HOME, un volume per pagina (0 HOME non si usa); [5] = basso (pagina BASSO, basso dello SPLIT e il loro sub)
    void setLivePage (int p) { livePage = std::clamp (p, 0, kPages - 1); }
    void setParams (const EngineParams& p) { params = p; for (auto& b : bus) b.fx = p; for (auto& q : pp) q = p; }   // di base tutte le pagine hanno gli stessi effetti; il processore li separa con setFxParams
    void setFxParams (int page, const EngineParams& p) { const auto k = (size_t) std::clamp (page, 0, kPages - 1); bus[k].fx = p; pp[k] = p; }   // m193: p porta anche il suono della pagina (oscillatori, filtri, inviluppi...)
    // effetti usati dalla batteria (motore a parte, senza voci): saturatore di armoniche e poi delay, con i parametri impostati con setParams
    float fxProcess (float in, float& side, float satAmt) { return bus[0].processDelay (sr, bus[0].satV.process (in, satAmt), side); }
    float satProcess (float in, float amt) { return bus[0].satV.process (in, amt); }
    float delayProcess (float dry, float feed, float& side) { return bus[0].processDelay (sr, dry, side, feed); }   // feed = quanto entra nel delay (gia' pesato colpo per colpo)

    // chiamata a ogni nota che parte o si spegne (per il MIDI in uscita); solo dal thread audio
    std::function<void (bool on, int note, float vel, int tag, bool bass)> noteTap;
    bool extMute = false;   // m214: pagina SERUM: voci del basso (tag 204/205) mute

    void noteOn (int note, float velocity, int mask = 3, int tag = 0, bool bass = false)
    {
        const EngineParams& params = pp[(size_t) pageOfTag (tag, livePage)];   // m193: ogni pagina ha il suo suono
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
        v->page = pageOfTag (tag, livePage);
        v->gate = true;
        v->fadeG = 1.0f; v->fadeInc = 0.0f;
        v->age = ++counter;
        v->target = f;
        v->freq = f;
        v->glideSec = 0.0f;
        if (! stolen)
        {
            v->ph1 = v->ph2 = 0.0f;
            v->phA = v->phB = 0.0f;
            for (int k = 0; k < 8; ++k) { v->uph1[(size_t) k] = std::fmod ((float) k * 0.381966f, 1.0f); v->uph2[(size_t) k] = std::fmod ((float) k * 0.618034f + 0.1f, 1.0f); }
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
        v->kickPh = 0.0f; v->kickT = 0.0f;   // m131 KICK LFO: il loop riparte da capo a ogni tasto
        if (params.kickOn != 0 && ! bass)
        {
            v->ph2 = 0.0f; v->e2.level = 0.0f;
            for (int k = 0; k < 8; ++k) v->uph2[(size_t) k] = std::fmod ((float) k * 0.618034f + 0.1f, 1.0f);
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

    // m204: fine di una funzione (basso, arpeggio, SEQ, FREE, LIVE LOOP): le voci di quella funzione che suonano non fanno il release, sfumano piano.
    // Vale solo per i tag di funzione (>= 200): i tasti normali e il suono di HOME non si toccano mai.
    bool fadeOnEnd = false;
    float fadeOutSec = 10.0f;
    void releaseVoice (Voice& v)
    {
        if (v.fadeInc > 0.0f) return;   // sta gia' sfumando: lo lascio finire
        if (v.gate && noteTap) noteTap (false, v.note, 0.0f, v.tag, v.bass);
        if (fadeOnEnd && v.gate && v.tag >= 200)
        {
            v.gate = false;
            v.fadeInc = 1.0f / (fadeOutSec * sr);   // l'inviluppo resta dov'e': scende solo il volume
            return;
        }
        v.gate = false;
        v.e1.gateOff();
        v.e2.gateOff(); v.eo.gateOff();
    }

    int countTag (int tag) const { int n = 0; for (const auto& v : voices) if (v.active && v.tag == tag) ++n; return n; }   // prova
    void allNotesOff (int keepTag = -1, int keepTag2 = -1, int keepTag3 = -1, int keepTag4 = -1, int keepTag5 = -1)   // keepTag: le voci di quel tag (LIVE LOOP, FREE col secondo, BASSO col terzo) non si toccano
    {
        for (auto& v : voices)
            if (v.active && (keepTag < 0 || v.tag != keepTag) && (keepTag2 < 0 || v.tag != keepTag2) && (keepTag3 < 0 || v.tag != keepTag3) && (keepTag4 < 0 || v.tag != keepTag4) && (keepTag5 < 0 || v.tag < keepTag5 || v.tag >= keepTag5 + 7))
                releaseVoice (v);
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
        for (auto& b : bus) { std::fill (b.delayBuf.begin(), b.delayBuf.end(), 0.0f); b.delayLp = 0.0f; }
    }

    int activeVoices() const
    {
        int n = 0;
        for (auto& v : voices) n += v.active ? 1 : 0;
        return n;
    }

    // Scrive (somma) n campioni mono in out. Con dryOut escono a parte il basso della tastiera divisa (senza effetti) e il sub (solo
    // distorsione): il chiamante li somma dopo gli altri effetti, uguali su L e R; senza dryOut passano dagli effetti come le altre voci.
    void render (float* out, int n, float* dryOut = nullptr, float* sideOut = nullptr)
    {   // senza pagine separate: tutte le catene sommate in un'uscita sola
        float pg[kPages][64] = {}, sd[kPages][64] = {};
        float* po[kPages]; float* ps[kPages];
        for (int p = 0; p < kPages; ++p) { po[p] = pg[p]; ps[p] = sd[p]; }
        renderPages (po, ps, n, dryOut);
        for (int i = 0; i < n; ++i)
            for (int p = 0; p < kPages; ++p) { out[i] += pg[p][i]; if (sideOut != nullptr) sideOut[i] += sd[p][i]; }
    }

    // Una uscita per pagina (outP[p], sideP[p]: PING PONG), con gli effetti di quella pagina. Con dryOut escono a parte il basso e il sub.
    void renderPages (float* const* outP, float* const* sideP, int n, float* dryOut = nullptr)
    {
        float gP[kPages];   // m193: il volume e' di ogni pagina
        for (int p = 0; p < kPages; ++p) gP[p] = pp[(size_t) p].volume * pp[(size_t) p].volume * 2.0f * pp[(size_t) p].splitGain;
        const float g = gP[(size_t) livePage];
        for (auto& b : bus)
        {   // m134: ogni inserimento del jack crea un nuovo strato congelato; staccando, lo strato resta e sfuma in 15 s: gli strati si accavallano
            if (b.fx.dlyFrzSeq != b.dfSeqSeen) { b.dfSeqSeen = b.fx.dlyFrzSeq; b.dfAbsent = 0.0f; b.dfRelease(); if (b.fx.dlyFrzOn != 0) b.captureDelayFreeze (sr); }
            else if (b.fx.dlyFrzOn != 0 && b.dfCur < 0) b.captureDelayFreeze (sr);
            if (b.fx.dlyFrzOn == 0) b.dfRelease();
            if (b.fx.dlyFrzOn != 0) b.dfAbsent = 0.0f; else b.dfAbsent += (float) n / sr;   // entro 5 s senza jack gli strati restano; oltre sfumano
            if (b.dfAbsent > 5.0f) for (auto& l : b.dfLay) if (l.active && ! l.held) l.fading = true;
        }
        const EngineParams& subFx = bus[(size_t) livePage].fx;
        for (int i = 0; i < n; ++i)
        {
            float mgP[kPages];
            for (int p = 0; p < kPages; ++p)
            {
                mgP[p] = processMg (p);
                const float kd = pp[(size_t) p].kickRate - kickRateSP[(size_t) p];
                if (std::fabs (kd) > 1.0e-6f) { kickRateSP[(size_t) p] += kd * 0.001f; kickHzP[(size_t) p] = (1.0f / 3.0f) * std::exp2 (kKickSpan * kickRateSP[(size_t) p]); }   // m131: la velocita' del KICK LFO scivola, niente scatti
            }
            float sums[kPages] = {};
            float drySum = 0.0f, subSum = 0.0f;
            for (auto& v : voices)
                if (v.active)
                {
                    float y = processVoice (v, mgP[(size_t) v.page]);
                    if ((v.tag >= 206 && v.tag <= 212) || (extMute && v.tag == 204)) { y = 0.0f; v.subOut = 0.0f; }   // m214: pagina SERUM: le note del basso vanno solo al MIDI, niente audio
                    if (v.bass) { y *= mixGain[5]; v.subOut *= mixGain[5]; }   // m205: il basso dello SPLIT segue il volume del basso
                    else v.subOut *= mixGain[(size_t) v.page];
                    if (v.fadeInc > 0.0f)
                    {   // m204: sfumatura d'uscita; a zero la voce si spegne
                        v.fadeG -= v.fadeInc;
                        if (v.fadeG <= 0.0f) { v.active = false; v.fadeInc = 0.0f; v.fadeG = 1.0f; v.subOut = 0.0f; y = 0.0f; }
                        else { const float gf = v.fadeG * v.fadeG; y *= gf; v.subOut *= gf; }
                    }
                    if (v.bass && dryOut != nullptr) drySum += y; else sums[(size_t) v.page] += y;
                    subSum += v.subOut;
                }
            // il basso a mano e il sub non prendono MAI delay ne' riverbero: solo saturazione e distorsione (della pagina che comanda)
            drySum = satB.process (drySum, subFx.satAmt);
            drySum = distBass.process (drySum, subFx.distOn != 0, subFx.distDrive, subFx.distTone, subFx.distLevel, subFx.distAmt);
            subSum = satS.process (subSum, subFx.satAmt) * mixSub;
            for (int p = 0; p < kPages; ++p)
            {
                auto& b = bus[(size_t) p];
                float sum = b.satV.process (sums[p], b.fx.satAmt);
                sum = b.dist.process (sum, b.fx.distOn != 0, b.fx.distDrive, b.fx.distTone, b.fx.distLevel, b.fx.distAmt);
                float dSide = 0.0f;
                sum = b.processDelay (sr, sum, dSide);
                if (sideP != nullptr && sideP[p] != nullptr) sideP[p][i] += std::tanh (dSide * gP[(size_t) p] * mixGain[(size_t) p]);
                sum += b.frozenDelay (sr, dfMute);
                outP[p][i] += std::tanh (sum * gP[(size_t) p] * mixGain[(size_t) p]);
            }
            // il sub e' solo sub: l'unico effetto che puo' ricevere e' la distorsione (quella della pagina attiva), mai delay, GROWL, phaser o riverbero
            subSum = distSub.process (subSum, subFx.distOn != 0, subFx.distDrive, subFx.distTone, subFx.distLevel, subFx.distAmt);
            if (dryOut != nullptr) dryOut[i] += std::tanh ((drySum + subSum) * g);
            else outP[0][i] += subSum * g + drySum * g;
        }
    }

    // PRESET: strati del DLY FREEZE (il suono congelato)
    bool dfMute = false;   // in attesa di Shift dopo il richiamo di un preset: i congelati non suonano
    void exportFreeze (std::vector<float>& o, int pg = 0) const
    {
        auto& dfLay = bus[(size_t) pg].dfLay; o.push_back ((float) bus[(size_t) pg].dfCur);
        for (const auto& l : dfLay)
        {
            o.push_back (l.active ? 1.0f : 0.0f); o.push_back (l.held ? 1.0f : 0.0f); o.push_back (l.fading ? 1.0f : 0.0f);
            o.push_back ((float) l.L); o.push_back ((float) l.F); o.push_back ((float) l.pos); o.push_back (l.fade); o.push_back (l.lev);
            const int n = l.active ? l.L + l.F : 0;
            o.push_back ((float) n);
            if (n > 0) o.insert (o.end(), l.buf.begin(), l.buf.begin() + n);
        }
    }
    bool importFreeze (const std::vector<float>& s, size_t& i, int seqNow, int pg = 0)
    {
        auto get = [&] (float& v) { if (i >= s.size()) return false; v = s[i++]; return true; };
        float cur = 0;
        if (! get (cur)) return false;
        for (auto& l : bus[(size_t) pg].dfLay)
        {
            float a = 0, h = 0, f = 0, L = 0, F = 0, p = 0, n = 0;
            if (! get (a) || ! get (h) || ! get (f) || ! get (L) || ! get (F) || ! get (p) || ! get (l.fade) || ! get (l.lev) || ! get (n)) return false;
            l.active = a > 0.5f; l.held = h > 0.5f; l.fading = f > 0.5f; l.L = (int) L; l.F = (int) F; l.pos = (int) p;
            if (n > 0)
            {
                if (i + (size_t) n > s.size() || (size_t) n > l.buf.size()) return false;
                std::copy (s.begin() + (std::ptrdiff_t) i, s.begin() + (std::ptrdiff_t) (i + (size_t) n), l.buf.begin()); i += (size_t) n;
            }
        }
        bus[(size_t) pg].dfCur = (int) cur; bus[(size_t) pg].dfSeqSeen = seqNow; bus[(size_t) pg].dfAbsent = 0.0f;   // niente nuovo strato al richiamo
        return true;
    }

private:
    Saturator satB, satS; // basso, sub (ognuno con la sua continua e il suo inviluppo); quello delle voci e' in ogni catena di pagina

    float sr = 44100.0f;
    static constexpr float kDual = 1.4f;   // compensazione di livello dei due percorsi rispetto a quello unico
    float bassA = 0.0f, bassD = 0.5f, bassS = 1.0f, bassR = 0.15f;   // basso dello split: attacco al minimo, nota continua (sustain pieno)
    EngineParams params;
    std::array<Voice, kNumVoices> voices;
    uint64_t counter = 0;

    // MG
    std::array<EngineParams, kPages> pp;   // m193: i controlli di ogni pagina
    std::array<float, kPages> mgFreqSeen { -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f }, mgHzP {};
    std::array<float, kPages> mgPhaseP {}, mgRandAP {}, mgRandBP {}, kickRateSP {}, kickHzP { 1.0f / 3.0f, 1.0f / 3.0f, 1.0f / 3.0f, 1.0f / 3.0f, 1.0f / 3.0f, 1.0f / 3.0f };

    static constexpr float kKickSpan = 11.550747f;   // log2 (3000): da 1/3 Hz a 1000 Hz
    Rng mgRng;

    Ds1 distSub; // distorsione dedicata al sub (stesse regolazioni della distorsione generale)
    Ds1 distBass; // distorsione dedicata al basso a mano dello split

    // CATENA DI EFFETTI DI UNA PAGINA (m191): saturatore, distorsione, delay e DLY FREEZE, con i parametri `fx` di quella pagina
    struct FxBus
    {
        Saturator satV;
        Ds1 dist;
        EngineParams fx;
        std::vector<float> delayBuf;
        // DLY FREEZE (m134, a strati): copia dell'ultimo giro del delay (lunga quanto il tempo di delay) che suona in loop; uscita = livello VALUE x dissolvenza (15 s allo stacco del jack).
        // Fino a 4 strati insieme: staccando e riattaccando il jack lo strato vecchio continua a sfumare e se ne crea uno nuovo.
        struct DfLayer { std::vector<float> buf; int L = 0, F = 0, pos = 0; float fade = 0.0f, lev = 0.0f; bool active = false, held = false, fading = false; };
        std::array<DfLayer, 4> dfLay;
        float dfAbsent = 0.0f;
        int dfCur = -1, dfSeqSeen = 0;
        int delayWrite = 0, delayWrite2 = 0;
        std::vector<float> delayBuf2; float delayLp2 = 0.0f, tSmooth = 0.0f;
        float delayLp = 0.0f;
        float wowPhase = 0.0f, flutterState = 0.0f;
        Rng delayRng;

        void dfRelease() { if (dfCur >= 0) { dfLay[(size_t) dfCur].held = false; dfCur = -1; } }
        // m193: il delay e' A TEMPO: un quarto del tempo generale (ESP 5 / Ableton) moltiplicato per la divisione scelta con DLY TIME: 1/16, 1/8, 1/4 (a riposo), 1/2, 1 battuta
        float delayTimeSec() const
        {
            static const float kMul[5] = { 0.25f, 0.5f, 1.0f, 2.0f, 4.0f };
            const int idx = std::clamp ((int) (std::clamp (fx.delayTime, 0.0f, 1.0f) * 5.0f), 0, 4);
            const float bpm = std::clamp (fx.tempoBpm, 20.0f, 400.0f);
            return 60.0f / bpm * kMul[idx];
        }
        void captureDelayFreeze (float sr)
        {
            int slot = -1;
            for (int i = 0; i < (int) dfLay.size() && slot < 0; ++i) if (! dfLay[(size_t) i].active) slot = i;
            if (slot < 0) { float best = 2.0f; for (int i = 0; i < (int) dfLay.size(); ++i) if (! dfLay[(size_t) i].held && dfLay[(size_t) i].fade < best) { best = dfLay[(size_t) i].fade; slot = i; } }
            if (slot < 0) slot = 0;
            auto& l = dfLay[(size_t) slot];
            const int size = (int) delayBuf.size();
            const float tSec = delayTimeSec();
            const int L = std::clamp ((int) (tSec * sr), 64, size - 16);
            l.F = std::min ((int) (0.01f * sr), L / 2);   // dissolvenza incrociata di 10 ms al punto di giunzione del loop
            for (int k = -l.F; k < L; ++k)
                l.buf[(size_t) (k + l.F)] = delayBuf[(size_t) ((((delayWrite - L + k) % size) + size) % size)];
            l.L = L; l.pos = 0; l.fade = 1.0f; l.lev = 0.0f; l.active = true; l.held = true; l.fading = false;
            dfCur = slot;
        }
        float frozenDelay (float sr, bool mute)
        {
            if (mute) return 0.0f;
            float sum = 0.0f;
            for (auto& l : dfLay)
            {
                if (! l.active) continue;
                if (l.held) l.lev += (fx.dlyFrzLevel - l.lev) * 0.002f;
                else if (l.fading)
                {
                    l.fade -= 1.0f / (15.0f * sr);   // sfuma in 15 secondi, col livello che aveva
                    if (l.fade <= 0.0f) { l.fade = 0.0f; l.active = false; continue; }
                }
                float y;
                if (l.pos < l.L - l.F) y = l.buf[(size_t) (l.pos + l.F)];
                else
                {
                    const float t = (float) (l.pos - (l.L - l.F)) / (float) std::max (1, l.F);
                    y = l.buf[(size_t) (l.pos + l.F)] * (1.0f - t) + l.buf[(size_t) (l.pos - l.L + l.F)] * t;
                }
                if (++l.pos >= l.L) l.pos = 0;
                sum += y * l.lev * l.fade;
            }
            return sum;
        }
        float processDelay (float sr, float in, float& side, float feed = 1.0e30f)
        {
            if (feed > 1.0e29f) feed = in;
            const float amt = fx.delayAmt;
            const float tTarget = delayTimeSec();
            if (tSmooth <= 0.0f) tSmooth = tTarget;
            tSmooth += (tTarget - tSmooth) * (8.0f / sr);   // il passo di 1 BPM scivola senza click
            const float tSec = tSmooth;
            wowPhase += 0.6f / sr;
            if (wowPhase >= 1.0f) wowPhase -= 1.0f;
            flutterState += (delayRng.next() - flutterState) * (40.0f / sr);
            const float mod = fx.delayWow * (0.004f * std::sin (kTwoPi * wowPhase) + 0.0008f * flutterState);
            const float dSamples = std::clamp ((tSec + mod) * sr, 2.0f, (float) delayBuf.size() - 4.0f);

            const int size = (int) delayBuf.size();
            float rp = (float) delayWrite - dSamples;
            while (rp < 0.0f) rp += (float) size;
            const int i0 = (int) rp;
            const float fr = rp - (float) i0;
            const int i1 = (i0 + 1) % size;
            const float delayed = delayBuf[(size_t) i0] * (1.0f - fr) + delayBuf[(size_t) i1] * fr;

            const float toneHz = 800.0f * std::pow (15.0f, fx.delayTone);
            const float a = std::exp (-kTwoPi * toneHz / sr);
            delayLp = (1.0f - a) * delayed + a * delayLp;

            side = 0.0f;
            if (fx.delayPP != 0)
            {
                // PING PONG: la prima ripetizione esce a sinistra, la seconda a destra, poi di nuovo a sinistra
                float rp2 = (float) delayWrite2 - dSamples;
                while (rp2 < 0.0f) rp2 += (float) size;
                const int j0 = (int) rp2; const float fr2 = rp2 - (float) j0; const int j1 = (j0 + 1) % size;
                const float d2 = delayBuf2[(size_t) j0] * (1.0f - fr2) + delayBuf2[(size_t) j1] * fr2;
                delayLp2 = (1.0f - a) * d2 + a * delayLp2;
                delayBuf[(size_t) delayWrite] = std::tanh (feed * amt + delayLp2 * fx.delayFb * 1.1f);
                delayBuf2[(size_t) delayWrite2] = std::tanh (delayLp);
                delayWrite = (delayWrite + 1) % size; delayWrite2 = (delayWrite2 + 1) % size;
                side = 0.5f * (delayed - d2) * fx.fxWet;
                return in + 0.5f * (delayed + d2) * fx.fxWet;
            }
            delayBuf[(size_t) delayWrite] = std::tanh (feed * amt + delayLp * fx.delayFb * 1.1f);
            delayWrite = (delayWrite + 1) % size;
            if (! delayBuf2.empty()) { delayBuf2[(size_t) delayWrite2] = 0.0f; delayWrite2 = (delayWrite2 + 1) % size; delayLp2 = 0.0f; }

            return in + delayed * fx.fxWet; // AMOUNT = quanto entra nel delay; il secco resta sempre al massimo; fxWet = master dry/wet (EFX D/W)
        }
    };
    std::array<FxBus, kPages> bus;

    Voice* allocate()
    {
        for (auto& v : voices)
            if (! v.active) return &v;
        Voice* best = nullptr;
        for (auto& v : voices)
            if (v.e2.st == Env2::Release && (best == nullptr || v.e2.level < best->e2.level))
                best = &v;
        if (best != nullptr) return best;
        for (auto& v : voices)
            if (v.fadeInc > 0.0f && (best == nullptr || v.fadeG < best->fadeG))
                best = &v;
        if (best != nullptr) return best;
        best = &voices[0];
        for (auto& v : voices)
            if (v.age < best->age) best = &v;
        return best;
    }

    float processMg (int pg)
    {
        const EngineParams& params = pp[(size_t) pg];
        float& mgPhase = mgPhaseP[(size_t) pg]; float& mgRandA = mgRandAP[(size_t) pg]; float& mgRandB = mgRandBP[(size_t) pg];
        if (params.mgFreq != mgFreqSeen[(size_t) pg]) { mgFreqSeen[(size_t) pg] = params.mgFreq; mgHzP[(size_t) pg] = 0.1f * std::pow (200.0f, params.mgFreq); }   // 0.1 - 20 Hz
        const float hz = mgHzP[(size_t) pg];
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
        const EngineParams& params = pp[(size_t) v.page];   // m193: la voce suona con i controlli della sua pagina
        const float kickHz = kickHzP[(size_t) v.page];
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
        // m131 KICK LFO: a ogni giro il VCO2 riparte da zero (fase, inviluppo, caduta d'intonazione); nuovi tac solo col tasto tenuto
        const bool kick = params.kickOn != 0 && ! v.bass;
        float kickTs = 1.0f, kickSemis = 0.0f;
        if (kick)
        {
            const float per = 1.0f / kickHz;
            v.kickPh += kickHz / sr;
            if (v.kickPh >= 1.0f)
            {
                v.kickPh -= std::floor (v.kickPh);
                if (v.gate)
                {
                    v.kickT = 0.0f;
                    v.ph2 = 0.0f;
                    for (int k = 0; k < 8; ++k) v.uph2[(size_t) k] = std::fmod ((float) k * 0.618034f + 0.1f, 1.0f);
                    v.e2.level = 0.0f; v.e2.st = Env2::Attack;
                }
            }
            v.kickT += 1.0f / sr;
            // attacco + decay piu' lunghi del giro: si accorciano da soli, cosi' i tac non si accavallano
            const float ad = knobTime (params.eg2Attack, 0.001f, 10.0f) + knobTime (params.eg2Decay, 0.005f, 10.0f);
            kickTs = std::min (1.0f, 0.9f * per / ad);
            // caduta d'intonazione: parte da +kickPunch * 48 semitoni e crolla in circa 12 ms (piu' corta se il giro e' piu' corto)
            const float tau = std::min (0.012f, 0.15f * per);
            kickSemis = params.kickPunch * 48.0f * std::exp (-v.kickT / tau);
            v.a2 = 1.0f;   // la forma del tac la da' solo l'inviluppo del VCO2
        }
        const float e2 = v.e2.process (knobTime (v.bass ? bassA : params.eg2Attack, 0.001f, 10.0f) * kickTs,
                                       knobTime (v.bass ? bassD : params.eg2Decay, 0.005f, 10.0f) * kickTs,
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
                                       * std::exp2 ((vco2PitchSemitones (params.vco2Pitch) + v.drift2 * 0.03f + (kick ? kickSemis : 0.0f)) / 12.0f),
                                   fMax);   // m132: caduta d'intonazione del KICK LFO sul VCO2
        const float dt1 = f1 / sr, dt2 = f2 / sr;
        v.ph1 += dt1; bool wrap1 = false; if (v.ph1 >= 1.0f) { v.ph1 -= 1.0f; wrap1 = true; }
        v.ph2 += dt2; if (v.ph2 >= 1.0f) v.ph2 -= 1.0f;

        // WAVES (manopola ex PW, m124): wavetable su tutta la corsa. Due oscillatori extra (agganciati in fase a VCO1 e VCO2) leggono una tabella
        // di 42 frame (sync, FM, vocali, fold, PWM, ring, metallo) e si sommano ai VCO senza toccarli; a manopola 0 sono muti.
        auto ss = [] (float u) { u = std::clamp (u, 0.0f, 1.0f); return u * u * (3.0f - 2.0f * u); };
        const float wp = v.bass ? 0.0f : params.vco1Pw;     // il basso della tastiera divisa non prende WAVES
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

        // coppia VCO1 + VCO2: una volta sola, oppure una volta per ogni voce dell'unison
        auto pairOsc = [&] (float p1, float d1, float p2, float d2, float& O1, float& O2)
        {
            const float rr1 = wave1 (p1, d1);                          // VCO1 normale: serve come base del ring del VCO2
            O1 = rr1; O2 = wave2 (p2, d2, rr1);
        };
        float o1 = 0.0f, o2 = 0.0f;
        const int nUni = v.bass ? 1 : std::clamp (params.unison, 1, kMaxUnison);   // m120: UNISON (il basso dello split resta una voce sola; il sub e' a parte)
        if (nUni <= 1)
            pairOsc (v.ph1, dt1, v.ph2, dt2, o1, o2);
        else
        {
            // voci dell'unison: frequenze distribuite in modo simmetrico da -detune a +detune (in cent), ognuna con la sua fase
            float s1 = 0.0f, s2 = 0.0f;
            for (int k = 0; k < nUni; ++k)
            {
                const float pos = -1.0f + 2.0f * (float) k / (float) (nUni - 1);
                const float ratio = std::exp2 (pos * params.unisonDetune * (1.0f / 1200.0f));
                const float d1 = dt1 * ratio, d2 = dt2 * ratio;
                v.uph1[(size_t) k] += d1; if (v.uph1[(size_t) k] >= 1.0f) v.uph1[(size_t) k] -= 1.0f;
                v.uph2[(size_t) k] += d2; if (v.uph2[(size_t) k] >= 1.0f) v.uph2[(size_t) k] -= 1.0f;
                float a = 0.0f, b = 0.0f;
                pairOsc (v.uph1[(size_t) k], d1, v.uph2[(size_t) k], d2, a, b);
                s1 += a; s2 += b;
            }
            const float g = 1.0f / std::sqrt ((float) nUni);   // somma incoerente: il livello resta quello di una voce sola
            o1 = s1 * g; o2 = s2 * g;
        }

        // oscillatori extra A e B: leggono il wavetable alla posizione WAVES, alla frequenza del VCO1 e del VCO2 (fase agganciata, sfasata di un quarto di ciclo)
        // Peso = VOL/LVL (GROWL LEVEL, 0,5 = pari ai VCO, 1 = doppio); la somma e' normalizzata sulla potenza, quindi girare WAVES cambia il timbro e non il volume.
        float layA = 0.0f, layB = 0.0f, cw = 1.0f;
        const float lay = std::min (1.0f, wp / 0.20f);   // m127: entra in modo lineare sui primi 20% della corsa (prima in 4%: nulla, poi di colpo)
        if (lay > 0.0005f)
        {
            v.phA = v.ph1 + 0.25f; if (v.phA >= 1.0f) v.phA -= 1.0f;
            v.phB = v.ph2 + 0.25f; if (v.phB >= 1.0f) v.phB -= 1.0f;
            const auto& wt = WaveTable::get();
            const float lw = lay * 2.0f * params.growlLevel;
            cw = 1.0f / std::sqrt (1.0f + lw * lw);
            layA = lw * cw * wt.read (v.phA, f1, sr, wp);
            layB = lw * cw * wt.read (v.phB, f2, sr, wp);
        }

        // ogni VCO ha il suo inviluppo EG2 e la sua rampa di attacco: VCO2 = manopole da sole, VCO1 = Shift + manopole
        v.a1 = std::min (1.0f, v.a1 + 1.0f / (knobTime (v.bass ? bassA : params.eg2Attack1, 0.001f, 10.0f) * sr));
        if (! kick) v.a2 = std::min (1.0f, v.a2 + 1.0f / (knobTime (v.bass ? bassA : params.eg2Attack, 0.001f, 10.0f) * sr));
        float x1 = (v.mask & 1) != 0 ? params.mixVco1 * (o1 * cw + layA) * v.a1 : 0.0f;
        float x2 = (v.mask & 2) != 0 ? params.mixVco2 * (o2 * cw + layB) * v.a2 : 0.0f;
        float x = x1 + x2;
        const float nz = params.noiseAdd > 0.0f ? params.noiseAdd * v.rng.next() : 0.0f;
        x += nz;
        // due percorsi di filtro: VCO1 e VCO2 hanno cutoff indipendenti.
        x2 += nz;

        // HPF -> LPF: due percorsi, VCO1 (inviluppo e cutoff 1) e VCO2 (inviluppo e cutoff 2).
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
        const float alpha = kick ? 1.0f : std::clamp (diff / 0.04f, 0.0f, 1.0f);   // 0 = percorso unico, 1 = due percorsi; passaggio morbido (m131: KICK LFO = sempre due percorsi)
        path (v.hpfS, v.lpfS, x, params.lpfCut, e2, params.lpfPeak, outS);
        if (alpha > 0.0f)
        {
            path (v.hpf, v.lpf, x1, params.lpfCut1, eo, params.lpfPeak1, out1);
            path (v.hpf2, v.lpf2, x2, params.lpfCut, e2, params.lpfPeak, out2);
        }

        // sub (jack 24): seno un'ottava sotto il VCO1, segue livello e attacco del VCO1 e il VCA. Esce a parte: mono, senza filtri ne' effetti
        if ((v.mask & 1) != 0 && params.subLevel > 0.0005f && (v.bass || v.page == 5))   // m210: il sub segue SOLO il basso (basso dello SPLIT o pagina BASSO), mai l'oscillatore dell'arpeggio o delle altre pagine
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
};

} // namespace cp
