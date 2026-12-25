#pragma once
// Sequencer a mano libera (jack FREE): registra in tempo reale quello che suoni, note con la loro durata e i movimenti delle
// manopole, e lo riproduce in loop quantizzato al sedicesimo. Nessuna dipendenza da JUCE: solo la logica, cosi' si prova da sola.
//
//  Shift = tocco (20 ms .. 1 s) oppure tenuto (1 s o piu'; bip a 1 s)
//  Idle   (cavo inserito)     tocco: senza sequenza parte il conteggio, con sequenza la fa partire; tenuto: nuova registrazione (conteggio)
//  Count  (solo click 4/4)    tempo libero con ESP 5; la prima nota suonata blocca il tempo e fa partire la registrazione; tocco = annulla
//  Rec    (click + note)      tocco = fine: l'ultima battuta e' quella del tocco (nel primo sedicesimo di una battuta vale la precedente);
//                             quantizza a 1/16, chiude a fine battuta e il loop parte alla battuta successiva; massimo 8 battute
//  Play   (loop)              un tasto trasporta la sequenza rispetto alla prima nota; tocco = stop; tenuto = nuova registrazione
//
// Tutti gli eventi escono in 'events' (note, click, bip, parametri) e vengono applicati dal processore.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace cp
{
struct FreeNote  { int start = 0, len = 1, note = 60, vel = 100; };   // start e len in sedicesimi
struct FreeParam { float t = 0.0f; int idx = 0; float v = 0.0f; };     // t in quarti dall'inizio del giro
struct FreeInit  { int idx = 0; float v = 0.0f; };                     // valore di partenza di ogni parametro toccato
struct FreeTake
{
    int steps = 0;   // lunghezza del giro in sedicesimi (lo Shift di chiusura e' l'"a capo": quantizzato al sedicesimo)
    std::vector<FreeNote> notes;
    std::vector<FreeParam> par;
    std::vector<FreeInit> init;
    bool empty() const { return steps <= 0 || notes.empty(); }
};

struct FreeEvent
{
    enum Type { NoteOn, NoteOff, Click, Beep, Param };
    Type type;
    int offset;     // campioni dall'inizio dell'intervallo
    int a;          // nota con ottave e trasposizione / 1 = click di inizio battuta / numero del bip / indice del parametro
    float b;        // velocita' 0..1 / valore del parametro
};

class FreeSeq
{
public:
    static constexpr int kMaxBars = 8;   // m129: massimo 32 click in quarti = 8 battute (prima 4)
    enum Mode { Off, Idle, Count, Rec, Play };
    enum Beep { BeepClose = 1, BeepCancel = 2, BeepNew = 3, BeepFull = 4 };
    static constexpr double kTapMin = 0.02, kLongAt = 1.0;

    void prepare (double sampleRate) { sr = sampleRate; }
    Mode mode() const { return mode_; }
    bool active() const { return mode_ != Off; }
    const FreeTake& take() const { return take_; }
    void setTake (const FreeTake& t) { take_ = t; if (mode_ == Play) { stopSound(); mode_ = Idle; } }
    int liveShift() const { return liveShift_; }
    // FOLLOW con FREE (m126): tasti tenuti durante il play e note del giro trasposte dal tasto
    bool anyLiveHeld() const { if (mode_ != Play) return false; for (bool b : liveHeld) if (b) return true; return false; }
    template <class L> void collectTransposed (L& list, int octShift) const
    {
        for (const auto& n : take_.notes) list.add (std::clamp (n.note + liveShift_ + 12 * octShift, 0, 127));
    }
    std::vector<FreeEvent> events;

    // cavo FREE inserito / tolto
    void setActive (bool on)
    {
        if (on == active()) return;
        if (on) { mode_ = Idle; held = false; liveShift_ = 0; }
        else { stopSound(); mode_ = Off; held = false; open.fill (-1); }
    }

    // ---------------------------------------------------------------- Shift
    // m195: inizio e fine li decide la PRESSIONE di Shift: l'azione parte subito; il rilascio non fa piu' niente
    void shiftDown (std::int64_t t)
    {
        if (! active()) return;
        held = true; cancelled = false; downT = t; beeped = false; downBeat = beatPos; pressAct = false; pressPrev = mode_;
        switch (mode_)
        {
            case Idle: if (take_.empty()) startCount(); else startPlay (0.0, 0.0); pressAct = true; break;
            case Count: mode_ = Idle; beep (BeepCancel); pressAct = true; break;
            case Rec: closeRec (downBeat - origin, false, beatPos - origin); pressAct = true; pressPrev = Rec; break;   // l'"a capo" e' il momento in cui PREMI Shift
            case Play: break;   // m216: il giro che suona non si ferma ne' si sostituisce con Shift: gesto vietato (lo segnala il processore con i 5 lampi, vedi takeBlocked)
            default: break;
        }
    }
    bool takeBlocked() { const bool b = blockedHit; blockedHit = false; return b; }   // m216: un gesto che avrebbe fermato o sostituito il giro e' stato rifiutato
    void shiftCancel()
    {   // manopola o tasto mossi con Shift premuto: non e' un gesto del sequencer (si annulla quello che la pressione aveva fatto, dove si puo')
        if (! held || cancelled) return;
        cancelled = true;
        if (! pressAct) return;
        pressAct = false;
        if (pressPrev == Idle) { stopSound(); mode_ = Idle; }
        else if (pressPrev == Count) startCount();
        else if (pressPrev == Play) startPlay (0.0, 0.0);
    }
    void poll (std::int64_t t)
    {
        if (! active() || ! held || cancelled || beeped || mode_ == Rec) return;
        if ((double) (t - downT) / sr >= kLongAt)
        {
            beeped = true;
            if (pressAct && (pressPrev == Play || (pressPrev == Idle && ! take_.empty()))) { stopSound(); startCount(); }   // tenuto a lungo: nuova registrazione
            if (pressPrev == Idle || pressPrev == Play) beep (BeepNew);
        }
    }
    void shiftUp (std::int64_t t)
    {
        if (! active() || ! held) { held = false; return; }
        held = false;
        if (cancelled) return;
        if (mode_ == Play) { if ((double) (t - downT) / sr >= kTapMin) blockedHit = true; return; }   // m216: vietato fermare/sostituire il giro che suona
        if (pressAct) { pressAct = false; return; }   // m195: tutto e' gia' successo alla pressione
        const double d = (double) (t - downT) / sr;
        if (d < kTapMin) return;
        const bool lng = d >= kLongAt;
        switch (mode_)
        {
            case Idle:
                if (take_.empty() || lng) startCount(); else startPlay (0.0, 0.0);
                break;
            case Count: mode_ = Idle; beep (BeepCancel); break;
            case Rec:   closeRec (downBeat - origin, false, beatPos - origin); break;   // l'"a capo" e' il momento in cui PREMI Shift, non quello in cui lo rilasci
            case Play:
                stopSound();
                if (lng) startCount(); else { mode_ = Idle; beep (BeepCancel); }
                break;
            default: break;
        }
    }

    // ---------------------------------------------------------------- tasti (note del Korg prima delle ottave); true = il tasto lo gestisce il sequencer
    bool key (int note, bool down, int vel127)
    {
        if (! active() || note < 0 || note > 127) return false;
        if (! down) liveHeld[(size_t) note] = false;
        if (mode_ == Count && down)
        {
            mode_ = Rec; lockedBpm = curBpm;
            const double q = std::round (beatPos * 4.0) / 4.0;
            origin = std::floor (q / 4.0 + 1e-9) * 4.0;
            originPh = (loopPh >= 0.0 && loopQ > 0.0) ? std::fmod (origin, loopQ) : -1.0;   // il punto zero della registrazione sul giro
            raw.clear(); rawPar.clear(); touched.assign (touched.size(), 0); open.fill (-1);
            snapReq = true;
        }
        if (mode_ == Rec)
        {
            if (down)
            {
                if (open[(size_t) note] >= 0) raw[(size_t) open[(size_t) note]].t1 = beatPos - origin;   // stesso tasto premuto due volte senza rilascio
                raw.push_back ({ beatPos - origin, -1.0, note, vel127 });
                open[(size_t) note] = (int) raw.size() - 1;
                flash = (int) (0.05 * sr);
            }
            else if (open[(size_t) note] >= 0) { raw[(size_t) open[(size_t) note]].t1 = beatPos - origin; open[(size_t) note] = -1; }
            return false;
        }
        if (mode_ == Play && ! take_.notes.empty())
        {
            if (down) { liveShift_ = note - take_.notes.front().note; liveHeld[(size_t) note] = true; }
            return true;
        }
        return false;
    }

    // movimento di una manopola (parametro normalizzato): si registra solo durante Rec
    bool snapshotRequested() const { return snapReq; }
    void setSnapshot (const std::vector<float>& values) { snap = values; touched.assign (values.size(), 0); snapReq = false; }
    void paramChanged (int idx, float v)
    {
        if (mode_ != Rec || idx < 0 || (size_t) idx >= snap.size() || rawPar.size() > 60000) return;
        const double t = std::max (0.0, beatPos - origin);
        for (size_t i = rawPar.size(); i-- > 0;)
            if (rawPar[i].idx == idx) { if (std::fabs (rawPar[i].v - v) < 0.002f) return; break; }
        if (! touched[(size_t) idx]) { touched[(size_t) idx] = 1; }
        rawPar.push_back ({ (float) t, idx, v });
    }

    // ---------------------------------------------------------------- tempo: n campioni a 'bpm'
    // giro del live loop che suona: fase (quarti dall'inizio del giro) e lunghezza in quarti; ph < 0 = nessun giro
    void setLoopLock (double ph, double q) { loopPh = ph; loopQ = q; }
    void alignBeat (double bp) { if (mode_ == Count && bp >= 0.0) beatPos = bp; }   // click sulla fase del live loop
    void advance (int n, double bpm, int octShift)
    {
        if (! active() || n <= 0) return;
        curBpm = bpm;
        flash = std::max (0, flash - n);
        if (mode_ == Count || mode_ == Rec)
        {
            const double bps = (mode_ == Rec ? lockedBpm : bpm) / 60.0 / sr;
            const double p0 = beatPos, p1 = p0 + (double) n * bps;
            // click in ottavi (m124): 8 a battuta, il primo (sul battere) con il tono alto, gli altri 7 bassi
            for (long long e = (long long) std::ceil (p0 * 2.0 - 1e-9); (double) e * 0.5 < p1 - 1e-9; ++e)
                events.push_back ({ FreeEvent::Click, std::clamp ((int) std::lround (((double) e * 0.5 - p0) / bps), 0, n - 1), (e % 8 == 0) ? 1 : 0, 0.0f });
            beatPos = p1;
            if (mode_ == Rec && beatPos - origin >= kMaxBars * 4.0 - 1e-9) closeRec (kMaxBars * 4.0, true);
            return;
        }
        if (mode_ != Play) return;

        const double bps = bpm / 60.0 / sr;
        const double len = take_.steps / 4.0;
        int base = 0;
        if (waiting > 0.0)
        {
            const double nb = (double) n * bps;
            if (nb < waiting) { waiting -= nb; return; }
            base = std::min (n, (int) std::ceil (waiting / bps));
            waiting = 0.0;
            beginLoop (base);
        }
        if (originPh >= 0.0 && loopPh >= 0.0 && loopQ > 0.0 && base == 0)
        {   // il giro di FREE resta agganciato al live loop: stessa fase del giro, qualunque cosa succeda al tempo
            double d = std::fmod (loopPh - originPh - playPos, loopQ);
            if (d > loopQ * 0.5) d -= loopQ; else if (d < -loopQ * 0.5) d += loopQ;
            if (std::fabs (d) > 0.02) playPos = std::clamp (playPos + d, 0.0, len - 1.0e-6);
        }
        double a = playPos, b = a + (double) (n - base) * bps;
        while (b >= len - 1e-12)
        {
            emitRange (a, len, bps, base, octShift);
            base += (int) std::lround ((len - a) / bps);
            base = std::min (base, n);
            stopSound();
            beginLoop (base);
            a = 0.0; b -= len;
        }
        emitRange (a, b, bps, base, octShift);
        playPos = b;
    }

    // ---------------------------------------------------------------- spie: bit0 MG, bit1 EG, bit2 PEAK, bit3 TRIG, bit4 VOLUME
    int ledMask() const
    {
        if (! active()) return 0;
        int m = 16;
        if (flash > 0) m |= 4;
        const double bpm = mode_ == Rec ? lockedBpm : curBpm;
        const double pulse = 0.06 * bpm / 60.0;   // 60 ms in quarti
        double pos = beatPos;
        if (mode_ == Play) pos = playPos;
        if (mode_ == Count || mode_ == Rec || (mode_ == Play && waiting <= 0.0))
        {
            const double fl = std::floor (pos), fr = pos - fl;
            if (fr < pulse) m |= 1;
            if (((long long) fl) % 4 == 0 && fr < 2.0 * pulse) m |= 2;
        }
        if (mode_ == Count) { if (pos - std::floor (pos) < 0.5) m |= 8; }
        else if (mode_ == Rec) m |= 8;
        else if (mode_ == Idle && take_.empty()) m |= 8;
        return m;
    }

private:
    double sr = 48000.0, curBpm = 120.0, lockedBpm = 120.0;
    double loopPh = -1.0, loopQ = 0.0, originPh = -1.0;   // aggancio al live loop
    Mode mode_ = Off;
    FreeTake take_;
    bool held = false, cancelled = false, beeped = false, snapReq = false, pressAct = false, blockedHit = false;
    int pressPrev = 0;   // m195: modo in cui era FREE alla pressione di Shift
    std::int64_t downT = 0;
    double downBeat = 0.0;   // posizione (in quarti) in cui e' stato premuto Shift
    int flash = 0, liveShift_ = 0;
    std::array<bool, 128> liveHeld {};   // tasti tenuti durante il play

    // registrazione
    double beatPos = 0.0, origin = 0.0;
    struct Raw { double t0, t1; int note, vel; };
    std::vector<Raw> raw;
    std::vector<FreeParam> rawPar;
    std::array<int, 128> open = [] { std::array<int, 128> a {}; a.fill (-1); return a; }();
    std::vector<float> snap;
    std::vector<char> touched;

    // riproduzione
    struct Item { double t; int kind; int a; float b; };   // kind: 0 = nota off, 1 = nota on, 2 = parametro
    std::vector<Item> sched;
    size_t ci = 0;
    double playPos = 0.0, waiting = 0.0;
    std::array<int, 128> playing = [] { std::array<int, 128> a {}; a.fill (-1); return a; }();
    int octNow = 0;

    void beep (int type) { events.push_back ({ FreeEvent::Beep, 0, type, 0.0f }); }
    int pitchOf (int n) const { return std::clamp (n + liveShift_ + 12 * octNow, 0, 127); }

    void startCount()
    {
        originPh = -1.0; mode_ = Count; beatPos = 0.0; raw.clear(); rawPar.clear(); open.fill (-1); held = false;
    }

    void buildSched()
    {
        sched.clear();
        for (const auto& n : take_.notes)
        {
            sched.push_back ({ n.start * 0.25, 1, n.note, n.vel / 127.0f });
            sched.push_back ({ (n.start + n.len) * 0.25, 0, n.note, 0.0f });
        }
        for (const auto& p : take_.par) sched.push_back ({ (double) p.t, 2, p.idx, p.v });
        std::stable_sort (sched.begin(), sched.end(), [] (const Item& x, const Item& y) { return x.t != y.t ? x.t < y.t : x.kind < y.kind; });
    }

    void startPlay (double delayBeats, double startPos)
    {
        buildSched();
        mode_ = Play; waiting = delayBeats; playPos = startPos; ci = 0;
        liveHeld.fill (false);
        playing.fill (-1);
        if (delayBeats <= 0.0)
        {
            beginLoop (0);
            // ripartenza a meta' giro (Shift dato dopo il battere): le note gia' passate non partono tutte insieme; i parametri si applicano subito
            while (ci < sched.size() && sched[ci].t < startPos)
            {
                if (sched[ci].kind == 2) events.push_back ({ FreeEvent::Param, 0, sched[ci].a, sched[ci].b });
                ++ci;
            }
        }
    }

    void beginLoop (int off)
    {
        ci = 0;
        for (const auto& i : take_.init) events.push_back ({ FreeEvent::Param, off, i.idx, i.v });
    }

    void emitRange (double a, double b, double bps, int base, int octShift)
    {
        octNow = octShift;
        while (ci < sched.size() && sched[ci].t < b)
        {
            const auto& it = sched[ci++];
            const int off = std::max (base, base + (int) std::lround ((it.t - a) / bps));
            if (it.kind == 2) events.push_back ({ FreeEvent::Param, off, it.a, it.b });
            else if (it.kind == 1)
            {
                if (playing[(size_t) it.a] >= 0) events.push_back ({ FreeEvent::NoteOff, off, playing[(size_t) it.a], 0.0f });
                playing[(size_t) it.a] = pitchOf (it.a);
                events.push_back ({ FreeEvent::NoteOn, off, playing[(size_t) it.a], it.b });
                flash = (int) (0.05 * sr);
            }
            else if (playing[(size_t) it.a] >= 0) { events.push_back ({ FreeEvent::NoteOff, off, playing[(size_t) it.a], 0.0f }); playing[(size_t) it.a] = -1; }
        }
    }

    void stopSound()
    {
        for (int n = 0; n < 128; ++n)
            if (playing[(size_t) n] >= 0) { events.push_back ({ FreeEvent::NoteOff, 0, playing[(size_t) n], 0.0f }); playing[(size_t) n] = -1; }
    }

    // tp = istante del tocco in quarti dall'inizio della prima battuta registrata
    void closeRec (double tp, bool full, double nowTp = -1.0)
    {
        if (nowTp < 0.0) nowTp = tp;
        // Lo Shift di chiusura e' l'"a capo": da quel momento riparte la nota 1. Il giro dura fino al tocco, quantizzato al sedicesimo.
        const bool lockLoop = originPh >= 0.0 && loopPh >= 0.0 && loopQ > 0.0 && ! full && std::floor (kMaxBars * 4.0 / loopQ) >= 1.0;
        if (lockLoop) tp = std::clamp (std::round (tp / loopQ), 1.0, std::floor (kMaxBars * 4.0 / loopQ)) * loopQ;   // con il giro che suona la registrazione dura un numero intero di giri
        int steps = (int) std::lround (tp * 4.0);
        steps = std::clamp (steps, 1, kMaxBars * 16);
        if (full) steps = kMaxBars * 16;
        const double L = steps / 4.0;
        const int total = steps;

        std::vector<FreeNote> v;
        for (const auto& r : raw)
        {
            const double t1 = r.t1 < 0.0 ? L : std::min (r.t1, L);
            // m124: le note si agganciano agli OTTAVI (griglia piu' larga dei sedicesimi); la lunghezza del giro resta al sedicesimo
            int s = 2 * (int) std::lround (std::max (0.0, r.t0) * 2.0);
            int e = 2 * (int) std::lround (t1 * 2.0);
            int len = std::max (2, e - s);
            if (s > total) continue;      // dopo la fine del giro: non fa parte della registrazione
            if (s == total) s = 0;
            len = std::min (len, total - s);
            v.push_back ({ s, len, r.note, r.vel });
        }
        std::stable_sort (v.begin(), v.end(), [] (const FreeNote& x, const FreeNote& y) { return x.start < y.start; });
        std::vector<FreeNote> out;
        for (const auto& n : v)
        {
            bool dup = false;   // accordi: note diverse nello stesso ottavo restano tutte; lo stesso tasto due volte nello stesso punto resta l'ultimo
            for (auto& o : out) if (o.start == n.start && o.note == n.note) { o = n; dup = true; break; }
            if (! dup) out.push_back (n);
        }
        for (size_t i = 0; i < out.size(); ++i)
            for (size_t j = i + 1; j < out.size(); ++j)
                if (out[j].start > out[i].start) { out[i].len = std::max (1, std::min (out[i].len, out[j].start - out[i].start)); break; }   // legato: finisce dove inizia il gruppo successivo (le note dello stesso accordo finiscono insieme)

        FreeTake t;
        t.steps = steps; t.notes = out;
        for (auto p : rawPar) { if ((double) p.t >= L) continue; p.t = (float) std::clamp ((double) p.t, 0.0, L - 1.0e-4); t.par.push_back (p); }
        for (size_t i = 0; i < touched.size(); ++i) if (touched[i]) t.init.push_back ({ (int) i, snap[i] });
        take_ = t;
        stopSound();
        beep (full ? BeepFull : BeepClose);
        if (lockLoop)
        {   // riparte quando il giro e' di nuovo al punto in cui e' iniziata la registrazione, poi resta agganciato al giro
            double w = std::fmod (originPh - loopPh + 2.0 * loopQ, loopQ);
            if (w < 1.0e-4 || w > loopQ - 1.0e-4) w = 0.0;
            startPlay (w, 0.0);
        }
        else if (L > nowTp) startPlay (L - nowTp, 0.0);    // il punto di ripartenza non e' ancora arrivato: si aspetta
        else startPlay (0.0, nowTp - L);              // e' gia' passato (Shift tenuto premuto un po'): riparte subito, gia' allineato
        held = false;
    }
};
} // namespace cp
