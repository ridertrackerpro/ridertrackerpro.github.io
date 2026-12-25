#pragma once
#include "Engine.h"
#include "ParamList.h"
#include <algorithm>

// Sezione ESP del Korg MS-20ic (5 potenziometri sotto il pannello patch):
//  - i primi 4 (CC 11, 88, 89, 90) governano arpeggio e accordi: 1 = tipo di arpeggio e 2 = tipo di accordo sempre, 3 e 4 a pagine;
//    la pagina cambia premendo l'interruttore (Channel Pressure);
//  - il 5 (CC 91) e' il master degli effetti: da 0 (tutti chiusi) a 1 apre in sequenza
//    riverbero, delay e distorsione, sommandosi ai comandi manuali.
namespace cp
{
inline float macroRamp (float v, float a, float b)
{
    const float t = std::clamp ((v - a) / std::max (1.0e-4f, b - a), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

constexpr float kFxReverbMax = 0.45f; // il riverbero non arriva mai al wet pieno

inline bool& macrosEnabled() { static bool on = true; return on; } // solo per i test del motore

inline void applyMacros (EngineParams& p)
{
    p.distAmt = 1.0f;
    if (! macrosEnabled())
        return;
    const float x = std::clamp (p.espFx, 0.0f, 1.0f);
    if (x <= 0.0f)
        return;
    p.reverbAmt   = std::clamp (p.reverbAmt   + kFxReverbMax * macroRamp (x, 0.0f, 0.6f), 0.0f, 1.0f);
    p.reverbDecay = std::clamp (p.reverbDecay + 0.30f * macroRamp (x, 0.1f, 0.7f), 0.0f, 1.0f);
    p.delayAmt    = std::clamp (p.delayAmt    + 0.50f * macroRamp (x, 0.2f, 0.8f), 0.0f, 1.0f);
    p.delayFb     = std::clamp (p.delayFb     + 0.30f * macroRamp (x, 0.4f, 1.0f), 0.0f, 1.0f);
    const float drive = 0.70f * macroRamp (x, 0.5f, 1.0f);
    p.distDrive = std::clamp (p.distDrive + drive, 0.0f, 1.0f);
    p.distTone  = std::clamp (p.distTone + 0.20f * macroRamp (x, 0.6f, 1.0f), 0.0f, 1.0f);
    p.distLevel = std::clamp (p.distLevel - 0.10f * macroRamp (x, 0.5f, 1.0f), 0.0f, 1.0f);
    if (drive > 0.0005f && p.distOn == 0)
    {
        p.distOn = 1; // la distorsione si innesta da sola, in dissolvenza insieme al knob
        p.distAmt = macroRamp (x, 0.5f, 1.0f);
    }
}

// Le 4 manopole ESP. Le prime due sono SEMPRE le stesse: 1 = tipo di arpeggio, 2 = ottave dell'arpeggio (1-4).
// Le manopole 3 e 4 cambiano con la pagina (interruttore del Korg).
inline const char* espTarget (int page, int knob)
{
    static const char* T[12][2] = {
        { "arpseq",     "arplen"      },  // pagina 1: ordine delle note (12), lunghezza
        { "arpdiv",     "arpoct"      },  // pagina 2: velocita', ottave di estensione
        { "chordspread","chordmode"   },  // pagina 3: apertura accordo, accordo on/off
        { "playmode",   "arptarget"   },  // pagina 4: Poly/Arp/Latch, bersaglio VCO
        { "arpsync",    "arptempo"    },  // pagina 5: sync, tempo libero
        { "arpshift",   "chordoct"    },  // pagina 6: spostamento ottava arpeggio / accordo
        { "delaytime",  "delayfb"     },  // pagina 7: delay
        { "delaywow",   "delaytone"   },  // pagina 8
        { "delayamt",   "reverbamt"   },  // pagina 9: mix delay, mix riverbero
        { "distdrive",  "disttone"    },  // pagina 10: distorsione
        { "distlevel",  "disten"      },  // pagina 11
        { "reverbdecay","reverbdamp"  },  // pagina 12: riverbero
    };
    if (knob == 0) return "arporder";
    if (knob == 1) return "arpoct";
    return T[std::clamp (page, 0, 11)][knob - 2];
}
} // namespace cp
