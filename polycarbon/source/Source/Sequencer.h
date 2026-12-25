#pragma once
// Step sequencer a 16 passi pilotato dal Korg (jack 4). Nessuna dipendenza da JUCE: solo la logica, cosi' si prova da sola.
//
//  Registrazione (Rec):   tasto = nota dello step; tocco di Shift (20 ms .. 2 s) = step successivo, bip subito (se non hai suonato niente lo step e' una pausa);
//                         Shift tenuto 2 s o piu' = chiude la sequenza e la fa partire (bip doppio a 2 s: si puo' lasciare)
//  Ferma (Stopped):       click = play dallo step 1; un tasto normale = nuova sequenza (la vecchia resta finche' non chiudi la nuova)
//  Play:                  tutti i tasti sono normali (anche il primo e l'ultimo); click = stop; un tasto premuto = la sequenza si trasporta rispetto alla prima nota e resta cosi' fino al prossimo tasto (anche dopo Stop/Play)
//  Revisione (Review):    si entra da Stop col primo/ultimo tasto (kLowKey / kHighKey, muti) = step indietro / avanti con la nota in anteprima;
//                         un tasto normale = sostituisce la nota; Shift 4 s = lo step diventa pausa; click = play
//
//  ESP 1 = variazione d'ordine (setPattern, 0..19: 0 = registrato, 19 = SPLIT: sotto il Fa3 basso a mano, sopra la sequenza che si trasporta)
//
// Tutti gli eventi escono in 'events' (note, bip) e vengono applicati dal processore.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace cp
{
struct SeqEvent
{
    enum Type { NoteOn, NoteOff, Beep };
    Type type;
    int offset; // campioni dall'inizio dell'intervallo (0 = subito)
    int value;  // nota MIDI (con ottave gia' applicate) oppure numero del bip
};

struct SeqClock
{
    bool grid = false;       // true = agganciato al transport dell'host
    bool loopLock = false;   // m193: agganciato al giro del LIVE LOOP: lo step dipende dalla posizione nel giro (step 0 = inizio giro)
    double ppq = 0.0;        // posizione dell'host all'inizio dell'intervallo
    double bpm = 120.0;
    double stepBeats = 0.25; // durata di uno step in quarti
};

class Sequencer
{
public:
    static constexpr int kMax = 64;   // m129: 64 passi = 8 battute contate in ottavi (come il FREE: 32 click in quarti); prima 16 passi
    static constexpr int kRest = -1, kUnset = -2;
    static constexpr int kSlots = 8;          // sequenze memorizzate per preset (ESP 2)
    static constexpr int kPatterns = 20;      // 0 = ordine registrato, 1..18 = variazioni, 19 = SPLIT (basso a mano sotto il Fa3)
    static constexpr int kSplitKey = 65;      // F3, come lo split dell'arpeggio
    static constexpr int kLowKey = 48, kHighKey = 84; // C3 e C6 del Korg (letti con MIDI-OX)
    enum Mode { Off, Rec, Stopped, Play, Review };
    // numeri dei bip (il processore li trasforma in suoni)
    enum Beep { BeepNext = 1, BeepRest = 2, BeepGo = 3, BeepStop = 4, BeepWrap = 5, BeepError = 6, BeepEmptyStep = 7 };

    // soglie di Shift in secondi
    static constexpr double kClickMin = 0.10, kClickMax = 1.0, kRestAt = 4.0, kPreviewSec = 0.35;
    // registrazione: tocco di Shift (da 20 ms a meno di 2 s) = step successivo; Shift tenuto 2 s o piu' = fine sequenza
    static constexpr double kRecTapMin = 0.02, kRecEndAt = 2.0;

    void prepare (double sampleRate) { sr = sampleRate; }

    Mode mode() const { return mode_; }
    bool active() const { return mode_ != Off; }
    int length() const { return savedLen; }
    int step (int i) const { return (i >= 0 && i < kMax) ? saved[(size_t) i] : kRest; }
    int cursor() const { return cursor_; }
    int playingStep() const { return curStep; }

    // caricamento dai preset: tutti gli slot insieme (steps = kSlots * kMax valori, lens = kSlots lunghezze)
    void setBank (const int* steps, const int* lens)
    {
        for (int sl = 0; sl < kSlots; ++sl)
        {
            bankLen[(size_t) sl] = std::clamp (lens[sl], 0, kMax);
            for (int i = 0; i < kMax; ++i)
                bank[(size_t) sl][(size_t) i] = (i < bankLen[(size_t) sl]) ? std::clamp (steps[sl * kMax + i], kRest, 127) : kRest;
        }
        saved = bank[(size_t) cur_]; savedLen = bankLen[(size_t) cur_];
    }
    int slot() const { return cur_; }
    int shownSlot() const { return shown_; }
    int slotLen (int sl) const { return sl == cur_ ? savedLen : bankLen[(size_t) std::clamp (sl, 0, kSlots - 1)]; }
    int slotStep (int sl, int i) const
    {
        i = std::clamp (i, 0, kMax - 1);
        return sl == cur_ ? saved[(size_t) i] : bank[(size_t) std::clamp (sl, 0, kSlots - 1)][(size_t) i];
    }

    // ESP 2: sceglie lo slot. In Stop cambia subito, in Play alla fine del giro; in registrazione e revisione e' ignorato.
    void selectSlot (int sl)
    {
        sl = std::clamp (sl, 0, kSlots - 1);
        const bool recEmpty = (mode_ == Rec && cursor_ == 0 && work[0] < 0);   // registrazione ancora vuota: lo slot si puo' scegliere
        if (! active() || (mode_ == Rec && ! recEmpty) || mode_ == Review || sl == shown_) return;
        shown_ = sl;
        if (recEmpty)
        {
            applySlot (sl); pendingSlot = -1;
            settleLeft = 0; flashPos = 0;
            if (savedLen > 0) mode_ = Stopped; else { mode_ = Rec; clearWork(); }
            return;
        }
        settleLeft = 0; flashPos = 0;     // la spia mostra il numero quando il knob si ferma
        if (mode_ == Stopped)
        {
            applySlot (sl); pendingSlot = -1;
            if (resumeAfterEmpty && savedLen > 0) startPlay (false);   // era in Play: riparte senza bip
        }
        else pendingSlot = (sl == cur_ || slotLen (sl) == 0) ? -1 : sl;   // in Play uno slot vuoto viene ignorato: la sequenza continua
    }

    std::vector<SeqEvent> events; // il processore li legge e li svuota

    // ---------------------------------------------------------------- cavo inserito / tolto
    void setActive (bool on)
    {
        if (on == active()) return;
        if (on)
        {
            clearTransient();
            shown_ = cur_; pendingSlot = -1; resumeAfterEmpty = false; settleLeft = 0; flashPos = -1;
            if (savedLen > 0) mode_ = Stopped;
            else { mode_ = Rec; clearWork(); }
        }
        else
        {
            releaseAll();
            mode_ = Off;
            clearTransient();
        }
    }

    // ---------------------------------------------------------------- Shift
    void shiftDown (std::int64_t t)
    {
        if (! active()) return;
        held = true; cancelled = false; downT = t; beeped2 = beeped4 = false;
        pressAdv = false; swallowUp = false;
        if (mode_ == Rec && cursor_ < kMax)   // m129: in registrazione lo step successivo scatta subito al tocco (non al rilascio)
        {
            prevWork = work[(size_t) cursor_];
            advanceRec (false);
            pressAdv = true;
            if (mode_ == Rec) beep (BeepNext); else swallowUp = true;   // massimo dei passi: chiusa e partita al tocco, il rilascio non deve fermarla
        }
        // m195: avvio e stop li decide la PRESSIONE di Shift, non il rilascio
        pressAct = 0;
        if (mode_ == Stopped && savedLen > 0) { startPlay(); pressAct = 1; swallowUp = true; }
        // m216: in Play la pressione non ferma piu' niente: fermare la sequenza che gira e' vietato (5 lampi dal processore, vedi takeBlocked)
    }
    bool takeBlocked() { const bool b = blockedHit; blockedHit = false; return b; }
    void undoPressAdvance()
    {
        if (pressAdv && mode_ == Rec && cursor_ > 0) { --cursor_; work[(size_t) cursor_] = prevWork; }
        pressAdv = false;
    }
    void shiftCancel()
    {
        if (! held || cancelled) return;
        cancelled = true; undoPressAdvance();
        if (pressAct == 1) { stopNotes(); mode_ = Stopped; }       // Shift usato con tasto/manopola: l'avvio alla pressione si annulla
        else if (pressAct == 2) startPlay();
        pressAct = 0;
    }   // manopola o tasto mossi con Shift premuto: non e' un gesto del sequencer

    // da chiamare a ogni blocco con il tempo attuale: bip alle soglie mentre Shift e' tenuto
    void poll (std::int64_t t)
    {
        if (! active() || ! held || cancelled) return;
        const double d = (double) (t - downT) / sr;
        if (mode_ == Rec)
        {
            if (! beeped2 && d >= kRecEndAt) { beeped2 = true; beep (BeepWrap); }   // 2 s: si puo' lasciare Shift, la sequenza si chiude
        }
        else if (mode_ == Review && cursor_ >= 0)
        {
            if (! beeped4 && d >= kRestAt) { beeped4 = true; beep (BeepRest); }
        }
    }

    void shiftUp (std::int64_t t, int octShift)
    {
        if (! active() || ! held) { held = false; return; }
        held = false;
        if (swallowUp) { swallowUp = false; return; }
        if (cancelled) return;
        const double d = (double) (t - downT) / sr;
        const bool click = d >= kClickMin && d < kClickMax;

        switch (mode_)
        {
            case Rec:
                if (d >= kRecEndAt) { undoPressAdvance(); closeRec(); }   // tenuto 2 s: fine sequenza (lo step scattato al tocco si annulla)
                pressAdv = false;
                break;
            case Stopped:
                if (click && savedLen > 0) startPlay();
                break;
            case Play:
                if (click) blockedHit = true;   // m216: vietato fermare la sequenza che gira
                break;
            case Review:
                if (click && savedLen > 0) startPlay();
                else if (d >= kRestAt && cursor_ >= 0 && cursor_ < savedLen) saved[(size_t) cursor_] = kRest;
                break;
            default: break;
        }
        (void) octShift;
    }

    // ---------------------------------------------------------------- tasti (note del Korg, prima della trasposizione di ottave)
    // Ritorna true se il sequencer gestisce il tasto (e quindi il processore non lo suona da solo).
    bool key (int note, bool down, int octShift)
    {
        if (! active()) return false;
        if (splitMode() && note < kSplitKey) return false;   // SPLIT: sotto il Fa3 il basso lo suona il processore
        if (! down)
        {
            if (keyPitch[(size_t) note] >= 0) { events.push_back ({ SeqEvent::NoteOff, 0, keyPitch[(size_t) note] }); keyPitch[(size_t) note] = -1; }
            if (liveHeld[(size_t) note]) { liveHeld[(size_t) note] = false; updateLive(); }
            return true;
        }
        shiftCancel();
        const bool endKey = note == kLowKey || note == kHighKey;

        if (endKey && mode_ != Play && ! (mode_ == Stopped && savedLen == 0))        // in Play sono tasti normali; solo in modifica (Stop, revisione, registrazione) sono muti
        {
            if (mode_ == Stopped) { stopNotes(); liveShift = 0; mode_ = Review; cursor_ = -1; }
            if (mode_ == Review) moveReview (note == kHighKey ? +1 : -1, octShift);
            return true;
        }

        switch (mode_)
        {
            case Stopped:                   // nuova sequenza: la vecchia resta finche' non chiudi la nuova
                mode_ = Rec; clearWork(); resumeAfterEmpty = false;
                [[fallthrough]];
            case Rec:
                if (cursor_ < kMax) { work[(size_t) cursor_] = std::clamp (note + 12 * recOct_, 0, 127); sound (note, octShift + recOct_); }   // la rotella (ottava) vale in registrazione
                return true;
            case Play:
                liveHeld[(size_t) note] = true; liveLast = note; updateLive();
                return true;
            case Review:
                if (cursor_ >= 0 && cursor_ < savedLen) { saved[(size_t) cursor_] = note; sound (note, octShift); }
                else beep (BeepError);
                return true;
            default: return false;
        }
    }


    // ---------------------------------------------------------------- variazioni d'ordine (ESP 1)
    // Ritorna l'indice di step da suonare al passo n del ciclo; le pause restano dove sono (si spostano insieme agli step).
    static int patternPeriod (int mode, int len)
    {
        if (len <= 1) return 1;
        switch (mode)
        {
            case 6: case 7: case 18: return 2 * len - 2;
            case 9: case 17: return 2 * len;
            default: return len;
        }
    }
    static int gcdI (int a, int b) { while (b) { const int t = a % b; a = b; b = t; } return a; }
    static int patternIndex (int mode, long long n, int len)
    {
        if (len <= 1) return 0;
        const int P = patternPeriod (mode, len);
        const int pos = (int) (n % P);
        const long long cycle = n / P;
        switch (mode)
        {
            case 1:  return len - 1 - pos;
            case 2: case 3: case 4: return (pos + (mode - 1)) % len;
            case 5:  return (pos % 2 == 0) ? pos / 2 : len - 1 - pos / 2;
            case 6:  return pos < len ? pos : 2 * len - 2 - pos;
            case 7:  return len - 1 - (pos < len ? pos : 2 * len - 2 - pos);
            case 8:  { const int h = (len + 1) / 2; return pos < h ? pos * 2 : (pos - h) * 2 + 1; }
            case 9:  return (pos / 2 + pos % 2) % len;
            case 10: case 11:
            {
                int st = mode == 10 ? 3 : 5;
                while (gcdI (st, len) != 1) ++st;
                return (pos * st) % len;
            }
            case 12: case 13: case 14: case 15: case 16:
            {
                static const uint32_t seeds[4] = { 11u, 23u, 37u, 59u };
                const uint32_t seed = (mode == 16) ? (uint32_t) (cycle * 7919 + 101) : seeds[mode - 12];
                int order[kMax];
                for (int i = 0; i < len; ++i) order[i] = i;
                uint32_t r = seed * 2654435761u + 12345u;
                for (int i = len - 1; i > 0; --i)
                {
                    r = r * 1664525u + 1013904223u;
                    std::swap (order[i], order[(int) ((r >> 8) % (uint32_t) (i + 1))]);
                }
                return order[pos];
            }
            case 17: return pos / 2;
            case 18: return pos % 2 == 0 ? 0 : pos / 2 + 1;
            default: return pos;
        }
    }
    void setRecOct (int o) { recOct_ = std::clamp (o, -1, 1); }   // rotella: ottava applicata alle note che si registrano
    void setPattern (int p) { pattern_ = std::clamp (p, 0, kPatterns - 1); }
    int pattern() const { return pattern_; }
    bool splitMode() const { return active() && ! follow_ && mode_ == Play && pattern_ == kPatterns - 1; }
    bool freePlaying() const { return mode_ == Play && savedLen > 0 && ! needInit; }   // m193: gira nel suo tempo libero: l'arpeggio puo' agganciarsi alla sua fase
    double beatPosNow() const { return beatPos; }

    // FOLLOW (m122): il tasto premuto e' la tonalita' unica; il processore legge da qui tasti tenuti, nota di riferimento e note della sequenza
    void setFollow (bool f) { follow_ = f; }
    bool anyLiveHeld() const { for (bool b : liveHeld) if (b) return true; return false; }
    int liveRoot() const { return liveLast; }
    template <class L> void collectTransposed (L& list, int octShift) const
    {
        for (int i = 0; i < savedLen; ++i)
            if (saved[(size_t) i] >= 0) list.add (pitchOf (saved[(size_t) i] + liveShift, octShift));
    }

    // ---------------------------------------------------------------- gate (manopola)
    void setGate (double g)
    {
        g = std::clamp (g, 0.0, 1.0);
        if (std::fabs (g - gate) > 1e-6) { gate = g; gateTouched = (int) (0.15 * sr); }
    }
    double getGate() const { return gate; }

    // ---------------------------------------------------------------- tempo
    // Da chiamare a ogni intervallo di n campioni (quando il sequencer e' attivo). octShift = trasposizione di ottave dei jack.
    void silence() { stopNotes(); }   // m186: Stop dell'host
    void advance (int n, const SeqClock& clk, int octShift)
    {
        if (! active()) return;
        if (settleLeft > 0) { settleLeft -= n; if (settleLeft <= 0) { settleLeft = 0; flashPos = 0; } }
        else if (flashPos >= 0)
        {
            flashPos += n;
            if ((double) flashPos > (double) (shown_ + 1) * 0.40 * sr) flashPos = -1;
        }
        const double bps = clk.bpm / 60.0 / sr;
        const double stepSamples = clk.stepBeats / bps;

        // anteprima del gate: quando smetti di girare la manopola
        if (gateTouched > 0)
        {
            gateTouched -= n;
            if (gateTouched <= 0 && (mode_ == Stopped || mode_ == Review))
            {
                gateTouched = 0;
                int note = -1;
                if (mode_ == Review && cursor_ >= 0 && cursor_ < savedLen) note = saved[(size_t) cursor_];
                if (note < 0) note = firstNote();
                if (note >= 0) preview (note, octShift, std::max(1, (int) (gateLen (stepSamples))));
            }
            else if (gateTouched < 0) gateTouched = 0;
        }

        // lampeggio di TRIG in revisione
        blinkPhase += n;

        if (mode_ == Play && savedLen > 0)
        {
            double b0 = clk.grid ? clk.ppq : beatPos;
            const double eps = 1e-9, step = clk.stepBeats;
            if (needInit)
            {
                needInit = false; nextIdx = 0;
                if (clk.grid) lastK = (long long) std::ceil ((b0 - eps) / step) - 1;
                else { beatPos = 0.0; b0 = 0.0; lastK = -1; }
                lastGrid = clk.grid;
            }
            else if (clk.grid != lastGrid)
            {
                lastGrid = clk.grid;
                if (! clk.grid) beatPos = (double) (lastK + 1) * step;
                lastK = (long long) std::ceil ((b0 - eps) / step) - 1;
            }
            const double b1 = b0 + (double) n * bps;
            long long k0 = (long long) std::ceil ((b0 - eps) / step);
            if (k0 < lastK) lastK = k0 - 1;                 // l'host e' tornato indietro (loop)
            const long long k1 = (long long) std::ceil ((b1 - eps) / step); // esclusa
            for (long long kk = std::max (k0, lastK + 1); kk < k1 && mode_ == Play; ++kk)
            {
                int off = (int) std::llround (((double) kk * step - b0) / bps);
                off = std::clamp (off, 0, std::max (0, n - 1));
                if (offAt >= 0 && offAt <= off) { noteOffNow (offAt); }
                if (clk.loopLock) nextIdx = kk;   // m193: lo step segue la posizione nel giro
                fire (off, stepSamples, octShift);
                lastK = kk;
            }
            if (! clk.grid) beatPos = b1;
        }

        // fine nota (gate) e anteprime
        if (offAt >= 0)
        {
            if (offAt < n) noteOffNow (offAt);
            else offAt -= n;
        }
        if (prevOffIn >= 0)
        {
            if (prevOffIn < n) { events.push_back ({ SeqEvent::NoteOff, prevOffIn, prevPitch }); prevPitch = -1; prevOffIn = -1; }
            else prevOffIn -= n;
        }
        peakLeft = std::max (0, peakLeft - n);
        mgLeft = std::max (0, mgLeft - n);
    }

    // spie del Korg: bit0 MG rate, bit1 EG, bit2 ESP PEAK, bit3 ESP TRIG, bit4 volume
    int ledMask() const
    {
        if (! active()) return 0;
        int m = (((long long) (blinkPhase / (0.5 * sr))) & 1) == 0 ? (1 << 4) : 0;   // spia volume: lampeggia di continuo finche' il cavo 4 e' inserito
        if (peakLeft > 0) m |= 4;   // m112: in sequencer resta solo la spia PEAK (via MG ed EG)
        const bool slotMode = (mode_ == Stopped || mode_ == Play || mode_ == Rec);
        if (slotMode && (flashPos >= 0 || settleLeft > 0))
        {
            if (flashPos >= 0 && (double) flashPos < (double) (shown_ + 1) * 0.40 * sr && std::fmod ((double) flashPos / sr, 0.40) < 0.20) m |= 8;   // tanti lampi quant'e' il numero dello slot
        }
        else if (slotMode && slotLen (shown_) == 0) m |= 8;                                 // slot vuoto: TRIG fissa
        if (mode_ == Rec) { if (flashPos < 0) m |= 8; }   // in Rec TRIG fissa, tranne mentre mostra il numero dello slot
        else if (mode_ == Review && (((long long) (blinkPhase / (0.25 * sr))) & 1) == 0) m |= 8;
        return m;
    }

private:
    double sr = 48000.0;
    Mode mode_ = Off;
    int pressAct = 0;   // m195: 1 = Shift ha avviato alla pressione, 2 = ha fermato
    bool pressAdv = false, swallowUp = false; int prevWork = -1;   // step avanzato al tocco di Shift in registrazione (e valore da ripristinare)
    std::array<int, kMax> saved {}, work {};
    int savedLen = 0, cursor_ = 0;

    // Shift
    bool held = false, cancelled = false, beeped2 = false, beeped4 = false, blockedHit = false;
    std::int64_t downT = 0;

    // tasti
    std::array<int, 128> keyPitch = makeMinus();
    std::array<bool, 128> liveHeld {};
    int liveLast = -1, liveShift = 0;

    // play
    bool needInit = false, lastGrid = false;
    double beatPos = 0.0;
    long long lastK = -1;
    std::array<std::array<int, kMax>, kSlots> bank {};
    std::array<int, kSlots> bankLen {};
    int cur_ = 0, shown_ = 0, pendingSlot = -1, settleLeft = 0;
    int recOct_ = 0;
    bool resumeAfterEmpty = false;   // fermata perche' lo slot scelto era vuoto: tornando su uno slot pieno riparte da sola
    long long flashPos = -1;
    long long nextIdx = 0;
    int pattern_ = 0;
    bool follow_ = false;
    int curStep = -1;
    int sounding = -1, offAt = -1;
    double gate = 0.5;
    int gateTouched = 0;
    int prevPitch = -1, prevOffIn = -1;
    int peakLeft = 0, mgLeft = 0;
    double blinkPhase = 0.0;

    static std::array<int, 128> makeMinus() { std::array<int, 128> a; a.fill (-1); return a; }

    void beep (int type) { events.push_back ({ SeqEvent::Beep, 0, type }); }
    int pitchOf (int note, int octShift) const { return std::clamp (note + 12 * octShift, 0, 127); }
    double gateLen (double stepSamples) const { return std::max (0.03 * sr, (0.08 + 0.92 * gate) * stepSamples); }

    void clearWork() { work.fill (kUnset); cursor_ = 0; }
    void clearTransient()
    {
        held = cancelled = false; liveHeld.fill (false); liveLast = -1; liveShift = 0;
        sounding = -1; offAt = -1; prevPitch = -1; prevOffIn = -1; peakLeft = mgLeft = 0; gateTouched = 0;
        keyPitch = makeMinus(); needInit = false; curStep = -1; cursor_ = std::min (cursor_, kMax);
    }

    int firstNote() const
    {
        for (int i = 0; i < savedLen; ++i) if (saved[(size_t) i] >= 0) return saved[(size_t) i];
        return -1;
    }

    void updateLive()
    {
        const int ref = firstNote();
        int use = -1;
        if (liveLast >= 0 && liveHeld[(size_t) liveLast]) use = liveLast;
        else for (int i = 127; i >= 0; --i) if (liveHeld[(size_t) i]) { use = i; liveLast = i; break; }
        if (use >= 0 && ref >= 0) liveShift = use - ref;   // rilasciando i tasti la trasposizione resta fino al prossimo tasto
    }

    void sound (int note, int octShift)
    {
        const int p = pitchOf (note, octShift);
        if (keyPitch[(size_t) note] >= 0) events.push_back ({ SeqEvent::NoteOff, 0, keyPitch[(size_t) note] });
        keyPitch[(size_t) note] = p;
        events.push_back ({ SeqEvent::NoteOn, 0, p });
    }

    void preview (int note, int octShift, int lenSamples)
    {
        if (prevPitch >= 0) events.push_back ({ SeqEvent::NoteOff, 0, prevPitch });
        prevPitch = pitchOf (note, octShift);
        events.push_back ({ SeqEvent::NoteOn, 0, prevPitch });
        prevOffIn = std::max (lenSamples, (int) (0.05 * sr));
    }

    void noteOffNow (int off)
    {
        if (sounding >= 0) events.push_back ({ SeqEvent::NoteOff, off, sounding });
        sounding = -1; offAt = -1;
    }

    void stopNotes()
    {
        if (sounding >= 0) events.push_back ({ SeqEvent::NoteOff, 0, sounding });
        sounding = -1; offAt = -1;
        if (prevPitch >= 0) events.push_back ({ SeqEvent::NoteOff, 0, prevPitch });
        prevPitch = -1; prevOffIn = -1;
        liveHeld.fill (false); liveLast = -1;   // la trasposizione (liveShift) resta tra Stop e Play
    }

    void releaseAll()
    {
        stopNotes();
        for (int i = 0; i < 128; ++i)
            if (keyPitch[(size_t) i] >= 0) { events.push_back ({ SeqEvent::NoteOff, 0, keyPitch[(size_t) i] }); keyPitch[(size_t) i] = -1; }
    }

    void applySlot (int sl)
    {
        bank[(size_t) cur_] = saved; bankLen[(size_t) cur_] = savedLen;
        cur_ = sl; saved = bank[(size_t) sl]; savedLen = bankLen[(size_t) sl];
        liveShift = 0; nextIdx = 0; curStep = -1; cursor_ = 0;
        pendingSlot = -1;
        if (savedLen <= 0 && mode_ == Play) { stopNotes(); mode_ = Stopped; resumeAfterEmpty = true; }
    }

    void startPlay (bool bip = true)
    {
        stopNotes();
        resumeAfterEmpty = false;
        mode_ = Play; needInit = true; nextIdx = 0; curStep = -1;
        if (bip) beep (BeepGo);
    }

    void closeRec()
    {
        int len = cursor_;
        if (cursor_ < kMax && work[(size_t) cursor_] >= 0) len = cursor_ + 1;
        finishRec (len);
    }

    void finishRec (int len)
    {
        if (len <= 0) { beep (BeepError); return; }
        for (int i = 0; i < kMax; ++i)
            saved[(size_t) i] = (i < len) ? (work[(size_t) i] == kUnset ? kRest : work[(size_t) i]) : kRest;
        savedLen = len;
        startPlay();
    }

    void advanceRec (bool restAfter)
    {
        if (cursor_ >= kMax) return;
        if (work[(size_t) cursor_] == kUnset) work[(size_t) cursor_] = kRest;
        ++cursor_;
        if (restAfter && cursor_ < kMax) { work[(size_t) cursor_] = kRest; ++cursor_; }
        if (cursor_ >= kMax) finishRec (kMax);
    }

    void moveReview (int dir, int octShift)
    {
        if (savedLen <= 0) return;
        bool wrapped = false;
        if (cursor_ < 0) cursor_ = (dir > 0) ? 0 : savedLen - 1;
        else
        {
            cursor_ += dir;
            if (cursor_ >= savedLen) { cursor_ = 0; wrapped = true; }
            if (cursor_ < 0) { cursor_ = savedLen - 1; wrapped = true; }
        }
        if (wrapped) beep (BeepWrap);
        const int s = saved[(size_t) cursor_];
        if (s >= 0) preview (s, octShift, (int) (kPreviewSec * sr));
        else beep (BeepEmptyStep);
    }

    void fire (int off, double stepSamples, int octShift)
    {
        if (sounding >= 0) noteOffNow (off);
        if (pendingSlot >= 0 && (nextIdx == 0 || nextIdx % patternPeriod (pattern_ == kPatterns - 1 ? 0 : pattern_, savedLen) == 0))
        {
            applySlot (pendingSlot);               // cambio slot alla fine del giro
            if (savedLen <= 0) return;
        }
        const int idx = patternIndex (pattern_ == kPatterns - 1 ? 0 : pattern_, nextIdx, savedLen);
        ++nextIdx;
        curStep = idx;
        const int s = saved[(size_t) idx];
        const int flash = (int) std::min (0.05 * sr, 0.5 * stepSamples);
        if (s >= 0)
        {
            const int p = pitchOf (s + liveShift, octShift);
            sounding = p;
            events.push_back ({ SeqEvent::NoteOn, off, p });
            offAt = (gate < 0.98) ? off + (int) gateLen (stepSamples) : -1;
            peakLeft = flash;
        }
        else
        {
            mgLeft = flash;      // pausa: lampeggia MG
            peakLeft = flash;
        }
    }
};
} // namespace cp
