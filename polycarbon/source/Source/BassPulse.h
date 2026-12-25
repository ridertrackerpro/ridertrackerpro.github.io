#pragma once
#include <vector>
#include <cmath>
#include <cstdint>
#include <algorithm>

// m200: BASSO STACCATO (jack RING = pagina basso).
// Spezza la nota del basso a mano in quarti, ottavi o sedicesimi, con disegno ritmico (pause), disegno di note e gate.
// Va sempre su una griglia di battute (host, giro, sequencer, arpeggio o orologio libero), cosi' sta a tempo con tutto.
namespace cp
{
// 8 disegni ritmici su 16 sedicesimi (bit 0 = primo sedicesimo). Con 1/8 e 1/4 si prendono i punti della stessa griglia.
inline const uint16_t* bassRhythms()
{
    static const uint16_t r[8] = {
        0xFFFF,   // 0 PIENO
        0x4444,   // 1 CONTRATTEMPO   (. . x .)
        0x4949,   // 2 SINCOPE        (x . . x . . x . | x . . x . . x .)
        0x1111,   // 3 QUARTI         (x . . .)
        0xDDDD,   // 4 GALOPPO        (x . x x)
        0xEEEE,   // 5 ROLLING        (. x x x: il basso rotolante di trance/psy/techno, vuoto sul battere della cassa; a 1/8 e' il contrattempo)
        0xAAAA,   // 6 OFFBEAT 16     (. x . x: solo la "e" e la "a" di ogni quarto; suona a 1/16)
        0x0101,   // 7 RADO           (uno ogni due quarti)
    };
    return r;
}
constexpr int kBassRhythms = 8;

// 9 disegni di note, in semitoni sopra il tasto premuto
struct BassNotePattern { int len; int n[8]; };
inline const BassNotePattern* bassNotePatterns()
{
    static const BassNotePattern p[9] = {
        { 1, { 0 } },                                // 0 FISSO
        { 2, { 0, 12 } },                            // 1 OTTAVA
        { 2, { 0, -12 } },                           // 2 OTTAVA SOTTO
        { 2, { 0, 7 } },                             // 3 QUINTA
        { 4, { 0, 7, 12, 7 } },                      // 4 QUINTA-OTTAVA
        { 8, { 0, 0, 12, 0, 0, 7, 0, 12 } },         // 5 303
        { 4, { 0, 3, 7, 12 } },                      // 6 MINORE (tonica, terza minore, quinta, ottava: trance, synthwave)
        { 4, { 0, 0, 3, 0 } },                       // 7 TECHNO (tonica con la terza minore ogni tanto: Detroit)
        { 4, { 0, 0, -5, -2 } },                    // 8 MORODER (I Feel Love): 4 sedicesimi = fondamentale, fondamentale, quinta sotto, settima minore sotto (C C G Bb, dal log reale del 9 dic); a 1/16 e ritmo PIENO e' il giro originale. Si trasporta col tasto premuto
    };
    return p;
}
constexpr int kBassNotePatterns = 9;
inline const double* bassStepBeats() { static const double s[3] = { 1.0, 0.5, 0.25 }; return s; }   // 1/4, 1/8, 1/16 (in quarti)

inline int bassFloorMod (int64_t a, int b) { const int64_t m = a % b; return (int) (m < 0 ? m + b : m); }

class BassPulse
{
public:
    struct Event { int offset; bool on; int idx; };

    void reset() { armed = false; offIn = -1; }
    // la nota e' appena stata suonata a mano: la spengo dopo 'samples' (cosi' non resta continua fino al primo step)
    void armOff (int samples) { offIn = std::max (1, samples); }

    // n campioni; ppqStart = posizione in quarti a inizio blocco; bps = quarti per campione; hit(idx) = vero se lo step suona
    template <class F>
    void process (int n, double ppqStart, double bps, double stepBeats, double gate, F&& hit, std::vector<Event>& out)
    {
        if (n <= 0 || bps <= 0.0) return;
        const double spp = stepBeats / bps;   // campioni per step
        const double endPpq = ppqStart + (double) n * bps;
        const int64_t k0 = (int64_t) std::ceil (ppqStart / stepBeats - 1.0e-9);
        if (! armed || lastIdx > k0 + 1) { armed = true; lastIdx = k0 - 1; }   // primo blocco, o la griglia e' tornata indietro: aspetta il prossimo step
        for (int64_t k = k0;; ++k)
        {
            const double bp = (double) k * stepBeats;
            if (bp >= endPpq - 1.0e-12) break;
            if (k <= lastIdx) continue;
            const int off = std::clamp ((int) ((bp - ppqStart) / bps), 0, n - 1);
            if (offIn >= 0 && offIn <= off) { out.push_back ({ offIn, false, 0 }); offIn = -1; }
            lastIdx = k;
            if (hit (k))
            {
                out.push_back ({ off, true, (int) k });
                offIn = off + std::max (1, (int) (std::clamp (gate, 0.05, 1.0) * spp));
            }
        }
        if (offIn >= 0)
        {
            if (offIn < n) { out.push_back ({ offIn, false, 0 }); offIn = -1; }
            else offIn -= n;
        }
    }

private:
    bool armed = false;
    int64_t lastIdx = -1;
    int offIn = -1;
};

} // namespace cp
