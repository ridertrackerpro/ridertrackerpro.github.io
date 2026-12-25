// Arpeggiatore "4ware": forma ricavata dall'analisi del MIDI (non le note del brano).
//  - passi da 1/16, ciclo di 5 passi indipendente dalla battuta da 16 (fase che si riallinea ogni 5 battute)
//  - pedale basso su 3 passi su 5 + due voci alte: [medio, basso, basso, alto, basso]
//  - cella variante [basso', alto, basso', medio, basso'] all'inizio/fine frase
//  - fill ogni 8 battute con salto in alto (+24..+31 semitoni)
//  - note legato (durata = 1 passo), velocity piatta
//  - LUNGHEZZA del ciclo da 3 a 16 passi (5 = originale) e VARIAZIONE dell'ordine delle note
//    (inverso, rotazioni, zigzag, rimescolamenti fissi, casuale a ogni battuta)
// Nessuna dipendenza da JUCE.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>
#include "Chords.h"

namespace cp
{
struct ArpContext
{
    int pedal = 48;  // nota piu' bassa dell'accordo
    int third = 3;   // terza dell'accordo (3, 4, oppure 2/5 per sus)
    int fifth = 7;
    int notes[16] = {};  // note della sorgente, in ordine crescente (servono ai type 4..19)
    int played[16] = {}; // le stesse note nell'ordine in cui sono state premute (type As Played)
    int count = 0;
    int degrees = 0;     // note del disegno fissato dal primo accordo (0 = quelle dell'accordo attuale)
};

inline ArpContext makeArpContext (const int* notes, int count)
{
    ArpContext c;
    if (count <= 0)
        return c;

    c.count = std::min (count, 16);
    for (int i = 0; i < c.count; ++i) { c.notes[i] = notes[i]; c.played[i] = notes[i]; }
    std::sort (c.notes, c.notes + c.count);

    int lo = 127;
    for (int i = 0; i < count; ++i) lo = std::min (lo, notes[i]);
    c.pedal = lo;

    bool pc[12] = {};
    for (int i = 0; i < count; ++i) pc[(notes[i] - lo) % 12] = true;

    c.third = pc[3] ? 3 : pc[4] ? 4 : pc[2] ? 2 : pc[5] ? 5 : 3; // senza terza: minore (come i brani di riferimento)
    c.fifth = pc[7] ? 7 : pc[6] ? 6 : pc[8] ? 8 : 7;
    return c;
}

inline int64_t floorDiv (int64_t a, int64_t b) { int64_t q = a / b; return (a % b != 0 && ((a < 0) != (b < 0))) ? q - 1 : q; }
inline int64_t floorMod (int64_t a, int64_t b) { return a - floorDiv (a, b) * b; }

constexpr int kArpMaxLen = 16;

// Tempo libero (manopola TEMPO 0..1): scala esponenziale da 3 a 12000 BPM.
// Con 1/16: da una nota ogni 5 secondi fino a circa 800 note al secondo (suono praticamente continuo).
// m128: tempo libero e tempo del delay in BPM interi: 57..184, 120 al centro (1 BPM per passo MIDI)
constexpr double kArpBpmMin = 57.0, kArpBpmMax = 184.0;
constexpr float kBpmCenterNorm = 63.0f / 127.0f; // 120 BPM
inline int bpmIntFromNorm (double x) { return 57 + (int) std::lround (std::clamp (x, 0.0, 1.0) * 127.0); }
inline double arpFreeBpm (double x) { return (double) bpmIntFromNorm (x); }
inline double arpFreeBpmToNorm (double bpm) { return std::clamp ((std::round (bpm) - kArpBpmMin) / 127.0, 0.0, 1.0); }

// Lunghezze del ciclo selezionabili e variazioni d'ordine (indici dei parametri).
inline int arpLenFromIndex (int idx)
{
    static const int lens[] = { 3, 4, 5, 6, 7, 8, 9, 10, 12, 16 };
    return lens[std::clamp (idx, 0, 9)];
}
constexpr int kArpSeqCount = 12; // 0 As is, 1 Reverse, 2..5 Rotate 1..4, 6 Zigzag, 7..10 Shuffle A..D, 11 Random

// Rimescolamento deterministico di 0..len-1 (stesso seme = stesso ordine, sempre).
inline void shuffledOrder (int len, uint32_t seed, int* out)
{
    for (int i = 0; i < len; ++i) out[i] = i;
    uint32_t s = seed * 2654435761u + 12345u;
    for (int i = len - 1; i > 0; --i)
    {
        s = s * 1664525u + 1013904223u;
        const int j = (int) ((s >> 8) % (uint32_t) (i + 1));
        std::swap (out[i], out[j]);
    }
}

// Posizione dentro il ciclo dopo la variazione d'ordine: stesso ciclo di note, suonate in ordine diverso.
inline int arpSeqPos (int pos, int len, int seq, int64_t bar)
{
    switch (seq)
    {
        case 0:  return pos;
        case 1:  return len - 1 - pos;
        case 2: case 3: case 4: case 5: return (pos + (seq - 1)) % len;
        case 6:  return (pos % 2 == 0) ? pos / 2 : len - 1 - pos / 2; // zigzag: 0, ultimo, 1, penultimo ...
        default:
        {
            static const uint32_t seeds[4] = { 11u, 23u, 37u, 59u };
            int order[kArpMaxLen];
            const uint32_t seed = (seq == 11) ? (uint32_t) (bar * 7919 + 101) : seeds[std::clamp (seq - 7, 0, 3)];
            shuffledOrder (len, seed, order);
            return order[pos];
        }
    }
}

constexpr int kArpTypeCount = 22; // 0..3 = 4ware (Pedal, Pedal Walk, Variant, Phrase), 4..19 = sequenze sulle note dell'accordo, 20 = As Played, 21 = Moroder
constexpr int kArpAsPlayed = 20;
constexpr int kArpMoroder = 21;   // m207: giro di I Feel Love sulla nota piu' bassa tenuta: fondamentale, fondamentale, quinta sotto, settima minore sotto (C C G Bb)

// Insieme di note da cui pescano i type 4..19: le note della sorgente, ripetute su 1..4 ottave.
// Con meno di 3 note (un solo tasto, accordi spenti) si usano radice, terza e quinta.
inline int arpBuildPool (const ArpContext& c, int octaves, int* pool, bool asPlayed = false)
{
    int base[16];
    int m = 0;
    if (c.count >= 3)
    {
        const int* src = asPlayed ? c.played : c.notes;
        for (int i = 0; i < c.count; ++i) base[m++] = src[i];
    }
    else
    {
        base[m++] = c.pedal; base[m++] = c.pedal + c.third; base[m++] = c.pedal + c.fifth;
    }
    int lo = base[0], hi = base[0];
    for (int i = 1; i < m; ++i) { lo = std::min (lo, base[i]); hi = std::max (hi, base[i]); }
    const int span = hi - lo;
    const int shift = 12 * (span / 12 + 1);
    const int oct = std::clamp (octaves, 1, 4);
    // il disegno ha m0 gradi (quelli del primo accordo): sull'accordo nuovo ogni grado diventa la sua nota,
    // se l'accordo ha meno note il grado in piu' sale di un'ottava
    const int m0 = c.degrees > 0 ? std::clamp (c.degrees, 1, 16) : m;
    int P = 0;
    for (int o = 0; o < oct; ++o)
        for (int d = 0; d < m0; ++d)
            pool[P++] = std::clamp (base[d % m] + shift * (o + d / m), 0, 127);
    return P;
}

// Sequenze dei type 4..19. i = posizione nel ciclo, P = note del pool. Restituisce l'indice nel pool
// e (octAdd) un'eventuale ottava in piu'.
inline int arpPatternIndex (int type, int64_t i64, int P, int64_t step, int& octAdd)
{
    octAdd = 0;
    const int i = (int) (i64 < 0 ? 0 : i64 % 1000000);
    if (P <= 1) return 0;
    const auto converge = [&] (int q) { return (q % 2 == 0) ? q / 2 : P - 1 - q / 2; };
    switch (type)
    {
        case 4:
        case 20: return i % P;                                                   // Up (20 = As Played: il pool e' gia' nell'ordine di pressione)
        case 5:  return P - 1 - (i % P);                                         // Down
        case 6:  { const int per = std::max (1, 2 * P - 2), q = i % per;         // Up-Down
                   return q < P ? q : 2 * P - 2 - q; }
        case 7:  { const int per = std::max (1, 2 * P - 2), q = i % per;         // Down-Up
                   return P - 1 - (q < P ? q : 2 * P - 2 - q); }
        case 8:  { const int q = i % (2 * P);                                    // Up-Down con le note estreme ripetute
                   return q < P ? q : 2 * P - 1 - q; }
        case 9:  return converge (i % P);                                        // Converge: dalle estremita' al centro
        case 10: return converge (P - 1 - (i % P));                              // Diverge: dal centro alle estremita'
        case 11: return (i % 2 == 0) ? 0 : 1 + (i / 2) % (P - 1);                // Thumb Up: la nota bassa tra le altre
        case 12: return (i % 2 == 0) ? P - 1 : (i / 2) % (P - 1);                // Pinky Up: la nota alta tra le altre
        case 13: return (2 * i + (2 * i) / P) % P;                               // Skip: una nota si e una no
        case 14: return (i / 2 + i % 2) % P;                                     // Walk Pairs: coppie che avanzano
        case 15: octAdd = 12 * (i % 2); return (i / 2) % P;                      // Octave Pulse: ogni nota con la sua ottava
        case 16: return (i / 2 + (i % 2) * 2) % P;                               // Leapfrog: due avanti, uno indietro
        case 17: { uint32_t s = (uint32_t) step * 2654435761u + 40503u;          // Random: cambia a ogni passo
                   s ^= s >> 15; s *= 2246822519u; s ^= s >> 13;
                   return (int) ((s >> 8) % (uint32_t) P); }
        case 18: { int order[64]; shuffledOrder (std::min (P, 64), 71u, order);  // Shuffle: ordine fisso rimescolato
                   return order[i % std::min (P, 64)]; }
        default: return (i / 3 + i % 3) % P;                                     // Cascade: tre note che salgono scalando
    }
}

// order: 0 Pedal, 1 Pedal Walk, 2 Variant, 3 Phrase, 4..19 sequenze sulle note. octaves: 1..4 (limite di estensione verso l'alto).
// len: lunghezza del ciclo in passi (5 = come 4ware). seq: variazione dell'ordine delle note (0 = originale).
inline int arpPitch (const ArpContext& c, int order, int octaves, int64_t step, int stepsPerBar,
                     int len = 5, int seq = 0)
{
    len = std::clamp (len, 2, kArpMaxLen);
    const int64_t bar = floorDiv (step, stepsPerBar);
    const int64_t stepInBar = step - bar * stepsPerBar;
    const int64_t phrase = floorDiv (bar, 8);
    const int pb = (int) (bar - phrase * 8); // battuta dentro la frase (0..7)
    const bool minor = (c.third == 3);
    const bool evenPhrase = (phrase % 2 == 0);

    const int midWalk[4] = { 12, 14, c.third + 12, 14 };
    const int mid = (order == 0) ? 12 : midWalk[floorMod (floorDiv (bar, 2), 4)];
    const int hi = (minor && evenPhrase) ? c.third + 12 : c.fifth + 12;
    const int far = evenPhrase ? c.third + 24 : c.fifth + 24;
    const int lowAlt = c.third;

    if (order == kArpMoroder)
    {
        static const int off[4] = { 0, 0, -5, -2 };
        return std::clamp (c.pedal + off[floorMod (step, (int64_t) 4)], 0, 127);
    }
    if (order >= 4)
    {
        int pool[64];
        const int P = arpBuildPool (c, octaves, pool, order == kArpAsPlayed);
        const int pos = arpSeqPos ((int) floorMod (step, len), len, seq, bar);
        int octAdd = 0;
        const int j = arpPatternIndex (std::min (order, kArpTypeCount - 1), pos, P, step, octAdd);
        return std::clamp (pool[std::clamp (j, 0, P - 1)] + octAdd, 0, 127);
    }

    int rel = 0;
    const bool fillBar = (order == 3 && pb == 7);
    const bool afterFill = (order == 3 && pb == 0 && bar > 0 && stepInBar < 10);

    // posti del ciclo (con len = 5: mid a 0, hi a 3, e nella variante hi a 1, mid a 3)
    const auto at = [&] (double f) { return (int) std::lround (f * len); };
    const int baseHi = at (0.6), varHi = at (0.2), varMid = at (0.6);

    if (order == 2 || fillBar || afterFill)
    {
        // cella variante, ancorata a inizio battuta (nei fill) o libera (Variant)
        const int pos = arpSeqPos ((int) floorMod (order == 2 ? step : stepInBar, len), len, seq, bar);
        if (pos == varHi)       rel = fillBar ? far : hi;
        else if (pos == varMid) rel = mid;
        else                    rel = lowAlt;
    }
    else
    {
        // cella di base, fase libera; con cicli lunghi entrano anche quinta e nona come colore
        const int pos = arpSeqPos ((int) floorMod (step, len), len, seq, bar);
        if (pos == 0)            rel = mid;
        else if (pos == baseHi)  rel = hi;
        else if (len >= 7 && pos == at (0.3)) rel = c.fifth;
        else if (len >= 10 && pos == at (0.8)) rel = 14;
        else                     rel = 0;
    }

    const int limit = 12 * std::clamp (octaves, 1, 4) + 7;
    while (rel > limit) rel -= 12;
    return std::clamp (c.pedal + rel, 0, 127);
}

// Orologio dell'arpeggiatore: trasforma il tempo in eventi di nota (offset in campioni dentro il blocco).
class ArpRunner
{
public:
    struct Event { int offset; bool on; int pitch; };

    void reset() { running = false; sounding = false; }

    void process (int n, double sr, bool active, const ArpContext& ctx, int order, int octaves,
                  double stepBeats, bool grid, double ppqStart, double bpm, std::vector<Event>& out,
                  int len = 5, int seq = 0, bool quantStart = false)
    {
        if (! active)
        {
            if (sounding) { out.push_back ({ 0, false, cur }); sounding = false; }
            running = false;
            return;
        }

        if (running && grid != lastGrid)
            running = false;
        lastGrid = grid;

        const int stepsPerBar = std::max (1, (int) std::lround (4.0 / stepBeats));
        auto trigger = [&] (int offset, int64_t idx)
        {
            if (sounding) out.push_back ({ offset, false, cur });
            cur = arpPitch (ctx, order, octaves, idx, stepsPerBar, len, seq);
            out.push_back ({ offset, true, cur });
            sounding = true;
            lastIdx = idx;
        };

        if (grid)
        {
            const double beatsPerSample = bpm / 60.0 / sr;
            const double endPpq = ppqStart + n * beatsPerSample;

            if (! running)
            {
                running = true;
                if (quantStart) lastIdx = (int64_t) std::ceil (ppqStart / stepBeats - 1.0e-9) - 1;   // m193: aggancio a un giro o a un sequencer: la prima nota aspetta il prossimo step della griglia
                else
                    trigger (0, (int64_t) std::floor (ppqStart / stepBeats + 1.0e-9));
            }

            for (int64_t k = (int64_t) std::ceil (ppqStart / stepBeats - 1.0e-9);; ++k)
            {
                const double bp = (double) k * stepBeats;
                if (bp >= endPpq - 1.0e-12) break;
                if (k != lastIdx)
                    trigger (std::clamp ((int) ((bp - ppqStart) / beatsPerSample), 0, n - 1), k);
            }
        }
        else
        {
            const double spp = stepBeats * 60.0 / bpm * sr;
            if (! running)
            {
                running = true;
                freeIdx = 0;
                countdown = spp;
                trigger (0, 0);
            }

            double t = 0.0;
            while (countdown < (double) n - t - 1.0e-6) // un passo esattamente a fine blocco cade nel blocco dopo
            {
                t += countdown;
                ++freeIdx;
                trigger (std::clamp ((int) std::lround (t), 0, n - 1), freeIdx);
                countdown = spp;
            }
            countdown -= ((double) n - t);
        }
    }

    bool isSounding() const { return sounding; }
    // m200: orologio libero dell'arpeggio (senza griglia): posizione in quarti a fine blocco, per tenere il basso staccato sullo stesso tempo
    bool runningFree() const { return running && ! lastGrid; }
    double freeBeatPos (double stepBeats, double bpm, double sr) const
    {
        const double spp = stepBeats * 60.0 / bpm * sr;
        return ((double) freeIdx + 1.0 - countdown / spp) * stepBeats;
    }

private:
    bool running = false, sounding = false, lastGrid = false;
    int cur = 0;
    int64_t lastIdx = -1, freeIdx = 0;
    double countdown = 0.0;
};

} // namespace cp
