#pragma once
// LIVE LOOP (jack LIVE LOOP, ex OCT UP): looper al volo, senza click e senza tempo.
//  Idle  cavo inserito: le note si suonano e si preascoltano liberamente (non registrate). Shift BREVE (sotto 2 s) = ARMA; la PRIMA nota dopo l'armo fa partire la registrazione (tempo zero)
//  Rec   le note con le durate suonate; Shift PREMUTO = chiude: la lunghezza del giro va dalla prima nota allo Shift, il loop parte subito
//  Play  il giro si ripete. Per aggiungere uno strato: Shift breve = arma (o disarma), la prima nota dopo l'armo fa partire lo strato, che registra
//        esattamente un giro intero (allineato al loop) e si chiude da solo, senza Shift. Stacco e riattacco del jack entro i 5 s (newLayer()) = armo.
//        Shift tenuto 2 s (rilascio fra 2 e 4 s) = toglie l'ultimo strato; tenuto 4 s o piu' = cancella tutto. Conferme sulle spie: 1 lampo = armato, 2 = ultimo strato tolto, 4 = tutto cancellato.
//        fino a 20 strati in totale (oltre si ricicla il piu' vecchio dopo il primo).
//  TEMPO: con Shift armato parte un lampo di spia (MG) a ogni quarto al tempo della manopola TEMPO (ESP 5, o tempo dell'host); la prima nota BLOCCA il tempo,
//        diventa il battere 1 e il lampo riparte da li'. Alla chiusura il giro dura un numero intero di quarti e le note si agganciano agli ottavi di quel tempo
//        (senza tempo noto: si cerca la griglia che sta meglio sulle note). Gli strati usano la stessa griglia. Nessun click.
//  Jack tolto per oltre 5 s (il processore chiama setActive(false)): tutto si spegne.
// Le note suonate dal vivo non vengono mai assorbite: suonano come sempre (e finiscono nel giro/strato). Nessuna dipendenza da JUCE.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace cp
{
struct LoopEvent
{
    enum Type { NoteOn, NoteOff, Beep };
    Type type = NoteOn;
    int offset = 0;     // campioni dall'inizio dell'intervallo
    int a = 0;          // nota / numero del bip (1 = chiusura, 2 = cancellato, 3 = strato chiuso)
    int fx = 0;         // colpi di batteria: numero dell'istantanea degli effetti con cui sono stati suonati
    float b = 0.0f;     // velocita'
};

class LiveLoop
{
public:
    enum Mode { Off, Idle, Rec, Play };
    static constexpr double kMaxSec = 600.0, kLongAt = 4.0, kUndoAt = 2.0, kMuteBelow = 0.25;
    static constexpr int kMaxLayers = 20, kDrumBase = 128;   // le note >= kDrumBase sono suoni di batteria (id = nota - 128)

    void prepare (double sampleRate) { sr = sampleRate; reset(); mode_ = Off; jack = false; }
    Mode mode() const { return mode_; }
    bool active() const { return mode_ != Off; }
    bool jackOn() const { return jack; }
    int layers() const { return layerCount; }
    // spie del Korg (bit0 MG, bit1 EG, bit2 PEAK, bit3 TRIG, bit4 volume):
    //  volume sempre accesa; in attesa della prima nota TRIG fissa; in registrazione TRIG fissa + MG che lampeggia piano;
    //  il giro che suona: MG lampo a ogni ripartenza; durante uno strato TRIG fissa; EG accesa con 2+ strati, PEAK con 3+
    int ledMask() const
    {
        if (mode_ == Off) return 0;
        if (blinkN > 0)   // conferma di un gesto Shift: n lampi di tutte le spie
        {
            const std::int64_t per = (std::int64_t) (0.25 * sr), t = clk - blinkT0;
            if (t >= 0 && t < per * blinkN) return (t % per) < (std::int64_t) (0.12 * sr) ? 31 : 16;
        }
        int m = 16;
        if (mode_ == Idle) { if (armed) { m |= 8; if (curBpm > 0.0) { if (beatPulse (clk - armT, 60.0 / curBpm * sr)) m |= 1; if (beatPulse (clk - armT, 4.0 * 60.0 / curBpm * sr)) m |= 2; } } }   // armato: MG ogni quarto, EG ogni 4 quarti
        else if (mode_ == Rec)
        {
            m |= 8;
            if (lockBpm > 0.0) { if (beatPulse (clk - startT, 60.0 / lockBpm * sr)) m |= 1; if (beatPulse (clk - startT, 4.0 * 60.0 / lockBpm * sr)) m |= 2; }
            else if (((clk * 2) / std::max<std::int64_t> (1, (std::int64_t) sr)) % 2 == 0) m |= 1;
        }
        else
        {
            if (beatS > 0.0 ? beatPulse (pos, beatS) : pos < (std::int64_t) (0.08 * sr)) m |= 1;                  // MG: ogni quarto
            if (beatS > 0.0 ? beatPulse (pos, 4.0 * beatS) : pos < (std::int64_t) (0.08 * sr)) m |= 2;            // EG: il primo quarto della battuta (come in FREE)
            if (ovr) m |= 8;
            else if (armed && ((clk * 4) / std::max<std::int64_t> (1, (std::int64_t) sr)) % 2 == 0) m |= 8;   // armato: TRIG che lampeggia
            if (layerCount >= 2) m |= 4;   // PEAK accesa con 2 o piu' strati
        }
        return m;
    }
    bool overdubbing() const { return ovr; }
    bool beatPulse (std::int64_t ph, double period) const { return period > 1.0 && ph >= 0 && std::fmod ((double) ph, period) < std::min (period * 0.4, 0.06 * sr); }   // lampo di 60 ms a ogni quarto
    bool isArmed() const { return armed; }
    bool drumMuted() const { return drumMute; }
    void leave() { if (jack && mode_ != Off) outside = true; }   // inserito un altro jack: sono fuori dal live loop, da ora si puo' mutare la batteria
    void enter() { outside = false; }   // la pagina che l'aveva coperto e' stata staccata: il loop torna a comandare (senza nuovo strato)
    bool isOutside() const { return outside; }
    void setBassPage (bool on) { bassPage = on; }   // m211: pagina BASSO (RING) attiva: il loop resta di Shift e registra i tasti anche se RING ha 'coperto' il live loop
    int closeCount() const { return closes; }   // quante registrazioni (giro o strato) si sono chiuse: serve a staccare gli effetti
    double lockedBpmNow() const { return lockBpm; }
    double loopQuarters() const { return (mode_ == Play && beatS > 0.0) ? (double) len / beatS : 0.0; }   // lunghezza del giro in quarti
    double beatPosNow() const { return (mode_ == Play && beatS > 0.0) ? (double) pos / beatS : -1.0; }   // posizione nel giro, in quarti (per sincronizzare FREE)
    void setDrumsOn (bool on) { drumsOn = on; if (! on) drumMute = false; }
    void setDrumPage (bool on) { drumPage = on; }   // true = la pagina attiva e' DRUMS: Shift lungo/medio tocca solo la batteria; false = solo il synth
    std::vector<LoopEvent> events;

    void setActive (bool on)
    {
        if (on == jack) return;
        jack = on; held = cancelled = ignoreUp = false; armed = false; blinkN = 0; if (! on) { drumsOn = false; drumMute = false; }
        if (on) { reset(); mode_ = Idle; }
        else { stopSound (0); reset(); mode_ = Off; }
    }

    // riattacco del jack entro i 5 s mentre il giro suona: nuovo strato (registra un giro intero)
    void newLayer()
    {
        if (! jack || mode_ != Play || ovr) return;
        outside = false; drumMute = false;   // rientro nel live loop: niente mute
        // niente armo automatico: si arma sempre con Shift breve (come in prima registrazione)
    }

    // jack DRUMS tolto per oltre 5 s: i colpi di batteria escono dal giro (strati e giro continuano per il resto)
    void dropDrums()
    {
        ev.erase (std::remove_if (ev.begin(), ev.end(), [] (const Ev& e) { return e.note >= kDrumBase; }), ev.end());
        for (auto& r : raw) if (r.note >= kDrumBase) r.end = r.start;
        raw.erase (std::remove_if (raw.begin(), raw.end(), [] (const Raw& r) { return r.note >= kDrumBase; }), raw.end());
        rawOvr.erase (std::remove_if (rawOvr.begin(), rawOvr.end(), [] (const Raw& r) { return r.note >= kDrumBase; }), rawOvr.end());
        open.fill (-1); openOvr.fill (-1);
        for (auto& r : raw) (void) r;
    }

    // m213: jack BASSO staccato (oltre l'attesa): le note del basso escono dal giro, il resto resta
    bool hasKind (int k) const { for (const auto& e : ev) if (k == 3 ? e.note >= kDrumBase : k == 2 ? (e.note < kDrumBase && e.fx >= 2 && e.fx <= 8) : (e.note < kDrumBase && e.fx == k)) return true; return false; }   // m218: k 0 = note del synth, 1 = BASS, 2 = SERUM, 3 = batteria
    bool hasBass (int fx = 1) const { for (const auto& e : ev) if (e.fx == fx && e.note < kDrumBase) return true; return false; }
    bool hasSerum() const { return hasKind (2); }   // m219: note SERUM di qualsiasi strumento (fx 2..8 = SERUM 1..7)
    void dropSerum() { for (int f = 2; f <= 8; ++f) dropBass (f); }   // m218: fx 1 = BASS, fx 2 = SERUM
    void dropBass (int fx = 1)
    {
        auto isB = [fx] (const Ev& e) { return e.fx == fx && e.note < kDrumBase; };
        ev.erase (std::remove_if (ev.begin(), ev.end(), isB), ev.end());
        raw.erase (std::remove_if (raw.begin(), raw.end(), [fx] (const Raw& r) { return r.fx == fx; }), raw.end());
        rawOvr.erase (std::remove_if (rawOvr.begin(), rawOvr.end(), [fx] (const Raw& r) { return r.fx == fx; }), rawOvr.end());
        open.fill (-1); openOvr.fill (-1); (fx >= 2 ? soundingS[(size_t) (fx - 2)] : soundingB).fill (false);
    }

    // nota suonata dal vivo (note finali, con le ottave)
    void key (int note, bool down, float vel, int fx = 0)
    {
        if (! jack || note < 0 || note > 167) return;
        if (mode_ == Idle && down && armed) { raw.clear(); open.fill (-1); startT = clk; lockBpm = curBpm; mode_ = Rec; armed = false; recOrigin = (hostOn && hostPlay) ? hostPpq : -1.0; }
        if (mode_ == Rec)
        {
            const std::int64_t t = clk - startT;
            if (down)
            {
                if (open[(size_t) note] >= 0) raw[(size_t) open[(size_t) note]].end = t;
                open[(size_t) note] = (int) raw.size();
                raw.push_back ({ t, -1, note, vel, fx });
            }
            else if (open[(size_t) note] >= 0) { raw[(size_t) open[(size_t) note]].end = t; open[(size_t) note] = -1; }
        }
        else if (mode_ == Play && armed && ! ovr && down)   // strato armato: la prima nota lo fa partire
        {
            if (layerCount >= kMaxLayers) dropLayer (1);
            armed = false; ovr = true; ovrElapsed = 0; ovrStart = pos; rawOvr.clear(); openOvr.fill (-1);
            openOvr[(size_t) note] = (int) rawOvr.size();
            rawOvr.push_back ({ 0, -1, note, vel, fx });
        }
        else if (mode_ == Play && ovr)
        {
            if (down)
            {
                if (openOvr[(size_t) note] >= 0) rawOvr[(size_t) openOvr[(size_t) note]].end = ovrElapsed;
                openOvr[(size_t) note] = (int) rawOvr.size();
                rawOvr.push_back ({ ovrElapsed, -1, note, vel, fx });
            }
            else if (openOvr[(size_t) note] >= 0) { rawOvr[(size_t) openOvr[(size_t) note]].end = ovrElapsed; openOvr[(size_t) note] = -1; }
        }
    }

    // m195: inizio e fine del giro li decide la PRESSIONE di Shift (non il rilascio): premendo si arma subito / si chiude subito
    void shiftDown()
    {
        if (! jack) return;
        held = true; cancelled = false; ignoreUp = false; downT = clk; armedAtDown = false;
        if (mode_ == Rec) { closeRec (clk - startT); ignoreUp = true; }
        else if (mode_ == Play && ovr)
        {   // m213: Shift durante la registrazione di uno strato lo chiude subito (bastano 4 colpi di cassa): lo strato resta com'e' e il giro continua
            for (std::size_t n = 0; n < openOvr.size(); ++n) if (openOvr[n] >= 0) { rawOvr[(size_t) openOvr[n]].end = ovrElapsed; openOvr[n] = -1; }
            closeOvr(); ignoreUp = true;
        }
        else if ((mode_ == Idle || (mode_ == Play && ! ovr && ! (outside && ! bassPage))) && ! (mode_ == Idle && outside && ! bassPage))
        {   // arma / disarma subito; se Shift resta premuto a lungo (undo / cancella) il rilascio rimette com'era
            wasArmedBefore = armed; armedAtDown = true; setArmed (! armed);
        }
    }
    bool takeBlocked() { const bool b = blockedHit; blockedHit = false; return b; }
    void shiftCancel() { if (held) cancelled = true; }   // manopola o tasto mossi con Shift premuto: non e' un gesto del loop
    void shiftUp()
    {
        const bool was = held;
        held = false;
        const bool atDown = armedAtDown; armedAtDown = false;
        if (! was || ignoreUp) return;
        if (cancelled) { if (atDown) armed = wasArmedBefore; return; }   // Shift usato con manopola/tasto: non e' un gesto del loop
        const double dt = (double) (clk - downT) / sr;
        if (atDown && mode_ == Idle && dt >= kUndoAt) armed = wasArmedBefore;   // Idle: tenuto a lungo non arma
        if (mode_ == Idle) return;   // Idle: Shift breve = arma / disarma (gia' fatto alla pressione)
        if (atDown && dt >= kUndoAt) armed = wasArmedBefore;   // gesto lungo: la pressione non doveva armare
        if (mode_ != Play) return;
        if (outside && ! bassPage)
        {   // fuori dal live loop (inserito un altro jack): Shift non fa niente (il mute della batteria e' sui tasti)
            (void) dt;   // m181: Shift non muta piu la batteria (il mute e' sui tasti della pagina drums)
            return;
        }
        // dentro il live loop: Shift breve = arma / disarma lo strato; 2 s = toglie l'ultimo strato; 4 s = cancella tutto
        // m218: cancellare il giro (4 s) o togliere l'ultimo strato (2 s) fa perdere un suono: vietato, 5 lampeggi veloci. Il suono si ferma solo staccando il jack per piu' di 5 s
        if (dt >= kUndoAt) blockedHit = true;
        // Shift breve: l'arma / disarma e' gia' avvenuto alla pressione
    }

    // fa avanzare il tempo di n campioni: riproduce il giro, registra lo strato e chiude da solo a 60 s
    // HOST: posizione in quarti all'inizio dell'intervallo, transport in play, sync con l'host attivo
    void setHost (double ppq, bool playing, bool syncOn) { hostPpq = ppq; hostPlay = playing; hostOn = syncOn; }
    // m225: durata di una nota del basso/SERUM a impulsi (gate x passo, in campioni; 0 = nessun impulso). Serve alla chiusura del giro
    void setPulseGate (std::int64_t samples) { pulseGate = samples; }
    bool pausedByHost() const { return pausedHost; }
    bool lockedToHost() const { return hostOrigin >= 0.0; }

    void advance (int n, double bpm = 0.0)
    {
        if (bpm > 0.0) curBpm = bpm;
        pausedHost = false;
        if (mode_ == Play && hostOrigin >= 0.0 && hostOn && lenBeats > 0 && beatS > 0.0)
        {
            if (! hostPlay)      // transport fermo: il giro tace e riparte con Play, sulla battuta giusta
            {
                if (! stoppedSent) { stopSound (0); stoppedSent = true; }
                pausedHost = true; clk += n; return;
            }
            stoppedSent = false;
            if (bpm > 0.0 && lockBpm > 0.0 && lenBeats > 0 && std::fabs (bpm - lockBpm) > 0.01) retime (bpm);
            double ph = std::fmod (hostPpq - hostOrigin, (double) lenBeats); if (ph < 0.0) ph += (double) lenBeats;
            const std::int64_t target = (std::int64_t) std::llround (ph * beatS) % len;
            if (target != pos)
            {
                std::int64_t d = std::llabs (target - pos); d = std::min (d, len - d);
                if ((double) d > 0.02 * sr) stopSound (0);   // salto di posizione (rilocazione): niente note appese
                pos = target;
            }
        }
        if (mode_ == Play && bpm > 0.0 && lockBpm > 0.0 && lenBeats > 0 && std::fabs (bpm - lockBpm) > 0.01) retime (bpm);   // TEMPO MASTER: il giro segue il tempo (manopola TEMPO o host)
        if (mode_ == Rec && (double) (clk + n - startT) / sr >= kMaxSec) closeRec ((std::int64_t) (kMaxSec * sr));
        if (mode_ == Play)
        {
            int done = 0;
            while (done < n)
            {
                std::int64_t room = std::max<std::int64_t> (1, len - pos);
                if (ovr) room = std::min<std::int64_t> (room, std::max<std::int64_t> (1, len - ovrElapsed));
                const int chunk = (int) std::min<std::int64_t> (n - done, room);
                for (const auto& e : ev)
                    if (e.t >= pos && e.t < pos + chunk)
                    {
                        LoopEvent o; o.type = e.on ? LoopEvent::NoteOn : LoopEvent::NoteOff; o.offset = done + (int) (e.t - pos); o.a = e.note; o.b = e.vel; o.fx = e.fx;
                        events.push_back (o);
                        if (e.note < kDrumBase) sndRef (e) = e.on;   // m213: fx 1 = nota del basso
                    }
                pos += chunk; done += chunk;
                if (ovr) { ovrElapsed += chunk; if (ovrElapsed >= len) closeOvr(); }
                if (pos >= len) pos = 0;
            }
        }
        clk += n;
    }

    // PRESET: stato del giro (solo se sta suonando); al richiamo resta fermo finche' non si chiama restart()
    bool hasLoop() const { return mode_ == Play && len > 0; }
    void exportState (std::vector<double>& o) const
    {
        o.push_back ((double) len); o.push_back (lenBeats); o.push_back (lockBpm); o.push_back (beatS); o.push_back (gridD);
        o.push_back (layerCount); o.push_back (hostOrigin); o.push_back (outside ? 1.0 : 0.0);
        o.push_back ((double) ev.size());
        for (const auto& e : ev) { o.push_back ((double) e.t); o.push_back (e.on ? 1.0 : 0.0); o.push_back (e.note); o.push_back (e.vel); o.push_back (e.layer); o.push_back (e.fx); o.push_back (e.q); }
    }
    bool importState (const std::vector<double>& s, size_t& i)
    {
        auto g = [&] (double& v) { if (i >= s.size()) return false; v = s[i++]; return true; };
        double a[9];
        for (auto& x : a) if (! g (x)) return false;
        const size_t n = (size_t) a[8];
        if (i + n * 7 > s.size()) return false;
        std::vector<Ev> nv;
        for (size_t k = 0; k < n; ++k)
        {
            Ev e; double v[7]; for (auto& x : v) g (x);
            e.t = (std::int64_t) v[0]; e.on = v[1] > 0.5; e.note = (int) v[2]; e.vel = (float) v[3]; e.layer = (int) v[4]; e.fx = (int) v[5]; e.q = v[6];
            nv.push_back (e);
        }
        ev = nv; sortEv(); len = (std::int64_t) a[0]; lenBeats = (int) a[1]; lockBpm = a[2]; beatS = a[3]; gridD = a[4];
        layerCount = (int) a[5]; hostOrigin = a[6]; outside = a[7] > 0.5;
        mode_ = len > 0 ? Play : Off; jack = len > 0; held = cancelled = ignoreUp = false; armed = false; ovr = false; pos = 0; sounding.fill (false); pausedHost = false; stoppedSent = false; soundingB.fill (false); for (auto& a : soundingS) a.fill (false);
        return true;
    }
    void restart() { pos = 0; sounding.fill (false); soundingB.fill (false); for (auto& a : soundingS) a.fill (false); }

private:
    struct Raw { std::int64_t start = 0, end = -1; int note = 60; float vel = 0.8f; int fx = 0; };
    struct Ev { std::int64_t t = 0; bool on = true; int note = 60; float vel = 0.8f; int layer = 0; int fx = 0; double q = -1.0; };   // q = posizione in quarti (serve a cambiare il tempo del giro senza accumulare errori)

    void syncQ()
    {
        if (beatS <= 0.0) return;
        for (auto& e : ev) if (e.q < 0.0) e.q = (double) e.t / beatS;
    }
    // m214: allo stesso istante il rilascio di una nota viene PRIMA dell'attacco (altrimenti l'off di un 48 spegne il 48 appena ripartito: nel basso la nota che torna dopo un altro tasto spariva)
    void sortEv() { std::stable_sort (ev.begin(), ev.end(), [] (const Ev& x, const Ev& y) { return x.t != y.t ? x.t < y.t : (! x.on && y.on); }); }
    void retime (double newBpm)
    {
        syncQ();
        const double oldLen = (double) len;
        const double nb = 60.0 / newBpm * sr;
        const std::int64_t nl = std::max<std::int64_t> (2, (std::int64_t) std::llround ((double) lenBeats * nb));
        for (auto& e : ev) e.t = std::clamp<std::int64_t> ((std::int64_t) std::llround (e.q * nb), 0, nl - 1);
        const double k = (double) nl / oldLen;
        pos = std::min<std::int64_t> (nl - 1, (std::int64_t) std::llround ((double) pos * k));
        ovrElapsed = (std::int64_t) std::llround ((double) ovrElapsed * k);
        ovrStart = (std::int64_t) std::llround ((double) ovrStart * k);
        len = nl; beatS = nb; gridD = nb / 2.0; lockBpm = newBpm;
    }

    void reset()
    {
        lenBeats = 0; hostOrigin = -1.0; recOrigin = -1.0; stoppedSent = false;
        raw.clear(); ev.clear(); rawOvr.clear(); open.fill (-1); openOvr.fill (-1); sounding.fill (false); soundingB.fill (false); for (auto& a : soundingS) a.fill (false);
        held = cancelled = ignoreUp = false; armed = false; gridD = 0.0; lockBpm = 0.0; beatS = 0.0; ovr = false; pos = 0; len = 0; layerCount = 0; outside = false; drumMute = false;
    }
    void flash (int n) { blinkN = n; blinkT0 = clk; }
    void setArmed (bool on) { armed = on; if (on) { armT = clk; flash (1); } }
    void beep (int n) { LoopEvent b; b.type = LoopEvent::Beep; b.a = n; events.push_back (b); }
    void stopSound (int at)
    {
        for (int n = 0; n < 128; ++n)
        {
            if (sounding[(size_t) n]) { LoopEvent o; o.type = LoopEvent::NoteOff; o.offset = at; o.a = n; events.push_back (o); sounding[(size_t) n] = false; }
            if (soundingB[(size_t) n]) { LoopEvent o; o.type = LoopEvent::NoteOff; o.offset = at; o.a = n; o.fx = 1; events.push_back (o); soundingB[(size_t) n] = false; }
            for (int d = 0; d < 7; ++d) if (soundingS[(size_t) d][(size_t) n]) { LoopEvent o; o.type = LoopEvent::NoteOff; o.offset = at; o.a = n; o.fx = 2 + d; events.push_back (o); soundingS[(size_t) d][(size_t) n] = false; }
        }
    }
    void addNote (std::int64_t startPos, std::int64_t dur, int note, float vel, int layer, int fx = 0)
    {
        const std::int64_t on = ((startPos % len) + len) % len;
        std::int64_t off = (on + std::clamp<std::int64_t> (dur, 1, len - 1)) % len;
        if (off == on) off = (on + 1) % len;
        ev.push_back ({ on, true, note, vel, layer, fx });
        ev.push_back ({ off, false, note, 0.0f, layer, fx });   // m196: anche i colpi di batteria hanno il loro rilascio (serve al kit SAMPLER: il campione dura quanto hai tenuto il tasto; i kit TR ignorano il rilascio)
    }
    // AUTOQUANTIZZAZIONE: il giro chiuso viene diviso in N ottavi uguali (N pari); si sceglie il numero che mette meglio in griglia
    // gli attacchi delle note (le fini si agganciano alla griglia scelta; preferendo multipli di 8, poi di 4, poi di 2, e la griglia piu' larga che regge: errore sotto il 10% di un ottavo)
    void chooseGrid()
    {
        gridD = 0.0;
        const int nMin = (int) std::ceil ((double) len / sr / 0.60), nMax = (int) std::floor ((double) len / sr / 0.15);
        if (nMax < 2 || raw.empty()) return;
        auto err = [&] (int n)
        {
            const double d = (double) len / n; double sum = 0.0; int cnt = 0;
            auto add = [&] (std::int64_t t) { const double x = (double) t / d; sum += std::fabs (x - std::round (x)); ++cnt; };
            for (const auto& r : raw) add (r.start);   // la griglia si sceglie sugli attacchi; le fini si agganciano dopo
            return cnt > 0 ? sum / cnt : 0.0;
        };
        double bestE = 1.0e9; int best = 0, pick = 0;
        for (int mul : { 8, 4, 2 })
        {
            for (int n = std::max (nMin, 2); n <= nMax; ++n)
            {
                if (n % mul != 0 || (mul == 4 && n % 8 == 0) || (mul == 2 && n % 4 == 0)) continue;
                const double e = err (n);
                if (e < 0.10) { pick = n; break; }
                if (e < bestE) { bestE = e; best = n; }
            }
            if (pick > 0) break;   // il gruppo ha una griglia buona: non si guarda oltre
        }
        if (pick == 0) pick = best;
        if (pick > 0) gridD = (double) len / pick;
    }
    std::int64_t snapT (std::int64_t t) const
    {
        if (gridD <= 0.0) return t;
        return (std::int64_t) std::llround (std::round ((double) t / gridD) * gridD);
    }
    void closeRec (std::int64_t length)
    {
        ++closes;
        ev.clear();
        if (lockBpm > 0.0)
        {   // tempo noto: durata = numero intero di quarti, ottavi di quel tempo
            beatS = 60.0 / lockBpm * sr;
            const std::int64_t nB = std::max<std::int64_t> (1, (std::int64_t) std::llround ((double) length / beatS));
            len = std::max<std::int64_t> ((std::int64_t) (0.1 * sr), (std::int64_t) std::llround ((double) nB * beatS));
            gridD = beatS / 2.0;
            lenBeats = (int) nB;
        }
        else
        {
            lenBeats = 0;
            len = std::max<std::int64_t> ((std::int64_t) (0.1 * sr), length);
            chooseGrid();
        }
        for (auto& r : raw)
        {
            if (pulseGate > 0 && r.fx >= 1 && (r.end < 0 || r.end - r.start < pulseGate)) r.end = r.start + pulseGate;   // m225: nessuna nota a impulsi e' mozzata (dal rilascio del tasto o dalla chiusura del giro): tutte durano il gate
            if (r.end < 0 || r.end > len) r.end = len;
            std::int64_t on = std::min (r.start, len - 2), dur = std::max<std::int64_t> (1, r.end - on);
            if (gridD > 0.0)
            {
                on = snapT (on);   // l'attacco si aggancia alla griglia, la durata resta quella suonata
                if (on >= len) on = 0;
            }
            addNote (on, dur, r.note, r.vel, 0, r.fx);
        }
        syncQ(); sortEv();
        pos = 0; layerCount = 1; mode_ = Play; beep (1);
        hostOrigin = (recOrigin >= 0.0 && lenBeats > 0) ? std::round (recOrigin * 2.0) / 2.0 : -1.0;   // il giro nasce sulla griglia dell'host (ottavo piu' vicino)
        stoppedSent = false;
    }
    void closeOvr()
    {
        ++closes;
        for (auto& r : rawOvr)
        {
            if (r.end < 0 || r.end > len) r.end = len;
            std::int64_t on = ovrStart + r.start, dur = std::max<std::int64_t> (1, r.end - r.start);
            if (gridD > 0.0)
            {   // stessa griglia del primo giro, sulla posizione assoluta nel giro
                const std::int64_t a = ((snapT (on) % len) + len) % len;
                on = a;   // durata come suonata
            }
            addNote (on, dur, r.note, r.vel, layerCount, r.fx);
        }
        syncQ(); sortEv();
        ++layerCount; ovr = false; rawOvr.clear(); openOvr.fill (-1); beep (3);
    }
    // m190: si ragiona per pagine. Nella pagina DRUMS Shift tocca solo i colpi di batteria, nella pagina synth solo le note del synth
    void finishKindDrop()
    {
        if (ev.empty()) { stopSound (0); reset(); mode_ = Idle; return; }   // non resta niente: si riparte da zero
        std::vector<int> ids;
        for (const auto& e : ev) ids.push_back (e.layer);
        std::sort (ids.begin(), ids.end()); ids.erase (std::unique (ids.begin(), ids.end()), ids.end());
        for (auto& e : ev) e.layer = (int) (std::lower_bound (ids.begin(), ids.end(), e.layer) - ids.begin());
        layerCount = (int) ids.size();
    }
    void clearKind()
    {
        const bool d = drumPage;
        if (! d) stopSound (0);
        ev.erase (std::remove_if (ev.begin(), ev.end(), [d] (const Ev& e) { return (e.note >= kDrumBase) == d; }), ev.end());
        finishKindDrop();
    }
    void removeLastLayerKind()
    {
        if (ovr) { ovr = false; rawOvr.clear(); openOvr.fill (-1); return; }   // strato in registrazione: lo annulla
        const bool d = drumPage;
        int last = -1;
        for (const auto& e : ev) if ((e.note >= kDrumBase) == d) last = std::max (last, e.layer);
        if (last < 0) return;   // in questa pagina non c'e' niente da togliere
        for (const auto& e : ev) if (e.layer == last && e.on && ! d && e.note < kDrumBase && sndRef (e)) { LoopEvent o; o.type = LoopEvent::NoteOff; o.offset = 0; o.a = e.note; o.fx = e.fx; events.push_back (o); sndRef (e) = false; }
        ev.erase (std::remove_if (ev.begin(), ev.end(), [d, last] (const Ev& e) { return e.layer == last && (e.note >= kDrumBase) == d; }), ev.end());
        finishKindDrop();
    }
    void removeLastLayer()
    {
        if (ovr) { ovr = false; rawOvr.clear(); openOvr.fill (-1); return; }   // strato in registrazione: lo annulla
        if (layerCount > 1) dropLayer (layerCount - 1);
        else { stopSound (0); reset(); mode_ = Idle; }                           // era l'ultimo: si riparte da zero
    }
    void dropLayer (int idx)   // toglie lo strato idx (e i suoi eventi); gli strati dopo scalano di uno
    {
        for (const auto& e : ev) if (e.layer == idx && e.on && e.note < kDrumBase && sndRef (e)) { LoopEvent o; o.type = LoopEvent::NoteOff; o.offset = 0; o.a = e.note; o.fx = e.fx; events.push_back (o); sndRef (e) = false; }
        ev.erase (std::remove_if (ev.begin(), ev.end(), [idx] (const Ev& e) { return e.layer == idx; }), ev.end());
        for (auto& e : ev) if (e.layer > idx) --e.layer;
        --layerCount;
    }

    double sr = 48000.0;
    Mode mode_ = Off;
    std::int64_t clk = 0, startT = 0, downT = 0, pos = 0, len = 0, ovrElapsed = 0, ovrStart = 0;
    bool held = false, cancelled = false, ignoreUp = false, jack = false, ovr = false;
    int layerCount = 0;
    bool bassPage = false, drumsOn = false, drumMute = false, outside = false, armed = false, drumPage = false;
    int blinkN = 0; std::int64_t blinkT0 = 0;
    double hostPpq = 0.0, recOrigin = -1.0, hostOrigin = -1.0;   // aggancio al transport dell'host: posizione, inizio registrazione, inizio del giro (in quarti)
    bool stoppedSent = false;
    bool hostOn = false, hostPlay = false, pausedHost = false, jumped = false;
    int lenBeats = 0;     // durata del giro in quarti interi (0 = senza tempo noto)
    bool blockedHit = false;
    bool armedAtDown = false, wasArmedBefore = false;   // m195: Shift ha gia' armato alla pressione
    double gridD = 0.0;   // durata di un ottavo in campioni (0 = nessuna griglia)
    int closes = 0;
    double curBpm = 0.0, lockBpm = 0.0, beatS = 0.0;   // tempo corrente, tempo bloccato dalla prima nota, quarto in campioni (dopo la chiusura)
    std::int64_t armT = 0;
    std::vector<Raw> raw, rawOvr;
    std::vector<Ev> ev;
    std::int64_t pulseGate = 0;
    std::array<int, 168> open {}, openOvr {};
    std::array<bool, 168> sounding {};
    std::array<std::array<bool, 128>, 7> soundingS {};   // m218/m219: note SERUM (fx 2..8 = strumenti 1..7) che suonano
    std::array<bool, 128> soundingB {};   // m213: note del basso (fx 1) che suonano
    bool& sndRef (const Ev& e) { return e.fx >= 2 && e.fx <= 8 ? soundingS[(size_t) (e.fx - 2)][(size_t) e.note] : e.fx == 1 ? soundingB[(size_t) e.note] : sounding[(size_t) e.note]; }
};
}
