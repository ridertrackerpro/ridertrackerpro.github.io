#pragma once
#include <algorithm>
#include <array>

// m23: i 35 jack del pannello patch dell'MS-20ic come interruttori.
// Il controller manda per ogni inserimento/estrazione un NRPN: CC 99 = 4 (inserito) o 5 (tolto),
// CC 98 = numero del jack, CC 6 = stesso numero. Ableton puo' non inoltrare i CC il cui valore
// e' uguale al precedente: il decoder ricorda l'ultimo valore e completa l'evento mancante.
namespace cp
{
constexpr int kNumJacks = 35;

struct CableEvent { bool insert = false; int id = -1; };

// m112: pannello patch riordinato per famiglie. Indice = presa fisica (ID NRPN del controller, invariato),
// valore = numero della funzione (le funzioni mantengono la numerazione storica), -1 = EMPTY (nessuna funzione).
// Etichetta sulla presa: ARP SEQ SPLIT HOLD SUB OCT OCT-UP FOLLOW RING LPF-EG2 LPF-MG HPF-MG WHEEL FREE KICK-LFO (m131, ex EG1-LOOP)
// WIDER BOTH PING-PONG UNISON DETUNE WHITE REV-FREEZE DLY-FREEZE DLY-DARK DLY-FB DRIVE DRIVE-TONE DRIVE-MIX SAT REV REV-L REV-DARK DLY DLY-TIME EFX-D/W
constexpr int kPhysToFunc[kNumJacks] = {
     2,  4, 26, 32, 24,  0, 25,  5,  9, -1,
     9, -1, 27, 11, 18, 19, 12, 22, 14, 16,   // m214: LPF-MG (ex DRUMS 808) = SERUM: stessa pagina di RING (BASSO) ma suona Serum via MIDI OUT. m208: LPF-MG (ex DRUMS 808) e HPF-MG (ex DRUMS 606) liberi (EMPTY); WHEEL = DRUMS, il kit si sceglie con ESP 1
    23,  1,  6, 15,  8,  3, 30, 31,  7, 29,
    20, 28, 33, 10, 34 };

// funzioni senza presa (EG2 REL; 19 = WIDER, 14 = UNISON, 16 = DETUNE): un preset vecchio non puo' lasciarle attive
inline bool funcHasJack (int f)
{
    for (int p = 0; p < kNumJacks; ++p) if (kPhysToFunc[p] == f) return true;
    return false;
}

// Stato "virtuale" dei jack: quali funzioni sono attive e i loro valori. Si salva nei preset.
struct JackState
{
    std::array<bool, kNumJacks> on {}, engaged {};
    std::array<float, kNumJacks> value {};
    std::array<long, kNumJacks> stamp {};
    std::array<int, kNumJacks> owner {};   // m192: pagina a cui appartiene ogni jack di effetto
};

struct CableDecoder
{
    bool has[3] = { false, false, false };
    int val[3] = { 0, 0, 0 };
    int lastOrder = -1;
    int lastType = 5, lastId = -1, lastData = -1;
    long quiet = 0;
    bool pending = false;

    static int orderOf (int cc) { return cc == 99 ? 0 : cc == 98 ? 1 : cc == 6 ? 2 : -1; }

    // true se cc fa parte del protocollo cavi
    static bool owns (int cc) { return orderOf (cc) >= 0; }

    // ritorna true e riempie ev se un evento precedente e' stato chiuso da questo messaggio
    bool feed (int cc, int value, CableEvent& ev)
    {
        const int o = orderOf (cc);
        if (o < 0) return false;
        bool done = false;
        if (pending && o <= lastOrder) done = finalize (ev);
        has[o] = true; val[o] = value; lastOrder = o; pending = true; quiet = 0;
        return done;
    }

    // chiamare a ogni blocco con i campioni trascorsi; chiude l'evento dopo un breve silenzio
    bool tick (long samples, long quietSamples, CableEvent& ev)
    {
        if (! pending) return false;
        quiet += samples;
        return quiet >= quietSamples ? finalize (ev) : false;
    }

    // chiude subito l'evento quando i tre numeri (99, 98, 6) sono arrivati: niente attesa del silenzio
    bool complete (CableEvent& ev)
    {
        return pending && has[0] && has[1] && has[2] && lastOrder == 2 ? finalize (ev) : false;
    }

private:
    bool finalize (CableEvent& ev)
    {
        pending = false;
        const int type = has[0] ? val[0] : lastType;
        const int id = has[1] ? val[1] : (lastId >= 0 ? lastId : (has[2] ? val[2] : -1));
        const int data = has[2] ? val[2] : (lastData >= 0 ? lastData : id);
        if (has[2]) lastData = val[2];
        if (has[0]) lastType = val[0];
        if (has[1]) lastId = val[1]; else if (has[2] && lastId < 0) lastId = val[2];
        has[0] = has[1] = has[2] = false;
        lastOrder = -1;
        if ((type != 4 && type != 5) || id < 0 || id >= kNumJacks) return false;
        // terzo numero diverso dall'ID = "questo jack e' collegato all'altro capo del cavo": non e' un nuovo
        // inserimento ne' una rimozione. Ogni capo del cavo conta come un cavo singolo.
        if (data != id) return false;
        ev.insert = type == 4; ev.id = id;
        return true;
    }
};
} // namespace cp
