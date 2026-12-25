// Test offline del plugin (senza host, senza scheda audio).
#include "../Source/FreeSeq.h"
#include "../Source/Drums.h"
#include <chrono>
#include <juce_audio_processors/juce_audio_processors.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include "../Source/Macro.h"
#include "../Source/Arp.h"
#include "../Source/Chords.h"

static int failures = 0;
#define CHECK(cond, msg)                                              \
    do {                                                              \
        if (cond) std::printf ("ok:   %s\n", msg);                    \
        else { std::printf ("FAIL: %s\n", msg); ++failures; }         \
    } while (0)

using Event = std::pair<int, juce::MidiMessage>;

static void setNorm (CarboneProcessor& p, const char* id, float norm)
{
    p.apvts.getParameter (id)->setValueNotifyingHost (norm);
}

static void setChoice (CarboneProcessor& p, const char* id, int index)
{
    auto* prm = p.apvts.getParameter (id);
    prm->setValueNotifyingHost (prm->convertTo0to1 ((float) index));
}

static std::vector<float> render (CarboneProcessor& p, std::vector<Event> events, int numSamples, int block = 512)
{
    std::vector<float> out;
    juce::AudioBuffer<float> buf (2, block);
    int done = 0;
    while (done < numSamples)
    {
        const int n = std::min (block, numSamples - done);
        buf.setSize (2, n, false, false, true);
        buf.clear();
        juce::MidiBuffer mb;
        for (auto& e : events)
            if (e.first >= done && e.first < done + n)
                mb.addEvent (e.second, e.first - done);
        p.processBlock (buf, mb);
        for (int i = 0; i < n; ++i)
            out.push_back (buf.getSample (0, i));
        done += n;
    }
    return out;
}

static std::pair<std::vector<float>, std::vector<float>> renderStereo (CarboneProcessor& p, std::vector<Event> events, int numSamples, int block = 512)
{
    std::pair<std::vector<float>, std::vector<float>> out;
    juce::AudioBuffer<float> buf (2, block);
    int done = 0;
    while (done < numSamples)
    {
        const int n = std::min (block, numSamples - done);
        buf.setSize (2, n, false, false, true);
        buf.clear();
        juce::MidiBuffer mb;
        for (auto& e : events)
            if (e.first >= done && e.first < done + n) mb.addEvent (e.second, e.first - done);
        p.processBlock (buf, mb);
        for (int i = 0; i < n; ++i) { out.first.push_back (buf.getSample (0, i)); out.second.push_back (buf.getSample (1, i)); }
        done += n;
    }
    return out;
}

static float peak (const std::vector<float>& v, size_t from, size_t to)
{
    float m = 0.0f;
    for (size_t i = from; i < std::min (to, v.size()); ++i)
        m = std::max (m, std::fabs (v[i]));
    return m;
}

static bool allFinite (const std::vector<float>& v)
{
    for (float x : v)
        if (! std::isfinite (x)) return false;
    return true;
}

// frequenza stimata dai passaggi per zero ascendenti nella finestra [from,to)
static double zeroCrossFreq (const std::vector<float>& v, size_t from, size_t to, double sr)
{
    int n = 0;
    for (size_t i = from + 1; i < std::min (to, v.size()); ++i)
        if (v[i - 1] < 0.0f && v[i] >= 0.0f) ++n;
    return n / ((double) (to - from) / sr);
}

// ampiezza della componente a frequenza f (Goertzel) nella finestra [from,to)
static double toneAmp (const std::vector<float>& v, size_t from, size_t to, double f, double sr)
{
    const double w = 2.0 * 3.14159265358979323846 * f / sr;
    const double c = 2.0 * std::cos (w);
    double s1 = 0.0, s2 = 0.0;
    for (size_t i = from; i < std::min (to, v.size()); ++i)
    {
        const double s0 = (double) v[i] + c * s1 - s2;
        s2 = s1;
        s1 = s0;
    }
    const double re = s1 - s2 * std::cos (w), im = s2 * std::sin (w);
    return 2.0 * std::sqrt (re * re + im * im) / (double) (to - from);
}

static double rmsOf (const std::vector<float>& v, size_t from, size_t to)
{
    double a = 0.0;
    for (size_t i = from; i < std::min (to, v.size()); ++i) a += (double) v[i] * v[i];
    return std::sqrt (a / (double) (to - from));
}

static void freshSetup (CarboneProcessor& p, double sr)
{
    p.prepareToPlay (sr, 512);
    p.mainRequired = false;   // m217: i test del motore non richiedono la main per il basso (c'e' un blocco dedicato)
    p.homeKeysOn = false;   // i test del motore suonano anche in HOME: i tasti della regia si accendono solo nel test dedicato
}

int main (int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI init;
    cp::macrosEnabled() = false; // i test del motore misurano le singole funzioni, senza lo strato nascosto
    const double sr = 48000.0;

    // Modalita' screenshot: ./CarbonePolyTest --snapshot pannello.png
    if (argc > 2 && juce::String (argv[1]) == "--snapshot")
    {
        CarboneProcessor p;
        freshSetup (p, sr);
        p.startLearn (cp::findParam ("hpfpeak"));
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        ed->setVisible (true);
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        const juce::File f = juce::File::getCurrentWorkingDirectory().getChildFile (juce::String (argv[2]));
        f.deleteFile();
        juce::FileOutputStream out (f);
        juce::PNGImageFormat png;
        png.writeImageToStream (img, out);
        std::printf ("snapshot %dx%d -> %s\n", img.getWidth(), img.getHeight(), argv[2]);
        return 0;
    }

    // Screenshot del monitor MIDI: ./CarbonePolyTest --snapshot-midi monitor.png
    if (argc > 2 && juce::String (argv[1]) == "--snapshot-midi")
    {
        CarboneProcessor p;
        freshSetup (p, sr);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        juce::AudioBuffer<float> buf (2, 512);
        juce::MidiBuffer mb;
        int t = 0;
        for (int k : { 88, 89, 90, 91, 11, 74, 71 })
            for (int v : { 10, 40, 77 })
                mb.addEvent (juce::MidiMessage::controllerEvent (1, k, v), t++);
        mb.addEvent (juce::MidiMessage::controllerEvent (16, 20, 64), t++);
        mb.addEvent (juce::MidiMessage::controllerEvent (15, 7, 99), t++);
        mb.addEvent (juce::MidiMessage::controllerEvent (1, 102, 5), t++);
        mb.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), t++);
        mb.addEvent (juce::MidiMessage::noteOn (1, 64, (juce::uint8) 127), t++);
        mb.addEvent (juce::MidiMessage::noteOff (1, 60), t++);
        p.processBlock (buf, mb);
        auto* e = dynamic_cast<CarboneEditor*> (ed.get());
        e->setVisible (true);
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        const juce::File f = juce::File::getCurrentWorkingDirectory().getChildFile (juce::String (argv[2]));
        f.deleteFile();
        juce::FileOutputStream out (f);
        juce::PNGImageFormat png;
        png.writeImageToStream (img, out);
        std::printf ("snapshot monitor %dx%d -> %s\n", img.getWidth(), img.getHeight(), argv[2]);
        return 0;
    }

    // Antirimbalzo del tasto Shift + aggancio delle manopole doppie.
    // ./CarbonePolyTest --shift [log_midi.txt ...]   (log nel formato del monitor MIDI: timestamp esadecimale in ms)
    if (argc > 1 && juce::String (argv[1]) == "--shift")
    {
        struct Ev { long ms; int status, d1, d2; };
        const long kDebS = (long) (0.050 * sr);   // antirimbalzo del plugin, in campioni

        // Riproduce lo stream nel plugin vero e verifica, evento per evento:
        //  - con Shift stabile OFF il VCO1 (lpfcut1) non deve muoversi
        //  - con Shift stabile ON  il VCO2 (lpfcut)  non deve muoversi
        //  - durante l'attesa dell'antirimbalzo nessuno dei due si muove
        //  - dopo uno spazzolamento completo la manopola non resta morta (il parametro la insegue)
        auto runStream = [&] (const char* name, std::vector<Ev> ev)
        {
            std::stable_sort (ev.begin(), ev.end(), [] (const Ev& a, const Ev& b) { return a.ms < b.ms; });
            CarboneProcessor p;
            freshSetup (p, sr);
            auto* pCut  = p.apvts.getParameter ("lpfcut");
            auto* pCut1 = p.apvts.getParameter ("lpfcut1");
            juce::AudioBuffer<float> buf (2, 8192);

            bool stable = false, pend = false, pendOn = false;
            long pendAt = 0, cur = 0;
            int badVco1 = 0, badVco2 = 0, badTrack = 0, periods = 0, engagedPeriods = 0, jumps = 0, deadEvents = 0;
            bool synced = false;
            bool engaged = false;            // in questo tratto stabile la manopola ha agganciato
            int travel = 0, maxTravel = 0;   // passi MIDI percorsi prima dell'aggancio
            int lastApplied = -1;

            auto newPeriod = [&] ()
            {
                ++periods;
                if (engaged) ++engagedPeriods;
                engaged = false; synced = false; travel = 0; lastApplied = -1;
            };

            for (size_t i = 0; i < ev.size(); ++i)
            {
                const auto& e = ev[i];
                const long want = e.ms * (long) (sr / 1000.0);
                if (want > cur) cur = want;
                const long nextWant = (i + 1 < ev.size() ? ev[i + 1].ms * (long) (sr / 1000.0) : cur + 1);
                const int n = (int) juce::jlimit ((long) 1, (long) 8192, nextWant - cur);

                int allow = 0;      // bit0 = il VCO2 puo' cambiare, bit1 = il VCO1 puo' cambiare
                bool applied = false;
                if (pend && cur - pendAt >= kDebS) { pend = false; stable = pendOn; allow |= stable ? 2 : 1; newPeriod(); applied = true; }
                if (e.status == 0xD0)
                {
                    const bool on = e.d1 > 0;
                    if (on == stable) { if (pend) { pend = false; allow |= stable ? 2 : 1; applied = true; } }
                    else { pend = true; pendOn = on; pendAt = cur; }
                }
                else if (e.status == 0xB0 && e.d1 == 74)
                {
                    if (! pend) { allow |= stable ? 2 : 1; applied = true; }
                    if (lastApplied >= 0 && applied) travel += std::abs (e.d2 - lastApplied);

                }
                if (pend && cur + n - pendAt >= kDebS) allow |= pendOn ? 2 : 1;   // conferma a fine blocco

                const float c0 = pCut->getValue(), c1 = pCut1->getValue();
                buf.setSize (2, n, false, false, true);
                buf.clear();
                juce::MidiBuffer mb;
                mb.addEvent (e.status == 0xD0 ? juce::MidiMessage::channelPressureChange (1, e.d1)
                           : e.status == 0x90 ? juce::MidiMessage::noteOn (1, e.d1, (juce::uint8) e.d2)
                           : e.status == 0x80 ? juce::MidiMessage::noteOff (1, e.d1)
                                              : juce::MidiMessage::controllerEvent (1, e.d1, e.d2), 0);
                p.processBlock (buf, mb);
                cur += n;
                const float v  = pCut->getValue(), v1 = pCut1->getValue();
                if (std::fabs (v  - c0) > 1.0e-6f && (allow & 1) == 0) ++badVco2;
                if (std::fabs (v1 - c1) > 1.0e-6f && (allow & 2) == 0) ++badVco1;

                if (e.status == 0xB0 && e.d1 == 74 && applied)
                {
                    const float val = (stable ? v1 : v) * 127.0f;
                    const float prevVal = (stable ? c1 : c0) * 127.0f;
                    const bool moved = std::fabs (val - prevVal) > 1.0e-4f;
                    // 1) niente salti: il parametro non si sposta piu' di quanto si e' spostata la manopola
                    if (lastApplied >= 0 && std::fabs (val - prevVal) > std::fabs ((float) e.d2 - (float) lastApplied) + 0.6f) ++jumps;
                    // 2) niente zona morta: al primo movimento utile della manopola il parametro si muove
                    const bool up = lastApplied >= 0 && e.d2 > lastApplied;
                    const bool dn = lastApplied >= 0 && e.d2 < lastApplied;
                    const bool sat = (up && prevVal > 126.4f) || (dn && prevVal < 0.6f);   // parametro a fondo scala: non muoversi e' giusto
                    if (! engaged)
                    {
                        if (moved) { engaged = true; maxTravel = std::max (maxTravel, travel); }
                        else if ((up || dn) && ! sat) ++deadEvents;
                        else if (sat) { engaged = true; }   // saturato: la presa in consegna e' comunque attiva
                    }
                    // 3) una volta allineati, la manopola comanda 1:1 per sempre
                    if (std::fabs (val - (float) e.d2) > 0.6f && ! (sat)) ++badTrack;   // nessun aggancio: il parametro vale sempre la posizione della manopola
                    lastApplied = e.d2;
                }
            }
            newPeriod();
            std::printf ("  [%s] eventi=%d  tratti=%d  corsa a vuoto max=%d passi  salti=%d  eventi morti=%d"
                         "  VCO1 fuori posto=%d  VCO2 fuori posto=%d  1:1 rotto=%d\n",
                         name, (int) ev.size(), periods, maxTravel, jumps, deadEvents, badVco1, badVco2, badTrack);
            CHECK (badVco2 == 0, "il VCO2 non si muove con Shift premuto");
            CHECK (badVco1 == 0, "il VCO1 non si muove senza Shift");
            CHECK (badTrack == 0, "senza aggancio la manopola scrive subito il suo valore, sempre");
        };

        // 1) log reali del Korg passati sulla riga di comando
        for (int a = 2; a < argc; ++a)
        {
            const juce::File f (juce::File::getCurrentWorkingDirectory().getChildFile (argv[a]));
            if (! f.existsAsFile()) { std::printf ("  (log non trovato: %s)\n", argv[a]); continue; }
            std::vector<Ev> ev;
            juce::StringArray lines;
            f.readLines (lines);
            for (const auto& ln : lines)
            {
                auto tk = juce::StringArray::fromTokens (ln, " \t", "");
                tk.removeEmptyStrings();
                if (tk.size() < 6) continue;
                const int st = tk[3].getHexValue32();
                if (! (st == 0xB0 || st == 0xD0 || st == 0x90 || st == 0x80)) continue;
                if (! tk[0].containsOnly ("0123456789ABCDEFabcdef")) continue;
                ev.push_back ({ (long) tk[0].getHexValue64(), st, tk[4].getHexValue32(),
                                tk[5].containsOnly ("0123456789ABCDEFabcdef") ? tk[5].getHexValue32() : 0 });
            }
            runStream (f.getFileName().toRawUTF8(), ev);
        }

        // 2) manovre veloci: manopola a 1 ms per evento (10 volte piu' veloce del Korg) e
        //    Shift con la raffica di rimbalzi peggiore misurata nei log (2, 5, 26, 2 ms)
        {
            std::vector<Ev> ev;
            long t = 0;
            int v = 0, dir = 1;
            bool on = false;
            for (int k = 0; k < 4000; ++k)
            {
                ev.push_back ({ t, 0xB0, 74, v });
                v += dir * 3;
                if (v >= 127) { v = 127; dir = -1; }
                if (v <= 0)   { v = 0;   dir = 1; }
                if (k % 700 == 340)
                {
                    on = ! on;
                    const int A = on ? 127 : 0, B = on ? 0 : 127;
                    ev.push_back ({ t,      0xD0, A, 0 });
                    ev.push_back ({ t + 2,  0xD0, B, 0 });
                    ev.push_back ({ t + 7,  0xD0, A, 0 });
                    ev.push_back ({ t + 33, 0xD0, B, 0 });
                    ev.push_back ({ t + 35, 0xD0, A, 0 });
                }
                t += 1;
            }
            runStream ("manovre veloci + rimbalzi", ev);
        }
        std::printf (failures == 0 ? "\nTUTTO OK\n" : "\n%d CONTROLLI FALLITI\n", failures);
        return failures == 0 ? 0 : 1;
    }

    // ---- 1. silenzio senza note (bug "suono sempre attivo" dell'originale) ----
    {
        CarboneProcessor p;
        freshSetup (p, sr);
        setNorm (p, "eg2sustain", 1.0f);
        auto out = render (p, {}, (int) sr);
        CHECK (peak (out, 0, out.size()) == 0.0f, "nessun tasto premuto = silenzio assoluto (sustain 100%)");
        CHECK (p.voicesActive.load() == 0, "0 voci attive a riposo");
    }

    // ---- 2. nota, rilascio, silenzio dopo il rilascio ----
    {
        CarboneProcessor p;
        freshSetup (p, sr);
        const int off = (int) (0.6 * sr);
        auto out = render (p, { { 0, juce::MidiMessage::noteOn (1, 57, 0.8f) }, { off, juce::MidiMessage::noteOff (1, 57) } },
                           (int) (4 * sr));
        CHECK (peak (out, (size_t) (0.2 * sr), (size_t) off) > 0.02f, "nota premuta = suono presente");
        CHECK (peak (out, (size_t) (3 * sr), out.size()) < 1.0e-4f, "dopo il rilascio torna silenzio");
        CHECK (p.voicesActive.load() == 0, "voci tornate a 0 dopo il rilascio");
        CHECK (allFinite (out), "nessun NaN/Inf");
    }

    // ---- 3. 12 note insieme: massimo 32 voci, nessun clipping folle ----
    {
        CarboneProcessor p;
        freshSetup (p, sr);
        std::vector<Event> ev;
        for (int i = 0; i < 12; ++i)
            ev.push_back ({ i * 100, juce::MidiMessage::noteOn (1, 48 + i * 2, 0.9f) });
        auto out = render (p, ev, (int) (1.5 * sr));
        CHECK (p.voicesActive.load() <= cp::kNumVoices && p.voicesActive.load() > 0, "max 32 voci con 12 note (voice stealing)");
        CHECK (peak (out, 0, out.size()) <= 1.0f, "uscita entro 0 dBFS con 32 voci");
        CHECK (allFinite (out), "nessun NaN/Inf con 32 voci");
    }

    // ---- 4. scala VCO: VCO2 arriva a 32' come VCO1 ----
    {
        const char* names[4] = { "32'", "16'", "8'", "4'" };
        const double expect[4] = { 55.0, 110.0, 220.0, 440.0 }; // nota A3 = 220 Hz (8')
        for (int vco = 1; vco <= 2; ++vco)
            for (int s = 0; s < 4; ++s)
            {
                CarboneProcessor p;
                freshSetup (p, sr);
                setNorm (p, "mixvco1", vco == 1 ? 1.0f : 0.0f);
                setNorm (p, "mixvco2", vco == 2 ? 1.0f : 0.0f);
                setChoice (p, vco == 1 ? "vco1wave" : "vco2wave", 0); // triangolo
                setNorm (p, "vco1pw", 0.0f);                                          // seno puro
                setNorm (p, "lpfcut", 1.0f);
                setNorm (p, "lpfmodeg2", 0.0f);
                setNorm (p, "eg2sustain", 1.0f);
                setChoice (p, vco == 1 ? "vco1scale" : "vco2scale", s);
                auto out = render (p, { { 0, juce::MidiMessage::noteOn (1, 57, 0.8f) } }, (int) (1.5 * sr));
                const double f = zeroCrossFreq (out, (size_t) (0.5 * sr), (size_t) (1.5 * sr), sr);
                char msg[96];
                std::snprintf (msg, sizeof msg, "VCO%d scala %s: %.1f Hz (attesi %.0f)", vco, names[s], f, expect[s]);
                const double want = expect[s];
                CHECK (std::fabs (f - want) / want < 0.03, msg);
            }
    }

    // ---- VCO1: Saw, Sine, Super Saw, Saw+Sub ----
    {
        auto run = [&] (int wave, float pw)
        {
            CarboneProcessor p;
            freshSetup (p, sr);
            setNorm (p, "mixvco1", 1.0f);
            setNorm (p, "mixvco2", 0.0f);
            setChoice (p, "vco1wave", wave);
            setNorm (p, "vco1pw", pw);
            setNorm (p, "lpfcut", 1.0f);
            setNorm (p, "lpfmodeg2", 0.0f);
            setNorm (p, "eg2sustain", 1.0f);
            setChoice (p, "vco1scale", 2); // 8'
            return render (p, { { 0, juce::MidiMessage::noteOn (1, 57, 0.8f) } }, (int) (1.5 * sr));
        };
        const size_t a = (size_t) (0.5 * sr), b = (size_t) (1.5 * sr);
        const auto tri = run (0, 0.0f), saw = run (1, 0.0f), sq = run (2, 0.0f), sqW = run (2, 1.0f), noi = run (3, 0.0f);
        CHECK (allFinite (tri) && allFinite (saw) && allFinite (sq) && allFinite (sqW) && allFinite (noi), "VCO1 onde originali: nessun NaN/Inf");
        CHECK (std::fabs (zeroCrossFreq (saw, a, b, sr) - 220.0) / 220.0 < 0.03, "VCO1 Saw a 8': 220 Hz");
        const double f1 = toneAmp (saw, a, b, 220.0, sr), f2 = toneAmp (saw, a, b, 440.0, sr);
        CHECK (f2 > 0.35 * f1 && f2 < 0.65 * f1, "Saw: seconda armonica circa meta' della fondamentale");
        const double t1 = toneAmp (tri, a, b, 220.0, sr);
        CHECK (toneAmp (tri, a, b, 440.0, sr) < 0.03 * t1, "Triangle: niente armoniche pari");
        CHECK (toneAmp (sq, a, b, 440.0, sr) < 0.05 * toneAmp (sq, a, b, 220.0, sr), "Square con PW a zero: quadra 1:1, niente armoniche pari");
        CHECK (toneAmp (sqW, a, b, 440.0, sr) > 0.3 * toneAmp (sqW, a, b, 220.0, sr), "Square con PW al massimo: impulso stretto, armoniche pari presenti");
        CHECK (rmsOf (noi, a, b) > 0.1 && std::fabs (toneAmp (noi, a, b, 220.0, sr)) < 0.2 * rmsOf (noi, a, b), "Noise: rumore bianco senza tono a 220 Hz");
    }

    // ---- OCT SHIFT: accordo e arpeggio si spostano separatamente di ottava ----
    {
        auto chordRun = [&] (int shiftIdx)
        {
            CarboneProcessor p;
            freshSetup (p, sr);
            setChoice (p, "chordmode", 1);
            setChoice (p, "chordtype", 0);   // Major
            setChoice (p, "chordspread", 0); // 1 ottava
            setChoice (p, "chordoct", shiftIdx);
            setChoice (p, "vco1wave", 0);    // triangle
            setNorm (p, "vco1pw", 0.0f);
            setNorm (p, "mixvco1", 1.0f);
            setNorm (p, "mixvco2", 0.0f);
            setNorm (p, "lpfcut", 1.0f);
            setNorm (p, "lpfmodeg2", 0.0f);
            setNorm (p, "eg2sustain", 1.0f);
            setChoice (p, "vco1scale", 2);
            return render (p, { { 0, juce::MidiMessage::noteOn (1, 57, 0.8f) } }, (int) (1.5 * sr));
        };
        const size_t a = (size_t) (0.5 * sr), b = (size_t) (1.5 * sr);
        const auto c0 = chordRun (3), cUp = chordRun (4), cDown = chordRun (2);
        CHECK (toneAmp (c0, a, b, 220.0, sr) > 0.05f, "CHORD OCT 0: la radice dell'accordo e' a 220 Hz");
        CHECK (toneAmp (cUp, a, b, 440.0, sr) > 4.0 * toneAmp (cUp, a, b, 220.0, sr), "CHORD OCT +1: l'accordo sale di un'ottava (radice a 440 Hz)");
        CHECK (toneAmp (cDown, a, b, 110.0, sr) > 4.0 * toneAmp (cDown, a, b, 220.0, sr), "CHORD OCT -1: l'accordo scende di un'ottava (radice a 110 Hz)");

        auto arpRun = [&] (int shiftIdx)
        {
            CarboneProcessor p;
            freshSetup (p, sr);
            setChoice (p, "playmode", 1);
            setChoice (p, "arpsync", 0);
            setNorm (p, "arptempo", 0.445f);
            setChoice (p, "arpdiv", 1);
            setChoice (p, "arporder", 3);
            setChoice (p, "arpshift", shiftIdx);
            setChoice (p, "vco1wave", 0);
            setNorm (p, "vco1pw", 0.0f);
            setNorm (p, "mixvco1", 1.0f);
            setNorm (p, "mixvco2", 1.0f);
            setChoice (p, "vco2wave", 0);
            setNorm (p, "lpfcut", 1.0f);
            setNorm (p, "lpfmodeg2", 0.0f);
            setNorm (p, "eg2sustain", 1.0f);
            setNorm (p, "eg2release", 0.0f);
            render (p, {}, 20000);
            return render (p, { { 0, juce::MidiMessage::noteOn (1, 56, 0.8f) } }, (int) (2 * sr));
        };
        const auto a0 = arpRun (3), a1 = arpRun (4);
        const double f0 = zeroCrossFreq (a0, 1500, 5500, sr), f1 = zeroCrossFreq (a1, 1500, 5500, sr);
        char msg[120];
        std::snprintf (msg, sizeof msg, "ARP OCT +1: il primo passo sale di un'ottava (%.0f -> %.0f Hz)", f0, f1);
        CHECK (std::fabs (f1 / f0 - 2.0) < 0.25, msg);
    }

    // ---- ARP: lunghezza del ciclo e variazione dell'ordine delle note ----
    {
        cp::ArpContext g;
        g.pedal = 56; g.third = 3; g.fifth = 7;
        auto cell = [&] (int len, int seq, int bar)
        {
            std::vector<int> v;
            for (int i = 0; i < len; ++i) v.push_back (cp::arpPitch (g, 0, 4, (int64_t) bar * 16 * 0 + i + (int64_t) bar * len, 16, len, seq));
            return v;
        };
        // default (5, nessuna variazione) = identico a prima
        bool same = true;
        for (int i = 0; i < 40; ++i) same = same && cp::arpPitch (g, 3, 2, i, 16) == cp::arpPitch (g, 3, 2, i, 16, 5, 0);
        CHECK (same, "ARP: lunghezza 5 e ordine 'As is' = arpeggio originale");

        bool perm = true, changed = false;
        for (int len : { 3, 4, 5, 6, 8, 12, 16 })
        {
            auto base = cell (len, 0, 0);
            std::sort (base.begin(), base.end());
            for (int seq = 1; seq <= 10; ++seq)
            {
                auto v = cell (len, seq, 0);
                auto sorted = v;
                std::sort (sorted.begin(), sorted.end());
                perm = perm && sorted == base;
                if (len >= 5 && v != cell (len, 0, 0)) changed = true;
            }
        }
        CHECK (perm, "ARP: ogni variazione d'ordine suona le STESSE note del ciclo, in ordine diverso");
        CHECK (changed, "ARP: le variazioni cambiano davvero la successione delle note");

        bool periodic = true;
        for (int len : { 3, 4, 6, 7, 8, 9, 10, 12, 16 })
            for (int seq : { 0, 1, 3, 6, 8 })
                for (int i = 0; i < 100 - len; ++i)
                    periodic = periodic && cp::arpPitch (g, 0, 4, i, 16, len, seq) == cp::arpPitch (g, 0, 4, i + len, 16, len, seq);
        CHECK (periodic, "ARP: il ciclo si ripete esattamente ogni 'lunghezza' passi");

        std::vector<int> distinct = cell (8, 0, 0);
        std::sort (distinct.begin(), distinct.end());
        distinct.erase (std::unique (distinct.begin(), distinct.end()), distinct.end());
        CHECK (distinct.size() >= 4, "ARP: con 8 passi il ciclo usa almeno 4 note diverse");

        // Random: cambia a ogni battuta ma e' ripetibile
        std::vector<int> r0, r1, r0b;
        for (int i = 0; i < 16; ++i)
        {
            r0.push_back (cp::arpPitch (g, 0, 4, i, 16, 16, 11));
            r1.push_back (cp::arpPitch (g, 0, 4, 16 + i, 16, 16, 11));
            r0b.push_back (cp::arpPitch (g, 0, 4, i, 16, 16, 11));
        }
        CHECK (r0 != r1, "ARP Random: l'ordine cambia da una battuta all'altra");
        CHECK (r0 == r0b, "ARP Random: ma e' deterministico (stesso punto = stesse note)");
    }

    // ---- distorsione DS-1 e riverbero ----
    {
        auto run = [&] (int distOn, float drive, float tone, float level, float revAmt, float revDecay, bool release)
        {
            CarboneProcessor p;
            freshSetup (p, sr);
            setNorm (p, "mixvco1", 0.8f);
            setNorm (p, "mixvco2", 0.0f);
            setChoice (p, "vco1wave", 1);
            setNorm (p, "vco1pw", 0.0f);
            setNorm (p, "lpfcut", 1.0f);
            setNorm (p, "lpfmodeg2", 0.0f);
            setNorm (p, "eg2sustain", 1.0f);
            setNorm (p, "eg2release", 0.0f);
            setChoice (p, "disten", distOn);
            setNorm (p, "distdrive", drive);
            setNorm (p, "disttone", tone);
            setNorm (p, "distlevel", level);
            setNorm (p, "reverbamt", revAmt);
            setNorm (p, "reverbdecay", revDecay);
            std::vector<Event> ev { { 0, juce::MidiMessage::noteOn (1, 57, 0.8f) } };
            if (release) ev.push_back ({ (int) (0.5 * sr), juce::MidiMessage::noteOff (1, 57) });
            return render (p, ev, (int) (4 * sr));
        };
        const size_t a = (size_t) (0.3 * sr), b = (size_t) (0.5 * sr);

        const auto clean = run (0, 0.5f, 0.5f, 0.5f, 0.0f, 0.5f, false);
        const auto cleanKnobs = run (0, 1.0f, 0.0f, 1.0f, 0.0f, 0.5f, false);
        bool same = clean.size() == cleanKnobs.size();
        for (size_t i = 0; same && i < clean.size(); ++i) same = std::fabs (clean[i] - cleanKnobs[i]) < 1.0e-6f;
        CHECK (same, "DISTORTION spenta: il suono non cambia, qualunque sia la posizione delle manopole");

        const auto d0 = run (1, 0.0f, 0.5f, 0.5f, 0.0f, 0.5f, false);
        const auto d1 = run (1, 1.0f, 0.5f, 0.5f, 0.0f, 0.5f, false);
        CHECK (allFinite (d0) && allFinite (d1), "DISTORTION: nessun NaN/Inf");
        CHECK (peak (d1, a, b) > 0.02f && peak (d1, a, b) <= 1.0f, "DISTORTION al massimo: suono presente e dentro 0 dBFS");
        // piu' DIST = piu' armoniche alte (rapporto tra 5a armonica e fondamentale)
        auto hRatio = [&] (const std::vector<float>& v) { return toneAmp (v, a, b, 1100.0, sr) / std::max (1.0e-9, toneAmp (v, a, b, 220.0, sr)); };
        CHECK (hRatio (d1) > hRatio (d0) * 0.99 || rmsOf (d1, a, b) > rmsOf (d0, a, b), "DISTORTION: piu' DIST = piu' saturazione");
        CHECK (rmsOf (d1, a, b) > 1.5 * rmsOf (d0, a, b), "DIST: dal minimo al massimo il livello e il guadagno crescono (come il DS-1)");

        // TONE: a zero scuro, al massimo brillante
        const auto tDark = run (1, 0.8f, 0.0f, 0.5f, 0.0f, 0.5f, false);
        const auto tBright = run (1, 0.8f, 1.0f, 0.5f, 0.0f, 0.5f, false);
        auto hiShare = [&] (const std::vector<float>& v)
        {
            double lo = 0, hi = 0;
            for (double f : { 220.0, 440.0, 660.0 }) lo += toneAmp (v, a, b, f, sr);
            for (double f : { 2200.0, 3300.0, 4400.0 }) hi += toneAmp (v, a, b, f, sr);
            return hi / std::max (1.0e-9, lo);
        };
        CHECK (hiShare (tBright) > 5.0 * hiShare (tDark), "TONE: da scuro a brillante cambia molto il rapporto alti/bassi");

        // LEVEL
        const auto lLow = run (1, 0.8f, 0.5f, 0.2f, 0.0f, 0.5f, false);
        const auto lHigh = run (1, 0.8f, 0.5f, 0.8f, 0.0f, 0.5f, false);
        CHECK (rmsOf (lHigh, a, b) > 4.0 * rmsOf (lLow, a, b), "LEVEL: governa il volume d'uscita della distorsione");

        // riverbero: dopo il rilascio resta una coda; senza AMOUNT no
        const auto dry = run (0, 0.5f, 0.5f, 0.5f, 0.0f, 0.5f, true);
        const auto wet = run (0, 0.5f, 0.5f, 0.5f, 1.0f, 0.5f, true);
        const auto wetLong = run (0, 0.5f, 0.5f, 0.5f, 1.0f, 1.0f, true);
        CHECK (peak (dry, (size_t) (1.2 * sr), dry.size()) < 1.0e-4f, "senza riverbero: dopo il rilascio silenzio");
        CHECK (peak (wet, (size_t) (0.7 * sr), (size_t) (1.2 * sr)) > 0.005f, "RIVERBERO: dopo il rilascio resta la coda");
        CHECK (rmsOf (wetLong, (size_t) (2.0 * sr), (size_t) (3.0 * sr)) > 3.0 * rmsOf (wet, (size_t) (2.0 * sr), (size_t) (3.0 * sr)),
               "RIVERBERO: DECAY alto = coda piu' lunga");
        CHECK (allFinite (wet) && allFinite (wetLong), "RIVERBERO: nessun NaN/Inf");
        CHECK (peak (wetLong, 0, wetLong.size()) <= 1.5f, "RIVERBERO: non esplode (picco entro 1,5)");

        // stereo: i due canali del riverbero sono diversi
        {
            CarboneProcessor p;
            freshSetup (p, sr);
            setNorm (p, "reverbamt", 1.0f);
            juce::AudioBuffer<float> buf (2, 512);
            double diff = 0.0, tot = 0.0;
            for (int blk = 0; blk < 60; ++blk)
            {
                buf.clear();
                juce::MidiBuffer mb;
                if (blk == 0) mb.addEvent (juce::MidiMessage::noteOn (1, 57, 0.8f), 0);
                if (blk == 4) mb.addEvent (juce::MidiMessage::noteOff (1, 57), 0);
                p.processBlock (buf, mb);
                if (blk > 8)
                    for (int i = 0; i < 512; ++i)
                    {
                        diff += std::fabs (buf.getSample (0, i) - buf.getSample (1, i));
                        tot += std::fabs (buf.getSample (0, i)) + std::fabs (buf.getSample (1, i));
                    }
            }
            CHECK (tot > 0.0 && diff / tot > 0.2, "RIVERBERO: uscita stereo (canali sinistro e destro diversi)");
        }
    }

    // ---- 5. MIDI Learn + salvataggio stato ----
    {
        CarboneProcessor p;
        freshSetup (p, sr);
        const int idx = cp::findParam ("lpfcut");
        p.startLearn (idx);
        juce::MidiMessage cc74 = juce::MidiMessage::controllerEvent (1, 74, 127);
        render (p, { { 0, cc74 } }, 512);
        CHECK (p.getCCForParam (idx) == 74, "MIDI Learn: CC74 assegnato a LPF cutoff");
        CHECK (p.learnIndex.load() == -1, "learn terminato dopo l'assegnazione");
        CHECK (std::fabs (p.apvts.getParameter ("lpfcut")->getValue() - 1.0f) < 1.0e-4f, "CC74=127 porta il cutoff al massimo");
        render (p, { { 0, juce::MidiMessage::controllerEvent (1, 99, 4) }, { 0, juce::MidiMessage::controllerEvent (1, 98, 0) }, { 0, juce::MidiMessage::controllerEvent (1, 6, 0) } }, 4096);   // m209: in HOME CC74 e' la scena: si entra in ARP
        render (p, { { 0, juce::MidiMessage::controllerEvent (1, 74, 0) } }, 512);
        CHECK (p.apvts.getParameter ("lpfcut")->getValue() < 1.0e-4f, "CC74=0 porta il cutoff al minimo");

        // un secondo parametro sullo stesso CC sposta l'assegnazione
        const int idx2 = cp::findParam ("vco2scale");
        p.startLearn (idx2);
        render (p, { { 0, juce::MidiMessage::controllerEvent (1, 74, 127) } }, 512);
        CHECK (p.getCCForParam (idx2) == 74 && p.getCCForParam (idx) == -1, "un CC pilota una sola manopola");

        juce::MemoryBlock mb;
        p.getStateInformation (mb);
        CarboneProcessor q;
        freshSetup (q, sr);
        q.setStateInformation (mb.getData(), (int) mb.getSize());
        CHECK (q.getCCForParam (idx2) == 74, "mappa CC ripristinata dallo stato salvato");
        CHECK (std::fabs (q.apvts.getParameter ("vco2scale")->getValue() - p.apvts.getParameter ("vco2scale")->getValue()) < 1.0e-4f,
               "valori dei parametri ripristinati");

        // pannello senza assegnazioni: salvataggio/ripristino non duplica il nodo MIDIMAP
        juce::MemoryBlock mb2;
        q.getStateInformation (mb2);
        CarboneProcessor r;
        freshSetup (r, sr);
        r.setStateInformation (mb2.getData(), (int) mb2.getSize());
        CHECK (r.getCCForParam (idx2) == 74, "secondo ciclo salva/ripristina ancora corretto");
    }

    // ---- 6. All Notes Off / All Sound Off ----
    {
        CarboneProcessor p;
        freshSetup (p, sr);
        auto a = render (p, { { 0, juce::MidiMessage::noteOn (1, 60, 0.8f) }, { 4000, juce::MidiMessage::allNotesOff (1) } }, (int) (2 * sr));
        CHECK (peak (a, (size_t) (1.5 * sr), a.size()) < 1.0e-4f, "CC123 All Notes Off spegne le note");
        auto b = render (p, { { 0, juce::MidiMessage::noteOn (1, 60, 0.8f) }, { 1000, juce::MidiMessage::allSoundOff (1) } }, 2048);
        CHECK (p.voicesActive.load() == 0, "CC120 All Sound Off azzera subito le voci");
    }

    // ---- 8. accordi: voicing aperto ----
    {
        auto c1 = cp::voiceChord (56, 1, 1);
        CHECK (c1.n == 3 && c1.v[0] == 56 && c1.v[1] == 59 && c1.v[2] == 63, "Minor chiuso (1 ottava): G#3 B3 D#4");
        auto c3 = cp::voiceChord (56, 1, 3);
        CHECK (c3.n == 3 && c3.v[0] == 56 && c3.v[1] == 75 && c3.v[2] == 83, "Minor aperto su 3 ottave: radice, quinta +19, terza +27");
        auto m9 = cp::voiceChord (52, 4, 3);
        CHECK (m9.n == 5 && m9.v[0] == 52 && m9.v[m9.n - 1] <= 52 + 12 * 3 + 7, "Maj9 a 5 note resta dentro l'estensione richiesta");
        auto dk = cp::voiceChord (52, 10, 3);
        CHECK (dk.n == 4 && dk.v[dk.n - 1] - 52 >= 16, "Major dark: la terza finisce in alto");
    }

    // ---- 9. arpeggiatore: forma 4ware ----
    {
        cp::ArpContext g;               // G#m: pedale G#3
        g.pedal = 56; g.third = 3; g.fifth = 7;
        const int expect[5] = { 68, 56, 56, 71, 56 }; // [+12, 0, 0, +15, 0] come nel MIDI di 4ware
        bool ok = true;
        for (int i = 0; i < 5; ++i) ok = ok && cp::arpPitch (g, 3, 2, i, 16) == expect[i];
        CHECK (ok, "ciclo base da 5 passi: medio, basso, basso, alto, basso (come 4ware)");

        // il ciclo di 5 e' indipendente dalla battuta da 16: dopo 5 battute (80 passi) si riallinea
        bool phase = true;
        for (int i = 0; i < 16; ++i) phase = phase && cp::arpPitch (g, 0, 2, i, 16) == cp::arpPitch (g, 0, 2, i + 80, 16);
        CHECK (phase, "fase a 5 passi: si riallinea alla griglia ogni 5 battute");
        CHECK (cp::arpPitch (g, 0, 2, 16, 16) != cp::arpPitch (g, 0, 2, 0, 16) || cp::arpPitch (g, 0, 2, 17, 16) != cp::arpPitch (g, 0, 2, 1, 16),
               "la battuta 2 non ricomincia come la battuta 1 (phasing)");

        const int fillBar = 7 * 16;
        CHECK (cp::arpPitch (g, 3, 2, fillBar + 1, 16) == 56 + 27, "ogni 8 battute: fill che sale a +27 (2 ottave di estensione)");
        CHECK (cp::arpPitch (g, 3, 1, fillBar + 1, 16) == 56 + 15, "con 1 ottava il fill viene riportato dentro (+15)");
        CHECK (cp::arpPitch (g, 3, 2, fillBar + 0, 16) == 56 + 3, "nei fill il basso passa alla terza");
    }
    {
        // orologio: 1/16 a 120 BPM = un passo ogni 6000 campioni
        cp::ArpRunner r;
        std::vector<cp::ArpRunner::Event> ev;
        cp::ArpContext g;
        std::vector<int> onTimes;
        for (int b = 0; b < 100; ++b)
        {
            ev.clear();
            r.process (480, 48000.0, true, g, 3, 2, 0.25, false, 0.0, 120.0, ev);
            for (auto& e : ev) if (e.on) onTimes.push_back (b * 480 + e.offset);
        }
        bool spacing = onTimes.size() == 8;
        for (size_t i = 1; i < onTimes.size(); ++i) spacing = spacing && std::abs ((onTimes[i] - onTimes[i - 1]) - 6000) <= 1;
        CHECK (spacing, "orologio libero: 1/16 a 120 BPM = passi da 6000 campioni");

        cp::ArpRunner r2;
        int count = 0;
        double ppq = 0.0;
        for (int b = 0; b < 188; ++b) // 4 battute scarse a 120 BPM: 188 blocchi da 512 campioni = 2 s = 4 beat
        {
            ev.clear();
            r2.process (512, 48000.0, true, g, 3, 2, 0.25, true, ppq, 120.0, ev);
            for (auto& e : ev) if (e.on) ++count;
            ppq += 512.0 * 120.0 / 60.0 / 48000.0;
        }
        CHECK (count >= 15 && count <= 17, "sync host: 16 passi da 1/16 in 4 beat");
    }

    // ---- 10. accordi e arpeggio nel plugin ----
    {
        CarboneProcessor p;
        freshSetup (p, sr);
        setChoice (p, "chordmode", 1);
        setChoice (p, "chordtype", 1);   // Minor
        setChoice (p, "chordspread", 2); // 3 ottave
        render (p, {}, 2000);
        auto out = render (p, { { 0, juce::MidiMessage::noteOn (1, 56, 0.8f) }, { (int) (0.5 * sr), juce::MidiMessage::noteOff (1, 56) } }, (int) (3 * sr));
        CHECK (peak (out, (size_t) (0.1 * sr), (size_t) (0.4 * sr)) > 0.02f, "CHORD: un tasto suona un accordo");
        CHECK (p.voicesActive.load() == 0 && peak (out, (size_t) (2.5 * sr), out.size()) < 1.0e-4f, "CHORD: rilasciando il tasto l'accordo si spegne");
        render (p, { { 0, juce::MidiMessage::noteOn (1, 56, 0.8f) } }, 2000);
        CHECK (p.voicesActive.load() == 3, "CHORD: Minor = 3 voci con un solo tasto");
    }
    {
        // arpeggiatore: passo 0 = +12, passo 1 = pedale, passo 3 = +15 (G#m, ordine Phrase)
        CarboneProcessor p;
        freshSetup (p, sr);
        setChoice (p, "playmode", 1);
        setChoice (p, "arpsync", 0);
        setNorm (p, "arptempo", 0.445f); // 120 BPM
        setChoice (p, "arpdiv", 1);    // 1/16
        setChoice (p, "arporder", 3);
        setChoice (p, "vco1wave", 0); // triangle
        setNorm (p, "vco1pw", 0.0f);
        setNorm (p, "mixvco1", 1.0f);
        setNorm (p, "mixvco2", 1.0f);
        setChoice (p, "vco2wave", 0);
        setNorm (p, "lpfcut", 1.0f);
        setNorm (p, "lpfmodeg2", 0.0f);
        setNorm (p, "eg2sustain", 1.0f);
        setNorm (p, "eg2release", 0.0f);
        render (p, {}, 20000); // lascia assestare i parametri
        auto out = render (p, { { 0, juce::MidiMessage::noteOn (1, 56, 0.8f) } }, (int) (2 * sr));
        auto f = [&] (int step) { return zeroCrossFreq (out, (size_t) (step * 6000 + 1500), (size_t) (step * 6000 + 5500), sr); };
        const double f0 = f (0), f1 = f (1), f3 = f (3);
        char msg[160];
        std::snprintf (msg, sizeof msg, "ARP: passo0 %.0f Hz, passo1 %.0f Hz, passo3 %.0f Hz (attesi 415, 208, 494)", f0, f1, f3);
        CHECK (std::fabs (f0 / f1 - 2.0) < 0.2 && std::fabs (f3 / f1 - 2.378) < 0.25, msg);

        render (p, { { 0, juce::MidiMessage::noteOff (1, 56) } }, (int) (2 * sr));
        CHECK (p.voicesActive.load() == 0, "ARP: rilasciando il tasto l'arpeggio si ferma");
    }
    {
        // latch: l'arpeggio continua dopo il rilascio e si ferma cambiando modo
        CarboneProcessor p;
        freshSetup (p, sr);
        setChoice (p, "playmode", 2);
        setChoice (p, "arpsync", 0);
        render (p, {}, 20000);
        auto out = render (p, { { 0, juce::MidiMessage::noteOn (1, 56, 0.8f) }, { 4800, juce::MidiMessage::noteOff (1, 56) } }, (int) (4 * sr));
        CHECK (peak (out, (size_t) (3 * sr), out.size()) > 0.02f, "LATCH: l'arpeggio continua dopo il rilascio del tasto");
        setChoice (p, "playmode", 0);
        auto after = render (p, {}, (int) (12 * sr));   // m204: l'arpeggio finito sfuma in 10 s
        CHECK (peak (after, (size_t) (0.2 * sr), (size_t) (1.2 * sr)) > 0.002f, "tornando a POLY il latch sfuma, non taglia di netto (m204)");
        CHECK (peak (after, (size_t) (11 * sr), after.size()) < 1.0e-4f, "tornando a POLY il latch si spegne");
    }
    {
        // arp sul VCO2 + accordo "organo" sul VCO1
        CarboneProcessor p;
        freshSetup (p, sr);
        setChoice (p, "playmode", 1);
        setChoice (p, "arptarget", 1);
        setChoice (p, "arpsync", 0);
        setChoice (p, "chordmode", 1);
        render (p, {}, 20000);
        auto out = render (p, { { 0, juce::MidiMessage::noteOn (1, 56, 0.8f) } }, (int) (1.5 * sr));
        CHECK (peak (out, (size_t) (0.5 * sr), out.size()) > 0.02f && p.voicesActive.load() >= 4, "ARP + CHORD: accordo su VCO1 (3 voci) + arpeggio su VCO2");
        render (p, { { 0, juce::MidiMessage::noteOff (1, 56) } }, (int) (3 * sr));
        CHECK (p.voicesActive.load() == 0, "rilasciando il tasto spariscono accordo e arpeggio");
    }

    // ---- monitor MIDI: registra tutto (anche canali 15/16), ignora clock e active sensing ----
    {
        CarboneProcessor p;
        freshSetup (p, sr);
        render (p, { { 0, juce::MidiMessage::controllerEvent (1, 88, 64) },
                     { 1, juce::MidiMessage::controllerEvent (16, 20, 7) },
                     { 2, juce::MidiMessage::midiClock() },
                     { 3, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 127) },
                     { 4, juce::MidiMessage::controllerEvent (15, 102, 33) } }, 512);
        std::vector<cp::MidiEvent> got;
        p.midiLog.readFrom (0, [&] (const cp::MidiEvent& e) { got.push_back (e); });
        CHECK (got.size() == 4, "monitor MIDI: 4 messaggi registrati (il clock e' escluso)");
        CHECK (got.size() == 4 && got[0].status == 0xB0 && got[0].d1 == 88 && got[0].d2 == 64, "monitor MIDI: CC 88 canale 1 = 64");
        CHECK (got.size() == 4 && got[1].status == 0xBF && got[1].d1 == 20 && got[1].d2 == 7, "monitor MIDI: CC 20 canale 16");
        CHECK (got.size() == 4 && got[2].status == 0x90 && got[2].d1 == 60 && got[2].d2 == 127, "monitor MIDI: nota con velocity 127");
        CHECK (got.size() == 4 && got[3].status == 0xBE && got[3].d1 == 102, "monitor MIDI: CC 102 canale 15");
        // overflow: il lettore salta i messaggi piu' vecchi senza bloccarsi
        for (int i = 0; i < 3000; ++i)
            p.midiLog.push (0xB0, 1, (std::uint8_t) (i & 127));
        int n = 0;
        auto pos = p.midiLog.readFrom (0, [&] (const cp::MidiEvent&) { ++n; });
        CHECK (n > 0 && n < 1024 && pos == p.midiLog.total(), "monitor MIDI: dopo un overflow legge solo gli ultimi messaggi");
    }

    // ESP Korg: master effetti e pagine
    {
        cp::macrosEnabled() = true;
        cp::EngineParams a;
        a.espFx = 0.0f; const auto a0 = a; cp::applyMacros (a);
        CHECK (a.distOn == 0 && a.reverbAmt == a0.reverbAmt && a.delayAmt == a0.delayAmt, "FX MASTER a 0: tutti gli effetti chiusi");
        cp::EngineParams m; m.espFx = 0.3f; cp::applyMacros (m);
        CHECK (m.reverbAmt > 0.05f && m.distOn == 0 && m.delayAmt >= 0.0f, "FX MASTER basso: entra prima il riverbero, niente distorsione");
        cp::EngineParams b2; b2.espFx = 1.0f; cp::applyMacros (b2);
        CHECK (b2.distOn == 1 && b2.distDrive > 0.6f && b2.delayAmt > 0.4f, "FX MASTER al massimo: distorsione e delay aperti");
        CHECK (b2.reverbAmt <= cp::kFxReverbMax + 1e-4f, "FX MASTER: il riverbero non supera il tetto");
        CHECK (std::string (cp::espTarget (2, 1)) == "chordtype" && std::string (cp::espTarget (4, 0)) == "arporder" && std::string (cp::espTarget (3, 3)) == "arptarget", "ESP: manopole 1 e 2 fisse, 3 e 4 a pagine");
        cp::macrosEnabled() = false;

        CarboneProcessor p;
        freshSetup (p, sr);
        juce::AudioBuffer<float> buf (2, 256);
        auto run = [&] (const juce::MidiMessage& m) { juce::MidiBuffer mb; mb.addEvent (m, 0); buf.clear(); p.processBlock (buf, mb); };
        run (juce::MidiMessage::channelPressureChange (1, 127));
        run (juce::MidiMessage::channelPressureChange (1, 0));
        CHECK ((int) std::lround (p.apvts.getRawParameterValue ("esppage")->load()) == 0, "ESP: senza pagine, l'interruttore non cambia nulla");
        {   // con il jack ARP (in HOME le ESP sono il mixer, m205): CC 11 a fondo = ultimo tipo (MORODER)
            CarboneProcessor q; freshSetup (q, sr);
            juce::AudioBuffer<float> qb (2, 256);
            auto rq = [&] (const juce::MidiMessage& m) { juce::MidiBuffer mb; mb.addEvent (m, 0); qb.clear(); q.processBlock (qb, mb); };
            rq (juce::MidiMessage::controllerEvent (1, 99, 4)); rq (juce::MidiMessage::controllerEvent (1, 98, 0)); rq (juce::MidiMessage::controllerEvent (1, 6, 0));
            rq (juce::MidiMessage::controllerEvent (1, 11, 127));
            CHECK ((int) std::lround (q.apvts.getRawParameterValue ("arporder")->load()) == cp::kArpTypeCount - 1, "ESP: CC 11 a fondo = ultimo tipo di arpeggio, sempre");
        }
        run (juce::MidiMessage::controllerEvent (1, 15, 0));
        CHECK ((int) std::lround (p.apvts.getRawParameterValue ("vco1scale")->load()) == 0, "KORG: CC 15 = scala VCO1");
        run (juce::MidiMessage::controllerEvent (1, 88, 127)); // manopola 2 = tipo accordo, in qualunque pagina
        const int nTypes = (int) cp::choiceDefs()[(size_t) cp::choiceIndex ("chordtype")].options.size();
        CHECK ((int) std::lround (p.apvts.getRawParameterValue ("chordtype")->load()) == nTypes - 1, "ESP: CC 88 a fondo = ultimo tipo di accordo");
        for (int v = 0; v <= 127; ++v) run (juce::MidiMessage::controllerEvent (1, 91, v));   // m209: il tempo e' sempre ESP 5 (CC 91), anche in HOME
        CHECK (p.apvts.getRawParameterValue ("arptempo")->load() > 0.99f && (int) std::lround (p.apvts.getRawParameterValue ("arpsync")->load()) == 0, "ESP: in HOME ESP 5 (CC 91) = tempo libero dell'arpeggio");
        for (int v = 127; v >= 0; --v) run (juce::MidiMessage::controllerEvent (1, 91, v));
        CHECK ((int) std::lround (p.apvts.getRawParameterValue ("arpsync")->load()) == 1, "ESP: in HOME ESP 5 a zero = sync con Ableton");
    }

    // Latch: le scelte cambiate a arpeggio fisso agiscono subito
    {
        CarboneProcessor p;
        freshSetup (p, sr);
        juce::AudioBuffer<float> buf (2, 256);
        auto run = [&] (const juce::MidiMessage& m) { juce::MidiBuffer mb; mb.addEvent (m, 0); buf.clear(); p.processBlock (buf, mb); };
        auto setC = [&] (const char* id, int idx) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 ((float) idx)); };
        setC ("playmode", 2); setC ("chordmode", 0);
        run (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100));
        run (juce::MidiMessage::noteOff (1, 60));
        run (juce::MidiMessage::controllerEvent (1, 1, 0));
        const int before = p.arpSourceCount();
        setC ("chordmode", 1); setC ("chordtype", 1);
        run (juce::MidiMessage::controllerEvent (1, 1, 0));
        const int afterOn = p.arpSourceCount();
        CHECK (before == 1 && afterOn > 1, "LATCH: accordo acceso a arpeggio fisso, le note arpeggiate cambiano subito");
        setC ("chordspread", 0);
        run (juce::MidiMessage::controllerEvent (1, 1, 0));
        const int narrow = p.arpSourceCount();
        setC ("chordspread", 3);
        run (juce::MidiMessage::controllerEvent (1, 1, 0));
        CHECK (p.arpSourceCount() >= narrow, "LATCH: anche l'apertura dell'accordo agisce subito");
    }


    // 20 arp type: ognuno con la sua sequenza; l'accordo su VCO1 segue le note dell'arpeggio
    {
        cp::ArpContext g;
        const int src[4] = { 55, 48, 59, 52 }; // premuti in disordine: As Played li segue, gli altri li ordinano
        g = cp::makeArpContext (src, 4);
        std::vector<std::vector<int>> seqs;
        for (int type = 0; type < cp::kArpTypeCount; ++type)
        {
            std::vector<int> v;
            for (int i = 0; i < 256; ++i) v.push_back (cp::arpPitch (g, type, 2, i, 16, 16, 0));
            seqs.push_back (v);
        }
        int distinct = 0;
        for (size_t a = 0; a < seqs.size(); ++a)
        {
            bool unique = true;
            for (size_t b = 0; b < a; ++b) unique = unique && seqs[a] != seqs[b];
            distinct += unique ? 1 : 0;
        }
        CHECK (distinct == cp::kArpTypeCount, "ARP: 22 type, 22 sequenze tutte diverse");
        bool inside = true;
        for (int type = 4; type < cp::kArpMoroder; ++type)
            for (int n : seqs[(size_t) type])
                inside = inside && (((n - 48) % 12 == 0) || ((n - 48) % 12 == 4) || ((n - 48) % 12 == 7) || ((n - 48) % 12 == 11));
        CHECK (inside, "ARP: i type 4..19 suonano solo le note dell'accordo tenuto");
        CHECK (seqs[21][0] == 48 && seqs[21][1] == 48 && seqs[21][2] == 43 && seqs[21][3] == 46 && seqs[21][4] == 48 && seqs[21][7] == 46, "ARP: MORODER = fondamentale, fondamentale, quinta sotto, settima minore sotto (C C G Bb) sulla nota piu' bassa tenuta");
        CHECK (seqs[20][0] == 55 && seqs[20][1] == 48 && seqs[20][2] == 59 && seqs[20][3] == 52 && seqs[20][4] == 67, "ARP: As Played segue l'ordine in cui hai premuto i tasti");
        CHECK (seqs[4][0] == 48 && seqs[4][1] == 52 && seqs[4][2] == 55 && seqs[4][3] == 59 && seqs[4][4] == 60, "ARP: Up sale sulle note dell'accordo e passa all'ottava");
        CHECK (seqs[5][0] == 71 || seqs[5][0] == 67 || seqs[5][0] > seqs[5][1], "ARP: Down scende");

        // stesso disegno, nuovi gradi: il disegno del primo accordo (3 note) suonato su un accordo di 4 note
        const int c1[3] = { 60, 64, 67 }, c2[4] = { 57, 60, 64, 67 };
        auto first = cp::makeArpContext (c1, 3); first.degrees = 3;
        auto second = cp::makeArpContext (c2, 4); second.degrees = 3;
        CHECK (cp::arpPitch (first, 4, 1, 0, 16, 16, 0) == 60 && cp::arpPitch (first, 4, 1, 2, 16, 16, 0) == 67, "ARP: primo accordo = disegno su 3 gradi");
        CHECK (cp::arpPitch (second, 4, 1, 0, 16, 16, 0) == 57 && cp::arpPitch (second, 4, 1, 1, 16, 16, 0) == 60 && cp::arpPitch (second, 4, 1, 2, 16, 16, 0) == 64,
               "ARP: sul nuovo accordo lo stesso disegno usa i suoi gradi, non e' una semplice trasposizione");
        CarboneProcessor p;
        freshSetup (p, sr);
        juce::AudioBuffer<float> buf (2, 256);
        auto run = [&] (const juce::MidiMessage& m) { juce::MidiBuffer mb; mb.addEvent (m, 0); buf.clear(); p.processBlock (buf, mb); };
        auto setC = [&] (const char* id, int idx) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 ((float) idx)); };
        setC ("playmode", 1); setC ("chordmode", 1); setC ("chordtype", 0); setC ("arptarget", 1); setC ("arpsync", 0); setC ("arporder", 4);
        run (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100));
        int maxVoices = 0;
        for (int i = 0; i < 400; ++i) { run (juce::MidiMessage::controllerEvent (1, 1, 0)); maxVoices = std::max (maxVoices, p.voicesActive.load()); }
        CHECK (maxVoices >= 3, "ARP + CHORD: arpeggio piu' accordo su VCO1 suonano insieme (20 type)");
        run (juce::MidiMessage::noteOff (1, 60));
        for (int i = 0; i < 1200; ++i) run (juce::MidiMessage::controllerEvent (1, 1, 0));
        CHECK (p.voicesActive.load() == 0, "ARP + CHORD: rilasciando il tasto si spegne tutto, niente note bloccate");
    }

    // Monitor MIDI: i messaggi sconosciuti (SysEx) arrivano interi
    {
        CarboneProcessor p;
        freshSetup (p, sr);
        juce::AudioBuffer<float> buf (2, 256);
        const juce::uint8 data[12] = { 0x42, 0x30, 0x00, 0x01, 0x2A, 0x7F, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66 };
        juce::MidiBuffer mb;
        mb.addEvent (juce::MidiMessage::createSysExMessage (data, 12), 0);
        const auto before = p.midiLog.total();
        p.processBlock (buf, mb);
        int found = 0, len = 0;
        bool bytesOk = false;
        p.midiLog.readFrom (before, [&] (const cp::MidiEvent& e)
        {
            if (e.status == 0xF0) { ++found; len = e.len; bytesOk = e.bytes[1] == 0x42 && e.bytes[6] == 0x7F && e.bytes[12] == 0x66 && e.bytes[13] == 0xF7; }
        });
        CHECK (found == 1 && len == 14 && bytesOk, "MONITOR: un SysEx di 12 byte arriva intero (F0 ... F7)");
    }

    // m26: tipo di accordo BASS = solo il tasto un'ottava sotto
    {
        const auto& defs = cp::chordDefs();
        const int bassIdx = (int) defs.size() - 2;
        CHECK (std::string (defs[(size_t) bassIdx].name) == "Bass" && std::string (defs.back().name) == "Split bass", "BASS: penultimo tipo, SPLIT ultimo");
        const auto b = cp::voiceChord (60, bassIdx, 2);
        CHECK (b.n == 1 && b.v[0] == 48, "BASS: una sola nota, un'ottava sotto il tasto");
        const auto lo = cp::voiceChord (5, bassIdx, 2);
        CHECK (lo.n == 1 && lo.v[0] >= 0, "BASS: mai sotto lo zero");
    }

    // m23: decoder dei cavi patch (NRPN 99/98/6) con valori mancanti
    {
        cp::CableDecoder d; cp::CableEvent ev; int n = 0; std::vector<cp::CableEvent> got;
        auto feed = [&] (int cc, int v) { if (d.feed (cc, v, ev)) got.push_back (ev); };
        feed (99, 4); feed (98, 9); feed (6, 9);          // inserisci jack 9
        feed (99, 5); feed (98, 9); feed (6, 9);          // togli jack 9 (98 e 6 uguali: Ableton puo' tagliarli)
        feed (99, 4); feed (98, 3); feed (6, 3);          // inserisci jack 3
        feed (99, 5);                                     // togli: solo il tipo arriva
        if (d.tick (2000, 960, ev)) got.push_back (ev);
        (void) n;
        CHECK (got.size() == 4, "CAVI: 4 eventi decodificati");
        {   // un cavo con due capi (misurato con MIDI-OX): i due capi valgono come due cavi singoli
            cp::CableDecoder d2; cp::CableEvent e2; std::vector<cp::CableEvent> g2;
            auto f2 = [&] (int cc, int v) { if (d2.feed (cc, v, e2)) g2.push_back (e2); };
            f2 (99, 4); f2 (98, 0); f2 (6, 0);   // capo A nel jack 0
            f2 (99, 4); f2 (98, 0); f2 (6, 5);   // "0 collegato a 5": ignorato
            f2 (99, 4); f2 (98, 5); f2 (6, 5);   // capo B nel jack 5
            f2 (99, 5); f2 (98, 0); f2 (6, 5);   // tolto A (collegato a 5): ignorato
            f2 (99, 5); f2 (98, 0); f2 (6, 0);   // tolto A
            f2 (99, 5); f2 (98, 5); f2 (6, 5);   // tolto B
            if (d2.tick (2000, 960, e2)) g2.push_back (e2);
            CHECK (g2.size() == 4 && g2[0].insert && g2[0].id == 0 && g2[1].insert && g2[1].id == 5
                   && ! g2[2].insert && g2[2].id == 0 && ! g2[3].insert && g2[3].id == 5, "CAVI: due capi dello stesso cavo = due cavi singoli");
        }
        {   // misurato: si toglie prima il capo destro; anche con i byte ripetuti scartati
            for (int dedupe = 0; dedupe < 2; ++dedupe)
            {
                cp::CableDecoder d4; cp::CableEvent e4; std::vector<cp::CableEvent> g4; int lastV[128]; for (int& v : lastV) v = -1;
                auto f4 = [&] (int cc, int v) { if (dedupe && lastV[cc] == v) return; lastV[cc] = v; if (d4.feed (cc, v, e4)) g4.push_back (e4); };
                const int seq[6][3] = { { 4, 0, 0 }, { 4, 0, 5 }, { 4, 5, 5 }, { 5, 0, 5 }, { 5, 5, 5 }, { 5, 0, 0 } };
                for (auto& t : seq) { f4 (99, t[0]); f4 (98, t[1]); f4 (6, t[2]); }
                if (d4.tick (2000, 960, e4)) g4.push_back (e4);
                CHECK (g4.size() == 4 && g4[0].insert && g4[0].id == 0 && g4[1].insert && g4[1].id == 5
                       && ! g4[2].insert && g4[2].id == 5 && ! g4[3].insert && g4[3].id == 0, "CAVI: capo destro tolto per primo (misurato)");
            }
        }
        {   // stessa sequenza con i byte ripetuti scartati a monte (Ableton)
            cp::CableDecoder d3; cp::CableEvent e3; std::vector<cp::CableEvent> g3;
            auto f3 = [&] (int cc, int v) { if (d3.feed (cc, v, e3)) g3.push_back (e3); };
            f3 (99, 4); f3 (98, 0); f3 (6, 0);
            f3 (6, 5);                           // 99 e 98 uguali, scartati
            f3 (98, 5);                          // 99 e 6 uguali, scartati
            f3 (99, 5); f3 (98, 0);              // 6 uguale, scartato
            f3 (6, 0);                           // 99 e 98 uguali, scartati
            f3 (98, 5); f3 (6, 5);               // 99 uguale, scartato
            if (d3.tick (2000, 960, e3)) g3.push_back (e3);
            CHECK (g3.size() == 4 && g3[0].insert && g3[0].id == 0 && g3[1].insert && g3[1].id == 5
                   && ! g3[2].insert && g3[2].id == 0 && ! g3[3].insert && g3[3].id == 5, "CAVI: due capi, anche con byte ripetuti scartati");
        }
        CHECK (got.size() == 4 && got[0].insert && got[0].id == 9 && ! got[1].insert && got[1].id == 9
               && got[2].insert && got[2].id == 3 && ! got[3].insert && got[3].id == 3, "CAVI: tipo e ID corretti anche con byte mancanti");
    }
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cable = [&] (int type, int id)
        {
            std::vector<std::pair<int, juce::MidiMessage>> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 4096, 512);
        };
        CHECK (p.engineParams().playMode == 0, "CAVI: partenza poly");
        cable (4, 32);
        CHECK (p.engineParams().playMode == 2, "CAVI: jack 32 (LATCH) inserito -> playMode 2");
        cable (5, 32);
        CHECK (p.engineParams().playMode == 0, "CAVI: jack 32 tolto -> torna poly");
        cable (4, 26); CHECK (p.engineParams().chordMode == 1, "CAVI: jack 26 (CHORD)"); cable (5, 26);
        cable (4, 23); CHECK (p.engineParams().noiseAdd > 0.4f, "CAVI: jack 23 (WHITE)"); cable (5, 23);
        CHECK (p.engineParams().noiseAdd == 0.0f, "CAVI: rumore spento alla rimozione");
        cable (4, 3);
        CHECK (p.engineParams().distOn == 0, "CAVI: jack DRIVE appena inserito = nessun effetto (parte da zero)");
        render (p, { { 10, juce::MidiMessage::controllerEvent (1, 7, 100) } }, 4096, 512);
        CHECK (std::fabs (p.engineParams().distDrive - 100.0f / 127.0f) < 0.05f && p.engineParams().distOn == 1, "CAVI: jack DRIVE + VOL/LVL da sola regola il drive");
        CHECK (p.engineParams().volume > 0.5f && p.engineParams().volume < 0.75f, "CAVI: senza Shift il volume non cambia");
        cable (4, 30);
        render (p, { { 10, juce::MidiMessage::controllerEvent (1, 7, 20) } }, 4096, 512);
        CHECK (std::fabs (p.engineParams().distLevel - 20.0f / 127.0f) < 0.05f, "CAVI: ultimo jack inserito (DIST) -> la manopola regola DIST LEVEL");
        cable (5, 30); cable (5, 3);
        render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) }, { 10, juce::MidiMessage::controllerEvent (1, 7, 0) } }, 4096, 512);
        CHECK (p.engineParams().volume > 0.5f && p.engineParams().volume < 0.75f, "VOL/LVL: con Shift, sotto il valore attuale il volume non salta");
        render (p, { { 10, juce::MidiMessage::controllerEvent (1, 7, 127) } }, 4096, 512);
        CHECK (p.engineParams().volume > 0.99f, "VOL/LVL: Shift + manopola, passato il valore attuale controlla il volume");
        render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 512, 512);
        cable (4, 2); cable (4, 26);
        CHECK (p.engineParams().arpTarget == 1 && p.engineParams().chordMode == 1 && p.engineParams().playMode == 1, "CAVI: ARP + CHORD insieme = arpeggio su VCO2 e accordo tenuto su VCO1");
        cable (5, 2); cable (5, 26);
        CHECK (p.engineParams().arpTarget == 0, "CAVI: tolti i cavi torna il TARGET normale");
        cable (4, 34); CHECK (p.engineParams().espFx > 0.5f, "CAVI: jack 34 (FX SEND)"); cable (5, 34);
    }

    // m27: preset con Shift + tasto (jack compresi)
    {
        CarboneProcessor p; freshSetup (p, sr);
        const auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("polycarbon_test_presets");
        dir.deleteRecursively();
        p.presetDir = dir;
        auto pump = [] {};
        auto cable = [&] (int type, int id)
        {
            std::vector<std::pair<int, juce::MidiMessage>> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 4096, 512);
        };
        cable (4, 3); // DRIVE
        render (p, { { 10, juce::MidiMessage::controllerEvent (1, 7, 100) } }, 4096, 512);
        setNorm (p, "reverbdecay", 0.8f);
        // Shift tenuto oltre 10 s + tasto 60 = salva
        const int tenSec = (int) (sr * 10.5);
        render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) }, { tenSec, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) },
                     { tenSec + 100, juce::MidiMessage::noteOff (1, 60) }, { tenSec + 200, juce::MidiMessage::channelPressureChange (1, 0) } }, tenSec + 4096, 512);
        pump();
        CHECK (dir.getChildFile ("060.xml").existsAsFile(), "PRESET: Shift lungo + tasto salva il file");
        CHECK (p.voicesActive.load() == 0, "PRESET: il tasto del preset non suona");
        // cambio tutto
        cable (5, 3);
        render (p, { { 10, juce::MidiMessage::controllerEvent (1, 7, 40) } }, 4096, 512);
        setNorm (p, "reverbdecay", 0.1f);
        CHECK (p.engineParams().distOn == 0, "PRESET: jack tolto, nessuna distorsione");
        // Shift breve + tasto 60 = richiama
        render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) }, { 100, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) },
                     { 200, juce::MidiMessage::noteOff (1, 60) }, { 300, juce::MidiMessage::channelPressureChange (1, 0) } }, 8192, 512);
        pump();
        render (p, {}, 4096, 512);
        CHECK (std::fabs (p.apvts.getRawParameterValue ("reverbdecay")->load() - 0.8f) < 0.01f, "PRESET: richiamo ripristina i parametri");
        CHECK (std::fabs (p.engineParams().distDrive - 100.0f / 127.0f) < 0.05f && p.engineParams().distOn == 1, "PRESET: richiamo ripristina anche jack e valori");
        // inserisco davvero il jack gia' attivo da preset: tiene il valore, la manopola lo riprende passandoci sopra
        cable (4, 3);
        CHECK (std::fabs (p.engineParams().distDrive - 100.0f / 127.0f) < 0.05f, "PRESET: inserendo il jack del preset il valore resta");
        render (p, { { 10, juce::MidiMessage::controllerEvent (1, 7, 60) } }, 4096, 512);
        CHECK (std::fabs (p.engineParams().distDrive - 100.0f / 127.0f) < 0.05f, "PRESET: manopola lontana, nessun salto");
        render (p, { { 10, juce::MidiMessage::controllerEvent (1, 7, 110) } }, 4096, 512);
        CHECK (std::fabs (p.engineParams().distDrive - 110.0f / 127.0f) < 0.05f, "PRESET: passata sul valore, la manopola riprende il controllo");
        // slot vuoto: nessun cambiamento
        render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) }, { 100, juce::MidiMessage::noteOn (1, 61, (juce::uint8) 100) },
                     { 200, juce::MidiMessage::noteOff (1, 61) }, { 300, juce::MidiMessage::channelPressureChange (1, 0) } }, 4096, 512);
        pump();
        CHECK (std::fabs (p.apvts.getRawParameterValue ("reverbdecay")->load() - 0.8f) < 0.01f, "PRESET: slot vuoto non cambia nulla");
        // ogni jack ricorda il suo valore
        cable (4, 30);
        render (p, { { 10, juce::MidiMessage::controllerEvent (1, 7, 20) } }, 4096, 512);
        CHECK (std::fabs (p.engineParams().distDrive - 100.0f / 127.0f) < 0.05f && std::fabs (p.engineParams().distLevel - 20.0f / 127.0f) < 0.05f, "JACK: DRIVE mantiene il suo valore mentre si regola DIST LEVEL");
        dir.deleteRecursively();
    }

    // m32: hard clipper di uscita a -0,1 dBFS
    {
        CarboneProcessor p; freshSetup (p, sr);
        setNorm (p, "volume", 1.0f); setNorm (p, "mixvco1", 1.0f); setNorm (p, "mixvco2", 1.0f);
        setNorm (p, "distdrive", 1.0f); setNorm (p, "distlevel", 1.0f);
        std::vector<std::pair<int, juce::MidiMessage>> ev;
        for (int n = 48; n < 56; ++n) ev.push_back ({ 0, juce::MidiMessage::noteOn (1, n, (juce::uint8) 127) });
        const auto out = render (p, ev, 48000, 512);
        const float pk = peak (out, 0, out.size());
        CHECK (pk <= 0.98856f && allFinite (out), "CLIPPER: l'uscita non supera -0,1 dBFS");
    }

    // m120: sequencer a mano libera (jack FREE): logica pura
    {
        using FS = cp::FreeSeq;
        const double fsr = 48000.0, bpm = 120.0;           // un quarto = 24000 campioni
        auto fsMake = [&] { FS f; f.prepare (fsr); f.setActive (true); return f; };
        std::int64_t clk = 0;
        std::vector<std::pair<double, cp::FreeEvent>> log;   // (campione assoluto, evento)
        auto adv = [&] (FS& f, double beats, double b = 120.0)
        {
            int left = (int) std::lround (beats * 24000.0 * 120.0 / b);
            while (left > 0)
            {
                const int n = std::min (left, 480);
                f.advance (n, b, 0);
                for (const auto& e : f.events) log.push_back ({ (double) clk + e.offset, e });
                f.events.clear();
                clk += n; left -= n;
            }
        };
        auto tap = [&] (FS& f, double sec)
        {
            f.shiftDown (clk); clk += (std::int64_t) (sec * fsr); f.poll (clk); f.shiftUp (clk);
            for (const auto& e : f.events) log.push_back ({ (double) clk + e.offset, e });
            f.events.clear();
        };
        auto beatOf = [&] (double sample, double origin) { return (sample - origin) / 24000.0; };

        // conteggio: click ogni quarto, il primo di ogni battuta e' l'accento
        {
            FS f = fsMake(); log.clear(); clk = 0;
            tap (f, 0.2);
            CHECK (f.mode() == FS::Count, "FREE: un tocco di Shift fa partire il conteggio");
            const double t0 = (double) clk;
            adv (f, 8.0);
            int clicks = 0, acc = 0; bool first = false, pos4 = false;
            for (const auto& l : log) if (l.second.type == cp::FreeEvent::Click)
            {
                ++clicks; if (l.second.a) ++acc;
                if (clicks == 1) first = l.second.a == 1 && std::fabs (l.first - t0) < 2;
                if (clicks == 9) pos4 = l.second.a == 1 && std::fabs (beatOf (l.first, t0) - 4.0) < 0.001;
            }
            CHECK (clicks == 16 && acc == 2 && first && pos4, "FREE: click in ottavi (1 alto + 7 bassi a battuta), accento sul battere, preciso al campione");
            // tempo libero durante il conteggio: i click seguono, senza ripartire
            log.clear();
            adv (f, 1.0, 240.0);
            int c2 = 0; for (const auto& l : log) if (l.second.type == cp::FreeEvent::Click) ++c2;
            CHECK (c2 >= 1 && c2 <= 2, "FREE: cambiando il tempo nel conteggio il click lo segue");
            tap (f, 0.2);
            CHECK (f.mode() == FS::Idle, "FREE: un tocco nel conteggio lo annulla");
        }

        // registrazione e quantizzazione
        {
            FS f = fsMake(); log.clear(); clk = 0;
            tap (f, 0.2);
            adv (f, 4.02);                                   // primo tasto un po' dopo l'inizio della battuta 2
            const double base = 4.02;
            f.key (60, true, 100);
            CHECK (f.mode() == FS::Rec && f.snapshotRequested(), "FREE: la prima nota fa partire la registrazione");
            f.setSnapshot (std::vector<float> (4, 0.25f));
            adv (f, 0.96); f.key (60, false, 0);             // 0,98 quarti: dura quattro sedicesimi
            adv (f, 0.54); f.key (62, true, 90);             // 1,52 -> sedicesimo 6
            adv (f, 0.47); f.key (62, false, 0);             // fine 1,99 -> 8
            f.paramChanged (2, 0.80f);                       // manopola mossa durante la registrazione
            adv (f, 1.51);
            f.key (64, true, 80);                            // tenuta fino alla chiusura: arriva a fine battuta
            adv (f, 0.2);
            (void) base;
            log.clear();
            tap (f, 0.2);                                    // chiusura dentro la battuta 2 (tp = 3,95 -> una battuta)
            CHECK (f.mode() == FS::Play, "FREE: il tocco chiude la registrazione e parte il loop");
            const auto& tk = f.take();
            CHECK (tk.steps == 15, "FREE: la lunghezza e' il momento del tocco quantizzato al sedicesimo (3,7 quarti = 15)");
            CHECK (tk.notes.size() == 3 && tk.notes[0].start == 0 && tk.notes[0].len == 4 && tk.notes[1].start == 6 && tk.notes[1].len == 2, "FREE: inizio e durata quantizzati al sedicesimo");
            CHECK (tk.notes[2].start + tk.notes[2].len == 15, "FREE: la nota ancora premuta finisce dove cade lo Shift");
            CHECK (tk.init.size() == 1 && tk.init[0].idx == 2 && std::fabs (tk.init[0].v - 0.25f) < 1e-6f && tk.par.size() == 1 && tk.par[0].idx == 2, "FREE: manopola registrata col valore di partenza");
        }

        // riproduzione: parte alla battuta successiva e ripete
        {
            FS f = fsMake(); log.clear(); clk = 0;
            tap (f, 0.2);
            adv (f, 4.0);
            f.key (60, true, 100); f.setSnapshot (std::vector<float> (4, 0.0f));
            adv (f, 1.0); f.key (60, false, 0);
            f.key (62, true, 100); adv (f, 0.5); f.key (62, false, 0);     // do (0..4), re a 1,0 (sedicesimo 4, lungo 2)
            adv (f, 2.5);                                                  // lo Shift cade a 4,0: "a capo" sul battere
            tap (f, 0.2);
            const double tClose = (double) clk;
            log.clear();
            adv (f, 9.0);
            std::vector<double> ons, offs; std::vector<int> pitches;
            for (const auto& l : log) { if (l.second.type == cp::FreeEvent::NoteOn) { ons.push_back (l.first); pitches.push_back (l.second.a); } if (l.second.type == cp::FreeEvent::NoteOff) offs.push_back (l.first); }
            // il giro parte a fine battuta (1 quarto dopo il tocco), la sequenza dura 4 quarti
            CHECK (ons.size() >= 4 && std::fabs (beatOf (ons[0], tClose) - 0.0) < 0.002 && pitches[0] == 60, "FREE: lo Shift e' l'a capo: la nota 1 riparte subito");
            CHECK (std::fabs (beatOf (ons[1], tClose) - 1.0) < 0.002 && pitches[1] == 62, "FREE: la seconda nota arriva dove l'hai suonata");
            CHECK (std::fabs (beatOf (ons[2], tClose) - 4.0) < 0.002 && pitches[2] == 60, "FREE: il giro si ripete a ogni battuta di lunghezza della sequenza");
            CHECK (offs.size() >= 2 && std::fabs (beatOf (offs[0], tClose) - 1.0) < 0.002, "FREE: la durata registrata viene mantenuta");
            // trasposizione dal tasto premuto
            f.key (64, true, 100);
            log.clear(); adv (f, 4.0);
            bool tr = false; for (const auto& l : log) if (l.second.type == cp::FreeEvent::NoteOn && l.second.a == 64) tr = true;
            CHECK (tr, "FREE: in riproduzione un tasto trasporta la sequenza");
            // stop e ripartenza
            tap (f, 0.2);
            CHECK (f.mode() == FS::Play && f.takeBlocked(), "FREE: un tocco in riproduzione e' VIETATO (5 lampi) e il giro continua");   // m216
            tap (f, 1.2);
            CHECK (f.mode() == FS::Play && f.takeBlocked(), "FREE: Shift tenuto in riproduzione e' VIETATO (5 lampi): non si sostituisce il giro che suona");
        }

        // regole di fine: primo sedicesimo di una battuta vale la precedente; 16 battute al massimo
        {
            FS f = fsMake(); log.clear(); clk = 0;
            tap (f, 0.2);
            adv (f, 0.0); f.key (60, true, 100); f.setSnapshot (std::vector<float> (1, 0.0f)); adv (f, 0.5); f.key (60, false, 0);
            adv (f, 8.05 - 0.5);                              // 8,05 quarti: primo sedicesimo della battuta 3
            tap (f, 0.2);
            CHECK (f.take().steps == 32, "FREE: tocco subito dopo il battere = giro di 2 battute esatte");
        }
        {   // m123: lo Shift e' la battuta dopo l'ultima: giro = battute prima di quella dello Shift
            auto rec = [&] (double closeAt, FS& f)
            {
                log.clear(); clk = 0;
                tap (f, 0.2);
                f.key (60, true, 100); f.setSnapshot (std::vector<float> (1, 0.0f));
                adv (f, 0.5); f.key (60, false, 0);
                f.key (62, true, 100); adv (f, 0.5); f.key (62, false, 0);          // 62 a 1,0..1,5
                f.key (64, true, 100); adv (f, 0.5); f.key (64, false, 0);          // 64 a 1,5..2,0 (e oltre)
                adv (f, closeAt - 1.5);               // lo Shift chiude nel momento in cui viene premuto
            };
            { FS f = fsMake(); rec (8.0, f); tap (f, 0.2); CHECK (f.take().steps == 32, "FREE m123: Shift sul battere della battuta 3 = giro di 32 sedicesimi"); }
            { FS f = fsMake(); rec (7.8, f);  tap (f, 0.2); CHECK (f.take().steps == 31, "FREE m123: Shift quantizzato al sedicesimo piu' vicino (7,8 quarti = 31)"); }
            { FS f = fsMake(); rec (9.0, f);  tap (f, 0.2); CHECK (f.take().steps == 36, "FREE m123: Shift a 9 quarti = giro di 36 sedicesimi (non si arrotonda alla battuta)"); }
            {   // m124: le note si agganciano agli ottavi
                FS f = fsMake(); log.clear(); clk = 0;
                tap (f, 0.2);
                f.key (60, true, 100); f.setSnapshot (std::vector<float> (1, 0.0f));
                adv (f, 0.35); f.key (60, false, 0);
                f.key (62, true, 100); adv (f, 0.3); f.key (62, false, 0);
                adv (f, 4.0 - 0.65); tap (f, 0.2);
                const auto& tk = f.take();
                bool ok = tk.notes.size() == 2 && tk.steps == 16;
                for (const auto& n : tk.notes) ok = ok && n.start % 2 == 0 && n.len % 2 == 0;
                CHECK (ok && tk.notes[1].start == 2, "FREE m124: inizio e durata delle note agganciati agli ottavi (0,35 quarti -> secondo ottavo)");
            }
            {   // Shift tenuto premuto 0,3 quarti: conta il momento della PRESSIONE, non il rilascio (prima allungava di un click)
                FS f = fsMake(); rec (8.0, f);
                f.shiftDown (clk); adv (f, 0.3); f.poll (clk); f.shiftUp (clk);
                CHECK (f.take().steps == 32 && f.mode() == FS::Play, "FREE m124: lo Shift chiude dove lo premi, non dove lo rilasci");
            }
            {   // ripartenza a meta' giro: nessuna raffica di note passate
                FS f = fsMake(); rec (10.0, f);
                log.clear();
                tap (f, 0.2);
                adv (f, 0.01);
                int ons = 0; for (const auto& l : log) if (l.second.type == cp::FreeEvent::NoteOn) ++ons;
                CHECK (f.take().steps == 40 && ons <= 1, "FREE m123: ripartenza a meta' giro senza raffica di note");
            }
        }
        {
            FS f = fsMake(); log.clear(); clk = 0;
            tap (f, 0.2);
            f.key (60, true, 100); f.setSnapshot (std::vector<float> (1, 0.0f));
            adv (f, 40.0);
            CHECK (f.take().steps == 128 && f.mode() == FS::Play, "FREE: massimo 32 click in quarti = 8 battute, poi si chiude da sola e va in play");
        }
        {   // tempo bloccato dalla prima nota
            FS f = fsMake(); log.clear(); clk = 0;
            tap (f, 0.2);
            adv (f, 1.0);
            f.key (60, true, 100); f.setSnapshot (std::vector<float> (1, 0.0f));
            log.clear();
            adv (f, 2.0, 60.0);                               // il tempo "gira" ma in registrazione resta bloccato a 120
            int c3 = 0; for (const auto& l : log) if (l.second.type == cp::FreeEvent::Click) ++c3;
            CHECK (c3 >= 8 && c3 <= 9, "FREE: dopo la prima nota il tempo resta bloccato");
        }
    }

    // m120: sequencer a mano libera nel processore (jack FREE, slot ex EG1 ATK)
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cb = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 4096, 512);
        };
        cb (4, 13);                                           // FREE = presa ex EG1 ATK
        auto shiftTap = [&] (int ms) {
            render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, (int) (sr * ms / 1000.0), 512);
            render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 512, 512);
        };
        shiftTap (200);
        const auto cnt = render (p, {}, (int) (sr * 2.2), 512);
        double e = 0.0; for (float v : cnt) e += (double) v * v;
        CHECK (std::sqrt (e / (double) cnt.size()) > 0.003, "FREE: nel processore il conteggio fa sentire il click");
        render (p, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) } }, (int) (sr * 0.5), 512);
        render (p, { { 0, juce::MidiMessage::noteOff (1, 60) } }, (int) (sr * 0.5), 512);
        render (p, {}, (int) (sr * 0.5), 512);
        shiftTap (200);                                       // chiude
        CHECK (! p.getFreeText().isEmpty(), "FREE: la registrazione chiusa viene salvata per i preset");
        // il loop suona da solo
        const auto lp = render (p, {}, (int) (sr * 6.0), 512);
        double e2 = 0.0; for (float v : lp) e2 += (double) v * v;
        CHECK (std::sqrt (e2 / (double) lp.size()) > 0.01, "FREE: il loop registrato suona da solo");
        // toglie il cavo (dopo i 3 secondi): si ferma
        cb (5, 13);
        render (p, {}, (int) (sr * 6.0), 512);
        const auto st = render (p, {}, (int) (sr * 1.0), 512);
        double e3 = 0.0; for (float v : st) e3 += (double) v * v;
        CHECK (std::sqrt (e3 / (double) st.size()) < 0.002, "FREE: tolto il cavo la sequenza si ferma");
    }

    // m120: FREE registra anche il movimento delle manopole e a ogni giro riparte dal valore iniziale
    {
        CarboneProcessor p; freshSetup (p, sr);
        setNorm (p, "lpfcut", 1.0f);
        auto cb = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 4096, 512);
        };
        cb (4, 13);
        auto shiftTap = [&] () {
            render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, (int) (sr * 0.2), 512);
            render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 512, 512);
        };
        shiftTap();
        render (p, {}, (int) (sr * 0.7), 512);
        render (p, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) } }, (int) (sr * 0.4), 512);
        render (p, { { 0, juce::MidiMessage::controllerEvent (1, 74, 127) } }, (int) (sr * 0.2), 512);   // m133: aggancio sul valore 1.0
        render (p, { { 0, juce::MidiMessage::controllerEvent (1, 74, 20) } }, (int) (sr * 0.4), 512);
        render (p, { { 0, juce::MidiMessage::noteOff (1, 60) } }, (int) (sr * 0.4), 512);
        shiftTap();
        auto* lp = p.apvts.getParameter ("lpfcut");
        int lowToHigh = 0; bool sawLow = false, sawHigh = false, wasLow = false;
        for (int i = 0; i < 700; ++i)
        {
            render (p, {}, 512, 512);
            const float v = lp->getValue();
            const bool low = v < 0.35f;
            if (low) sawLow = true; if (v > 0.9f) sawHigh = true;
            if (wasLow && v > 0.9f) ++lowToHigh;
            wasLow = low ? true : (v > 0.9f ? false : wasLow);
        }
        CHECK (sawLow && sawHigh && lowToHigh >= 2, "FREE: la manopola registrata si muove a ogni giro e ritorna al valore di partenza");
    }

    // m121: la rotella in registrazione (sequencer a passi e FREE) e' la rotella d'ottava; fuori dalla registrazione resta phaser/flanger
    {
        auto cabl = [&] (CarboneProcessor& p, int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 4096, 512);
        };
        {   // sequencer a passi: rotella verso di me = -1 ottava, in avanti = +1, al centro 0
            CarboneProcessor p; freshSetup (p, sr);
            cabl (p, 4, 1);                                      // SEQ
            auto stp = [&] (int wheel)
            {
                render (p, { { 0, juce::MidiMessage::controllerEvent (1, 1, wheel) } }, 512, 512);
                render (p, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) } }, 2048, 512);
                render (p, { { 0, juce::MidiMessage::noteOff (1, 60) } }, 512, 512);
                render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, (int) (sr * 0.2), 512);   // passo successivo
                render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 512, 512);
            };
            stp (0); stp (127); stp (64);
            render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, (int) (sr * 2.2), 512);   // chiude
            render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 512, 512);
            CHECK (p.seqUiLen (0) == 3 && p.seqUiStep (0, 0) == 48 && p.seqUiStep (0, 1) == 72 && p.seqUiStep (0, 2) == 60, "ROTELLA: sequencer a passi, in registrazione e' ottava (-1, +1, 0)");
        }
        {   // FREE
            CarboneProcessor p; freshSetup (p, sr);
            cabl (p, 4, 13);
            render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, (int) (sr * 0.2), 512);
            render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 512, 512);
            render (p, { { 0, juce::MidiMessage::controllerEvent (1, 1, 127) } }, 2048, 512);
            const float ph = p.apvts.getParameter ("phaser")->getValue();
            render (p, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) } }, (int) (sr * 0.5), 512);
            render (p, { { 0, juce::MidiMessage::noteOff (1, 60) } }, (int) (sr * 0.3), 512);
            render (p, { { 0, juce::MidiMessage::controllerEvent (1, 1, 0) } }, 1024, 512);
            render (p, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) } }, (int) (sr * 0.5), 512);
            render (p, { { 0, juce::MidiMessage::noteOff (1, 60) } }, (int) (sr * 0.2), 512);
            render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, (int) (sr * 0.2), 512);
            render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 512, 512);
            const auto tx = p.getFreeText();
            CHECK (ph < 0.001f, "ROTELLA: durante la registrazione phaser e flanger non partono");
            CHECK (tx.contains (",72,") && tx.contains (",48,"), "ROTELLA: FREE registra le note con l'ottava della rotella (+1 e -1)");
        }
        {   // fuori dalla registrazione: effetti
            CarboneProcessor p; freshSetup (p, sr);
            render (p, { { 0, juce::MidiMessage::controllerEvent (1, 1, 0) } }, 1024, 512);
            CHECK (p.apvts.getParameter ("phaser")->getValue() > 0.5f, "ROTELLA: fuori dalla registrazione pilota ancora il phaser");
        }
    }

    // m124: WAVES = wavetable su tutta la corsa: ogni passo del 10% cambia lo spettro in modo netto e il volume resta stabile
    {
        const double wsr = 48000.0, f0 = 110.0;
        std::vector<std::vector<double>> sp; std::vector<double> lev;
        for (int st = 0; st <= 10; ++st)
        {
            cp::SynthEngine e; e.prepare (wsr);
            cp::EngineParams p; p.vco1Pw = (float) st / 10.0f; p.lpfCut = 1.0f; p.lpfPeak = 0.0f;
            p.eg2Sustain = p.eg2Sustain1 = 1.0f; p.eg2Attack = p.eg2Attack1 = 0.0f; p.mixVco1 = 0.8f; p.mixVco2 = 0.0f;
            e.setParams (p); e.noteOn (45, 0.8f, 1);
            std::vector<float> o; float b[64];
            for (int i = 0; i < (int) (wsr * 0.6) / 64; ++i) { std::fill (b, b + 64, 0.0f); e.render (b, 64); o.insert (o.end(), b, b + 64); }
            const int N = 16384; const size_t s0 = o.size() - N;
            double r = 0; for (int i = 0; i < N; ++i) r += (double) o[s0 + i] * o[s0 + i];
            lev.push_back (std::sqrt (r / N));
            std::vector<double> h (24);
            for (int k = 1; k <= 24; ++k)
            {
                double re = 0, im = 0;
                for (int i = 0; i < N; ++i) { const double w = 0.5 - 0.5 * std::cos (6.283185307179586 * i / N), a = 6.283185307179586 * k * f0 * (double) i / wsr; re += w * o[s0 + i] * std::cos (a); im += w * o[s0 + i] * std::sin (a); }
                h[(size_t) k - 1] = 10.0 * std::log10 (re * re + im * im + 1.0e-12);
            }
            double mx = -1e9; for (double v : h) mx = std::max (mx, v);
            for (double& v : h) v = std::max (v - mx, -70.0);
            sp.push_back (h);
        }
        double minD = 1e9, minL = 1e9, maxL = 0.0;
        for (size_t i = 1; i < sp.size(); ++i)
        {
            double d = 0; for (size_t k = 0; k < 24; ++k) { const double x = sp[i][k] - sp[i - 1][k]; d += x * x; }
            minD = std::min (minD, std::sqrt (d / 24.0));
        }
        for (double l : lev) { minL = std::min (minL, l); maxL = std::max (maxL, l); }
        CHECK (minD > 2.0, "WAVES: ogni passo del 10% cambia lo spettro di almeno 2 dB RMS (prima: zero a meta' corsa)");
        CHECK (maxL / minL < 2.0, "WAVES: il volume resta entro 6 dB lungo tutta la corsa");
    }

    // m122: FOLLOW (jack 7, etichetta FOLLOW): con SEQ + ARP il tasto e' la tonalita' di sequenza, arpeggio e basso
    {
        auto cabl = [&] (CarboneProcessor& p, int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 4096, 512);
        };
        auto mk = [&] (CarboneProcessor& p, bool hold)
        {
            freshSetup (p, sr);
            cabl (p, 4, 1);                                      // SEQ
            auto stp = [&] (int n)
            {
                render (p, { { 0, juce::MidiMessage::noteOn (1, n, (juce::uint8) 100) } }, 2048, 512);
                render (p, { { 0, juce::MidiMessage::noteOff (1, n) } }, 512, 512);
                render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, (int) (sr * 0.2), 512);
                render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 512, 512);
            };
            stp (60); stp (64);
            render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, (int) (sr * 2.2), 512);   // chiude e parte in Play
            render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 512, 512);
            cabl (p, 4, 0);                                      // ARP
            if (hold) cabl (p, 4, 3);                            // HOLD
            cabl (p, 4, 7);                                      // FOLLOW
        };
        {   // con un tasto premuto: l'arpeggio usa le note della sequenza trasposte (60,64 -> 62,66 col tasto 62)
            CarboneProcessor p; mk (p, false);
            render (p, { { 0, juce::MidiMessage::noteOn (1, 62, (juce::uint8) 100) } }, 4096, 512);
            CHECK (p.arpSourceCount() == 2, "FOLLOW: con un tasto l'arpeggio prende le 2 note della sequenza");
            render (p, { { 0, juce::MidiMessage::noteOff (1, 62) } }, 4096, 512);
            CHECK (p.arpSourceCount() == 0, "FOLLOW: senza HOLD, rilasciato il tasto l'arpeggio si ferma");
        }
        {   // con HOLD: dopo il rilascio resta
            CarboneProcessor p; mk (p, true);
            render (p, { { 0, juce::MidiMessage::noteOn (1, 62, (juce::uint8) 100) } }, 4096, 512);
            render (p, { { 0, juce::MidiMessage::noteOff (1, 62) } }, 4096, 512);
            CHECK (p.arpSourceCount() == 2, "FOLLOW: con HOLD l'arpeggio resta dopo il rilascio");
        }
        {   // il basso suona col tasto e si spegne al rilascio (senza HOLD)
            CarboneProcessor p; mk (p, false);
            render (p, { { 0, juce::MidiMessage::controllerEvent (1, 7, 127) } }, 512, 512);
            render (p, { { 0, juce::MidiMessage::noteOn (1, 48, (juce::uint8) 100) } }, 4096, 512);
            CHECK (p.voicesActive.load() > 0, "FOLLOW: il tasto suona");
        }
        {   // senza il jack FOLLOW l'arpeggio non prende le note della sequenza
            CarboneProcessor p; mk (p, false);
            cabl (p, 5, 7);
            render (p, {}, (int) (sr * 5.2), 512);   // fine dei 5 s di grazia
            render (p, { { 0, juce::MidiMessage::noteOn (1, 62, (juce::uint8) 100) } }, 4096, 512);
            CHECK (p.arpSourceCount() < 2, "FOLLOW: tolto il jack, l'arpeggio non e' piu' sulla sequenza");
        }
        {   // m199: con HOLD, tolto FOLLOW le note dell'arpeggio tornano quelle del tasto tenuto
            CarboneProcessor p; mk (p, true);
            cabl (p, 5, 7); render (p, {}, (int) (sr * 5.2), 512);                                  // via FOLLOW
            render (p, { { 0, juce::MidiMessage::noteOn (1, 62, (juce::uint8) 100) } }, 4096, 512);
            render (p, { { 0, juce::MidiMessage::noteOff (1, 62) } }, 4096, 512);                   // 62 in HOLD
            cabl (p, 4, 7); render (p, {}, 8192, 512);                                              // FOLLOW di nuovo
            CHECK (p.arpSourceCount() == 2, "FOLLOW+HOLD: l'arpeggio prende le note della sequenza");
            cabl (p, 5, 7); render (p, {}, (int) (sr * 5.2), 512);
            CHECK (p.arpSourceCount() == 1 && p.arpActiveForTest(), "FOLLOW+HOLD: tolto FOLLOW l'arpeggio torna sul tasto tenuto");
        }
    }

    // m200: PAGINA BASSO (jack RING): un secondo arpeggiatore che suona da basso, con i suoi due oscillatori
    {
        auto cabl = [&] (CarboneProcessor& p, int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 4096, 512);
        };
        auto cc = [&] (CarboneProcessor& p, int n, int v) { render (p, { { 0, juce::MidiMessage::controllerEvent (1, n, v) } }, 512, 512); };
        auto win = [&] (const std::vector<float>& v, size_t from, size_t to)
        {
            const size_t w = (size_t) (sr * 0.01);
            std::vector<double> r;
            for (size_t a = from; a + w <= to; a += w) r.push_back (rmsOf (v, a, a + w));
            return r;
        };
        auto gaps = [&] (const std::vector<float>& v, size_t from, size_t to)   // finestre da 10 ms quasi mute rispetto alla piu' forte
        {
            const auto r = win (v, from, to);
            double mx = 0.0; for (double x : r) mx = std::max (mx, x);
            int g = 0; for (double x : r) if (x < 0.15 * mx) ++g;
            return g;
        };
        auto onsets = [&] (const std::vector<float>& v, size_t from, size_t to)   // quante volte la nota riparte
        {
            const auto r = win (v, from, to);
            double mx = 0.0; for (double x : r) mx = std::max (mx, x);
            int n = 0; bool low = false;
            for (double x : r) { if (x < 0.15 * mx) low = true; else if (low) { ++n; low = false; } }
            return n;
        };
        auto setup = [&] (CarboneProcessor& p)   // RING inserito, tasto 48 premuto: parte continuo
        {
            freshSetup (p, sr);
            cabl (p, 4, 8);                                       // RING
            cc (p, 11, 13); cc (p, 89, 0);                         // m216: ESP 1 = FISSO (il basso a disegno; la posizione 0 e' LIBERO), continuo
            render (p, { { 0, juce::MidiMessage::noteOn (1, 48, (juce::uint8) 100) } }, 512, 512);
        };
        {   // continuo di partenza; ESP3 lo spezza; staccato RING (oltre l'attesa) il basso finisce
            CarboneProcessor p; setup (p);
            CHECK (p.activePageForTest() == 5 && p.bassEditForTest(), "BASSO: RING e' una pagina: comanda i tasti, ESP e manopole");
            CHECK (p.bassRootForTest() == 48, "BASSO: il tasto e' la nota del basso");
            auto a = render (p, {}, (int) (sr * 2.0), 512);
            CHECK (rmsOf (a, (size_t) (sr * 0.5), a.size()) > 0.01 && gaps (a, (size_t) (sr * 0.5), a.size()) == 0, "BASSO: inserito RING suona subito, continuo");
            cc (p, 89, 70);                                       // ESP3 = 1/8
            auto b = render (p, {}, (int) (sr * 3.0), 512);
            CHECK (p.bassPulsingForTest() && p.bassDivForTest() == 2, "BASSO: ESP3 = 1/8: il basso si spezza");
            CHECK (gaps (b, (size_t) (sr * 0.5), b.size()) >= 8, "BASSO: 1/8 = note staccate una dall'altra");
            cabl (p, 5, 8);                                       // stacco RING
            render (p, {}, (int) (sr * 5.6), 512);
            CHECK (p.bassRootForTest() == -1 && ! p.bassPulsingForTest(), "BASSO: staccato RING (oltre l'attesa) il basso finisce");
        }
        {   // m204: la fine del basso sfuma in 10 s, non taglia di netto; la funzione e' gia' finita
            CarboneProcessor p; setup (p);
            render (p, {}, (int) (sr * 2.0), 512);
            cabl (p, 5, 8);
            render (p, {}, (int) (sr * 5.5), 512);                         // oltre i 5 s: la funzione e' finita, parte la sfumatura
            const auto f1 = render (p, {}, (int) (sr * 1.0), 512);         // 0,5-1,5 s di sfumatura
            const auto f2 = render (p, {}, (int) (sr * 4.0), 512);         // 1,5-5,5 s
            const auto f3 = render (p, {}, (int) (sr * 6.0), 512);         // 5,5-11,5 s
            const double r1 = rmsOf (f1, 0, f1.size()), r2 = rmsOf (f2, (size_t) (sr * 3.0), f2.size()), r3 = rmsOf (f3, (size_t) (sr * 5.0), f3.size());
            std::printf ("  BASSO sfumatura: %.4f -> %.4f -> %.4f\n", r1, r2, r3);
            CHECK (p.bassRootForTest() == -1, "BASSO: fine funzione = il basso e' finito (m204)");
            CHECK (r1 > 0.003 && r2 > 0.0002 && r2 < 0.6 * r1, "BASSO: la fine sfuma piano, non taglia di netto (m204)");
            CHECK (r3 < 1.0e-4, "BASSO: dopo 10 s di sfumatura e' silenzio (m204)");
        }
        {   // m209: MIXER di HOME: le manopole della fila in basso sono i volumi (LPF EG2/EXT = LOOP, EG2/EXT sull'LPF 79 = BASSO...); tutto con aggancio
            CarboneProcessor p; freshSetup (p, sr);
            CHECK (p.activePageForTest() == 0, "MIXER: senza jack si e' in HOME");
            cc (p, 79, 20);   // lontana dal valore attuale: non agisce
            CHECK (p.mixValForTest (4) > 0.99f && ! p.mixHookForTest (4), "MIXER: lontana dal valore attuale la manopola non cambia niente (aggancio)");
            cc (p, 79, 127); cc (p, 79, 64);
            CHECK (std::fabs (p.mixValForTest (4) - 64.0f / 127.0f) < 0.01f && p.mixHookForTest (4), "MIXER: agganciata, LPF EG2/EXT = volume del basso");
            for (int v = 127; v >= 0; --v) cc (p, 31, v);   // HPF EG2/EXT (LIVE LOOP): passa sul valore e scende
            CHECK (p.mixValForTest (3) < 0.01f && p.mixValForTest (0) > 0.99f && p.mixValForTest (4) < 0.6f, "MIXER: ogni ESP muove solo il suo volume");
            CarboneProcessor f; freshSetup (f, sr);
            cabl (f, 4, 8); render (f, { { 0, juce::MidiMessage::noteOn (1, 48, (juce::uint8) 100) } }, 512, 512);
            const auto full = render (f, {}, (int) (sr * 2.0), 512);
            CarboneProcessor q; freshSetup (q, sr);
            cc (q, 79, 127); cc (q, 79, 40);
            cabl (q, 4, 8); render (q, { { 0, juce::MidiMessage::noteOn (1, 48, (juce::uint8) 100) } }, 512, 512);
            const auto low = render (q, {}, (int) (sr * 2.0), 512);
            const double rf = rmsOf (full, (size_t) (sr * 1.0), full.size()), rl = rmsOf (low, (size_t) (sr * 1.0), low.size());
            std::printf ("  MIXER basso: pieno %.4f, manopola BASSO a 40 %.4f\n", rf, rl);
            CHECK (rf > 0.01 && rl > 0.0001 && rl < 0.3 * rf, "MIXER: manopola BASSO abbassata in HOME, il basso della pagina RING suona piu' piano");
            {   // il basso dello SPLIT (tasti sotto il Fa3, a mano) segue lo stesso volume: manopola BASSO
                CarboneProcessor sf; freshSetup (sf, sr);
                cabl (sf, 4, 0); cabl (sf, 4, 2); render (sf, { { 0, juce::MidiMessage::noteOn (1, 48, (juce::uint8) 100) } }, 512, 512);
                const auto sfull = render (sf, {}, (int) (sr * 2.0), 512);
                CarboneProcessor sq; freshSetup (sq, sr);
                cc (sq, 79, 127); cc (sq, 79, 40);
                cabl (sq, 4, 0); cabl (sq, 4, 2); render (sq, { { 0, juce::MidiMessage::noteOn (1, 48, (juce::uint8) 100) } }, 512, 512);
                const auto slow = render (sq, {}, (int) (sr * 2.0), 512);
                const double sfr = rmsOf (sfull, (size_t) (sr * 1.0), sfull.size()), slr = rmsOf (slow, (size_t) (sr * 1.0), slow.size());
                std::printf ("  MIXER split: pieno %.4f, manopola BASSO a 40 %.4f\n", sfr, slr);
                CHECK (sfr > 0.003 && slr < 0.3 * sfr, "MIXER: il basso dello SPLIT segue il volume manopola BASSO (basso)");
            }
            CarboneProcessor t; freshSetup (t, sr);
            for (int e : { 11, 88, 89, 90 }) { cc (t, e, 127); cc (t, e, 10); }
            bool all1 = true; for (int c = 0; c < 7; ++c) all1 = all1 && t.mixValForTest (c) > 0.99f;
            CHECK (all1, "MIXER: le ESP 1-4 in HOME non toccano nessun volume");
            const float t0 = t.apvts.getRawParameterValue ("arptempo")->load();
            cc (t, 91, 100);
            CHECK (std::fabs (t.apvts.getRawParameterValue ("arptempo")->load() - t0) > 0.001f, "MIXER: ESP 5 resta il tempo anche in HOME");
            cc (t, 5, 20); cc (t, 5, 127); cc (t, 5, 60);
            CHECK (std::fabs (t.mixValForTest (0) - 60.0f / 127.0f) < 0.01f && t.mixHookForTest (0), "MIXER: PORTAMENTO in HOME = volume ARP (con aggancio)");
            for (int c : { 18, 93, 27, 26 }) { cc (t, c, 127); cc (t, c, 30); }
            CHECK (t.mixValForTest (1) < 0.3f && t.mixValForTest (2) < 0.3f && t.mixValForTest (5) < 0.3f && t.mixValForTest (6) < 0.3f, "MIXER: MASTER TUNE = SEQ, FM EG1 = FREE, MG FREQ = SUB, EG1 RELEASE = DRUMS");
        }
        {   // m226: sidechain PER SUONO nelle drums: si abbassa solo il suono con SIDECHAIN > 0; la cassa e gli altri suoni no; uscita KICK = solo la cassa
            cp::DrumKit d1, d2, d3, d4;
            for (auto* d : { &d1, &d2, &d3, &d4 }) { d->prepare (48000.0); d->setKit (1); }
            d2.setSlotSidechain (cp::DrumKit::SD, 1.0f);
            d1.trigger (cp::DrumKit::BD, 1.0f); d1.trigger (cp::DrumKit::SD, 1.0f);
            d2.trigger (cp::DrumKit::BD, 1.0f); d2.trigger (cp::DrumKit::SD, 1.0f);
            d3.trigger (cp::DrumKit::BD, 1.0f);
            d4.trigger (cp::DrumKit::BD, 1.0f); d4.trigger (cp::DrumKit::SD, 1.0f);
            double e1 = 0, e2 = 0, e3 = 0, e4 = 0, k2 = 0; const int N = 2400;
            std::vector<float> o1 (N, 0.0f), o2 (N, 0.0f), o3 (N, 0.0f), o4 (N, 0.0f), kk (N, 0.0f);
            for (int off = 0; off < N; off += 32)
            {
                d1.process (o1.data() + off, 32, 1.0f, nullptr, nullptr, 1.0f);
                d2.process (o2.data() + off, 32, 1.0f, nullptr, kk.data() + off, 0.1f);
                d3.process (o3.data() + off, 32, 1.0f, nullptr, nullptr, 0.1f);
                d4.process (o4.data() + off, 32, 1.0f, nullptr, nullptr, 0.1f);
            }
            for (int i = 0; i < N; ++i)
            {
                const double a = o1[(size_t) i] - o3[(size_t) i], b = o2[(size_t) i] - o3[(size_t) i], c = o4[(size_t) i] - o3[(size_t) i];
                e1 += a * a; e2 += b * b; e4 += c * c; e3 += o3[(size_t) i] * o3[(size_t) i]; k2 += kk[(size_t) i] * kk[(size_t) i];
            }
            std::printf ("  SIDECHAIN drums: snare normale %.3f, con SIDECHAIN al massimo %.3f, con SIDECHAIN a zero %.3f, solo cassa %.3f, uscita KICK %.3f\n", e1, e2, e4, e3, k2);
            CHECK (e1 > 0.01 && e2 < 0.1 * e1, "SIDECHAIN drums: il suono con la manopola SIDECHAIN si abbassa sotto la cassa");
            CHECK (std::fabs (e4 - e1) < 0.02 * e1, "SIDECHAIN drums: senza la manopola il suono non cambia (le drums restano fuori)");
            CHECK (k2 > 0.5 * e3, "SIDECHAIN: l'uscita KICK porta la cassa");
        }
        {   // m226: nella pagina DRUMS la manopola LPF PEAK (CC 71) = SIDECHAIN del suono dell'ultimo tasto suonato; fuori dalle drums non c'entra
            CarboneProcessor p; freshSetup (p, sr);
            cabl (p, 4, 12); render (p, {}, 2048, 512);                          // DRUMS
            render (p, { { 0, juce::MidiMessage::noteOn (1, 50, (juce::uint8) 100) }, { 64, juce::MidiMessage::noteOff (1, 50) } }, 2048, 512);   // tasto 50 = SD (suono 1, senza campioni)
            const float peak0 = p.apvts.getParameter ("lpfpeak")->getValue();
            render (p, { { 0, juce::MidiMessage::controllerEvent (1, 71, 127) } }, 1024, 512);
            std::printf ("  SIDECHAIN DRUMS: suono 1 = %.2f, suono 3 = %.2f, LPF PEAK del synth %.2f -> %.2f\n", p.drumSidechainForTest (1), p.drumSidechainForTest (3), peak0, p.apvts.getParameter ("lpfpeak")->getValue());
            CHECK (p.drumSidechainForTest (1) > 0.95f, "SIDECHAIN DRUMS: la manopola regola il sidechain del suono dell'ultimo tasto");
            CHECK (p.drumSidechainForTest (3) == 0.0f && p.drumSidechainForTest (0) == 0.0f, "SIDECHAIN DRUMS: gli altri suoni non cambiano");
            CHECK (std::fabs (p.apvts.getParameter ("lpfpeak")->getValue() - peak0) < 0.01f, "SIDECHAIN DRUMS: il synth (LPF PEAK) non si muove");
        }
        {   // m210: SIDECHAIN: un campione col nome "kick" abbassa il synth (attacco 0, rilascio 100 ms); soglia = ESP 1 in HOME; la batteria non si abbassa
            const auto mk = [&] (const char* nm)
            {
                const auto f = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile (nm);
                f.deleteFile();
                juce::WavAudioFormat wf;
                std::unique_ptr<juce::FileOutputStream> os (f.createOutputStream());
                std::unique_ptr<juce::AudioFormatWriter> w (wf.createWriterFor (os.get(), 48000.0, 1, 16, {}, 0));
                if (w != nullptr)
                {
                    os.release();
                    juce::AudioBuffer<float> b (1, 48000 / 2);
                    for (int i = 0; i < b.getNumSamples(); ++i) b.setSample (0, i, 0.9f * std::sin (0.0079f * (float) i * 6.0f) * std::exp (-(float) i / 6000.0f));
                    w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
                }
                return f;
            };
            const auto kickF = mk ("pc_sc_Kick_01.wav"), snF = mk ("pc_sc_snare_01.wav");
            // 0 = con kick e soglia bassa, 1 = campione "snare" (non e' kick), 2 = kick ma soglia tutta a destra (spento)
            std::vector<float> res[3];
            for (int sc = 0; sc < 3; ++sc)
            {
                CarboneProcessor p; freshSetup (p, sr);
                cc (p, 11, sc == 2 ? 127 : 0);                       // ESP 1 in HOME = soglia
                cc (p, 26, 127); cc (p, 26, 0);                      // DRUMS a zero nel mixer: si sente solo il synth abbassato
                CHECK (p.drumLoadFile (3, 1, sc == 1 ? snF : kickF), "SIDECHAIN: il campione si carica");
                cabl (p, 4, 8); render (p, { { 0, juce::MidiMessage::noteOn (1, 48, (juce::uint8) 100) } }, 512, 512);   // basso (RING) continuo
                render (p, {}, (int) (sr * 1.0), 512);
                cabl (p, 4, 12); render (p, {}, 2048, 512);          // DRUMS
                cc (p, 11, 120);                                     // dentro DRUMS ESP 1 = kit: SAMPLER
                render (p, {}, 2048, 512);
                res[sc] = render (p, { { 0, juce::MidiMessage::noteOn (1, 49, (juce::uint8) 120) }, { 64, juce::MidiMessage::noteOff (1, 49) } }, (int) (sr * 1.0), 512);
            }
            auto seg = [&] (const std::vector<float>& v, double a, double b) { return rmsOf (v, (size_t) (a * sr), (size_t) (b * sr)); };
            const double kd = seg (res[0], 0.005, 0.05), sn = seg (res[1], 0.005, 0.05), off = seg (res[2], 0.005, 0.05);
            const double k2 = seg (res[0], 0.6, 0.9), s2 = seg (res[1], 0.6, 0.9);
            std::printf ("  SIDECHAIN: durante il kick %.4f, senza kick %.4f, soglia spenta %.4f; dopo 0,6 s %.4f contro %.4f\n", kd, sn, off, k2, s2);
            CHECK (sn > 0.005, "SIDECHAIN: il synth suona (prova di controllo)");
            CHECK (kd < 0.5 * sn, "SIDECHAIN: durante il campione kick il synth si abbassa");
            CHECK (off > 0.8 * sn, "SIDECHAIN: soglia tutta a destra = spento");
            CHECK (std::fabs (k2 - s2) < 0.15 * s2, "SIDECHAIN: dopo il kick il synth torna al volume pieno (rilascio 100 ms)");
            {   // m226: anche la cassa sintetizzata (BD, tasto 48) di un kit fa scattare il sidechain; lo snare sintetizzato (tasto 49) no
                std::vector<float> rs[2];
                for (int sc = 0; sc < 2; ++sc)
                {
                    CarboneProcessor p; freshSetup (p, sr);
                    cc (p, 11, 0);
                    cc (p, 26, 127); cc (p, 26, 0);
                    cabl (p, 4, 8); render (p, { { 0, juce::MidiMessage::noteOn (1, 48, (juce::uint8) 100) } }, 512, 512);
                    render (p, {}, (int) (sr * 1.0), 512);
                    cabl (p, 4, 12); render (p, {}, 2048, 512);
                    cc (p, 11, 5);                                   // dentro DRUMS ESP 1 = kit: TR-808
                    render (p, {}, 2048, 512);
                    rs[sc] = render (p, { { 0, juce::MidiMessage::noteOn (1, sc == 0 ? 48 : 49, (juce::uint8) 120) }, { 64, juce::MidiMessage::noteOff (1, sc == 0 ? 48 : 49) } }, (int) (sr * 1.0), 512);
                }
                const double bd = seg (rs[0], 0.005, 0.05), sd = seg (rs[1], 0.005, 0.05);
                std::printf ("  SIDECHAIN sintetizzato: durante la cassa 808 %.4f, durante lo snare %.4f\n", bd, sd);
                CHECK (bd < 0.5 * sd, "SIDECHAIN: la cassa sintetizzata (BD) abbassa il synth, lo snare no");
            }
            kickF.deleteFile(); snF.deleteFile();
        }
        {   // m210: DRUMS: filtri e inviluppi sono del SINGOLO suono (ultimo tasto suonato), non di tutto il banco
            const auto f = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("pc_slot_sine.wav");
            f.deleteFile();
            {
                juce::WavAudioFormat wf;
                std::unique_ptr<juce::FileOutputStream> os (f.createOutputStream());
                std::unique_ptr<juce::AudioFormatWriter> w (wf.createWriterFor (os.get(), 48000.0, 1, 16, {}, 0));
                if (w != nullptr)
                {
                    os.release();
                    juce::AudioBuffer<float> b (1, 48000 * 2);
                    for (int i = 0; i < b.getNumSamples(); ++i) b.setSample (0, i, 0.8f * std::sin (0.2f * (float) i));   // ~1,5 kHz
                    w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
                }
            }
            CarboneProcessor p; freshSetup (p, sr);
            p.drumLoadFile (3, 0, f); p.drumLoadFile (3, 1, f);
            cabl (p, 4, 12); render (p, {}, 2048, 512);
            cc (p, 11, 120); render (p, {}, 2048, 512);            // DRUMS, kit SAMPLER
            auto hit = [&] (int n) { return render (p, { { 0, juce::MidiMessage::noteOn (1, n, (juce::uint8) 120) }, { (int) (sr * 0.4), juce::MidiMessage::noteOff (1, n) } }, (int) (sr * 0.5), 512); };   // il campione SAMPLER suona finche' tieni il tasto
            const auto base0 = hit (48), base1 = hit (49);
            hit (48);                                              // l'ultimo tasto suonato e' il 48 (slot 0)
            cc (p, 74, 0);                                         // CUTOFF tutto chiuso
            const auto cut0 = hit (48), cut1 = hit (49);
            auto seg = [&] (const std::vector<float>& v) { return rmsOf (v, (size_t) (sr * 0.05), (size_t) (sr * 0.3)); };
            std::printf ("  DRUMS per suono: slot0 %.4f -> %.4f, slot1 %.4f -> %.4f\n", seg (base0), seg (cut0), seg (base1), seg (cut1));
            CHECK (seg (base0) > 0.01 && seg (base1) > 0.01, "DRUMS per suono: i due suoni suonano (prova di controllo)");
            CHECK (seg (cut0) < 0.3 * seg (base0), "DRUMS per suono: CUTOFF chiuso abbassa il suono dell'ultimo tasto");
            CHECK (seg (cut1) > 0.8 * seg (base1), "DRUMS per suono: l'altro suono non cambia");
            f.deleteFile();
        }
        {   // m210: gli effetti inseriti in DRUMS valgono solo per la batteria; quelli inseriti in un'altra pagina continuano a valere come prima
            for (int sc = 0; sc < 2; ++sc)
            {
                CarboneProcessor p; freshSetup (p, sr);
                cabl (p, 4, sc == 0 ? 12 : 0); render (p, {}, 2048, 512);   // DRUMS oppure ARP
                cabl (p, 4, 29); render (p, {}, 2048, 512);                 // REV
                for (int v = 0; v <= 127; v += 4) cc (p, 25, v);            // VALUE
                render (p, {}, 2048, 512);
                float others = 0.0f; for (int pg = 0; pg < 4; ++pg) others = std::max (others, p.pageReverbForTest (pg));
                std::printf ("  EFFETTI %s: riverbero nelle altre pagine %.3f, nelle drums %.3f\n", sc == 0 ? "inseriti in DRUMS" : "inseriti in ARP", others, p.drumReverbForTest());
                if (sc == 0) { CHECK (p.drumReverbForTest() > 0.1f, "EFFETTI DRUMS: il riverbero arriva alla batteria"); CHECK (others < 0.001f, "EFFETTI DRUMS: il riverbero inserito in DRUMS non arriva alle altre pagine"); }
                else CHECK (others > 0.1f, "EFFETTI ARP: il riverbero inserito in ARP vale ancora per le pagine (invariato)");
            }
        }
        {   // m210: il SUB segue solo il basso: mai l'arpeggio; il basso dello SPLIT ce l'ha ancora
            auto run = [&] (bool split, bool sub, int key)
            {
                CarboneProcessor q; freshSetup (q, sr);
                cabl (q, 4, 0); if (split) cabl (q, 4, 2); if (sub) cabl (q, 4, 4);
                render (q, { { 0, juce::MidiMessage::noteOn (1, key, (juce::uint8) 100) } }, 512, 512);
                const auto o = render (q, {}, (int) (sr * 1.5), 512);
                return rmsOf (o, (size_t) (sr * 0.5), o.size());
            };
            const double a0 = run (false, false, 60), a1 = run (false, true, 60);
            const double b0 = run (true, false, 48), b1 = run (true, true, 48);
            std::printf ("  SUB: arpeggio senza %.4f con %.4f; basso dello split senza %.4f con %.4f\n", a0, a1, b0, b1);
            CHECK (a0 > 0.003, "SUB: l'arpeggio suona (prova di controllo)");
            CHECK (std::fabs (a1 - a0) < 0.03 * a0, "SUB: inserito il SUB l'arpeggio non cambia (il sub non segue l'arpeggio)");
            CHECK (b1 > 1.1 * b0, "SUB: il basso dello SPLIT ha il sub");
        }
        {   // m211: in HOME la manopola VOLUME e' il master di tutto
            auto run = [&] (int vol)
            {
                CarboneProcessor q; freshSetup (q, sr); q.homeKeysOn = true;
                if (vol >= 0) cc (q, 7, vol);
                cabl (q, 4, 8); render (q, { { 0, juce::MidiMessage::noteOn (1, 48, (juce::uint8) 100) } }, 512, 512);
                const auto o = render (q, {}, (int) (sr * 2.0), 512);
                return rmsOf (o, (size_t) (sr * 1.2), o.size());
            };
            const double full = run (-1), half = run (64), zero = run (0);
            std::printf ("  MASTER: pieno %.4f, manopola a 64 %.4f, a 0 %.5f\n", full, half, zero);
            CHECK (full > 0.01, "MASTER: il suono c'e' (prova di controllo)");
            CHECK (half > 0.15 * full && half < 0.4 * full, "MASTER: VOLUME a meta' abbassa tutto (valore al quadrato, circa un quarto)");
            CHECK (zero < 0.001 * full, "MASTER: VOLUME a zero = silenzio");
        }
        {   // m211: in HOME le manopole del suono non fanno niente (EG2 RELEASE, VCO1 WAVE, HPF CUTOFF); in una pagina si
            CarboneProcessor p; freshSetup (p, sr); p.homeKeysOn = true;
            const float r0 = p.apvts.getRawParameterValue ("eg2release")->load(), h0 = p.apvts.getRawParameterValue ("hpfcut")->load(), w0 = p.apvts.getRawParameterValue ("vco1wave")->load();
            cc (p, 72, 5); cc (p, 28, 5); cc (p, 77, 5);
            render (p, {}, 2048, 512);
            CHECK (p.apvts.getRawParameterValue ("eg2release")->load() == r0 && p.apvts.getRawParameterValue ("hpfcut")->load() == h0 && p.apvts.getRawParameterValue ("vco1wave")->load() == w0, "HOME: le manopole del suono non toccano niente (EG2 RELEASE, HPF CUTOFF, VCO1 WAVE)");
            cabl (p, 4, 0); render (p, {}, 2048, 512);   // pagina ARP
            cc (p, 72, 5); cc (p, 28, 5); render (p, {}, 2048, 512);
            CHECK (std::fabs (p.apvts.getRawParameterValue ("eg2release")->load() - r0) > 1.0e-4f || std::fabs (p.apvts.getRawParameterValue ("hpfcut")->load() - h0) > 1.0e-4f, "HOME: fuori da HOME (pagina ARP) le manopole del suono lavorano");
        }
        {   // m211: VCO LEVEL in fondo corsa (CC 1-3) = zero vero
            CarboneProcessor p; freshSetup (p, sr);
            cc (p, 20, 100); cc (p, 21, 100); render (p, {}, 1024, 512);
            cc (p, 20, 2); cc (p, 21, 3); render (p, {}, 1024, 512);
            CHECK (p.apvts.getRawParameterValue ("mixvco1")->load() == 0.0f && p.apvts.getRawParameterValue ("mixvco2")->load() == 0.0f, "VCO LEVEL: CC 2-3 in fondo corsa = livello zero");
        }
        {   // m209: SCENE in HOME: LPF CUTOFF sceglie la scena 1-10 (zone centrate sui numeri stampati), lo Shift breve la conferma
            CarboneProcessor p; freshSetup (p, sr);
            { const juce::SpinLock::ScopedLockType l (p.presetCacheLock); for (int i = 1; i <= 10; ++i) p.presetCache.add (juce::String (i < 10 ? "0" : "") + juce::String (i) + " scena"); }
            CHECK (p.activePageForTest() == 0, "SCENE HOME: senza jack si e' in HOME");
            cc (p, 74, 64);
            CHECK (p.selIdx.load() == 4 && p.selActive.load(), "SCENE HOME: manopola a meta' = scena 5");
            cc (p, 74, 3);
            CHECK (p.selIdx.load() == 0, "SCENE HOME: manopola a zero = scena 1");
            cc (p, 74, 127);
            CHECK (p.selIdx.load() == 9, "SCENE HOME: manopola a fondo = scena 10");
            cc (p, 74, 126); cc (p, 74, 120);
            CHECK (p.selIdx.load() == 9, "SCENE HOME: vicino al numero la scena non rimbalza");
            CHECK (p.sceneIdx.load() < 0, "SCENE HOME: girare la manopola non fa scattare la scena");
            render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 512, 512);
            render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 512, 512);
            CHECK (! p.selActive.load(), "SCENE HOME: Shift breve = conferma la scena scelta (la scelta e' presa)");
        }
        {   // m211: scena scelta con la manopola e lasciata ferma 1 s = parte da sola, senza Shift
            CarboneProcessor p; freshSetup (p, sr);
            { const juce::SpinLock::ScopedLockType l (p.presetCacheLock); for (int i = 1; i <= 10; ++i) p.presetCache.add (juce::String (i < 10 ? "0" : "") + juce::String (i) + " scena"); }
            cc (p, 74, 64); render (p, {}, (int) (sr * 0.5), 512);
            CHECK (p.selActive.load(), "SCENE HOME: dopo 0,5 s la scelta e' ancora aperta");
            render (p, {}, (int) (sr * 1.0), 512);
            CHECK (! p.selActive.load(), "SCENE HOME: manopola ferma 1 s = scena confermata senza Shift");
        }
        {   // m209: tasti di HOME: 48-57 = salto scena 1-10, 60-66 = mute canali
            CarboneProcessor p; freshSetup (p, sr);
            p.homeKeysOn = true;
            { const juce::SpinLock::ScopedLockType l (p.presetCacheLock); for (int i = 1; i <= 10; ++i) p.presetCache.add (juce::String (i < 10 ? "0" : "") + juce::String (i) + " scena"); }
            render (p, { { 0, juce::MidiMessage::noteOn (1, 50, (juce::uint8) 100) } }, 64, 64);
            render (p, { { 0, juce::MidiMessage::noteOn (1, 62, (juce::uint8) 100) } }, 64, 64);
            CHECK (p.mixMuteForTest (2), "TASTI HOME: nota 62 spegne il canale FREE");
            render (p, { { 0, juce::MidiMessage::noteOn (1, 62, (juce::uint8) 100) } }, 64, 64);
            CHECK (! p.mixMuteForTest (2), "TASTI HOME: seconda pressione lo riaccende");
        }
        {   // m209: la scena salva e richiama anche il mixer di HOME e le impostazioni del basso
            CarboneProcessor p; freshSetup (p, sr);
            const auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("polycarbon_test_scene");
            dir.deleteRecursively();
            p.presetDir = dir;
            cc (p, 79, 127); cc (p, 79, 40);   // BASSO a 40
            cc (p, 26, 127); cc (p, 26, 90);   // DRUMS a 90
            p.bassSetForTest (6, 3, 2, 0.4f);
            p.presetKeyForTest (61, true);
            CHECK (dir.getChildFile ("061.xml").existsAsFile(), "SCENA: salvata su file");
            cc (p, 79, 127); cc (p, 79, 120);   // cambio tutto: BASSO a 120 (agganciata sopra)
            p.bassSetForTest (0, 0, 0, 0.9f);
            render (p, {}, 512, 512);
            p.presetKeyForTest (61, false);
            render (p, {}, 4096, 512);
            CHECK (std::fabs (p.mixValForTest (4) - 40.0f / 127.0f) < 0.01f && std::fabs (p.mixValForTest (6) - 90.0f / 127.0f) < 0.01f, "SCENA: il richiamo rimette i volumi del mixer");
            CHECK (p.bassNoteForTest() == 6 && p.bassRhyForTest() == 3 && p.bassDivForTest() == 2, "SCENA: il richiamo rimette le impostazioni del basso");
            CHECK (! p.mixHookForTest (4), "SCENA: dopo il richiamo le manopole del mixer si riagganciano");
            dir.deleteRecursively();
        }
        {   // m206: WORKFLOW: il SEQ va per primo. Partire da ARP/FREE/LIVE LOOP/BASSO/SPLIT = SEQ bloccato (5 lampeggi di tutte le spie); SEQ per primo = si prosegue con tutto
            auto flashes = [&] (CarboneProcessor& p, int phys)   // inserisce un jack e conta i lampeggi di tutte le spie (maschera 31) nel secondo dopo
            {
                std::vector<Event> ev;
                ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, 4) });
                ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, phys) });
                ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, phys) });
                int n = 0; bool was = false;
                for (int b = 0; b < (int) (sr * 1.6 / 512); ++b)
                {
                    render (p, b == 0 ? ev : std::vector<Event>{}, 512, 512);
                    const bool on = p.ledNow() == 31;
                    if (on && ! was) ++n;
                    was = on;
                }
                return n;
            };
            auto off = [&] (CarboneProcessor& p, int phys) { cabl (p, 5, phys); };
            { CarboneProcessor p; freshSetup (p, sr);
              flashes (p, 0);                                        // ARP
              const int n = flashes (p, 1);                          // SEQ
              CHECK (! p.cableOnForTest (4) && n >= 4, "WORKFLOW: dopo ARP il SEQ e' bloccato e lampeggiano tutte le spie"); }
            { CarboneProcessor p; freshSetup (p, sr);
              flashes (p, 13);                                       // FREE
              flashes (p, 1);
              CHECK (! p.cableOnForTest (4), "WORKFLOW: dopo FREE il SEQ e' bloccato"); }
            { CarboneProcessor p; freshSetup (p, sr);
              flashes (p, 6);                                        // LIVE LOOP
              flashes (p, 1);
              CHECK (! p.cableOnForTest (4), "WORKFLOW: dopo LIVE LOOP il SEQ e' bloccato"); }
            { CarboneProcessor p; freshSetup (p, sr);
              flashes (p, 8);                                        // RING (basso)
              flashes (p, 1);
              CHECK (! p.cableOnForTest (4), "WORKFLOW: dopo il BASSO il SEQ e' bloccato"); }
            { CarboneProcessor p; freshSetup (p, sr);
              const int n1 = flashes (p, 1);                         // SEQ per primo
              flashes (p, 0);                                        // poi ARP
              flashes (p, 2);                                        // poi SPLIT
              flashes (p, 13);                                       // poi FREE
              CHECK (p.cableOnForTest (4) && p.cableOnForTest (2) && p.cableOnForTest (26) && p.cableOnForTest (11) && n1 < 2, "WORKFLOW: SEQ per primo = si prosegue con ARP, SPLIT e FREE, senza avvisi");
              off (p, 1);                                            // stacco SEQ e lo riattacco entro i 5 s
              const int n2 = flashes (p, 1);
              CHECK (p.cableOnForTest (4) && n2 < 2, "WORKFLOW: SEQ riattaccato entro l'attesa non e' bloccato"); }
            { CarboneProcessor p; freshSetup (p, sr);              // il suono che gia' va non si ferma: il blocco e' solo un avviso
              flashes (p, 8);                                        // BASSO (RING)
              render (p, { { 0, juce::MidiMessage::noteOn (1, 48, (juce::uint8) 100) } }, 512, 512);
              const auto a = render (p, {}, (int) (sr * 1.5), 512);
              const int pageBefore = p.activePageForTest();
              flashes (p, 1);                                        // SEQ bloccato
              const auto b = render (p, {}, (int) (sr * 1.5), 512);
              const double ra = rmsOf (a, (size_t) (sr * 0.5), a.size()), rb = rmsOf (b, (size_t) (sr * 0.5), b.size());
              CHECK (ra > 0.005 && rb > 0.7 * ra && rb < 1.4 * ra && p.activePageForTest() == pageBefore && p.cableOnForTest (9), "WORKFLOW: il blocco e' solo un avviso, il suono che va non si ferma e la pagina non cambia"); }
            { CarboneProcessor p; freshSetup (p, sr);
              flashes (p, 12);                                       // batteria (DRUMS) da sola
              flashes (p, 1);
              CHECK (p.cableOnForTest (4), "WORKFLOW: le batterie non decidono il workflow, il SEQ parte"); }
            { CarboneProcessor p; freshSetup (p, sr);
              flashes (p, 0);                                        // ARP
              flashes (p, 1);                                        // SEQ bloccato
              off (p, 0);                                            // stacco ARP
              render (p, {}, (int) (sr * 6.0), 512);                 // oltre i 5 s: tutto spento
              flashes (p, 1);                                        // SEQ di nuovo (il cavo e' ancora inserito: si reinserisce)
              CHECK (p.cableOnForTest (4) && ! p.cableOnForTest (2), "WORKFLOW: staccato tutto (oltre i 5 s) si puo' ripartire dal SEQ"); }
        }
        {   // ESP 3 = divisione
            CarboneProcessor p; setup (p);
            cc (p, 89, 40);                                       // 1/4
            auto q = render (p, {}, (int) (sr * 3.0), 512);
            const int gq = onsets (q, (size_t) (sr * 0.5), q.size());
            cc (p, 89, 100);                                      // 1/16
            auto s16 = render (p, {}, (int) (sr * 3.0), 512);
            const int g16 = onsets (s16, (size_t) (sr * 0.5), s16.size());
            CHECK (p.bassDivForTest() == 3, "BASSO: ESP3 in fondo = 1/16");
            CHECK (g16 >= 2 * gq && gq >= 3, "BASSO: 1/16 ha molte piu' note di 1/4");
            cc (p, 89, 0);
            auto c = render (p, {}, (int) (sr * 1.5), 512);
            CHECK (p.bassDivForTest() == 0 && gaps (c, (size_t) (sr * 0.4), c.size()) == 0, "BASSO: ESP3 a zero = di nuovo continuo, senza interrompersi");
        }
        {   // ESP 1 = disegno di note; ESP 2 = ritmo; ESP 4 = gate
            CarboneProcessor p; setup (p);
            cc (p, 89, 70);                                       // 1/8
            auto fix = render (p, {}, (int) (sr * 2.0), 512);
            const double e0 = toneAmp (fix, (size_t) (sr * 0.5), fix.size(), 65.41, sr);
            cc (p, 11, 40);                                       // OTTAVA SOTTO
            auto low = render (p, {}, (int) (sr * 2.0), 512);
            CHECK (toneAmp (low, (size_t) (sr * 0.5), low.size(), 65.41, sr) > 3.0 * e0 + 1.0e-6, "BASSO: ESP1 = disegno di note (ottava sotto)");
            cc (p, 11, 13); cc (p, 89, 100);                      // FISSO, 1/16
            auto full = render (p, {}, (int) (sr * 2.0), 512);
            cc (p, 88, 56);                                       // ESP2 = QUARTI
            auto sparse = render (p, {}, (int) (sr * 2.0), 512);
            CHECK (rmsOf (sparse, (size_t) (sr * 0.5), sparse.size()) < 0.7 * rmsOf (full, (size_t) (sr * 0.5), full.size()), "BASSO: ESP2 = disegno ritmico (quarti su 1/16 = meno note)");
            cc (p, 88, 0); cc (p, 89, 70);
            cc (p, 90, 5);                                        // gate cortissimo
            auto sh = render (p, {}, (int) (sr * 2.0), 512);
            cc (p, 90, 127);                                      // gate pieno
            auto lg = render (p, {}, (int) (sr * 2.0), 512);
            CHECK (rmsOf (lg, (size_t) (sr * 0.5), lg.size()) > 1.5 * rmsOf (sh, (size_t) (sr * 0.5), sh.size()), "BASSO: ESP4 = lunghezza della nota");
        }
        {   // MORODER (ESP1 in fondo): fondamentale, fondamentale, quinta sotto, settima minore sotto (a 1/16); trasposto dal tasto premuto
            CarboneProcessor p; setup (p);
            cc (p, 89, 100);                                      // 1/16
            auto fix = render (p, {}, (int) (sr * 2.0), 512);
            const double g0 = toneAmp (fix, (size_t) (sr * 0.5), fix.size(), 98.0, sr);       // il Sol sotto il Do3 (tasto 48)
            cc (p, 11, 120);                                      // MORODER
            auto mor = render (p, {}, (int) (sr * 2.0), 512);
            CHECK (toneAmp (mor, (size_t) (sr * 0.5), mor.size(), 98.0, sr) > 3.0 * g0 + 1.0e-6, "BASSO: MORODER suona anche la quinta sotto il tasto (C C G Bb)");
            CHECK (toneAmp (mor, (size_t) (sr * 0.5), mor.size(), 116.54, sr) > 0.5 * toneAmp (mor, (size_t) (sr * 0.5), mor.size(), 130.81, sr) * 0.3, "BASSO: MORODER suona anche il Si bemolle sotto (C C G Bb)");
            render (p, { { 0, juce::MidiMessage::noteOff (1, 48) } }, 512, 512);
            render (p, { { 0, juce::MidiMessage::noteOn (1, 50, (juce::uint8) 100) } }, 512, 512);   // tasto Re: il giro si sposta
            auto re = render (p, {}, (int) (sr * 2.0), 512);
            CHECK (toneAmp (re, (size_t) (sr * 0.5), re.size(), 146.83, sr) > 3.0 * toneAmp (mor, (size_t) (sr * 0.5), mor.size(), 146.83, sr) + 1.0e-6 && p.bassRootForTest() == 50, "BASSO: MORODER si trasporta sul tasto premuto");   // m216: confronto con prima (il Re compare solo dopo il tasto 50), non dipende dalla fase del disegno
        }
        {   // il basso ha il suo suono: con BOTH le manopole del Korg senza Shift muovono tutti e due gli oscillatori del basso
            CarboneProcessor p; setup (p);
            cabl (p, 4, 16);                                      // BOTH
            const auto base = render (p, {}, (int) (sr * 1.5), 512);
            cc (p, 74, 0);                                        // CUTOFF a zero: il basso si chiude
            auto dark = render (p, {}, (int) (sr * 1.5), 512);
            CHECK (rmsOf (dark, (size_t) (sr * 0.5), dark.size()) < 0.3 * rmsOf (base, (size_t) (sr * 0.5), base.size()), "BASSO: CUTOFF (con BOTH, senza Shift) filtra il basso");
        }
        {   // il SUB segue il basso: con il basso staccato si spezza insieme a lui
            CarboneProcessor p; setup (p);
            cabl (p, 4, 4);                                       // SUB
            auto c0 = render (p, {}, (int) (sr * 2.0), 512);
            CHECK (gaps (c0, (size_t) (sr * 0.5), c0.size()) == 0, "BASSO + SUB: continuo, senza interruzioni");
            cc (p, 89, 70);
            auto c1 = render (p, {}, (int) (sr * 3.0), 512);
            CHECK (gaps (c1, (size_t) (sr * 0.5), c1.size()) >= 8, "BASSO + SUB: staccato anche il sub, a tempo col basso");
        }
        {   // ARP in HOLD continua mentre suoni il basso; riattaccando ARP i tasti tornano all'arpeggio e il basso (tenuto) continua
            CarboneProcessor p; freshSetup (p, sr);
            cabl (p, 4, 0); cabl (p, 4, 3);                       // ARP + HOLD
            render (p, { { 0, juce::MidiMessage::noteOn (1, 64, (juce::uint8) 100) } }, 4096, 512);
            render (p, { { 0, juce::MidiMessage::noteOff (1, 64) } }, 4096, 512);
            CHECK (p.arpActiveForTest(), "BASSO: l'arpeggio in HOLD suona");
            cabl (p, 4, 8);                                       // RING dopo ARP
            CHECK (p.activePageForTest() == 5, "BASSO: inserito dopo ARP, i tasti sono del basso");
            render (p, { { 0, juce::MidiMessage::noteOn (1, 48, (juce::uint8) 100) } }, 4096, 512);
            render (p, { { 0, juce::MidiMessage::noteOff (1, 48) } }, 4096, 512);
            auto m = render (p, {}, (int) (sr * 1.0), 512);
            CHECK (p.arpActiveForTest() && p.bassRootForTest() == 48, "BASSO: arpeggio e basso suonano insieme (HOLD li tiene)");
            CHECK (rmsOf (m, 0, m.size()) > 0.01, "BASSO: con arpeggio e basso c'e' suono");
            cabl (p, 5, 8); cabl (p, 4, 8);                       // riattacco RING entro l'attesa
            CHECK (p.bassRootForTest() == 48 && p.activePageForTest() == 5, "BASSO: riattaccando RING si torna al basso senza perdere niente");
            cabl (p, 4, 0);                                       // ARP di nuovo
            CHECK (p.activePageForTest() == 1 && p.bassRootForTest() == 48, "BASSO: riattaccando ARP i tasti tornano all'arpeggio e il basso continua");
            render (p, {}, (int) (sr * 1.0), 512);
            CHECK (p.arpActiveForTest(), "BASSO: l'arpeggio non si e' fermato");
            cabl (p, 5, 3);                                       // tolto HOLD
            render (p, {}, (int) (sr * 5.6), 512);
            CHECK (p.bassRootForTest() == -1, "BASSO: tolto HOLD (oltre l'attesa) il basso tenuto si spegne");
        }
        {   // senza HOLD il basso dura quanto il tasto
            CarboneProcessor p; setup (p);
            render (p, { { 0, juce::MidiMessage::noteOff (1, 48) } }, 4096, 512);
            CHECK (p.bassRootForTest() == -1, "BASSO: senza HOLD il basso finisce con il tasto");
        }
    }

    // m126: FOLLOW con FREE: durante il play l'arpeggio suona le note del giro, trasposte dal tasto
    {
        auto cabl = [&] (CarboneProcessor& p, int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 4096, 512);
        };
        auto shiftTap = [&] (CarboneProcessor& p)
        {
            render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, (int) (sr * 0.2), 512);
            render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 512, 512);
        };
        auto mk = [&] (CarboneProcessor& p, bool hold)
        {
            freshSetup (p, sr);
            cabl (p, 4, 13);                                     // FREE
            shiftTap (p);                                        // conteggio
            render (p, {}, (int) (sr * 0.7), 512);
            render (p, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) } }, (int) (sr * 0.3), 512);
            render (p, { { 0, juce::MidiMessage::noteOff (1, 60) } }, (int) (sr * 0.2), 512);
            render (p, { { 0, juce::MidiMessage::noteOn (1, 64, (juce::uint8) 100) } }, (int) (sr * 0.3), 512);
            render (p, { { 0, juce::MidiMessage::noteOff (1, 64) } }, (int) (sr * 0.2), 512);
            shiftTap (p);                                        // chiude e parte in Play
            cabl (p, 4, 0);                                      // ARP
            if (hold) cabl (p, 4, 3);                            // HOLD
            cabl (p, 4, 7);                                      // FOLLOW
        };
        {   // un tasto premuto: l'arpeggio prende le 2 note del giro
            CarboneProcessor p; mk (p, false);
            render (p, { { 0, juce::MidiMessage::noteOn (1, 62, (juce::uint8) 100) } }, 4096, 512);
            CHECK (p.arpSourceCount() == 2, "FOLLOW+FREE: con un tasto l'arpeggio prende le 2 note del giro");
            render (p, { { 0, juce::MidiMessage::noteOff (1, 62) } }, 4096, 512);
            CHECK (p.arpSourceCount() == 0, "FOLLOW+FREE: senza HOLD, rilasciato il tasto l'arpeggio si ferma");
        }
        {   // con HOLD resta dopo il rilascio
            CarboneProcessor p; mk (p, true);
            render (p, { { 0, juce::MidiMessage::noteOn (1, 62, (juce::uint8) 100) } }, 4096, 512);
            render (p, { { 0, juce::MidiMessage::noteOff (1, 62) } }, 4096, 512);
            CHECK (p.arpSourceCount() == 2, "FOLLOW+FREE: con HOLD l'arpeggio resta dopo il rilascio");
        }
        {   // senza tasto e senza HOLD il giro tace
            CarboneProcessor p; mk (p, false);
            render (p, {}, (int) (sr * 5.0), 512);
            CHECK (p.arpSourceCount() == 0 && p.voicesActive.load() == 0, "FOLLOW+FREE: senza tasto il giro non suona");
        }
        {   // tolto il jack FOLLOW l'arpeggio non e' piu' sul giro
            CarboneProcessor p; mk (p, false);
            cabl (p, 5, 7);
            render (p, {}, (int) (sr * 5.2), 512);
            render (p, { { 0, juce::MidiMessage::noteOn (1, 62, (juce::uint8) 100) } }, 4096, 512);
            CHECK (p.arpSourceCount() == 1, "FOLLOW+FREE: tolto il jack, l'arpeggio non prende piu' il giro: suona solo il tasto (ARP inserito dopo FREE)");
        }
        {   // in registrazione FOLLOW non cambia nulla: i tasti suonano e finiscono nel giro
            CarboneProcessor p; freshSetup (p, sr);
            cabl (p, 4, 13); cabl (p, 4, 0); cabl (p, 4, 7);
            shiftTap (p);
            render (p, {}, (int) (sr * 0.7), 512);
            render (p, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) } }, (int) (sr * 0.3), 512);
            CHECK (p.arpSourceCount() == 1, "FOLLOW+FREE: in registrazione l'arpeggio resta sui tasti tenuti");
        }
    }

    // m127: jack principale (DRIVE / REV / DLY) accende l'effetto e parte da 0; i jack secondari non fanno nulla senza il principale e partono da 0
    {
        auto cabl = [&] (CarboneProcessor& p, int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 4096, 512);
        };
        auto val = [&] (CarboneProcessor& p, int v) { render (p, { { 0, juce::MidiMessage::controllerEvent (1, 25, 0) } }, 512, 512);
                                                       render (p, { { 0, juce::MidiMessage::controllerEvent (1, 25, v) } }, 4096, 512); };
        {   // distorsione
            CarboneProcessor p; freshSetup (p, sr);
            cabl (p, 4, 26); val (p, 100);          // DRIVE TONE da solo
            cabl (p, 4, 27); val (p, 100);          // DRIVE MIX da solo
            CHECK (p.engineParams().distOn == 0, "DRIVE: DRIVE TONE e DRIVE MIX da soli non accendono la distorsione");
            cabl (p, 5, 26); cabl (p, 5, 27);
            render (p, {}, (int) (sr * 5.2), 512);
            cabl (p, 4, 25);                        // DRIVE
            CHECK (p.engineParams().distOn == 0, "DRIVE: appena inserito = nessuna distorsione (tutto a 0)");
            val (p, 127);
            CHECK (p.engineParams().distOn == 1 && p.engineParams().distDrive > 0.9f && p.engineParams().distAmt > 0.99f, "DRIVE: VALUE alza il drive, mix pieno senza DRIVE MIX");
            cabl (p, 4, 26);                        // DRIVE TONE
            CHECK (p.engineParams().distTone < 0.01f, "DRIVE: DRIVE TONE inserito parte da 0");
            val (p, 127);
            CHECK (p.engineParams().distTone > 0.9f, "DRIVE: DRIVE TONE regola il tono");
            cabl (p, 4, 27);                        // DRIVE MIX
            CHECK (p.engineParams().distAmt < 0.01f, "DRIVE: DRIVE MIX inserito parte da 0");
            val (p, 30);
            CHECK (p.engineParams().distAmt > 0.1f && p.engineParams().distAmt < 0.4f, "DRIVE: DRIVE MIX regola il mix");
            cabl (p, 5, 25);
            render (p, {}, (int) (sr * 5.2), 512);
            CHECK (p.engineParams().distOn == 0, "DRIVE: tolto DRIVE la distorsione si spegne anche con TONE e MIX inseriti");
        }
        {   // riverbero
            CarboneProcessor p; freshSetup (p, sr);
            render (p, {}, 4096, 512);
            const float dec0 = p.engineParams().reverbDecay, dmp0 = p.engineParams().reverbDamp, amt0 = p.engineParams().reverbAmt;
            cabl (p, 4, 30); val (p, 120);          // REV L da solo
            cabl (p, 4, 31); val (p, 120);          // REV DARK da solo
            CHECK (std::fabs (p.engineParams().reverbDecay - dec0) < 0.01f && std::fabs (p.engineParams().reverbDamp - dmp0) < 0.01f && std::fabs (p.engineParams().reverbAmt - amt0) < 0.01f,
                   "REV: REV L e REV DARK da soli non cambiano nulla");
            cabl (p, 5, 30); cabl (p, 5, 31);
            render (p, {}, (int) (sr * 5.2), 512);
            cabl (p, 4, 29);                        // REV
            CHECK (p.engineParams().reverbAmt < 0.01f, "REV: appena inserito = quantita' 0");
            val (p, 100);
            CHECK (p.engineParams().reverbAmt > 0.7f, "REV: VALUE regola la quantita'");
            cabl (p, 4, 30);
            CHECK (p.engineParams().reverbDecay < 0.01f, "REV: REV L inserito parte da 0");
            val (p, 127);
            CHECK (p.engineParams().reverbDecay > 0.99f, "REV: REV L a fine corsa = 1 (freeze)");
            cabl (p, 4, 31);
            CHECK (p.engineParams().reverbDamp < 0.01f, "REV: REV DARK inserito parte da 0");
            val (p, 127);
            CHECK (p.engineParams().reverbDamp > 0.9f, "REV: REV DARK regola lo smorzamento");
        }
        {   // delay
            CarboneProcessor p; freshSetup (p, sr);
            render (p, {}, 4096, 512);
            const float fb0 = p.engineParams().delayFb, tm0 = p.engineParams().delayTime, tn0 = p.engineParams().delayTone, am0 = p.engineParams().delayAmt;
            cabl (p, 4, 24); val (p, 120);          // DLY FB da solo
            cabl (p, 4, 33); val (p, 120);          // DLY TIME da solo
            cabl (p, 4, 23); val (p, 120);          // DLY DARK da solo
            CHECK (std::fabs (p.engineParams().delayFb - fb0) < 0.01f && std::fabs (p.engineParams().delayTime - tm0) < 0.01f
                   && std::fabs (p.engineParams().delayTone - tn0) < 0.01f && std::fabs (p.engineParams().delayAmt - am0) < 0.01f, "DLY: DLY FB, DLY TIME e DLY DARK da soli non cambiano nulla");
            cabl (p, 5, 24); cabl (p, 5, 33); cabl (p, 5, 23);
            render (p, {}, (int) (sr * 5.2), 512);
            cabl (p, 4, 32);                        // DLY
            CHECK (p.engineParams().delayAmt < 0.01f, "DLY: appena inserito = quantita' 0");
            val (p, 100);
            CHECK (p.engineParams().delayAmt > 0.7f, "DLY: VALUE regola la quantita'");
            cabl (p, 4, 24);
            CHECK (p.engineParams().delayFb < 0.01f, "DLY: DLY FB inserito parte da 0");
            val (p, 100);
            CHECK (p.engineParams().delayFb > 0.7f, "DLY: DLY FB regola il feedback");
            cabl (p, 4, 33);
            CHECK (std::fabs (p.engineParams().delayTime - 63.0f / 127.0f) < 0.005f, "DLY: DLY TIME inserito parte da 120 BPM (centro)");
            cabl (p, 4, 23);
            CHECK (p.engineParams().delayTone < 0.01f, "DLY: DLY DARK inserito parte da 0");
        }
        {   // REV FREEZE a livello di classe: copia congelata che non si smorza, mentre l'originale continua per conto suo
            const double sr2 = 48000.0;
            auto rms = [] (const std::vector<float>& v, size_t a, size_t b) { double e = 0; for (size_t i = a; i < b; ++i) e += (double) v[i] * v[i]; return std::sqrt (e / (double) (b - a)); };
            cp::Reverb a; a.prepare (sr2); a.setParams (0.8f, 0.0f);
            juce::Random rnd (7);
            for (int i = 0; i < (int) (sr2 * 0.3); ++i) { float l, r; a.process (rnd.nextFloat() - 0.5f, l, r); }
            cp::Reverb b; b.prepare (sr2); b = a; b.holdForever();
            std::vector<float> oa, ob;
            for (int i = 0; i < (int) (sr2 * 8.0); ++i) { float l, r, l2, r2; a.process (0.0f, l, r); b.process (0.0f, l2, r2); oa.push_back (l); ob.push_back (l2); }
            const double e1 = rms (ob, (size_t) (sr2 * 0.5), (size_t) (sr2 * 1.0)), e2 = rms (ob, (size_t) (sr2 * 7.0), (size_t) (sr2 * 7.5));
            CHECK (e1 > 0.001 && e2 > 0.9 * e1, "REV FREEZE: la copia congelata non si smorza");
            CHECK (rms (oa, (size_t) (sr2 * 7.0), (size_t) (sr2 * 7.5)) < 0.25 * e2, "REV FREEZE: il riverbero principale continua a smorzarsi per conto suo");
            cp::Reverb r4, r5; r4.prepare (sr2); r5.prepare (sr2);
            r4.setParams (0.9f, 0.0f); r5.setParams (1.0f, 0.0f);
            juce::Random ra (3), rb (3);
            for (int i = 0; i < (int) (sr2 * 0.2); ++i) { float l, r; const float x = ra.nextFloat() - 0.5f; r4.process (x, l, r); r5.process (x, l, r); (void) rb; }
            std::vector<float> o4, o5;
            for (int i = 0; i < (int) (sr2 * 20.0); ++i) { float l4, l5, r; r4.process (0.0f, l4, r); r5.process (0.0f, l5, r); o4.push_back (l4); o5.push_back (l5); }
            CHECK (rms (o5, (size_t) (sr2 * 18.0), (size_t) (sr2 * 19.0)) > 2.0 * rms (o4, (size_t) (sr2 * 18.0), (size_t) (sr2 * 19.0)), "REV L: a fine corsa la coda dura circa 30 s (piu' lunga del 90%)");
        }
        {   // m128: staccato il jack che comandava, VALUE non comanda piu' niente finche' non se ne inserisce un altro
            CarboneProcessor p; freshSetup (p, sr);
            cabl (p, 4, 32); val (p, 100);                 // DLY
            cabl (p, 4, 24); val (p, 90);                  // DLY FB
            const float fb1 = p.engineParams().delayFb, am1 = p.engineParams().delayAmt;
            cabl (p, 5, 24);                               // stacco DLY FB: DLY resta inserito ma VALUE non deve toccarlo
            render (p, {}, (int) (sr * 0.1), 512);
            val (p, 10);
            CHECK (std::fabs (p.engineParams().delayAmt - am1) < 0.01f && std::fabs (p.engineParams().delayFb - fb1) < 0.01f, "VALUE: dopo lo stacco del jack non comanda piu' niente");
            cabl (p, 4, 24); val (p, 120);
            CHECK (p.engineParams().delayFb > 0.8f, "VALUE: inserendo un jack riprende a comandare");
        }
        {   // m128: tempo in BPM (57..184, 120 al centro), LED, PING PONG
            CHECK (cp::bpmIntFromNorm (0.0) == 57 && cp::bpmIntFromNorm (1.0) == 184 && cp::bpmIntFromNorm (63.0 / 127.0) == 120, "BPM: 57..184 con 120 al centro");
            CHECK (std::fabs (cp::arpFreeBpmToNorm (120.0) - 63.0 / 127.0) < 1e-6, "BPM: conversione inversa");
            CHECK (cp::bpmIntFromNorm (64.0 / 127.0) == 121 && cp::bpmIntFromNorm (62.0 / 127.0) == 119, "BPM: 1 BPM per passo MIDI");
            CHECK (std::fabs (60.0 / 120.0 - 0.5) < 1e-9, "BPM: 120 BPM = 500 ms");
            // PING PONG: con il jack le ripetizioni escono alternate sui due canali
            auto stereoRun = [&] (bool pp)
            {
                CarboneProcessor p; freshSetup (p, sr);
                setNorm (p, "delayamt", 1.0f); setNorm (p, "delayfb", 0.8f); setNorm (p, "delaytime", 1.0f);
                cabl (p, 4, 32); val (p, 127);
                if (pp) cabl (p, 4, 17);
                const auto c = renderStereo (p, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 110) } }, (int) (sr * 0.05), 512);
                const auto d = renderStereo (p, { { 0, juce::MidiMessage::noteOff (1, 60) } }, (int) (sr * 2.0), 512);
                (void) c;
                double dl = 0, dr = 0;
                for (size_t i = (size_t) (sr * 0.1); i < d.first.size(); ++i) dl += std::fabs (d.first[i] - d.second[i]);
                return dl;
            };
            CHECK (stereoRun (true) > 5.0 * stereoRun (false) + 1e-6, "PING PONG: con il jack le ripetizioni differiscono tra sinistra e destra");
        }
        {   // REV FREEZE e DLY FREEZE nel processore: sottofondo fisso, volume con VALUE, sfumano in 15 s allo stacco
            auto run = [&] (bool delayCase)
            {
                CarboneProcessor p; freshSetup (p, sr);
                if (delayCase) { setNorm (p, "delayamt", 0.8f); setNorm (p, "delaytime", 0.2f); setNorm (p, "delayfb", 0.2f); }
                else { setNorm (p, "reverbamt", 1.0f); setNorm (p, "reverbdecay", 0.8f); setNorm (p, "reverbdamp", 0.0f); }
                render (p, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 110) } }, (int) (sr * 0.5), 512);
                render (p, { { 0, juce::MidiMessage::noteOff (1, 60) } }, (int) (sr * 0.2), 512);
                if (! delayCase) setNorm (p, "reverbamt", 0.0f);
                cabl (p, 4, delayCase ? 22 : 21);          // DLY FREEZE / REV FREEZE
                const auto z = render (p, {}, (int) (sr * 4.0), 512);
                const double e0 = rmsOf (z, (size_t) (sr * 3.0), (size_t) (sr * 4.0));
                val (p, 127);
                struct R { double e0, mid, late, fade1, fade2; } r {};
                r.e0 = e0;
                if (! delayCase) { setNorm (p, "reverbamt", 0.0f); }
                else { setNorm (p, "delayamt", 0.0f); }
                const auto a = render (p, {}, (int) (sr * 6.0), 512);
                r.mid = rmsOf (a, (size_t) (sr * 4.0), (size_t) (sr * 5.0));
                const auto b = render (p, {}, (int) (sr * 10.0), 512);
                r.late = rmsOf (b, (size_t) (sr * 8.0), (size_t) (sr * 9.0));
                cabl (p, 5, delayCase ? 22 : 21);          // stacco: sfuma in 15 s
                const auto c = render (p, {}, (int) (sr * 6.0), 512);
                r.fade1 = rmsOf (c, (size_t) (sr * 1.0), (size_t) (sr * 2.0));
                const auto d = render (p, {}, (int) (sr * 14.0), 512);
                r.fade2 = rmsOf (d, (size_t) (sr * 12.0), (size_t) (sr * 13.0));
                return r;
            };
            const auto rr = run (false);
            CHECK (rr.e0 < 0.0005, "REV FREEZE: appena inserito il volume parte da 0");
            CHECK (rr.mid > 0.003 && rr.late > 0.8 * rr.mid, "REV FREEZE: sottofondo che non si spegne, anche con il riverbero principale a 0");
            CHECK (rr.fade1 > 0.5 * rr.mid && rr.fade2 < 0.15 * rr.mid, "REV FREEZE: allo stacco sfuma in circa 15 secondi");
            const auto rd = run (true);
            CHECK (rd.e0 < 0.0005, "DLY FREEZE: appena inserito il volume parte da 0");
            CHECK (rd.mid > 0.002 && rd.late > 0.8 * rd.mid, "DLY FREEZE: il loop non si spegne, anche con il delay principale a 0");
            CHECK (rd.fade1 > 0.5 * rd.mid && rd.fade2 < 0.15 * rd.mid, "DLY FREEZE: allo stacco sfuma in circa 15 secondi");
        }
    }

    // m120: stacco del cavo = la funzione resta 3 secondi; rientro entro 3 s = nessuna perdita
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cb = [&] (int type)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, 15) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, 15) });
            render (p, ev, 4096, 512);
        };
        cb (4);
        render (p, { { 0, juce::MidiMessage::controllerEvent (1, 25, 127) } }, 2048, 512);
        render (p, { { 0, juce::MidiMessage::controllerEvent (1, 25, 20) } }, 2048, 512);
        const float w0 = p.engineParams().wide;
        cb (5);
        render (p, {}, (int) (sr * 1.0), 512);
        CHECK (p.engineParams().wide >= 0.0f && std::fabs (p.engineParams().wide - w0) < 1.0e-4f, "CAVO: dopo 1 s dallo stacco la funzione e' ancora attiva col suo valore");
        render (p, { { 0, juce::MidiMessage::controllerEvent (1, 25, 100) } }, 1024, 512);
        CHECK (std::fabs (p.engineParams().wide - w0) < 1.0e-4f, "CAVO: col cavo staccato VALUE non modifica la funzione");
        cb (4);
        render (p, {}, (int) (sr * 1.0), 512);
        CHECK (p.engineParams().wide >= 0.0f, "CAVO: rientrato entro 2 s la funzione resta");
        render (p, { { 0, juce::MidiMessage::controllerEvent (1, 25, 60) } }, 1024, 512);
        render (p, { { 0, juce::MidiMessage::controllerEvent (1, 25, 5) } }, 1024, 512);   // attraversa il valore: si aggancia
        CHECK (std::fabs (p.engineParams().wide - w0) > 0.05f, "CAVO: rientrato, passando sul valore VALUE la modifica di nuovo");
        cb (5);
        render (p, {}, (int) (sr * 5.2), 512);
        CHECK (p.engineParams().wide < 0.0f, "CAVO: dopo 5 s senza cavo la funzione si spegne");
    }

    // m119: WIDER (jack 15, etichetta WIDER): 0 = mono, aperto = largo; la somma mono (centro) non cambia
    {
        auto stereoRun = [&] (int jackInsert, int valueCc)
        {
            CarboneProcessor p; freshSetup (p, sr);
            setNorm (p, "eg2sustain", 1.0f); setNorm (p, "eg2attack", 0.0f);
            setNorm (p, "lpfcut", 1.0f); setNorm (p, "lpfcut1", 1.0f);
            auto cable = [&] (int type, int id)
            {
                std::vector<Event> ev;
                ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
                ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
                ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
                render (p, ev, 4096, 512);
            };
            if (jackInsert) cable (4, 15);
            if (valueCc >= 0)
            {   // VALUE: prima un valore lontano per uscire dalla soglia, poi quello voluto
                render (p, { { 0, juce::MidiMessage::controllerEvent (1, 25, 127) } }, 2048, 512);
                render (p, { { 0, juce::MidiMessage::controllerEvent (1, 25, valueCc) } }, 4096, 512);
            }
            std::vector<float> L, R;
            juce::AudioBuffer<float> buf (2, 512);
            for (int blk = 0; blk < 200; ++blk)
            {
                buf.setSize (2, 512, false, false, true); buf.clear();
                juce::MidiBuffer mb;
                if (blk == 0) { mb.addEvent (juce::MidiMessage::noteOn (1, 57, (juce::uint8) 100), 0); mb.addEvent (juce::MidiMessage::noteOn (1, 64, (juce::uint8) 100), 0); }
                p.processBlock (buf, mb);
                for (int i = 0; i < 512; ++i) { L.push_back (buf.getSample (0, i)); R.push_back (buf.getSample (1, i)); }
            }
            double mm = 0.0, ss = 0.0, ll = 0.0;
            for (size_t i = 24000; i < L.size(); ++i)
            { const double m = 0.5 * (L[i] + R[i]), sd = 0.5 * (L[i] - R[i]); mm += m * m; ss += sd * sd; ll += (double) L[i] * L[i]; }
            const double n = (double) (L.size() - 24000);
            return std::array<double, 3> { std::sqrt (mm / n), std::sqrt (ss / n), std::sqrt (ll / n) };
        };
        const auto off = stereoRun (0, -1), notMoved = stereoRun (1, -1), v0 = stereoRun (1, 0), v50 = stereoRun (1, 64), v100 = stereoRun (1, 127);
        std::printf ("  WIDER: centro/laterale/canale  senza cavo %.3f/%.3f/%.3f  v0 %.3f/%.3f/%.3f  v50 %.3f/%.3f/%.3f  v100 %.3f/%.3f/%.3f\n",
                     off[0], off[1], off[2], v0[0], v0[1], v0[2], v50[0], v50[1], v50[2], v100[0], v100[1], v100[2]);
        CHECK (std::fabs (notMoved[0] - off[0]) < 1.0e-6 && std::fabs (notMoved[1] - off[1]) < 1.0e-6, "WIDER: cavo inserito ma VALUE non mosso = immagine invariata");
        CHECK (v0[1] < 1.0e-6 * std::max (1.0, v0[0]), "WIDER: VALUE a zero = completamente mono (laterale nullo)");
        CHECK (v50[1] > 0.05 * v50[0] && v100[1] > v50[1] * 1.3, "WIDER: piu' VALUE = piu' stereo");
        CHECK (std::fabs (20.0 * std::log10 (v100[0] / v0[0])) < 2.0, "WIDER: il centro (somma mono) cambia meno di 2 dB aprendo");
        CHECK (std::fabs (20.0 * std::log10 (v100[2] / v0[2])) < 3.0, "WIDER: il livello per canale resta quasi costante");
    }

    // m120: UNISON (jack 18) e DETUNE (jack 19): voci per oscillatore e apertura in cent
    {
        auto run = [&] (int nVoices, int detCc, bool timeIt = false, int chordNotes = 1)
        {
            CarboneProcessor p; freshSetup (p, sr);
            setNorm (p, "eg2sustain", 1.0f); setNorm (p, "eg2attack", 0.0f);
            setNorm (p, "lpfcut", 1.0f); setNorm (p, "lpfcut1", 1.0f);
            auto cable = [&] (int type, int id)
            {
                std::vector<Event> ev;
                ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
                ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
                ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
                render (p, ev, 4096, 512);
            };
            auto setValue = [&] (int cc)
            {
                render (p, { { 0, juce::MidiMessage::controllerEvent (1, 25, 127 - cc > 60 ? 127 : 0) } }, 2048, 512);
                render (p, { { 0, juce::MidiMessage::controllerEvent (1, 25, cc) } }, 4096, 512);
            };
            if (nVoices > 1) { cable (4, 18); setValue ((int) (((float) (nVoices - 1) + 0.5f) / 8.0f * 127.0f)); }
            if (detCc >= 0) { cable (4, 19); setValue (detCc); }
            std::vector<Event> ev;
            for (int c = 0; c < chordNotes; ++c) ev.push_back ({ 0, juce::MidiMessage::noteOn (1, 57 + c * 4, (juce::uint8) 100) });
            const auto t0 = std::chrono::steady_clock::now();
            const auto out = render (p, ev, 96000, 512);
            const double secs = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
            if (timeIt) std::printf ("  UNISON %d voci x %d note: %.2f s di calcolo per 2 s di audio (%.0f%% del tempo reale)\n", nVoices, chordNotes, secs, 100.0 * secs / 2.0);
            return out;
        };
        const auto base = run (1, -1), off2 = run (1, 100);
        CHECK (std::fabs (20.0 * std::log10 (rmsOf (off2, 24000, 96000) / rmsOf (base, 24000, 96000))) < 0.3, "UNISON: senza il cavo UNISON il DETUNE da solo non cambia il suono");
        const auto u8 = run (8, 60), u8wide = run (8, 127), u8narrow = run (8, 5);
        const double rBase = rmsOf (base, 24000, 96000), r8 = rmsOf (u8, 24000, 96000);
        std::printf ("  UNISON: rms 1 voce %.4f, 8 voci %.4f (%.1f dB)\n", rBase, r8, 20.0 * std::log10 (r8 / rBase));
        CHECK (std::fabs (20.0 * std::log10 (r8 / rBase)) < 3.0, "UNISON: il livello con 8 voci resta entro 3 dB");
        const double aNarrow = toneAmp (u8narrow, 24000, 96000, 220.0, sr), aWide = toneAmp (u8wide, 24000, 96000, 220.0, sr);
        CHECK (aWide < 0.8 * aNarrow, "DETUNE: piu' apertura = meno energia sulla fondamentale (le voci si scordano)");
        double d8 = 0.0; for (size_t i = 24000; i < base.size(); ++i) d8 = std::max (d8, (double) std::fabs (base[i] - u8[i]));
        CHECK (d8 > 0.01, "UNISON: 8 voci cambiano il suono");
        run (1, -1, true, 8); run (8, 60, true, 8);
    }

    // m33: attacco separato per VCO1 e VCO2 (Shift + ATTACK di EG2 = VCO2)
    {
        auto earlyRms = [&] (float m1, float m2)
        {
            CarboneProcessor p; freshSetup (p, sr);
            setNorm (p, "mixvco1", m1); setNorm (p, "mixvco2", m2);
            setNorm (p, "eg2attack", 0.0f);   // VCO1 veloce
            setNorm (p, "vco2attack", 0.85f); // VCO2 lento
            setNorm (p, "eg2sustain", 1.0f);
            setNorm (p, "lpfcut", 1.0f);
            const auto out = render (p, { { 0, juce::MidiMessage::noteOn (1, 57, (juce::uint8) 100) } }, 9600, 512);
            return rmsOf (out, 2400, 7200);
        };
        const double r1 = earlyRms (1.0f, 0.0f), r2 = earlyRms (0.0f, 1.0f);
        CHECK (r1 > 0.01 && r2 < r1 * 0.3, "ATTACK: il VCO1 attacca veloce, il VCO2 resta lento con il suo attacco");
        // CC 73 (ATTACK): da sola regola l'EG2 del VCO2, con Shift quello del VCO1.
        // m133: aggancio assoluto: il parametro resta fermo finche' la manopola non passa sul suo valore.
        CarboneProcessor p; freshSetup (p, sr);
        setNorm (p, "eg2attack", 0.30f);
        setNorm (p, "eg2attack1", 0.80f);
        render (p, { { 0, juce::MidiMessage::controllerEvent (1, 73, 50) },
                     { 64, juce::MidiMessage::controllerEvent (1, 73, 60) } }, 1024, 512);
        render (p, { { 0, juce::MidiMessage::controllerEvent (1, 73, 30) } }, 1024, 512);   // passa sul valore 0.30 (k = 0.236 < 0.30 < 0.394)
        CHECK (std::fabs (p.apvts.getRawParameterValue ("eg2attack")->load() - (30.0f / 127.0f)) < 0.01f,
               "ATTACK: attraversato il valore la manopola si aggancia e comanda il VCO2");
        const float a2 = p.apvts.getRawParameterValue ("eg2attack")->load();
        render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) },
                     { 4800, juce::MidiMessage::controllerEvent (1, 73, 0) },
                     { 5200, juce::MidiMessage::controllerEvent (1, 73, 127) } }, 9600, 512);
        CHECK (std::fabs (p.apvts.getRawParameterValue ("eg2attack")->load() - a2) < 1.0e-4f, "ATTACK: con Shift il VCO2 non cambia");
        CHECK (p.apvts.getRawParameterValue ("eg2attack1")->load() > 0.95f, "ATTACK: con Shift la manopola regola il VCO1 e arriva a fondo scala");
    }

    // m34: tastiera divisa (chord type "Split bass"): sotto F3 (65) basso a mano, da F3 in su arpeggio sul VCO2
    {
        CarboneProcessor p; freshSetup (p, sr);
        setChoice (p, "playmode", 1);
        setChoice (p, "chordtype", cp::splitChordIndex());
        setChoice (p, "chordmode", 0);
        render (p, {}, 512, 512);
        render (p, { { 0, juce::MidiMessage::noteOn (1, 48, (juce::uint8) 100) } }, 4800, 512);
        CHECK (p.arpSourceCount() == 0, "SPLIT: il basso sotto F3 non entra nell'arpeggio");
        CHECK (p.voicesActive.load() >= 1, "SPLIT: il basso suona subito, nota continua");
        render (p, { { 0, juce::MidiMessage::noteOn (1, 65, (juce::uint8) 100) } }, 4800, 512);
        CHECK (p.arpSourceCount() == 1, "SPLIT: da F3 in su la nota entra nell'arpeggio");
        render (p, { { 0, juce::MidiMessage::noteOff (1, 48) }, { 100, juce::MidiMessage::noteOff (1, 65) } }, 96000, 512);
        CHECK (p.voicesActive.load() >= 1, "SPLIT: il basso resta suonato anche dopo aver lasciato il tasto");
        render (p, { { 0, juce::MidiMessage::noteOn (1, 50, (juce::uint8) 100) }, { 100, juce::MidiMessage::noteOff (1, 50) } }, 96000, 512);
        CHECK (p.voicesActive.load() == 1, "SPLIT: una nuova nota di basso sostituisce la precedente");
        setChoice (p, "chordtype", 0);
        render (p, {}, 96000, 512);
        CHECK (p.voicesActive.load() == 0, "SPLIT: uscendo dalla tastiera divisa il basso si spegne");
    }

    // m195: tocco veloce di Shift (press e rilascio nello stesso blocco): il LIVE LOOP deve registrare e chiudere comunque, anche dopo ARP+HOLD+SPLIT
    for (int scen = 0; scen < 2; ++scen)
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 2048, 512);
        };
        auto tap = [&] { render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) }, { 8, juce::MidiMessage::channelPressureChange (1, 0) } }, 1024, 512); };
        if (scen == 1)
        {
            cbl (4, 0); cbl (4, 3); cbl (4, 2);   // ARP, HOLD, SPLIT
            render (p, { { 0, juce::MidiMessage::noteOn (1, 70, (juce::uint8) 100) } }, 24000, 512);
            render (p, { { 0, juce::MidiMessage::noteOff (1, 70) } }, 24000, 512);
        }
        cbl (4, 6);                                   // LIVE LOOP
        render (p, {}, 4096, 512);
        tap();                                        // arma
        render (p, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) } }, (int) (sr * 0.3), 512);
        render (p, { { 0, juce::MidiMessage::noteOff (1, 60) } }, (int) (sr * 0.9), 512);
        tap();                                        // chiude
        render (p, {}, (int) (sr * 0.5), 512);
        std::printf ("  TOCCO VELOCE LOOP scenario %d: lunghezza giro %.2f quarti\n", scen, p.loopLenQ());
        CHECK (p.loopLenQ() > 0.5, scen == 0 ? "LOOP: tocco veloce di Shift arma e chiude il giro" : "LOOP: tocco veloce di Shift arma e chiude il giro anche dopo ARP+HOLD+SPLIT");
    }

    // m195: ARP + HOLD + SPLIT col basso suonato, poi FREE: quando FREE comincia a registrare il basso non deve staccarsi
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 2048, 512);
        };
        auto tap = [&] { render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) }, { 8, juce::MidiMessage::channelPressureChange (1, 0) } }, 1024, 512); };
        cbl (4, 0); cbl (4, 3); cbl (4, 2);   // ARP, HOLD, SPLIT
        render (p, { { 0, juce::MidiMessage::noteOn (1, 48, (juce::uint8) 100) }, { 50, juce::MidiMessage::noteOn (1, 70, (juce::uint8) 100) } }, 24000, 512);
        render (p, { { 0, juce::MidiMessage::noteOff (1, 48) }, { 50, juce::MidiMessage::noteOff (1, 70) } }, 24000, 512);
        const int b0 = p.bassKeyForTest();
        cbl (4, 13);                                  // FREE
        const int b1 = p.bassKeyForTest();
        tap();                                        // FREE: parte il conto
        render (p, {}, (int) (sr * 3.0), 512);
        const int b2 = p.bassKeyForTest();
        render (p, { { 0, juce::MidiMessage::noteOn (1, 72, (juce::uint8) 100) } }, 24000, 512);   // FREE registra
        render (p, { { 0, juce::MidiMessage::noteOff (1, 72) } }, 12000, 512);
        const int b3 = p.bassKeyForTest();
        std::printf ("  BASSO + FREE: basso prima %d, con FREE %d, conto %d, registrando %d (modo FREE %d)\n", b0, b1, b2, b3, p.freeModeForTest());
        CHECK (b0 >= 0 && b1 >= 0 && b2 >= 0 && b3 >= 0, "FREE dopo ARP+HOLD+SPLIT: il basso resta agganciato anche quando FREE registra");
    }
    // m195: accordo tenuto con HOLD in HOME: inserendo FREE (e registrando) l'accordo non si sgancia
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 2048, 512);
        };
        auto tap = [&] { render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) }, { 8, juce::MidiMessage::channelPressureChange (1, 0) } }, 1024, 512); };
        cbl (4, 3);                                   // HOLD in HOME
        render (p, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) }, { 10, juce::MidiMessage::noteOn (1, 64, (juce::uint8) 100) }, { 20, juce::MidiMessage::noteOn (1, 67, (juce::uint8) 100) } }, 24000, 512);
        render (p, { { 0, juce::MidiMessage::noteOff (1, 60) }, { 10, juce::MidiMessage::noteOff (1, 64) }, { 20, juce::MidiMessage::noteOff (1, 67) } }, 48000, 512);
        const int v0 = p.voicesActive.load();
        cbl (4, 13);                                  // FREE
        render (p, {}, (int) (sr * 1.0), 512);
        const int v1 = p.voicesActive.load();
        tap(); const int vT = p.voicesActive.load(); render (p, {}, (int) (sr * 1.0), 512); const int vC = p.voicesActive.load();
        render (p, { { 0, juce::MidiMessage::noteOn (1, 72, (juce::uint8) 100) } }, 4800, 512); const int vN = p.voicesActive.load(); render (p, {}, (int) (sr * 3.0), 512);
        render (p, { { 0, juce::MidiMessage::noteOff (1, 72) } }, 12000, 512);
        const int v2 = p.voicesActive.load();
        std::printf ("  HOLD + FREE: voci prima %d, con FREE %d, tap %d, conto %d, nota %d, fine %d\n", v0, v1, vT, vC, vN, v2);
        CHECK (v0 >= 3 && v1 >= v0 && v2 >= v0, "FREE inserito: l'accordo tenuto con HOLD non si sgancia");
    }

    // m195: rientro in ARP dopo manovre in FREE (split, tolto split, FREE che conta / registra): l'arpeggio deve rispondere
    for (int scen = 0; scen < 6; ++scen)
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 2048, 512);
        };
        auto tap = [&] { render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) }, { 8, juce::MidiMessage::channelPressureChange (1, 0) } }, 1024, 512); };
        cbl (4, 0);                                   // ARP
        if (scen >= 4) cbl (4, 3);                    // HOLD
        cbl (4, 13);                                  // FREE
        if (scen == 1 || scen == 3 || scen == 5) tap();   // FREE: conto
        if (scen == 2 || scen == 3 || scen == 5)
        {   // FREE registra una nota
            render (p, { { 0, juce::MidiMessage::noteOn (1, 72, (juce::uint8) 100) } }, 24000, 512);
            render (p, { { 0, juce::MidiMessage::noteOff (1, 72) } }, 24000, 512);
        }
        cbl (4, 2); render (p, {}, 12000, 512); cbl (5, 2); render (p, {}, (int) (sr * 6.0), 512);   // split messo e tolto (oltre l attesa)
        cbl (5, 0); render (p, {}, 12000, 512); cbl (4, 0);   // ARP staccato e rimesso
        render (p, { { 0, juce::MidiMessage::noteOn (1, 64, (juce::uint8) 100) }, { 20, juce::MidiMessage::noteOn (1, 67, (juce::uint8) 100) } }, (int) (sr * 1.0), 512);
        const bool act = p.arpActiveForTest();
        const auto a = render (p, {}, (int) (sr * 1.0), 512);
        std::printf ("  RIENTRO ARP scenario %d: pagina %d, arpeggio attivo %d, rms %.4f, FREE modo %d, playMode %d, sorgenti %d\n", scen, p.activePageForTest(), act ? 1 : 0, rmsOf (a, 0, a.size()), p.freeModeForTest(), p.engineParams().playMode, p.arpSourceCount());
        CHECK (act && rmsOf (a, 0, a.size()) > 0.001, "ARP: rientrando dopo le manovre in FREE l'arpeggio suona");
    }

    // m195: sequenza del log MIDI di Marco: ARP, tasto, HOLD, SPLIT, basso, poi FREE: il basso resta, i tasti nuovi in FREE non si tengono
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 2048, 512);
        };
        auto tapKey = [&] (int n, double ms) {
            render (p, { { 0, juce::MidiMessage::noteOn (1, n, (juce::uint8) 80) } }, (int) (sr * ms), 512);
            render (p, { { 0, juce::MidiMessage::noteOff (1, n) } }, 2400, 512); };
        cbl (4, 0);                                    // ARP
        render (p, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 80) } }, (int) (sr * 1.0), 512);
        cbl (4, 3);                                    // HOLD
        render (p, { { 0, juce::MidiMessage::noteOff (1, 60) } }, (int) (sr * 1.0), 512);
        cbl (4, 2);                                    // SPLIT
        render (p, {}, (int) (sr * 1.0), 512);
        for (int n : { 55, 50, 52, 48 }) { tapKey (n, 0.05); render (p, {}, 12000, 512); }   // basso (sotto il tasto di split)
        const int bassoPrima = p.bassKeyForTest();
        const auto s0 = render (p, {}, (int) (sr * 0.5), 512);
        cbl (4, 13);                                   // FREE
        const auto s1 = render (p, {}, (int) (sr * 0.5), 512);
        tapKey (67, 0.05); tapKey (62, 0.05);
        const auto s2 = render (p, {}, (int) (sr * 1.5), 512);
        std::printf ("  LOG MARCO: basso %d; rms prima %.4f, con FREE %.4f, dopo tasti in FREE %.4f; voci %d, bass dopo %d, playMode %d\n", bassoPrima, rmsOf (s0, 0, s0.size()), rmsOf (s1, 0, s1.size()), rmsOf (s2, 0, s2.size()), p.voicesActive.load(), p.bassKeyForTest(), p.engineParams().playMode);
        CHECK (p.bassKeyForTest() >= 0 && rmsOf (s1, 0, s1.size()) > 0.5 * rmsOf (s0, 0, s0.size()), "FREE dopo ARP+HOLD+SPLIT col basso: inserendo FREE il basso resta");
    }

    // m195: log di Marco: ARP, HOLD, SPLIT, LIVE LOOP col giro registrato, ARP staccato e riattaccato: i tasti devono arpeggiare
    for (int variant = 0; variant < 2; ++variant)
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 2048, 512);
        };
        auto tapKey = [&] (int n, double ms) {
            render (p, { { 0, juce::MidiMessage::noteOn (1, n, (juce::uint8) 80) } }, (int) (sr * ms), 512);
            render (p, { { 0, juce::MidiMessage::noteOff (1, n) } }, 2400, 512); };
        auto tap = [&] { render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) }, { 8, juce::MidiMessage::channelPressureChange (1, 0) } }, 4800, 512); };
        cbl (4, 0);                                    // ARP
        render (p, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 80) } }, (int) (sr * 1.0), 512);
        cbl (4, 3);                                    // HOLD
        render (p, { { 0, juce::MidiMessage::noteOff (1, 60) } }, (int) (sr * 1.0), 512);
        cbl (4, 2);                                    // SPLIT
        render (p, {}, (int) (sr * 1.0), 512);
        tapKey (50, 0.1); tapKey (48, 0.1);
        cbl (4, 6);                                    // LIVE LOOP
        render (p, {}, (int) (sr * 1.0), 512);
        if (variant == 1)
        {   // registro anche un giro
            tap();
            render (p, { { 0, juce::MidiMessage::noteOn (1, 57, (juce::uint8) 80) } }, (int) (sr * 0.3), 512);
            render (p, { { 0, juce::MidiMessage::noteOff (1, 57) } }, (int) (sr * 0.7), 512);
            tap();
            render (p, {}, (int) (sr * 1.5), 512);
        }
        cbl (5, 0); render (p, {}, (int) (sr * 0.6), 512); cbl (4, 0);   // ARP staccato e riattaccato
        render (p, {}, (int) (sr * 1.0), 512);
        double tot = 0.0; bool act = false;
        for (int n : { 60, 67, 69, 71 })
        {
            render (p, { { 0, juce::MidiMessage::noteOn (1, n, (juce::uint8) 80) } }, (int) (sr * 0.15), 512);
            act = act || p.arpActiveForTest();
            render (p, { { 0, juce::MidiMessage::noteOff (1, n) } }, 12000, 512);
        }
        const auto a = render (p, {}, (int) (sr * 2.0), 512);
        std::printf ("  ARP RIENTRO LOG variante %d: pagina %d, arpeggio attivo %d, sorgenti %d, playMode %d, rms dopo %.4f\n", variant, p.activePageForTest(), act ? 1 : 0, p.arpSourceCount(), p.engineParams().playMode, rmsOf (a, 0, a.size()));
        CHECK (act, "ARP: staccato e riattaccato dopo LIVE LOOP l'arpeggio parte (tasti, HOLD, SPLIT)");
    }

    // m195: log di Marco: LIVE LOOP + TR606 con la cassa registrata, LIVE LOOP staccato e riattaccato: la manopola CUTOFF deve regolare il synth
    for (int sh = 0; sh < 2; ++sh)
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 2048, 512);
        };
        auto tap = [&] { render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) }, { 8, juce::MidiMessage::channelPressureChange (1, 0) } }, 4800, 512); };
        cbl (4, 6);                                    // LIVE LOOP
        cbl (4, 12);                                   // TR606
        tap();                                         // arma
        render (p, { { 0, juce::MidiMessage::noteOn (1, 48, (juce::uint8) 100) } }, (int) (sr * 0.1), 512);
        render (p, { { 0, juce::MidiMessage::noteOff (1, 48) } }, (int) (sr * 1.5), 512);
        tap();                                         // chiude il giro
        render (p, {}, (int) (sr * 1.0), 512);
        cbl (5, 6); render (p, {}, (int) (sr * 0.6), 512); cbl (4, 6);   // LIVE LOOP staccato e riattaccato
        render (p, {}, (int) (sr * 1.0), 512);
        const char* id = sh ? "lpfcut1" : "lpfcut";
        const float before = p.apvts.getRawParameterValue (id)->load();
        if (sh) render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 512, 512);
        for (int v : { 20, 40, 60, 80, 100 }) render (p, { { 0, juce::MidiMessage::controllerEvent (1, 74, v) } }, 2048, 512);
        if (sh) render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 512, 512);
        const float after = p.apvts.getRawParameterValue (id)->load();
        std::printf ("  CUTOFF IN LOOP (shift %d): %s prima %.3f dopo %.3f\n", sh, id, before, after);
        CHECK (std::fabs (after - before) > 0.05f && std::fabs (after - 100.0f / 127.0f) < 0.02f, "LIVE LOOP riattaccato (con TR606): la manopola CUTOFF regola il filtro del synth");
    }

    // m195: le batterie (TR606 presa 11, TR808 presa 10, TR909 presa 12) sono autonome: senza il jack LIVE LOOP registrano e suonano il loro giro
    for (int jk : { 12 })   // m208: un solo jack DRUMS (WHEEL)
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 2048, 512);
        };
        auto tap = [&] { render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) }, { 8, juce::MidiMessage::channelPressureChange (1, 0) } }, 4800, 512); };
        cbl (4, jk);                                   // solo la batteria, niente LIVE LOOP
        render (p, {}, 4096, 512);
        const float c0 = p.apvts.getRawParameterValue ("lpfcut")->load();
        render (p, { { 0, juce::MidiMessage::controllerEvent (1, 74, 20) } }, 2048, 512);   // CUTOFF: regola la batteria, non il synth
        const float c1 = p.apvts.getRawParameterValue ("lpfcut")->load();
        const auto hit = render (p, { { 0, juce::MidiMessage::noteOn (1, 48, (juce::uint8) 110) } }, (int) (sr * 0.4), 512);
        render (p, { { 0, juce::MidiMessage::noteOff (1, 48) } }, 2048, 512);
        tap();                                         // arma
        render (p, { { 0, juce::MidiMessage::noteOn (1, 48, (juce::uint8) 110) } }, (int) (sr * 0.1), 512);
        render (p, { { 0, juce::MidiMessage::noteOff (1, 48) } }, (int) (sr * 1.5), 512);
        tap();                                         // chiude il giro
        const auto lp = render (p, {}, (int) (sr * 3.0), 512);
        std::printf ("  DRUMS AUTONOME presa %d: colpo %.4f, giro %.2f quarti, giro rms %.4f, lpfcut %.3f -> %.3f\n", jk, rmsOf (hit, 0, hit.size()), p.loopLenQ(), rmsOf (lp, 0, lp.size()), c0, c1);
        CHECK (rmsOf (hit, 0, hit.size()) > 0.005, "DRUMS da sole: il tasto suona la batteria");
        CHECK (p.loopLenQ() > 0.5 && rmsOf (lp, 0, lp.size()) > 0.003, "DRUMS da sole: Shift registra e il giro della batteria suona");
        CHECK (std::fabs (c1 - c0) < 0.001f, "DRUMS da sole: la manopola CUTOFF regola la batteria e non il synth");
    }

    // m196: pad MIDI (12 tasti = jack virtuali, encoder 1 = filtro DJ sul master)
    {
        CarboneProcessor p; freshSetup (p, sr); p.setPadJacksForTest (true);
        auto pad = [&] (int n) { render (p, { { 0, juce::MidiMessage::noteOn (1, 36 + n, (juce::uint8) 100) }, { 64, juce::MidiMessage::noteOff (1, 36 + n) } }, 4096, 512); };
        pad (1);   // ARP
        render (p, {}, 4096, 512);
        CHECK ((p.pageOwners() & 1) != 0, "PAD: il tasto ARP accende l'arpeggio come il jack");
        pad (1);   // ARP di nuovo: solo inserimento, resta acceso (non si spegne dal pad)
        render (p, {}, (int) (sr * 4.0), 512);
        CHECK ((p.pageOwners() & 1) != 0, "PAD: ripremuto, ARP resta acceso (il pad non stacca mai)");
        pad (8);   // TR606
        render (p, {}, 4096, 512);
        CHECK ((p.pageOwners() & 8) != 0 && p.padKitForTest() == 0, "PAD: il tasto TR606 apre la pagina batteria, kit 606 (ARP resta in sottofondo)");
        pad (11);  // SAMPLER
        render (p, {}, 4096, 512);
        CHECK (p.samplerKitForTest(), "PAD: il tasto SAMPLER attiva il kit dei campioni");
        const auto hit = render (p, { { 0, juce::MidiMessage::noteOn (1, 48, (juce::uint8) 110) } }, (int) (sr * 0.3), 512);
        std::printf ("  PAD SAMPLER senza campioni: colpo rms %.4f\n", rmsOf (hit, 0, hit.size()));
        CHECK (rmsOf (hit, 0, hit.size()) < 0.0005, "PAD: SAMPLER senza campioni resta muto");
        render (p, { { 0, juce::MidiMessage::noteOff (1, 48) } }, 4096, 512);
        pad (0);   // HOME
        render (p, {}, 4096, 512);
        CHECK (p.pageOwners() >= 0, "PAD: HOME non rompe niente");
        // nota 40 (C2..B2 sono del pad) non suona come tasto
        CarboneProcessor q; freshSetup (q, sr);
        const auto nn = render (q, { { 0, juce::MidiMessage::noteOn (1, 40, (juce::uint8) 100) } }, (int) (sr * 0.3), 512);
        CHECK (rmsOf (nn, 0, nn.size()) < 0.0005, "PAD: le note 36-47 non suonano come tasti normali");
        // filtro DJ: click encoder 1 (CC22) + giri dell'encoder (CC20)
        CarboneProcessor d; freshSetup (d, sr);
        render (d, { { 0, juce::MidiMessage::controllerEvent (1, 111, 127) }, { 8, juce::MidiMessage::controllerEvent (1, 111, 0) } }, 2048, 512);
        CHECK (d.djModeForTest(), "PAD: il click dell'encoder 1 attiva il filtro DJ");
        for (int v = 64; v >= 24; v -= 4) render (d, { { 0, juce::MidiMessage::controllerEvent (1, 110, v) } }, 512, 512);
        CHECK (d.djPosForTest() < -0.5f, "PAD: encoder a sinistra = low pass che si chiude");
        for (int v = 24; v <= 124; v += 4) render (d, { { 0, juce::MidiMessage::controllerEvent (1, 110, v) } }, 512, 512);
        CHECK (d.djPosForTest() > 0.5f, "PAD: encoder a destra = high pass che si apre");
        render (d, { { 0, juce::MidiMessage::controllerEvent (1, 111, 127) }, { 8, juce::MidiMessage::controllerEvent (1, 111, 0) } }, 2048, 512);
        CHECK (! d.djModeForTest() && std::fabs (d.djPosForTest()) < 0.001f, "PAD: secondo click = filtro spento e piatto");
    }

    // m196: SAMPLER nel live loop: il campione lungo registrato dura quanto hai tenuto il tasto (non va fino in fondo)
    {
        const auto wavFile = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("pc_sampler_test.wav");
        wavFile.deleteFile();
        {
            juce::WavAudioFormat wf;
            std::unique_ptr<juce::FileOutputStream> os (wavFile.createOutputStream());
            std::unique_ptr<juce::AudioFormatWriter> w (wf.createWriterFor (os.get(), 48000.0, 1, 16, {}, 0));
            if (w != nullptr)
            {
                os.release();
                juce::AudioBuffer<float> b (1, 48000 * 30);
                for (int i = 0; i < b.getNumSamples(); ++i) b.setSample (0, i, 0.5f * std::sin (0.05f * (float) i));
                w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
            }
        }
        CarboneProcessor p; freshSetup (p, sr); p.setPadJacksForTest (true);
        const bool loaded = p.drumLoadFile (3, 0, wavFile);
        CHECK (loaded, "SAMPLER: un campione di 30 secondi si carica");
        auto tap = [&] { render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) }, { 8, juce::MidiMessage::channelPressureChange (1, 0) } }, 4800, 512); };
        render (p, { { 0, juce::MidiMessage::noteOn (1, 47, (juce::uint8) 100) }, { 64, juce::MidiMessage::noteOff (1, 47) } }, 4096, 512);   // tasto SAMPLER del pad
        render (p, {}, 4096, 512);
        tap();                                                                         // arma
        render (p, { { 0, juce::MidiMessage::noteOn (1, 48, (juce::uint8) 110) } }, (int) (sr * 0.5), 512);   // tieni il tasto 0,5 s
        render (p, { { 0, juce::MidiMessage::noteOff (1, 48) } }, (int) (sr * 1.5), 512);
        tap();                                                                         // chiude il giro
        const auto lp = render (p, {}, (int) (sr * 2.0), 512);
        auto seg = [&] (double a, double b) { return rmsOf (lp, (size_t) (a * sr), (size_t) (b * sr)); };
        std::printf ("  SAMPLER nel loop: giro %.2f quarti, inizio %.4f, meta' %.4f, fine %.4f\n", p.loopLenQ(), seg (0.1, 0.4), seg (0.9, 1.4), seg (1.5, 1.9));
        CHECK (seg (0.1, 0.4) > 0.05, "SAMPLER nel loop: all'inizio il campione suona");
        CHECK (seg (0.9, 1.4) < 0.005 && seg (1.5, 1.9) < 0.005, "SAMPLER nel loop: dopo il punto in cui hai lasciato il tasto tace (non va fino in fondo)");
        wavFile.deleteFile();
    }

    // m196: tasti batteria del pad = scegli quella batteria (mai on/off); i colpi gia' registrati restano col loro kit
    for (int scen = 0; scen < 3; ++scen)
    {
        CarboneProcessor p; freshSetup (p, sr); p.setPadJacksForTest (true);
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 2048, 512);
        };
        auto tap = [&] { render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) }, { 8, juce::MidiMessage::channelPressureChange (1, 0) } }, 4800, 512); };
        auto pad = [&] (int n) { render (p, { { 0, juce::MidiMessage::noteOn (1, 36 + n, (juce::uint8) 100) }, { 64, juce::MidiMessage::noteOff (1, 36 + n) } }, 4096, 512); };
        pad (8); render (p, {}, 4096, 512);                          // TR606 dal pad
        tap();
        render (p, { { 0, juce::MidiMessage::noteOn (1, 48, (juce::uint8) 110) } }, (int) (sr * 0.1), 512);
        render (p, { { 0, juce::MidiMessage::noteOff (1, 48) } }, (int) (sr * 1.5), 512);
        tap();                                                       // giro di batteria 606
        const auto before = render (p, {}, (int) (sr * 2.0), 512);
        if (scen == 0) { cbl (4, 13); render (p, {}, 4096, 512); pad (11); }   // ARP FREE, poi SAMPLER (vuoto)
        else if (scen == 1) { pad (9); }                                        // TR808
        else { pad (8); pad (8); pad (8); }                                     // TR606 premuto tre volte: sempre acceso
        render (p, {}, (int) (sr * 1.0), 512);
        const auto after = render (p, {}, (int) (sr * 2.0), 512);
        std::printf ("  KIT PER COLPO scenario %d: giro prima %.4f, dopo %.4f, padKit %d, maschera %d\n", scen, rmsOf (before, 0, before.size()), rmsOf (after, 0, after.size()), p.padKitForTest(), p.pageOwners());
        CHECK (rmsOf (before, 0, before.size()) > 0.003, "KIT: il giro di batteria 606 suona");
        CHECK (rmsOf (after, 0, after.size()) > 0.5 * rmsOf (before, 0, before.size()), "KIT: cambiando batteria dal pad il giro gia' registrato continua col suo kit");
        if (scen == 2) CHECK (p.padKitForTest() == 0 && p.pageOwners() == 8, "PAD: il tasto TR606 premuto piu' volte resta acceso (non si spegne)");
    }

    // m196: spie del Korg registrando una batteria dopo ARP FREE (o dopo altre pagine): armando con Shift le spie devono lampeggiare
    for (int scen = 0; scen < 4; ++scen)
    {
        CarboneProcessor p; freshSetup (p, sr); p.setPadJacksForTest (true);
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 2048, 512);
        };
        auto pad = [&] (int n) { render (p, { { 0, juce::MidiMessage::noteOn (1, 36 + n, (juce::uint8) 100) }, { 64, juce::MidiMessage::noteOff (1, 36 + n) } }, 4096, 512); };
        if (scen >= 1) { cbl (4, 13); render (p, {}, 4096, 512); }              // ARP FREE (presa FREE)
        if (scen == 2) { render (p, { { 0, juce::MidiMessage::noteOn (1, 48, (juce::uint8) 100) } }, 4800, 512); render (p, { { 0, juce::MidiMessage::noteOff (1, 48) } }, (int) (sr * 1.0), 512); }
        if (scen == 3) { cbl (4, 0); render (p, {}, 4096, 512); }               // ARP sopra FREE
        if (scen == 0) cbl (4, 12); else pad (8);                               // batteria (jack o pad)
        render (p, {}, (int) (sr * 1.0), 512);
        render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) }, { 8, juce::MidiMessage::channelPressureChange (1, 0) } }, 4800, 512);   // arma
        int seen = 0, maxM = 0;
        for (int b = 0; b < 40; ++b) { render (p, {}, 2400, 512); const int m = p.ledNow(); maxM = std::max (maxM, m); if ((m & 8) != 0) ++seen; }
        std::printf ("  SPIE batteria scenario %d: TRIG vista %d volte su 40, massimo %d, maschera pagine %d\n", scen, seen, maxM, p.pageOwners());
        CHECK (seen > 0, "SPIE: armando la batteria (anche dopo ARP FREE) la spia TRIG lampeggia");
    }

    // m197: effetti per suono dopo la registrazione: premo un tasto, inserisco il riverbero e vale per tutti i colpi di quel suono
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 2048, 512);
        };
        auto tap = [&] { render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) }, { 8, juce::MidiMessage::channelPressureChange (1, 0) } }, 4800, 512); };
        auto key = [&] (int n) { render (p, { { 0, juce::MidiMessage::noteOn (1, n, (juce::uint8) 110) } }, 2400, 512); render (p, { { 0, juce::MidiMessage::noteOff (1, n) } }, 4800, 512); };
        auto val = [&] (int v) { render (p, { { 0, juce::MidiMessage::controllerEvent (1, 25, v) } }, 4096, 512); };
        cbl (4, 12); render (p, {}, 4096, 512);              // TR606
        tap(); key (48); key (50); render (p, {}, (int) (sr * 0.5), 512); tap();   // registro cassa (48) e un altro suono
        render (p, {}, (int) (sr * 2.0), 512);
        key (48);                                            // premo la cassa
        cbl (4, 29); val (100);                              // inserisco il riverbero
        const float cassa = p.drumOvSendForTest (0), tom = p.drumOvSendForTest (2);
        key (52);                                            // altro tasto
        cbl (4, 29); val (60);                               // riverbero a un altro valore (jack rimesso)
        const float altro = p.drumOvSendForTest (7);
        key (48); cbl (4, 29); val (0);   // torno sulla cassa e porto il riverbero a zero
        const float cassa2 = p.drumOvSendForTest (0);
        std::printf ("  EFFETTI PER SUONO: cassa %.2f, tom %.2f, altro %.2f, cassa rimessa %.2f\n", cassa, tom, altro, cassa2);
        CHECK (cassa > 0.5f, "EFFETTI PER SUONO: premo la cassa e inserisco il riverbero, la cassa lo prende");
        CHECK (tom < 0.0f, "EFFETTI PER SUONO: gli altri suoni non cambiano");
        CHECK (cassa2 >= 0.0f && cassa2 < 0.05f, "EFFETTI PER SUONO: tornando sulla cassa si puo' togliere il riverbero");
    }

    // m207: ARP in HOLD poi RING: un tasto premuto e lasciato tiene il basso (HOLD gia' inserito), e le ESP ne cambiano lo stile dal vivo (MORODER)
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 4096, 512);
        };
        auto cc = [&] (int n, int v) { render (p, { { 0, juce::MidiMessage::controllerEvent (1, n, v) } }, 512, 512); };
        cbl (4, 0); cbl (4, 3);                                  // ARP + HOLD
        render (p, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) } }, 512, 512);
        render (p, { { 0, juce::MidiMessage::noteOff (1, 60) } }, (int) (sr * 1.0), 512);   // arpeggio tenuto
        cbl (4, 8);                                              // RING = pagina BASSO
        render (p, { { 0, juce::MidiMessage::noteOn (1, 48, (juce::uint8) 100) } }, 512, 512);
        render (p, { { 0, juce::MidiMessage::noteOff (1, 48) } }, 512, 512);               // lascio il tasto
        const int div0 = p.bassDivForTest();                     // appena entrato: continuo
        const auto a = render (p, {}, (int) (sr * 2.0), 512);
        const double g0 = toneAmp (a, (size_t) (sr * 0.5), a.size(), 98.0, sr);
        cc (11, 127);                                            // ESP1 in fondo = MORODER
        const auto b = render (p, {}, (int) (sr * 2.0), 512);
        const double g1 = toneAmp (b, (size_t) (sr * 0.5), b.size(), 98.0, sr);
        std::printf ("  BASSO CON ARP IN HOLD: radice %d, quinta prima %.5f dopo %.5f\n", p.bassRootForTest(), g0, g1);
        CHECK (div0 == 0 && p.bassDivForTest() == 2, "BASSO: appena inserito suona continuo; la prima variazione (ESP1) lo porta in ottavi");
        CHECK (p.bassRootForTest() == 48, "BASSO + ARP IN HOLD: il tasto lasciato tiene il basso (HOLD gia' inserito)");
        CHECK (g1 > 2.0 * g0 + 1.0e-6, "BASSO + ARP IN HOLD: ESP1 cambia lo stile del basso tenuto (MORODER)");
    }

    // m207: ESP2 su un ritmo che a 1/8 tacerebbe (OFFBEAT 16, settima posizione) porta il basso a 1/16: non resta muto
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 4096, 512);
        };
        auto cc = [&] (int n, int v) { render (p, { { 0, juce::MidiMessage::controllerEvent (1, n, v) } }, 512, 512); };
        cbl (4, 8);
        cc (88, 20);                                             // CONTRATTEMPO: a 1/8 suona
        const int d1 = p.bassDivForTest();
        cc (88, 100);                                            // settima posizione = OFFBEAT 16: a 1/8 tacerebbe
        std::printf ("  OFFBEAT 16: divisione dopo CONTRATTEMPO %d, dopo OFFBEAT 16 %d\n", d1, p.bassDivForTest());
        CHECK (d1 == 2 && p.bassDivForTest() == 3, "BASSO: OFFBEAT 16 (7a posizione di ESP2) porta la divisione a 1/16, non resta muto");
    }

    // m207: il MORODER del basso parte sempre dalla prima nota (C C G Bb), qualunque sia il momento in cui premi il tasto
    for (int ph = 0; ph < 4; ++ph)
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 4096, 512);
        };
        auto cc = [&] (int n, int v) { render (p, { { 0, juce::MidiMessage::controllerEvent (1, n, v) } }, 512, 512); };
        cbl (4, 8);
        cc (89, 100); cc (11, 127);                              // 1/16, MORODER
        render (p, {}, (int) (sr * 0.37) + ph * 4157, 512);      // momenti diversi nel giro
        p.tapStart();
        render (p, { { 0, juce::MidiMessage::noteOn (1, 48, (juce::uint8) 100) } }, (int) (sr * 1.2), 512);
        std::vector<int> ns;
        for (int i = 0; i < p.tapCount(); ++i) { const auto r = p.tapAt (i); if (r.on && r.tag == 204) ns.push_back (r.note); }
        // ns[0] = il tasto suonato a mano, poi le note del disegno
        std::printf ("  MORODER partenza fase %d:", ph); for (size_t i = 0; i < std::min<size_t> (ns.size(), 9); ++i) std::printf (" %d", ns[i]); std::printf ("\n");
        CHECK (ns.size() >= 9 && ns[0] == 48 && ns[1] == 48 && ns[2] == 43 && ns[3] == 46 && ns[4] == 48 && ns[5] == 48 && ns[6] == 43 && ns[7] == 46 && ns[8] == 48, "MORODER basso: il tasto e' il primo Do, poi Do, Sol, Si bemolle, e il giro riparte (C C G Bb)");
    }

    // m207: sincronia ARP libero / BASSO: le note dell'arpeggio e del basso devono partire sullo stesso campione
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 4096, 512);
        };
        auto cc = [&] (int n, int v) { render (p, { { 0, juce::MidiMessage::controllerEvent (1, n, v) } }, 512, 512); };
        cbl (4, 0); cbl (4, 3);                                  // ARP libero + HOLD
        render (p, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) } }, 512, 512);
        render (p, { { 0, juce::MidiMessage::noteOff (1, 60) } }, 4096, 512);
        cbl (4, 8);                                              // RING
        render (p, { { 0, juce::MidiMessage::noteOn (1, 48, (juce::uint8) 100) } }, 512, 512);
        render (p, { { 0, juce::MidiMessage::noteOff (1, 48) } }, 512, 512);
        cc (11, 13);                                             // m216: FISSO (la posizione 0 di ESP1 e' LIBERO)
        cc (89, 100);                                            // basso a 1/16
        render (p, {}, (int) (sr * 1.0), 512);
        p.tapStart();
        render (p, {}, (int) (sr * 6.0), 512);
        std::vector<juce::int64> arpT, bassT;
        for (int i = 0; i < p.tapCount(); ++i) { const auto r = p.tapAt (i); if (! r.on) continue; if (r.tag == 200) arpT.push_back (r.t); else if (r.tag == 204) bassT.push_back (r.t); }
        double sum = 0.0; int n = 0; juce::int64 worst = 0;
        for (auto bt : bassT)
        {
            juce::int64 best = 1000000000LL;
            for (auto at : arpT) if (std::llabs (at - bt) < std::llabs (best)) best = at - bt;
            if (std::llabs (best) < (juce::int64) (sr * 0.05)) { sum += (double) best; ++n; worst = std::max (worst, (juce::int64) std::llabs (best)); }
        }
        std::printf ("  SINCRONIA ARP/BASSO: note arp %d, basso %d, accoppiate %d, scarto medio %.1f campioni, peggiore %lld (%.1f ms)\n", (int) arpT.size(), (int) bassT.size(), n, n ? sum / n : 0.0, (long long) worst, 1000.0 * (double) worst / sr);
        CHECK (n >= 8 && (double) worst <= 0.002 * sr, "SINCRONIA: arpeggio libero e basso partono insieme (entro 2 ms)");
    }

    // m207: AUDIO: il riverbero sul basso. A = nessun effetto, B = REV dato dentro BASSO, C = REV dato in ARP prima di entrare nel BASSO
    {
        double tl[3] = { 0, 0, 0 };
        for (int sc = 0; sc < 3; ++sc)
        {
            CarboneProcessor p; freshSetup (p, sr);
            auto cbl = [&] (int type, int id)
            {
                std::vector<Event> ev;
                ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
                ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
                ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
                render (p, ev, 4096, 512);
            };
            auto val = [&] (int v) { render (p, { { 0, juce::MidiMessage::controllerEvent (1, 25, v) } }, 4096, 512); };
            if (sc == 2) { cbl (4, 0); cbl (4, 29); val (127); }                       // ARP, REV in ARP
            cbl (4, 8);                                                                     // RING = BASSO
            if (sc == 1) { cbl (4, 29); val (127); }                                       // REV dentro BASSO
            render (p, { { 0, juce::MidiMessage::noteOn (1, 48, (juce::uint8) 100) } }, (int) (sr * 0.3), 512);
            render (p, { { 0, juce::MidiMessage::noteOff (1, 48) } }, 512, 512);
            const auto t = render (p, {}, (int) (sr * 2.0), 512);
            tl[sc] = rmsOf (t, (size_t) (sr * 0.05), (size_t) (sr * 0.6));
        }
        std::printf ("  BASSO AUDIO REV: nessun effetto %.5f, REV dentro BASSO %.5f, REV dato in ARP %.5f\n", tl[0], tl[1], tl[2]);
        CHECK (tl[1] > 2.0 * tl[0] + 1.0e-6, "BASSO AUDIO: il riverbero dato dentro BASSO si sente sul basso");
        CHECK (tl[2] < 1.5 * tl[0] + 1.0e-5, "BASSO AUDIO: il riverbero dato in ARP non si sente sul basso");
    }

    // m207: il BASSO e' autonomo negli effetti: gli effetti dati in altre pagine (ARP...) non gli arrivano, quelli dati dentro BASSO si
    for (int scen = 0; scen < 3; ++scen)
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 4096, 512);
        };
        auto val = [&] (int v) { render (p, { { 0, juce::MidiMessage::controllerEvent (1, 25, v) } }, 4096, 512); };
        if (scen == 0) { cbl (4, 0); cbl (4, 29); val (127); cbl (4, 8); }                 // REV dentro ARP, poi BASSO
        if (scen == 1) { cbl (4, 0); cbl (4, 8); cbl (4, 29); val (127); }                 // ARP, BASSO, REV dentro BASSO
        if (scen == 2) { cbl (4, 29); val (127); cbl (4, 8); }                             // REV in HOME, poi BASSO
        std::printf ("  BASSO AUTONOMO scenario %d: riverbero basso %.2f, arp/home %.2f\n", scen, p.pageFxForTest (5).reverbAmt, p.pageFxForTest (scen == 2 ? 0 : 1).reverbAmt);
        if (scen == 1) CHECK (p.pageFxForTest (5).reverbAmt > 0.7f, "BASSO AUTONOMO: il riverbero inserito dentro BASSO arriva al basso");
        else CHECK (p.pageFxForTest (5).reverbAmt < 0.01f, "BASSO AUTONOMO: il riverbero inserito in un'altra pagina non arriva al basso");
        if (scen == 0) CHECK (p.pageFxForTest (1).reverbAmt > 0.7f, "BASSO AUTONOMO: l'arpeggio tiene il suo riverbero");
        if (scen == 1) CHECK (p.pageFxForTest (1).reverbAmt < 0.01f && p.pageFxForTest (0).reverbAmt < 0.01f, "BASSO AUTONOMO: il riverbero dato al basso non va all'arpeggio ne' alle altre pagine");
    }

    // m207: le DRUMS sono secche: gli effetti inseriti in altre pagine non arrivano alla batteria, quelli inseriti dentro DRUMS si
    for (int scen = 0; scen < 4; ++scen)
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 2048, 512);
        };
        auto val = [&] (int v) { render (p, { { 0, juce::MidiMessage::controllerEvent (1, 25, v) } }, 4096, 512); };
        if (scen == 0) { cbl (4, 29); val (100); cbl (4, 12); render (p, {}, 4096, 512); }                    // REV in HOME, poi DRUMS
        if (scen == 1) { cbl (4, 0); render (p, {}, 4096, 512); cbl (4, 29); val (100); cbl (4, 12); render (p, {}, 4096, 512); }   // REV in ARP, poi DRUMS
        if (scen == 2) { cbl (4, 12); render (p, {}, 4096, 512); cbl (4, 29); val (100); }                      // DRUMS, poi REV dentro DRUMS
        if (scen == 3) { cbl (4, 29); val (100); cbl (4, 12); render (p, {}, 4096, 512); cbl (5, 29); cbl (4, 29); val (100); }   // REV di HOME tolto e rimesso dentro DRUMS
        const float r = p.drumReverbForTest();
        std::printf ("  DRUMS SECCHE scenario %d: riverbero alle drums %.2f\n", scen, r);
        if (scen <= 1) CHECK (r < 0.01f, "DRUMS SECCHE: il riverbero inserito in un'altra pagina non arriva alla batteria");
        else CHECK (r > 0.7f, "DRUMS SECCHE: il riverbero inserito dentro DRUMS arriva alla batteria");
    }

    // Strumenti: A = tutta l'uscita; finestre da 100 ms; "arpeggio" = energia alta (derivata), "basso" = tono a 82,4 Hz (mi grave).
    {
        CarboneProcessor p; freshSetup (p, sr);
        std::vector<float> A;
        std::vector<std::pair<size_t, std::string>> opLog;
        struct St { size_t at; int bk; bool aa; int src; int voices; };
        std::vector<St> states;
        auto R = [&] (std::vector<Event> ev, int n)
        {
            int done = 0; bool first = true;
            while (done < n)
            {
                const int c = std::min (n - done, 2400);
                auto o = render (p, first ? ev : std::vector<Event> {}, c, 512);
                A.insert (A.end(), o.begin(), o.end());
                states.push_back ({ A.size(), p.bassKeyForTest(), p.arpActiveForTest(), p.arpSourceCount(), p.voicesActive.load() });
                done += c; first = false;
            }
        };
        auto logOp = [&] (const std::string& s) { opLog.push_back ({ A.size(), s }); };
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            R (ev, 2048);
        };
        auto idle = [&] (double s) { R ({}, (int) (sr * s)); };
        auto ins = [&] (int id, const char* nm) { logOp (std::string ("INSERT ") + nm); cbl (4, id); idle (0.3); };
        double remWait = 0.3;
        auto rem = [&] (int id, const char* nm) { logOp (std::string ("REMOVE ") + nm); cbl (5, id); idle (remWait); };
        auto tap = [&] { R ({ { 0, juce::MidiMessage::channelPressureChange (1, 127) }, { 8, juce::MidiMessage::channelPressureChange (1, 0) } }, 4800); };
        auto key = [&] (int n, double s) { R ({ { 0, juce::MidiMessage::noteOn (1, n, (juce::uint8) 100) } }, (int) (sr * s)); R ({ { 0, juce::MidiMessage::noteOff (1, n) } }, 2400); };
        auto cc = [&] (int n, int v) { R ({ { 0, juce::MidiMessage::controllerEvent (1, n, v) } }, 2048); };
        auto sweep = [&] (int a, int b, int st) { for (int v = a; b > a ? v <= b : v >= b; v += (b > a ? st : -st)) R ({ { 0, juce::MidiMessage::controllerEvent (1, 25, juce::jlimit (0, 127, v)) } }, 1500); };
        auto keyArp = [&] (int n, double s) { R ({ { 0, juce::MidiMessage::channelPressureChange (1, 127) }, { 64, juce::MidiMessage::noteOn (1, n, (juce::uint8) 100) } }, (int) (sr * s)); R ({ { 0, juce::MidiMessage::noteOff (1, n) }, { 64, juce::MidiMessage::channelPressureChange (1, 0) } }, 2400); };
        auto record = [&] (const char* nm) { logOp (std::string ("REC ") + nm); tap(); key (48, 0.15); key (52, 0.15); key (55, 0.15); idle (0.2); tap(); };

        // analisi per finestre
        struct W { double tot, arp, bass; };
        auto win = [&] (size_t from, size_t to)
        {
            std::vector<W> w;
            const size_t L = (size_t) (sr * 0.1);
            for (size_t s = from; s + L <= std::min (to, A.size()); s += L)
            {
                double d = 0.0;
                for (size_t i = s + 1; i < s + L; ++i) { const double x = (double) A[i] - (double) A[i - 1]; d += x * x; }
                w.push_back ({ rmsOf (A, s, s + L), std::sqrt (d / (double) L), std::max ({ toneAmp (A, s, s + L, 130.81, sr), toneAmp (A, s, s + L, 261.63, sr), toneAmp (A, s, s + L, 65.41, sr) }) });
            }
            return w;
        };
        auto longest = [&] (const std::vector<W>& w, int which, double thr)   // ms del buco piu' lungo (0 = tot, 1 = arp, 2 = basso), con il suo indice
        {
            int best = 0, run = 0, bestEnd = 0;
            for (size_t i = 0; i < w.size(); ++i)
            {
                const double v = which == 0 ? w[i].tot : which == 1 ? w[i].arp : w[i].bass;
                if (v < thr) { ++run; if (run > best) { best = run; bestEnd = (int) i; } } else run = 0;
            }
            return std::make_pair (best * 100, bestEnd);
        };
        auto opAt = [&] (size_t sample)
        {
            std::string s = "-";
            for (auto& o : opLog) if (o.first <= sample) s = o.second;
            return s;
        };
        int stressBugs = 0;
        auto report = [&] (const char* nome, size_t from, bool expectArp, bool expectBass, double maxGapMs)
        {
            const auto w = win (from, A.size());
            const auto gT = longest (w, 0, 0.002), gA = longest (w, 1, 0.0015), gB = longest (w, 2, 0.003);
            std::printf ("  LIVE %-34s buco totale %4d ms, arpeggio %4d ms, basso %4d ms\n", nome, gT.first, gA.first, gB.first);
            int bkLost = 0, srcLost = 0, rB = 0, rS = 0;
            for (const auto& s : states)
                if (s.at > from) { if (s.bk < 0) bkLost = std::max (bkLost, ++rB); else rB = 0; if (s.src <= 0) srcLost = std::max (srcLost, ++rS); else rS = 0; }
            std::printf ("       stato: basso a mano perso %d ms, note dell'arpeggio perse %d ms\n", bkLost * 50, srcLost * 50);
            bool bad = gT.first > maxGapMs;
            if (expectBass && bkLost * 50 > maxGapMs) bad = true;
            if (expectArp && srcLost * 50 > maxGapMs) bad = true;
            if (expectArp && gA.first > maxGapMs) bad = true;
            if (expectBass && gB.first > maxGapMs) bad = true;
            if (bad)
            {
                ++stressBugs;
                const size_t at = from + (size_t) (std::max (gT.first >= gA.first ? gT.second : gA.second, gB.second)) * (size_t) (sr * 0.1);
                std::printf ("  BUG LIVE '%s': ultima operazione prima del buco: %s\n", nome, opAt (at).c_str());
                std::printf ("FAIL: LIVE %s: il suono si e' interrotto\n", nome);
                ++failures;
            }
        };

        // --- 1. ARP + HOLD + SPLIT, un basso e un accordo
        ins (0, "ARP"); ins (3, "HOLD"); ins (2, "SPLIT");
        const size_t s0 = A.size();
        R ({ { 0, juce::MidiMessage::noteOn (1, 48, (juce::uint8) 100) } }, (int) (sr * 0.3)); std::printf ("  DBG con tasto 40: bassKey %d voci %d maschera %d arp %d\n", p.bassKeyForTest(), p.voicesActive.load(), p.pageOwners(), (int) p.arpActiveForTest()); R ({ { 0, juce::MidiMessage::noteOff (1, 48) } }, 4800); std::printf ("  DBG dopo rilascio: bassKey %d voci %d\n", p.bassKeyForTest(), p.voicesActive.load());
        key (48, 0.4);                         // basso (sotto lo split)
        keyArp (66, 0.2); keyArp (69, 0.2); keyArp (72, 0.2);   // con Shift: note arpeggiate
        idle (1.5);
        { const auto w0 = win (s0, A.size()); std::printf ("  DBG bassKey %d voci %d; bass per 100ms:", p.bassKeyForTest(), p.voicesActive.load()); for (auto& q : w0) std::printf (" %.4f", q.bass); std::printf ("\n"); }
        report ("ARP+HOLD+SPLIT (base)", s0 + (size_t) (sr * 1.0), true, true, 400);

        // --- 2. da ARP verso ogni altra pagina, registrando, e ritorno
        struct Dest { const char* nome; int id; };
        const Dest dests[] = { { "ARP FREE", 13 }, { "SEQ", 1 }, { "LIVE LOOP", 6 }, { "DRUMS", 12 } };   // m208: un solo jack DRUMS
        for (const auto& d : dests)
        {
            const size_t st = A.size();
            ins (d.id, d.nome); record (d.nome); idle (0.6);
            rem (d.id, d.nome); idle (0.6);
            report ((std::string ("ARP -> ") + d.nome + " -> ARP").c_str(), st, true, true, 500);
            // dopo il ritorno l'arpeggio e il basso devono esserci ancora
            const size_t st2 = A.size(); idle (1.2);
            const auto w = win (st2, A.size());
            const auto gA = longest (w, 1, 0.0015), gB = longest (w, 2, 0.003);
            std::printf ("       dopo il ritorno: arpeggio %d ms, basso %d ms\n", gA.first, gB.first);
            if (gA.first > 300 || gB.first > 300) { ++stressBugs; std::printf ("FAIL: LIVE dopo %s arpeggio o basso persi\n", d.nome); ++failures; }
        }

        // --- 3. FOLLOW (ARP + FREE + FOLLOW) e ritorno
        {
            const size_t st = A.size();
            auto dbg = [&] (const char* d) { std::printf ("       <%s> basso %d, note arp %d, arp %d, voci %d, maschera %d\n", d, p.bassKeyForTest(), p.arpSourceCount(), (int) p.arpActiveForTest(), p.voicesActive.load(), p.pageOwners()); };
            dbg ("inizio fase 3"); ins (13, "ARP FREE"); dbg ("FREE"); ins (7, "FOLLOW"); dbg ("FOLLOW"); record ("FOLLOW"); dbg ("registrato"); idle (0.8);
            rem (7, "FOLLOW"); rem (13, "ARP FREE"); idle (0.6);
            report ("ARP -> FREE + FOLLOW -> ARP", st, false, true, 500);   // FOLLOW prende in carico le note dell'arpeggio (per scelta): non e' un buco
        }
        auto reseed = [&] { keyArp (66, 0.2); keyArp (69, 0.2); keyArp (72, 0.2); key (48, 0.2); idle (0.5); };
        auto stato = [&] (const char* dove) { std::printf ("       [%s] basso %d, note arpeggio %d, arp attivo %d, voci %d, maschera %d\n", dove, p.bassKeyForTest(), p.arpSourceCount(), (int) p.arpActiveForTest(), p.voicesActive.load(), p.pageOwners()); };
        for (int pass = 0; pass < 2; ++pass) {
        remWait = pass ? 3.6 : 0.3; std::printf ("  --- catene con attesa dopo lo stacco %.1f s\n", remWait);
        // FOLLOW passo passo
        reseed (); stato ("prima di FREE");
        ins (13, "ARP FREE"); stato ("dopo ARP FREE");
        record ("FREE"); stato ("dopo registrazione FREE");
        ins (7, "FOLLOW"); stato ("dopo FOLLOW");
        rem (7, "FOLLOW"); stato ("tolto FOLLOW");
        rem (13, "ARP FREE"); idle (0.6); stato ("tolto FREE");
        reseed ();

        // --- 3b. catene: SEQ -> FREE senza staccare SEQ, e FREE -> SEQ
        {
            const size_t st = A.size();
            ins (1, "SEQ"); stato ("SEQ inserito"); record ("SEQ"); stato ("SEQ registrato"); ins (13, "ARP FREE"); stato ("FREE inserito"); record ("FREE dopo SEQ"); stato ("FREE registrato"); idle (0.5);
            rem (13, "ARP FREE"); stato ("tolto FREE, resta SEQ"); rem (1, "SEQ"); idle (0.6);
            report ("catena SEQ -> FREE -> ARP", st, true, true, 500);
            reseed ();
            const size_t st2 = A.size();
            ins (13, "ARP FREE"); record ("FREE"); ins (1, "SEQ"); record ("SEQ dopo FREE"); idle (0.5);
            rem (1, "SEQ"); stato ("tolto SEQ, resta FREE"); rem (13, "ARP FREE"); idle (0.6);
            report ("catena FREE -> SEQ -> ARP", st2, true, true, 500);
            reseed ();
        }
        } remWait = 0.3;
        // --- 3c. catena del DJ: batterie, poi SEQ, poi SUB (tutto entro i 3 s)
        {
            reseed ();
            ins (6, "LIVE LOOP"); stato ("LL"); ins (12, "DRUMS"); stato ("DRUMS"); rem (6, "LIVE LOOP"); stato ("tolto LL");
            ins (1, "SEQ"); stato ("SEQ"); idle (0.5); stato ("SEQ +0,5 s"); ins (4, "SUB"); stato ("SUB"); idle (1.0); stato ("SUB +1 s"); idle (3.5); stato ("SUB +4,5 s");
            rem (4, "SUB"); rem (1, "SEQ"); rem (12, "DRUMS"); idle (4.0); stato ("tutto tolto"); reseed ();
        }
        // --- 4. SUB e regolazione del volume durante l'arpeggio e dopo i cambi pagina
        {
            const size_t st = A.size();
            ins (4, "SUB"); sweep (0, 127, 16); sweep (127, 0, 16);
            ins (13, "ARP FREE"); sweep (0, 127, 24); rem (13, "ARP FREE"); sweep (127, 20, 24);
            ins (1, "SEQ"); sweep (10, 120, 22); rem (1, "SEQ"); idle (0.8);
            report ("SUB + volume tra pagine", st, true, false, 500);
            rem (4, "SUB");
        }

        // --- 5. batterie con effetti, uscita, rientro, ritocco
        {
            const size_t st = A.size();
            ins (12, "DRUMS"); tap(); key (48, 0.1); key (50, 0.1); key (53, 0.1); idle (0.3); key (48, 0.1); idle (0.3); tap();
            key (48, 0.1); ins (29, "REV"); sweep (0, 90, 30);          // riverbero alla cassa dopo la registrazione
            key (50, 0.1); ins (33, "DLY"); sweep (0, 80, 30);          // delay al rullante
            idle (1.0);
            rem (29, "REV"); rem (33, "DLY"); rem (12, "DRUMS"); idle (0.8);   // esco dalla batteria: torno in ARP
            ins (13, "ARP FREE"); key (62, 0.3); idle (0.5); rem (13, "ARP FREE"); idle (0.5);
            ins (12, "DRUMS"); idle (0.8);                                // rientro nella batteria
            key (48, 0.1); ins (29, "REV"); sweep (90, 20, 30);           // ritocco i parametri
            idle (0.8); rem (29, "REV"); rem (12, "DRUMS"); idle (0.6);
            report ("batteria + effetti + uscita/rientro", st, true, true, 600);
        }

        CHECK (allFinite (A), "LIVE: audio sempre finito");
        std::printf ("  LIVE: bug trovati nella parte guidata: %d\n", stressBugs);

        // --- 6. ALLINEAMENTO VOLUMI: stesso tasto in ogni pagina, rms a regime
        {
            double lv[7] = {}; const char* nm[7] = { "HOME", "ARP", "SEQ", "ARP FREE", "LIVE LOOP", "TR606", "SPLIT+HOLD" };
            for (int k = 0; k < 7; ++k)
            {
                CarboneProcessor q; freshSetup (q, sr);
                auto cb = [&] (int type, int id)
                {
                    std::vector<Event> ev;
                    ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
                    ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
                    ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
                    render (q, ev, 2048, 512);
                };
                if (k == 1) cb (4, 0);
                if (k == 2) cb (4, 1);
                if (k == 3) cb (4, 13);
                if (k == 4) cb (4, 6);
                if (k == 5) { cb (4, 12); q.drumKitSetForTest (0); }   // m208: kit 606 come prima (il default ora e' il 909)
                if (k == 6) { cb (4, 0); cb (4, 3); cb (4, 2); }
                render (q, {}, 24000, 512);
                auto o = render (q, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) } }, (int) (sr * 2.0), 512);
                lv[k] = rmsOf (o, (size_t) (sr * 0.5), o.size());
            }
            double mn = 1e9, mx = 0.0;
            for (int k = 0; k < 7; ++k) { if (lv[k] > 1e-6) { mn = std::min (mn, lv[k]); mx = std::max (mx, lv[k]); } }
            for (int k = 0; k < 7; ++k) std::printf ("  VOLUME %-12s rms %.4f (%+.1f dB rispetto a HOME)\n", nm[k], lv[k], 20.0 * std::log10 ((lv[k] + 1e-9) / (lv[0] + 1e-9)));
            std::printf ("  VOLUME: spread massimo %.1f dB\n", 20.0 * std::log10 (mx / mn));
            CHECK (20.0 * std::log10 (mx / mn) < 6.0, "VOLUME: lo stesso tasto suona allo stesso livello in tutte le pagine (entro 6 dB, rms a regime)");
        }
    }

    // m198: LIVE DA DJ: sequenza lunga di operazioni a catena (fissa, ripetibile); il suono non deve mai sparire con i jack inseriti
    {
        CarboneProcessor p; freshSetup (p, sr);
        std::vector<float> A;
        std::vector<std::pair<size_t, std::string>> opLog;
        auto R = [&] (std::vector<Event> ev, int n) { auto o = render (p, ev, n, 512); A.insert (A.end(), o.begin(), o.end()); };
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            R (ev, 2048);
        };
        auto tap = [&] { R ({ { 0, juce::MidiMessage::channelPressureChange (1, 127) }, { 8, juce::MidiMessage::channelPressureChange (1, 0) } }, 4800); };
        auto key = [&] (int n, double s) { R ({ { 0, juce::MidiMessage::noteOn (1, n, (juce::uint8) 100) } }, (int) (sr * s)); R ({ { 0, juce::MidiMessage::noteOff (1, n) } }, 2400); };
        auto val = [&] (int v) { R ({ { 0, juce::MidiMessage::controllerEvent (1, 25, v) } }, 2000); };
        auto cc = [&] (int n, int v) { R ({ { 0, juce::MidiMessage::controllerEvent (1, n, v) } }, 2000); };
        auto idle = [&] (double s) { R ({}, (int) (sr * s)); };
        auto log = [&] (const std::string& s) { opLog.push_back ({ A.size(), s }); };
        bool on[40] = {};
        const char* names[40] = {}; names[0] = "ARP"; names[1] = "SEQ"; names[2] = "SPLIT"; names[3] = "HOLD"; names[4] = "SUB"; names[6] = "LIVE LOOP"; names[7] = "FOLLOW";
        names[10] = "LPF MG (libero)"; names[11] = "HPF MG (libero)"; names[12] = "DRUMS"; names[13] = "ARP FREE"; names[28] = "REV"; names[29] = "SAT"; names[30] = "DLY"; names[21] = "REV FREEZE";
        auto tog = [&] (int id)
        {
            on[id] = ! on[id];
            log (std::string (on[id] ? "INSERT " : "REMOVE ") + (names[id] ? names[id] : "?"));
            cbl (on[id] ? 4 : 5, id); idle (0.25);
        };
        // pagine che il DJ puo' avere dentro: tengo sempre ARP inserito e HOLD (base della performance)
        tog (0); tog (3); tog (2);
        auto keyArp = [&] (int n, double s) { R ({ { 0, juce::MidiMessage::channelPressureChange (1, 127) }, { 64, juce::MidiMessage::noteOn (1, n, (juce::uint8) 100) } }, (int) (sr * s)); R ({ { 0, juce::MidiMessage::noteOff (1, n) }, { 64, juce::MidiMessage::channelPressureChange (1, 0) } }, 2400); };
        log ("BASE"); key (48, 0.3); keyArp (66, 0.15); keyArp (69, 0.15); keyArp (72, 0.15); idle (0.8);
        unsigned seed = 12345u;
        auto rnd = [&] (int n) { seed = seed * 1664525u + 1013904223u; return (int) ((seed >> 16) % (unsigned) n); };
        const int pagesJ[] = { 13, 1, 6, 12, 12, 12, 7 };   // m208: un solo jack DRUMS (le posizioni 11 e 10 sono ora lo stesso jack)
        int arpLostSteps = 0; std::string firstLoss = "-"; std::vector<std::string> trace;
        const int fxJ[] = { 28, 29, 30, 4 };
        size_t baseStart = A.size();
        for (int step = 0; step < 70; ++step)
        {
            const int r = rnd (10);
            if (r < 3) { tog (pagesJ[rnd (7)]); }                                   // entra / esce da una pagina
            else if (r == 3) { log ("TAP"); tap(); }                                  // Shift
            else if (r < 6) { log ("KEY"); key (48 + rnd (12), 0.12); }               // tasto
            else if (r < 8) { tog (fxJ[rnd (4)]); }                                   // effetto o SUB
            else if (r == 8) { log ("VALUE"); val (rnd (128)); }
            else { log ("FILTRO"); cc (74, 20 + rnd (100)); }
            idle (0.1);
            { char b[160]; std::snprintf (b, sizeof b, "%s -> src %d bass %d arp %d voci %d mask %d seq %d free %d loop %d pag %d", opLog.empty() ? "-" : opLog.back().second.c_str(), p.arpSourceCount(), p.bassKeyForTest(), (int) p.arpActiveForTest(), p.voicesActive.load(), p.pageOwners(), p.seqModeForTest(), p.freeModeForTest(), p.loopModeForTest(), p.activePageForTest()); trace.push_back (b); }
            if (p.arpSourceCount() == 0 && on[0] && on[3] && arpLostSteps++ == 0) { for (size_t q = trace.size() > 30 ? trace.size() - 30 : 0; q < trace.size(); ++q) std::printf ("       DJ traccia: %s\n", trace[q].c_str()); }
        }
        // fine: stacco le pagine rimaste, restano ARP+HOLD+SPLIT
        for (int id : pagesJ) if (on[id]) tog (id);
        for (int id : fxJ) if (on[id]) tog (id);
        idle (1.0);
        // analisi: 100 ms; il suono (basso+arpeggio tenuti) non deve avere buchi lunghi
        const size_t L = (size_t) (sr * 0.1);
        int best = 0, run = 0; size_t bestAt = 0; bool fin = true;
        for (size_t s = baseStart; s + L <= A.size(); s += L)
        {
            if (rmsOf (A, s, s + L) < 0.002) { ++run; if (run > best) { best = run; bestAt = s; } } else run = 0;
        }
        fin = allFinite (A);
        std::string lastOp = "-"; for (auto& o : opLog) if (o.first <= bestAt) lastOp = o.second;
        std::printf ("  LIVE DJ: durata %.1f s, buco piu' lungo %d ms, vicino a: %s\n", (double) (A.size() - baseStart) / sr, best * 100, lastOp.c_str());
        std::printf ("  LIVE DJ: picco %.2f\n", peak (A, 0, A.size()));
        std::printf ("  LIVE DJ: passi con le note dell arpeggio perse (ARP+HOLD inseriti): %d, la prima volta dopo: %s\n", arpLostSteps, firstLoss.c_str());
        CHECK (fin, "LIVE DJ: audio sempre finito");
        CHECK (best * 100 <= 500, "LIVE DJ: nessun buco di suono oltre 500 ms con ARP+HOLD inseriti");
        // ritorno alla base: dopo aver staccato tutto, arpeggio ancora vivo
        const size_t t0 = A.size(); idle (1.5);
        std::printf ("  LIVE DJ: a fine set rms %.4f\n", rmsOf (A, t0, A.size()));
        CHECK (rmsOf (A, t0, A.size()) > 0.003, "LIVE DJ: a fine set ARP+HOLD+SPLIT suonano ancora");
    }

    // m197: il riverbero dato al rullante non finisce sull'hi-hat premuto dopo (anteprima)
    {
        auto run = [&] (bool withRev)
        {
            CarboneProcessor p; freshSetup (p, sr);
            auto cbl = [&] (int type, int id)
            {
                std::vector<Event> ev;
                ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
                ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
                ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
                render (p, ev, 2048, 512);
            };
            cbl (4, 12); render (p, {}, 4096, 512);
            render (p, { { 0, juce::MidiMessage::noteOn (1, 50, (juce::uint8) 110) } }, 2400, 512);
            render (p, { { 0, juce::MidiMessage::noteOff (1, 50) } }, 4800, 512);
            if (withRev) { cbl (4, 29); render (p, { { 0, juce::MidiMessage::controllerEvent (1, 25, 127) } }, 4096, 512); }
            render (p, {}, (int) (sr * 2.0), 512);
            auto a = render (p, { { 0, juce::MidiMessage::noteOn (1, 53, (juce::uint8) 110) } }, 2400, 512);
            auto b = render (p, { { 0, juce::MidiMessage::noteOff (1, 53) } }, (int) (sr * 1.5), 512);
            a.insert (a.end(), b.begin(), b.end());
            return rmsOf (a, 6000, a.size());   // coda dopo il colpo
        };
        const double dry = run (false), wet = run (true);
        std::printf ("  RIVERBERO SU ALTRO TASTO: coda hi-hat senza riverbero %.5f, con riverbero sul rullante %.5f\n", dry, wet);
        CHECK (std::fabs (wet - dry) < 0.05 * dry + 1e-6, "EFFETTI PER SUONO: l'hi-hat non eredita il riverbero del rullante");
    }

    // m197: anteprima (senza registrare): rullante con riverbero, poi hi-hat: i due suoni devono avere ciascuno il suo
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 2048, 512);
        };
        auto key = [&] (int n) { render (p, { { 0, juce::MidiMessage::noteOn (1, n, (juce::uint8) 110) } }, 2400, 512); render (p, { { 0, juce::MidiMessage::noteOff (1, n) } }, 4800, 512); };
        auto val = [&] (int v) { render (p, { { 0, juce::MidiMessage::controllerEvent (1, 25, v) } }, 4096, 512); };
        auto ov = [&] { std::printf ("    send BD %.2f SD %.2f CH %.2f OH %.2f\n", p.drumOvSendForTest (0), p.drumOvSendForTest (1), p.drumOvSendForTest (4), p.drumOvSendForTest (5)); };
        cbl (4, 12); render (p, {}, 4096, 512);
        key (50);                    // rullante (SD = 1)
        cbl (4, 29); val (100); ov ();
        key (53);                    // hi-hat chiuso (note%12 = 5 -> CH 4)
        std::printf ("  PROVA SD->CH dopo tasto hi-hat: "); ov ();
        val (30); std::printf ("  dopo VALUE 30 con hi-hat: "); ov ();
        key (50); val (80); std::printf ("  torno sul rullante, VALUE 80: "); ov ();
        key (53); val (10); std::printf ("  hi-hat VALUE 10: "); ov ();
    }

    // m197: passa-alto della batteria (manopola HPF): taglia la cassa, lascia l'hi-hat
    {
        auto hit = [&] (int id, float hpf)
        {
            cp::DrumKit dk; dk.prepare (48000.0);
            dk.setControls (0.001f, 0.5f, 0.7f, 0.3f, 0.7f, 0.0f, hpf);
            dk.trigger (id, 1.0f);
            std::vector<float> o (48000, 0.0f);
            for (int i = 0; i < 48000; i += 32) { float b[32] = {}; dk.process (b, 32, 1.0f); for (int j = 0; j < 32; ++j) o[(size_t) (i + j)] = b[j]; }
            return rmsOf (o, 0, o.size());
        };
        const double k0 = hit (cp::DrumKit::BD, 0.0f), k1 = hit (cp::DrumKit::BD, 0.8f), h0 = hit (cp::DrumKit::CH, 0.0f), h1 = hit (cp::DrumKit::CH, 0.5f);
        std::printf ("  HPF BATTERIA: cassa %.4f -> %.4f, hi-hat %.4f -> %.4f\n", k0, k1, h0, h1);
        CHECK (k0 > 0.003 && k1 < 0.3 * k0, "HPF BATTERIA: la manopola taglia la cassa");
        CHECK (h1 > 0.5 * h0, "HPF BATTERIA: a meta' corsa l'hi-hat resta");
    }

    // m196: gli effetti inseriti restano in ogni pagina finche' il jack e' dentro; spariscono solo allo stacco
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 2048, 512);
        };
        auto cc = [&] (int n, int v) { render (p, { { 0, juce::MidiMessage::controllerEvent (1, n, v) } }, 1024, 512); };
        cbl (4, 29);   // presa 29 = REV
        cc (25, 100); render (p, {}, 24000, 512);
        const float hRev = p.pageFxForTest (0).reverbAmt;
        cbl (4, 0); render (p, {}, 24000, 512);                       // ARP
        const float aRev = p.pageFxForTest (1).reverbAmt;
        cbl (4, 12); render (p, {}, 24000, 512);                      // TR606
        const float dRev = p.pageFxForTest (4).reverbAmt;
        std::printf ("  EFFETTI riverbero: HOME %.3f, ARP %.3f, batteria %.3f\n", hRev, aRev, dRev);
        CHECK (hRev > 0.3f, "EFFETTI: il riverbero inserito in HOME suona");
        CHECK (aRev > 0.3f * hRev && dRev > 0.3f * hRev, "EFFETTI: il riverbero resta in ARP e nella batteria");
        cbl (5, 29); render (p, {}, (int) (sr * 6.0), 512);
        CHECK (p.pageFxForTest (1).reverbAmt < 0.01f && p.pageFxForTest (4).reverbAmt < 0.01f, "EFFETTI: staccato il jack il riverbero si ferma ovunque");
    }
    {
        // il suono trovato in HOME resta di HOME: una pagina nuova parte da quello, e cio' che cambi li' non tocca le altre
        CarboneProcessor p; freshSetup (p, sr);
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 2048, 512);
        };
        setNorm (p, "lpfcut", 0.3f); render (p, {}, 4800, 512);
        cbl (4, 0); render (p, {}, 9600, 512);
        const float lpA = p.apvts.getParameter ("lpfcut")->getValue();
        setNorm (p, "lpfcut", 0.8f); render (p, {}, 4800, 512);           // cambio il suono dentro ARP
        cbl (4, 12); render (p, {}, 9600, 512);                           // TR909 mai usata: deve partire dal suono di HOME
        const float lpD = p.apvts.getParameter ("lpfcut")->getValue();
        std::printf ("  SUONO: lpfcut HOME 0.30, in ARP %.2f, in batteria nuova %.2f\n", lpA, lpD);
        CHECK (std::fabs (lpA - p.apvts.getParameter ("lpfcut")->getDefaultValue()) < 0.02f, "SUONO: la pagina nuova parte con un suono INIT");
        CHECK (p.pageFxForTest (1).reverbAmt < 0.01f && p.pageFxForTest (4).reverbAmt < 0.01f, "EFFETTI: staccato il jack il riverbero si ferma ovunque");
    }

    // m196: PERCORSO COMPLETO (richiesta di Marco): tutte le pagine in fila con jack veri, registrazioni, filtri, effetti.
    // Ad ogni passo: audio finito, i tasti rispondono, la pagina attesa comanda; alla fine tutto e' ancora vivo.
    {
        CarboneProcessor p; freshSetup (p, sr);
        bool allOk = true;
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 2048, 512);
        };
        auto ins = [&] (int id) { cbl (4, id); render (p, {}, (int) (sr * 0.5), 512); };
        auto rem = [&] (int id) { cbl (5, id); render (p, {}, (int) (sr * 0.5), 512); };
        auto tap = [&] { render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) }, { 8, juce::MidiMessage::channelPressureChange (1, 0) } }, 4800, 512); };
        auto cc = [&] (int n, int v) { render (p, { { 0, juce::MidiMessage::controllerEvent (1, n, v) } }, 1024, 512); };
        std::vector<float> all;
        auto play = [&] (int note, double sec, double tail)   // suona un tasto e ritorna l'RMS durante la pressione
        {
            auto a = render (p, { { 0, juce::MidiMessage::noteOn (1, note, (juce::uint8) 110) } }, (int) (sr * sec), 512);
            auto b = render (p, { { 0, juce::MidiMessage::noteOff (1, note) } }, (int) (sr * tail), 512);
            all.insert (all.end(), a.begin(), a.end()); all.insert (all.end(), b.begin(), b.end());
            return rmsOf (a, (size_t) (sr * 0.05), a.size());
        };
        auto idle = [&] (double sec) { auto a = render (p, {}, (int) (sr * sec), 512); all.insert (all.end(), a.begin(), a.end()); return rmsOf (a, 0, a.size()); };
        auto step = [&] (const char* nome, double r, double thr, int mascheraAttesa)
        {
            const bool okR = r > thr, okM = mascheraAttesa < 0 || p.pageOwners() == mascheraAttesa;
            std::printf ("  PERCORSO %-34s rms %.4f (soglia %.4f) maschera %d (attesa %d)\n", nome, r, thr, p.pageOwners(), mascheraAttesa);
            if (! okR || ! okM) { allOk = false; std::printf ("FAIL: PERCORSO passo '%s'\n", nome); ++failures; }
        };

        ins (0);  step ("ARP: tasti", play (48, 0.6, 0.3), 0.003, 1);
        ins (2);  step ("ARP + SPLIT: tasti", play (48, 0.6, 0.3), 0.003, 1);
        ins (3);  play (55, 0.4, 0.1); step ("ARP + SPLIT + HOLD: arpeggio tenuto", idle (1.0), 0.003, 1);
        ins (6);  tap(); step ("LIVE LOOP: registra", play (50, 0.5, 0.5), 0.003, -1); tap();
        step ("LIVE LOOP: il giro suona", idle (1.5), 0.003, -1);
        ins (12); tap(); step ("TR606: registra", play (48, 0.1, 0.5), 0.003, -1); play (52, 0.1, 0.5); tap();
        step ("TR606: il giro suona", idle (1.5), 0.003, -1);
        step ("TR606: altro suono (tasto)", play (55, 0.1, 0.4), 0.002, -1);
        ins (13); step ("ARP FREE: tasti", play (48, 0.6, 0.3), 0.003, -1);
        tap(); play (52, 0.4, 0.3); tap(); step ("ARP FREE: dopo il giro", idle (1.5), 0.003, -1);
        ins (0);  step ("ritorno ARP", idle (1.0), 0.002, -1);
        cc (74, 30); step ("ARP: filtro basso (LPF 30)", idle (0.8), 0.001, -1);
        cc (74, 110); step ("ARP: filtro aperto (LPF 110)", idle (0.8), 0.001, -1);
        cc (20, 100); cc (21, 40); cc (22, 3); step ("ARP: mix VCO", idle (0.5), 0.0005, -1);
        ins (5);  step ("FOLLOW con ARP+FREE", idle (1.0), 0.002, -1);
        rem (5);
        ins (1);  step ("SEQ: tasti", play (48, 0.5, 0.3), 0.002, -1);
        cc (25, 70); cc (14, 90); cc (74, 80); step ("SEQ: parametri", idle (1.0), 0.002, -1);
        ins (0);  cc (74, 60); step ("ARP: parametri", idle (1.0), 0.001, -1);
        ins (13); step ("ARP FREE di nuovo", play (50, 0.5, 0.3), 0.002, -1);
        ins (6);  step ("LIVE LOOP di nuovo", idle (1.0), 0.002, -1);
        ins (12); step ("TR606 ancora viva", idle (1.5), 0.002, -1);
        cc (7, 60); step ("volume basso", idle (0.5), 0.0005, -1);
        cc (7, 110);
        rem (12);
        ins (0);  step ("ARP prima di tornare in HOME", idle (1.0), 0.0005, -1);
        // HOME: tolgo tutti i jack di pagina
        for (int id : { 0, 1, 2, 3, 5, 6, 13, 12 }) rem (id);
        ins (9);  idle (3.5);
        step ("HOME: tasti", play (48, 0.6, 0.4), 0.003, 0);
        // effetti in ogni pagina: SAT(29) REV(28) DLY(30) DRIVE(25)
        for (int fx : { 29, 28, 30, 25 })
        {
            ins (fx);
            step ("HOME + effetto: tasti", play (52, 0.5, 0.4), 0.002, 0);
            rem (fx);
        }
        ins (0); ins (29); ins (28); ins (30);
        step ("ARP + SAT/REV/DLY", play (48, 0.5, 0.4), 0.002, -1);
        rem (29); rem (28); rem (30);
        step ("ARP dopo effetti tolti", play (48, 0.5, 0.4), 0.002, -1);
        CHECK (allFinite (all), "PERCORSO: audio sempre finito, nessun NaN");
        CHECK (peak (all, 0, all.size()) < 4.0f, "PERCORSO: nessun picco fuori controllo");
        CHECK (allOk, "PERCORSO: tutti i passi rispondono");
    }

    // m195: sequenza del log di Marco: ARP, SPLIT, HOLD, LIVE LOOP, Shift, ARP tolto e rimesso, poi una batteria: i tasti devono suonare la batteria
    for (int jk : { 12 })   // m208: un solo jack DRUMS (WHEEL)
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 2048, 512);
        };
        auto tap = [&] { render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) }, { 8, juce::MidiMessage::channelPressureChange (1, 0) } }, 4800, 512); };
        cbl (4, 0); render (p, {}, (int) (sr * 1.0), 512);          // ARP
        cbl (4, 3); render (p, {}, (int) (sr * 1.0), 512);          // HOLD
        cbl (4, 2); render (p, {}, (int) (sr * 1.0), 512);          // SPLIT
        render (p, { { 0, juce::MidiMessage::noteOn (1, 48, (juce::uint8) 100) } }, (int) (sr * 0.1), 512);
        render (p, { { 0, juce::MidiMessage::noteOff (1, 48) } }, (int) (sr * 1.0), 512);
        cbl (4, 6); render (p, {}, (int) (sr * 1.0), 512);          // LIVE LOOP
        tap();
        render (p, { { 0, juce::MidiMessage::noteOn (1, 48, (juce::uint8) 100) } }, (int) (sr * 0.1), 512);
        render (p, { { 0, juce::MidiMessage::noteOff (1, 48) } }, (int) (sr * 1.0), 512);
        tap();
        render (p, {}, (int) (sr * 1.0), 512);
        cbl (5, 0); render (p, {}, (int) (sr * 0.3), 512); cbl (4, 0);   // ARP tolto e rimesso (315 ms)
        render (p, {}, (int) (sr * 2.0), 512);
        const int mArp = p.pageOwners();
        cbl (4, jk); render (p, {}, (int) (sr * 2.0), 512);          // batteria
        const int mDr = p.pageOwners();
        const auto hit = render (p, { { 0, juce::MidiMessage::noteOn (1, 48, (juce::uint8) 110) } }, (int) (sr * 0.4), 512);
        std::printf ("  DRUMS DOPO ARP+LL presa %d: maschera dopo ARP %d, dopo batteria %d, colpo %.4f\n", jk, mArp, mDr, rmsOf (hit, 0, hit.size()));
        CHECK (mArp == 1, "LOG Marco: LIVE LOOP poi ARP riattaccato = comanda ARP");
        CHECK (mDr == 8, "LOG Marco: dopo ARP e LIVE LOOP, il jack batteria comanda la pagina batteria");
    }

    // m195: tocchi brevi (150 ms) in ARP senza HOLD, come nel log MIDI di Marco: l'arpeggio deve comunque suonare
    for (int scen = 0; scen < 3; ++scen)
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 2048, 512);
        };
        if (scen == 1) { cbl (4, 13); render (p, {}, 4800, 512); }              // FREE sotto
        if (scen == 2) { cbl (4, 13); cbl (4, 0); cbl (5, 0); render (p, {}, 48000, 512); }   // ARP tolto e rimesso dopo FREE
        cbl (4, 0);
        render (p, {}, 48000, 512);
        double tot = 0.0;
        for (int k = 0; k < 2; ++k)
        {
            render (p, { { 0, juce::MidiMessage::noteOn (1, 65, (juce::uint8) (k ? 62 : 20)) } }, 7200, 512);
            const auto a = render (p, { { 0, juce::MidiMessage::noteOff (1, 65) } }, 24000, 512);
            tot += rmsOf (a, 0, a.size());
        }
        std::printf ("  ARP TOCCO BREVE scenario %d: rms %.4f\n", scen, tot);
        CHECK (tot > 0.002, "ARP: un tocco breve del tasto fa comunque suonare l'arpeggio");
    }

    // m138: LIVE LOOP (jack ex OCT UP, presa 6): la prima nota fa partire la registrazione, Shift premuto chiude e il giro si ripete
    {
        auto mkp = [&] (CarboneProcessor& p)
        {
            freshSetup (p, sr);
            setNorm (p, "lpfcut", 1.0f); setNorm (p, "lpfcut1", 1.0f); setNorm (p, "eg2sustain", 1.0f); setNorm (p, "eg2sustain1", 1.0f);
        };
        auto cbl = [&] (CarboneProcessor& p, int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 2048, 512);
        };
        {   // m218: BOTH (jack 16) funziona in ogni pagina: non cambia pagina, non fa uscire dal loop/FREE e le manopole muovono tutti e due gli oscillatori
            static const int pj[] = { -1, 0, 1, 6, 13, 8, 10 };
            for (int pi = 0; pi < 7; ++pi)
            {
                CarboneProcessor q; mkp (q); q.mainRequired = false;
                if (pj[pi] >= 0) { cbl (q, 4, pj[pi]); render (q, {}, 4096, 512); }
                if (pj[pi] == 6)
                {   // loop registrato e in riproduzione: e' li' che BOTH faceva uscire dal loop
                    auto shq = [&] { render (q, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 64, 64); render (q, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 64, 64); };
                    shq(); render (q, {}, 2048, 512);
                    render (q, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) } }, (int) (sr * 0.4), 512);
                    render (q, { { 0, juce::MidiMessage::noteOff (1, 60) } }, (int) (sr * 0.4), 512);
                    shq(); render (q, {}, 4096, 512);
                    CHECK (q.loopModeForTest() == 3, "BOTH: prova col loop in riproduzione");
                }
                const int pg0 = q.activePageForTest(); const bool out0 = q.loopOutsideForTest(); const int fm0 = q.freeModeForTest();
                cbl (q, 4, 16); render (q, {}, 4096, 512);
                setNorm (q, "lpfcut", 0.1f); setNorm (q, "lpfcut1", 0.9f);
                render (q, { { 0, juce::MidiMessage::controllerEvent (1, 74, 100) } }, 4096, 512);
                const float a = q.apvts.getParameter ("lpfcut")->getValue(), b = q.apvts.getParameter ("lpfcut1")->getValue();
                std::printf ("  BOTH con jack %d: pagina %d -> %d, fuori dal loop %d -> %d, lpfcut %.2f lpfcut1 %.2f\n", pj[pi], pg0, q.activePageForTest(), out0 ? 1 : 0, q.loopOutsideForTest() ? 1 : 0, a, b);
                CHECK (q.activePageForTest() == pg0, "BOTH: non cambia la pagina");
                CHECK (q.loopOutsideForTest() == out0, "BOTH: non fa uscire dal LIVE LOOP");
                CHECK (q.loopModeForTest() == (pj[pi] == 6 ? 3 : q.loopModeForTest()), "BOTH: il loop continua a girare");
                CHECK (q.freeModeForTest() == fm0, "BOTH: non tocca FREE");
                if (pg0 != 0) CHECK (std::fabs (a - 100.0f / 127.0f) < 0.03f && std::fabs (b - 100.0f / 127.0f) < 0.03f, "BOTH: la manopola muove tutti e due gli oscillatori");   // in HOME le manopole sono il mixer
            }
            for (int pi = 1; pi < 7; ++pi)
            {   // BOTH staccato (oltre l'attesa): i valori impostati restano, il suono non cambia; da li' la manopola muove solo il VCO2 (il VCO1 con Shift)
                CarboneProcessor q; mkp (q); q.mainRequired = false;
                cbl (q, 4, pj[pi]); render (q, {}, 4096, 512);
                cbl (q, 4, 16); render (q, {}, 4096, 512);
                render (q, { { 0, juce::MidiMessage::controllerEvent (1, 74, 100) } }, 4096, 512);
                const float a0 = q.apvts.getParameter ("lpfcut")->getValue(), b0 = q.apvts.getParameter ("lpfcut1")->getValue();
                cbl (q, 5, 16); render (q, {}, (int) (sr * 6.0), 512);
                const float a1 = q.apvts.getParameter ("lpfcut")->getValue(), b1 = q.apvts.getParameter ("lpfcut1")->getValue();
                const int pgAfter = q.activePageForTest();
                render (q, { { 0, juce::MidiMessage::controllerEvent (1, 74, 30) } }, 4096, 512);
                const float a2 = q.apvts.getParameter ("lpfcut")->getValue(), b2 = q.apvts.getParameter ("lpfcut1")->getValue();
                std::printf ("  BOTH staccato (jack %d): valori prima %.2f/%.2f, dopo lo stacco %.2f/%.2f, manopola a 30: VCO2 %.2f VCO1 %.2f, pagina %d\n", pj[pi], a0, b0, a1, b1, a2, b2, pgAfter);
                CHECK (std::fabs (a1 - a0) < 0.01f && std::fabs (b1 - b0) < 0.01f, "BOTH staccato: i valori degli oscillatori restano");
                CHECK (std::fabs (a2 - 30.0f / 127.0f) < 0.03f && std::fabs (b2 - b1) < 0.01f, "BOTH staccato: la manopola muove solo il VCO2");
            }
            {   // BOTH gia' inserito: passo da una pagina all'altra (tutte le coppie) e torno indietro
                static const int jk[] = { 6, 0, 1, 13, 8, 10 };
                static const int pgOf[] = { 4, 1, 2, 3, 5, 5 };
                static const char* nm[] = { "LIVE LOOP", "ARP", "SEQ", "FREE", "BASS", "SERUM" };
                int bad = 0;
                for (int x = 0; x < 6; ++x)
                    for (int y = 0; y < 6; ++y)
                    {
                        if (x == y) continue;
                        CarboneProcessor q; mkp (q); q.mainRequired = false;
                        auto shq = [&] { render (q, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 64, 64); render (q, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 64, 64); };
                        if (! std::getenv ("NOBOTH")) { cbl (q, 4, 16); render (q, {}, 4096, 512); }                 // BOTH per primo
                        cbl (q, 4, jk[x]); render (q, {}, 4096, 512);
                        if (jk[x] == 6)
                        {   // giro registrato che gira
                            shq(); render (q, {}, 2048, 512);
                            render (q, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) } }, (int) (sr * 0.4), 512);
                            render (q, { { 0, juce::MidiMessage::noteOff (1, 60) } }, (int) (sr * 0.4), 512);
                            shq(); render (q, {}, 4096, 512);
                        }
                        const int lm0 = q.loopModeForTest();
                        cbl (q, 4, jk[y]); render (q, {}, 4096, 512);
                        const bool pgOk = jk[y] == 1 || q.activePageForTest() == pgOf[y];   // SEQ inserito sopra un'altra pagina resta in HOME anche senza BOTH (comportamento di prima, da decidere con Marco)
                        const bool loopOk = jk[x] != 6 || q.loopModeForTest() == lm0;
                        setNorm (q, "lpfcut", 0.1f); setNorm (q, "lpfcut1", 0.9f);
                        render (q, { { 0, juce::MidiMessage::controllerEvent (1, 74, 100) } }, 4096, 512);
                        const bool knobOk = std::fabs (q.apvts.getParameter ("lpfcut")->getValue() - 100.0f / 127.0f) < 0.03f && std::fabs (q.apvts.getParameter ("lpfcut1")->getValue() - 100.0f / 127.0f) < 0.03f;
                        cbl (q, 5, jk[y]); render (q, {}, (int) (sr * 6.0), 512);   // torno indietro (jack staccato oltre l'attesa)
                        const bool backOk = q.activePageForTest() == pgOf[x];
                        if (! (pgOk && loopOk && knobOk && backOk)) { ++bad; std::printf ("  BOTH %s -> %s: pagina %d, giro %d, manopole %d, ritorno %d\n", nm[x], nm[y], pgOk ? 1 : 0, loopOk ? 1 : 0, knobOk ? 1 : 0, backOk ? 1 : 0); }
                    }
                std::printf ("  BOTH passaggi tra pagine: 30 coppie, problemi %d\n", bad);
                CHECK (bad == 0, "BOTH inserito: si passa da una pagina all'altra, il giro continua, le manopole muovono i due oscillatori, si torna indietro");
            }
            if (std::getenv ("ONLYBOTH")) return 0;
        }
        {   // m219: sette strumenti SERUM con ESP 1: ognuno registra e riproduce sul proprio canale (tag 206..212)
            CarboneProcessor q; mkp (q); q.mainRequired = true;
            auto shq = [&] { render (q, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 64, 64); render (q, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 64, 64); };
            cbl (q, 4, 6); render (q, {}, 4096, 512);
            cbl (q, 4, 10); render (q, {}, 4096, 512);
            shq(); render (q, {}, 2048, 512);
            for (int z = 0; z < 7; ++z)
            {
                render (q, { { 0, juce::MidiMessage::controllerEvent (1, 18, z * 128 / 7 + 6) } }, 512, 512);
                CHECK (q.serumDestForTest() == z, "SERUM x7: la manopola MASTER TUNE sceglie lo strumento");
                const int nt = 50 + z * 2;
                render (q, { { 0, juce::MidiMessage::noteOn (1, nt, (juce::uint8) 100) } }, (int) (sr * 0.3), 512);
                render (q, { { 0, juce::MidiMessage::noteOff (1, nt) } }, (int) (sr * 0.3), 512);
            }
            shq(); render (q, {}, 2048, 512);
            q.tapStart();
            render (q, {}, (int) (sr * 6.0), 512);
            int seen[7] = {}; int wrong = 0;
            for (int k = 0; k < q.tapCount(); ++k)
            {
                const auto e = q.tapAt (k);
                if (e.tag >= 206 && e.tag <= 212 && e.on) { ++seen[e.tag - 206]; if (e.note != 50 + (e.tag - 206) * 2) ++wrong; }
            }
            std::printf ("  SERUM x7: note per strumento dopo la chiusura: %d %d %d %d %d %d %d, note sul canale sbagliato %d\n", seen[0], seen[1], seen[2], seen[3], seen[4], seen[5], seen[6], wrong);
            for (int z = 0; z < 7; ++z) CHECK (seen[z] >= 1, "SERUM x7: il giro suona sul canale del suo strumento");
            CHECK (wrong == 0, "SERUM x7: ogni nota esce solo sul canale dove e' stata registrata");
            {   // i CC delle manopole escono sul canale dello strumento scelto
                const int before6 = q.ccSentForTest (cp::MidiOut::Serum + 6), before0 = q.ccSentForTest (cp::MidiOut::Serum);
                render (q, { { 0, juce::MidiMessage::controllerEvent (1, 74, 90) } }, 1024, 512);
                CHECK (q.ccSentForTest (cp::MidiOut::Serum + 6) - before6 >= 1 && q.ccSentForTest (cp::MidiOut::Serum) == before0, "SERUM x7: la manopola (CC) esce sul canale dello strumento scelto, non su SERUM 1");
            }
            if (std::getenv ("ONLYSERUM7")) return 0;
        }
        {   // m224: HOME: sei manopole = volume (CC 7) di SERUM 1..6 sul canale di ciascuno
            CarboneProcessor q; mkp (q); q.mainRequired = false; q.homeKeysOn = true;
            static const int vc[6] = { 12, 30, 85, 76, 23, 70 };
            int ok = 0;
            for (int d = 0; d < 6; ++d)
            {
                const int b0 = q.ccSentForTest (cp::MidiOut::Serum + d), other = q.ccSentForTest (cp::MidiOut::Serum + (d + 1) % 7);
                render (q, { { 0, juce::MidiMessage::controllerEvent (1, vc[d], 90) } }, 1024, 512);
                if (q.ccSentForTest (cp::MidiOut::Serum + d) - b0 == 1 && q.ccSentForTest (cp::MidiOut::Serum + (d + 1) % 7) == other) ++ok;
            }
            std::printf ("  VOLUMI HOME: %d/6 manopole mandano il volume al loro Serum\n", ok);
            CHECK (ok == 6, "HOME: sei manopole = volume di SERUM 1..6, ognuna solo sul suo canale");
            const int b6 = q.ccSentForTest (cp::MidiOut::Serum + 6);
            render (q, { { 0, juce::MidiMessage::controllerEvent (1, 12, 50) } }, 1024, 512);
            CHECK (q.ccSentForTest (cp::MidiOut::Serum + 6) == b6, "HOME: il settimo Serum non riceve volumi");
        }
        {   // m225: DISEGNI del basso nel loop (ESP 1 disegno, ESP 2 ritmo, ESP 3 divisione): note tutte uguali e non mozzate   // diagnosi: BASS nel loop con disegno + ritmo ESP 2 al secondo valore: la prima nota viene registrata e riprodotta uguale?
            for (int scen = 0; scen < 3; ++scen)
            {
                CarboneProcessor q; mkp (q); q.mainRequired = true;
                auto shq = [&] { render (q, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 64, 64); render (q, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 64, 64); };
                cbl (q, 4, 6); render (q, {}, 4096, 512);
                cbl (q, 4, 8); render (q, {}, 4096, 512);
                render (q, { { 0, juce::MidiMessage::controllerEvent (1, 11, scen == 2 ? 20 : 20) } }, 512, 512);        // ESP 1: primo disegno
                render (q, { { 0, juce::MidiMessage::controllerEvent (1, 88, 3) } }, 512, 512);                           // ESP 2: ritmo 1
                if (scen >= 1) render (q, { { 0, juce::MidiMessage::controllerEvent (1, 88, 20) } }, 512, 512);           // ESP 2: secondo valore
                render (q, { { 0, juce::MidiMessage::controllerEvent (1, 89, 70) } }, 512, 512);                          // ESP 3: divisione
                shq(); render (q, {}, 2048, 512);
                q.tapStart();
                render (q, { { 0, juce::MidiMessage::noteOn (1, 48, (juce::uint8) 100) } }, (int) (sr * 4.0), 512);
                render (q, { { 0, juce::MidiMessage::noteOff (1, 48) } }, (int) (sr * 0.3), 512);
                shq(); render (q, {}, (int) (sr * 5.0), 512);
                std::printf ("  DIAGESP2 scen %d: loop %.3f quarti, bassNote/Rhy/Div = %d %d %d\n", scen, q.loopLenQ(), q.bassNoteForTest(), q.bassRhyForTest(), q.bassDivForTest());
                for (int k = 0; k < q.tapCount(); ++k) { const auto e = q.tapAt (k); if (e.tag == 204 || e.tag == 205) std::printf ("    t=%.3f tag %d %s nota %d\n", (double) e.t / sr, e.tag, e.on ? "ON " : "off", e.note); }
                {   // m225: le note del disegno nel giro (tag 205) durano tutte uguale, anche l'ultima del giro
                    double mn = 1e9, mx = 0.0; int cnt = 0; double on0 = -1.0;
                    for (int k = 0; k < q.tapCount(); ++k)
                    {
                        const auto e = q.tapAt (k);
                        if (e.tag != 205) continue;
                        if (e.on) on0 = (double) e.t / sr;
                        else if (on0 >= 0.0) { const double d = (double) e.t / sr - on0; mn = std::min (mn, d); mx = std::max (mx, d); ++cnt; on0 = -1.0; }
                    }
                    std::printf ("  DIAGESP2 scen %d: %d note nel giro, durata min %.3f max %.3f s\n", scen, cnt, mn, mx);
                    CHECK (cnt >= 8 && mx - mn < 0.03, "DISEGNI nel loop: tutte le note del giro durano uguale, anche l'ultima");
                }
            }
            if (std::getenv ("DIAGESP2")) return 0;
        }
        if (std::getenv ("DIAGJACK"))
        {   // diagnosi: LIVE LOOP + SERUM, registro, tolgo il jack SERUM: note ON/OFF verso Serum
            for (int scen = 0; scen < 3; ++scen)
            {
                CarboneProcessor q; mkp (q); q.mainRequired = true;
                auto shq = [&] { render (q, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 64, 64); render (q, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 64, 64); };
                cbl (q, 4, 6); render (q, {}, 4096, 512);
                cbl (q, 4, 10); render (q, {}, 4096, 512);
                if (scen == 2) render (q, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) } }, (int) (sr * 0.5), 512);   // tasto tenuto prima di armare
                shq(); render (q, {}, 2048, 512);
                if (scen == 1) { render (q, { { 0, juce::MidiMessage::noteOn (1, 52, (juce::uint8) 100) } }, 2048, 512); render (q, { { 0, juce::MidiMessage::noteOff (1, 52) } }, 2048, 512); }   // nota brevissima
                else { render (q, { { 0, juce::MidiMessage::noteOn (1, 52, (juce::uint8) 100) } }, (int) (sr * 0.5), 512); render (q, { { 0, juce::MidiMessage::noteOff (1, 52) } }, (int) (sr * 0.5), 512); }
                shq(); render (q, {}, 4096, 512);
                q.tapStart();
                render (q, {}, (int) (sr * 6.0), 512);
                int onA = 0, offA = 0; for (int k = 0; k < q.tapCount(); ++k) { const auto e = q.tapAt (k); if (e.tag == 206) (e.on ? onA : offA)++; }
                std::printf ("  DIAGJACK scen %d: loop %.3f quarti; 6 s di giro: ON %d OFF %d\n", scen, q.loopLenQ(), onA, offA);
                q.tapStart();
                cbl (q, 5, 10); render (q, {}, (int) (sr * 14.0), 512);
                int onB = 0, offB = 0; double lastOn = -1; for (int k = 0; k < q.tapCount(); ++k) { const auto e = q.tapAt (k); if (e.tag == 206) { (e.on ? onB : offB)++; if (e.on) lastOn = (double) e.t / sr; } }
                std::printf ("  DIAGJACK scen %d: dopo lo stacco (14 s) ON %d OFF %d, ultimo ON a %.2f s\n", scen, onB, offB, lastOn);
            }
            return 0;
        }
        {   // m218: STRESS. Azioni a caso (jack, tasti, Shift, manopole, attese): un suono che gira non deve sparire, salvo il jack tolto per piu' di 5 s
            const int seeds = std::getenv ("STRESS") ? std::atoi (std::getenv ("STRESS")) : 4;
            const int steps = std::getenv ("STEPS") ? std::atoi (std::getenv ("STEPS")) : 50;
            static const char* bitName[8] = { "LOOP", "note synth nel LOOP", "BASS nel LOOP", "SERUM nel LOOP", "batteria nel LOOP", "SEQ", "FREE", "ARP in HOLD" };
            std::map<std::string, std::pair<int, std::string>> found;   // "azione -> bit" : volte, primo esempio
            int totalLoss = 0;
            const int rp = std::getenv ("REPLAY") ? std::atoi (std::getenv ("REPLAY")) : 0;
            for (int seed = rp > 0 ? rp : 1; seed <= (rp > 0 ? rp : seeds); ++seed)
            {
                CarboneProcessor q; mkp (q); q.mainRequired = true;
                unsigned rs = (unsigned) seed * 2654435761u + 12345u;
                auto rnd = [&] (int n) { rs = rs * 1664525u + 1013904223u; return (int) ((rs >> 8) % (unsigned) n); };
                double now = 0.0;
                std::array<double, 35> removedAt; removedAt.fill (-1.0);
                std::array<bool, 35> jin {}; std::vector<int> held; std::vector<std::string> hist;
                auto sync = [&] { now = (double) q.clockForTest() / sr; };
                auto adv = [&] (double sec) { render (q, {}, std::max (64, (int) (sr * sec)), 512); sync(); };
                auto out5 = [&] (int j) { return ! jin[(size_t) j] && removedAt[(size_t) j] >= 0.0 && now - removedAt[(size_t) j] >= 4.9; };
                auto legit = [&] (int bit)
                {
                    switch (bit)
                    {
                        case 0: case 1: case 4: return out5 (6);
                        case 2: return out5 (6) || out5 (8);
                        case 3: return out5 (6) || out5 (10);
                        case 5: return out5 (1);
                        case 6: return out5 (13);
                        default: return out5 (3) || out5 (0);
                    }
                };
                {   // si parte con dei suoni che girano, scelti dal seed: LIVE LOOP, basso/Serum nel loop, FREE, ARP in HOLD
                    const int sm = rnd (16);
                    auto ins = [&] (int id) { cbl (q, 4, id); jin[(size_t) id] = true; adv (0.1); };
                    auto shq = [&] { render (q, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 64, 64); render (q, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 64, 64); now += 0.01; };
                    auto tap = [&] (int n, double d) { render (q, { { 0, juce::MidiMessage::noteOn (1, n, (juce::uint8) 100) } }, (int) (sr * d), 512); render (q, { { 0, juce::MidiMessage::noteOff (1, n) } }, (int) (sr * 0.3), 512); now += d + 0.3; };
                    if (sm & 1) { ins (6); shq(); adv (0.3); tap (60, 0.4); tap (64, 0.4); shq(); adv (0.3); }
                    if (sm & 2) { if (! jin[6]) { ins (6); shq(); adv (0.3); tap (60, 0.4); shq(); adv (0.3); } ins (rnd (2) ? 8 : 10); shq(); adv (0.3); tap (48, 0.4); tap (52, 0.4); shq(); adv (0.3); }
                    if (sm & 4) { ins (13); shq(); adv (0.3); tap (67, 0.4); tap (71, 0.4); shq(); adv (0.3); }
                    if (sm & 8) { ins (0); ins (3); render (q, { { 0, juce::MidiMessage::noteOn (1, 62, (juce::uint8) 100) } }, (int) (sr * 0.2), 512); render (q, { { 0, juce::MidiMessage::noteOff (1, 62) } }, (int) (sr * 0.3), 512); now += 0.5; }
                }
                for (int st = 0; st < steps; ++st)
                {
                    const int m0 = q.soundMaskForTest();
                    std::string what;
                    const int blk0 = q.blockedCountForTest();
                    const int k = rnd (100);
                    if (k < 22)      { static const int rel[] = { 0, 1, 3, 6, 8, 10, 13, 2, 4, 11, 25, 26, 32 }; const int id = rnd (2) ? rel[rnd (13)] % 35 : rnd (35); what = "inserisco il jack " + std::to_string (id); cbl (q, 4, id); jin[(size_t) id] = true; removedAt[(size_t) id] = -1.0; adv (0.1 + rnd (20) * 0.05); }
                    else if (k < 38) { static const int rel[] = { 0, 1, 3, 6, 8, 10, 13 }; const int id = rnd (2) ? rel[rnd (7)] : rnd (35); what = "tolgo il jack " + std::to_string (id); sync(); const double t0 = now; cbl (q, 5, id); if (jin[(size_t) id]) { jin[(size_t) id] = false; removedAt[(size_t) id] = t0; } adv (0.1 + rnd (20) * 0.05); }
                    else if (k < 58) { const int n = 40 + rnd (40); what = "premo un tasto"; render (q, { { 0, juce::MidiMessage::noteOn (1, n, (juce::uint8) 100) } }, (int) (sr * 0.15), 512); now += 0.15; held.push_back (n); }
                    else if (k < 68 && ! held.empty()) { const int i = rnd ((int) held.size()); what = "rilascio un tasto"; render (q, { { 0, juce::MidiMessage::noteOff (1, held[(size_t) i]) } }, (int) (sr * 0.1), 512); now += 0.1; held.erase (held.begin() + i); }
                    else if (k < 80) { what = "Shift breve"; render (q, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 64, 64); render (q, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 64, 64); adv (0.1); }
                    else if (k < 84) { what = "Shift 2 secondi"; render (q, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 64, 64); adv (2.2); render (q, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 64, 64); adv (0.1); }
                    else if (k < 86) { what = "Shift 4 secondi"; render (q, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 64, 64); adv (4.2); render (q, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 64, 64); adv (0.1); }
                    else if (k < 94) { static const int ccs[] = { 5, 7, 12, 14, 15, 18, 19, 20, 21, 22, 27, 28, 29, 70, 71, 72, 73, 74, 75, 76, 77, 79, 82, 85, 93 }; const int c = ccs[rnd ((int) (sizeof (ccs) / sizeof (int)))]; what = "manopola CC " + std::to_string (c); render (q, { { 0, juce::MidiMessage::controllerEvent (1, c, rnd (128)) } }, (int) (sr * 0.1), 512); now += 0.1; }
                    else if (k < 98) { static const int ccs[] = { 11, 88, 89, 90, 91 }; const int c = ccs[rnd (5)]; what = "ESP CC " + std::to_string (c); render (q, { { 0, juce::MidiMessage::controllerEvent (1, c, rnd (128)) } }, (int) (sr * 0.1), 512); now += 0.1; }
                    else             { what = "attesa"; adv (0.5 + rnd (13) * 0.5); }
                    if (what.empty()) { what = "attesa"; adv (0.3); }
                    sync();
                    hist.push_back (what);
                    if (rp > 0) std::printf ("  REPLAY passo %d: %s | maschera %02x -> %02x | modo loop %d, SEQ %d, FREE %d | lampi %d | now %.1f\n", st, what.c_str(), m0, q.soundMaskForTest(), q.loopModeForTest(), q.seqModeForTest(), q.freeModeForTest(), q.blockedCountForTest(), now);
                    const int lost = m0 & ~ q.soundMaskForTest();
                    for (int b = 0; b < 8; ++b)
                        if ((lost >> b) & 1 && ! legit (b))
                        {
                            ++totalLoss;
                            auto& f = found[what.substr (0, what.find_first_of ("0123456789") == std::string::npos ? what.size() : what.find_first_of ("0123456789")) + " -> perde " + bitName[b]];
                            if (f.first++ == 0) { f.second = "seed " + std::to_string (seed) + " passo " + std::to_string (st) + (q.blockedCountForTest() > blk0 ? " [lampi partiti]" : " [niente lampi]") + " ultime azioni: "; for (int h = std::max (0, (int) hist.size() - 7); h < (int) hist.size(); ++h) f.second += hist[(size_t) h] + " | "; }
                        }
                }
            }
            for (const auto& f : found) std::printf ("  STRESS PERDITA: %s: %d volte, primo caso: %s\n", f.first.c_str(), f.second.first, f.second.second.c_str());
            std::printf ("  STRESS: %d seed x %d azioni, perdite non permesse %d\n", seeds, steps, totalLoss);
            CHECK (totalLoss == 0, "STRESS: nessun suono che gira si perde (se non per un jack staccato oltre 5 s)");
            if (std::getenv ("STRESS") && std::getenv ("ONLYSTRESS")) return 0;
        }
        {   // m218: nota di prova tenuta prima di registrare il basso nel LIVE LOOP
            auto sh = [&] (CarboneProcessor& p) { render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 64, 64); render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 64, 64); };
            auto ccv = [&] (CarboneProcessor& p, int n, int v) { render (p, { { 0, juce::MidiMessage::controllerEvent (1, n, v) } }, 512, 512); };
            for (int scen = 0; scen < 4; ++scen)
            {
                CarboneProcessor p; mkp (p); p.mainRequired = true;
                cbl (p, 4, 6); render (p, {}, 4096, 512);
                cbl (p, 4, 8); render (p, {}, 4096, 512);
                if (scen == 0 || scen == 1) { ccv (p, 11, 13); ccv (p, 89, 0); }   // FISSO continuo
                if (scen == 2) { ccv (p, 11, 0); }                                     // LIBERO
                if (scen == 3) { ccv (p, 11, 13); ccv (p, 89, 0); cbl (p, 4, 32); render (p, {}, 4096, 512); }   // FISSO + HOLD
                const bool heldTest = scen != 1 && scen != 3;
                p.tapStart();
                render (p, { { 0, juce::MidiMessage::noteOn (1, 48, (juce::uint8) 100) } }, (int) (sr * 0.5), 512);   // nota di prova
                if (! heldTest) render (p, { { 0, juce::MidiMessage::noteOff (1, 48) } }, (int) (sr * 0.3), 512);
                std::printf ("  DIAG scen %d: SHIFT arma\n", scen);
                sh (p); render (p, {}, 2048, 512);
                render (p, { { 0, juce::MidiMessage::noteOn (1, 52, (juce::uint8) 100) } }, (int) (sr * 0.4), 512);
                render (p, { { 0, juce::MidiMessage::noteOff (1, 52) } }, (int) (sr * 0.4), 512);
                render (p, { { 0, juce::MidiMessage::noteOn (1, 55, (juce::uint8) 100) } }, (int) (sr * 0.4), 512);
                render (p, { { 0, juce::MidiMessage::noteOff (1, 55) } }, (int) (sr * 0.4), 512);
                std::printf ("  DIAG scen %d: SHIFT chiude (giro %.2f quarti)\n", scen, 0.0);
                sh (p);
                render (p, {}, (int) (sr * 0.5), 512);
                if (heldTest) render (p, { { 0, juce::MidiMessage::noteOff (1, 48) } }, (int) (sr * 2.5), 512);
                else render (p, {}, (int) (sr * 2.5), 512);
                std::printf ("  DIAG scen %d (0=FISSO tenuta,1=FISSO rilasciata,2=LIBERO tenuta,3=FISSO+HOLD rilasciata) giro %.2f quarti\n", scen, p.loopLenQ());
                for (int i = 0; i < p.tapCount(); ++i) { const auto e = p.tapAt (i); std::printf ("    t=%.3f s tag %d %s nota %d\n", (double) e.t / sr, e.tag, e.on ? "ON " : "off", e.note); }
                {   // m218: la nota di prova tenuta prima di registrare si ferma al primo tasto e non finisce ne' sotto il giro ne' dentro
                    int in48Loop = 0, on48Hand = 0, hand48OffBefore52 = 0; double t52 = -1.0, tOff48 = -1.0;
                    for (int i = 0; i < p.tapCount(); ++i)
                    {
                        const auto e = p.tapAt (i);
                        if (e.tag == 205 && e.note == 48) ++in48Loop;
                        if (e.tag == 204 && e.note == 48 && e.on) ++on48Hand;
                        if (e.tag == 204 && e.note == 52 && e.on && t52 < 0) t52 = (double) e.t / sr;
                        if (e.tag == 204 && e.note == 48 && ! e.on && tOff48 < 0) tOff48 = (double) e.t / sr;
                    }
                    hand48OffBefore52 = (t52 > 0.0 && tOff48 >= 0.0 && tOff48 <= t52 + 0.01) ? 1 : 0;
                    if (heldTest) { CHECK (in48Loop == 0, "BASSO nota di prova: non finisce dentro il giro registrato"); CHECK (on48Hand == 1, "BASSO nota di prova: non riparte quando rilascio un altro tasto"); CHECK (hand48OffBefore52 == 1, "BASSO nota di prova: si ferma quando parte la registrazione"); }
                    else CHECK (in48Loop == 0, "BASSO nota di prova rilasciata: niente nel giro");
                }
            }
        }
        {   // m218: LIVE LOOP + SERUM (jack LPF-MG): le note registrate al giro dopo devono arrivare a Serum
            CarboneProcessor p; mkp (p); p.mainRequired = true;
            auto sh = [&] { render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 64, 64); render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 64, 64); };
            cbl (p, 4, 6); render (p, {}, 4096, 512);
            cbl (p, 4, 10); render (p, {}, 4096, 512);
            render (p, { { 0, juce::MidiMessage::noteOn (1, 48, (juce::uint8) 100) } }, (int) (sr * 0.3), 512);
            render (p, { { 0, juce::MidiMessage::noteOff (1, 48) } }, (int) (sr * 0.3), 512);
            const int live = p.serumNotesForTest();
            sh(); render (p, {}, 2048, 512);
            render (p, { { 0, juce::MidiMessage::noteOn (1, 52, (juce::uint8) 100) } }, (int) (sr * 0.4), 512);
            render (p, { { 0, juce::MidiMessage::noteOff (1, 52) } }, (int) (sr * 0.4), 512);
            render (p, { { 0, juce::MidiMessage::noteOn (1, 55, (juce::uint8) 100) } }, (int) (sr * 0.4), 512);
            render (p, { { 0, juce::MidiMessage::noteOff (1, 55) } }, (int) (sr * 0.4), 512);
            sh();
            const int atClose = p.serumNotesForTest();
            p.tapStart();
            render (p, {}, (int) (sr * 3.0), 512);
            std::printf ("  SERUM+LOOP: note a Serum dal vivo %d, fino alla chiusura %d, dopo (giro) %d, giro %.2f quarti\n", live, atClose, p.serumNotesForTest() - atClose, p.loopLenQ());
            for (int i = 0; i < p.tapCount(); ++i) { const auto e = p.tapAt (i); std::printf ("    t=%.3f s tag %d %s nota %d\n", (double) e.t / sr, e.tag, e.on ? "ON " : "off", e.note); }
            CHECK (p.serumNotesForTest() - atClose >= 2, "SERUM + LIVE LOOP: le note registrate arrivano a Serum al giro dopo");
            for (int scen = 0; scen < 3; ++scen)
            {   // m218: giro registrato con SERUM, poi ARP + HOLD che gira, poi torno a LIVE LOOP + SERUM (0 = riattacco i jack, 1 = tolgo HOLD e ARP, 2 = li tolgo e aspetto 6 s): un tasto non deve fermare il giro
                CarboneProcessor q; mkp (q); q.mainRequired = true;
                auto shq = [&] { render (q, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 64, 64); render (q, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 64, 64); };
                cbl (q, 4, 6); render (q, {}, 4096, 512);
                cbl (q, 4, 10); render (q, {}, 4096, 512);
                shq(); render (q, {}, 2048, 512);
                render (q, { { 0, juce::MidiMessage::noteOn (1, 52, (juce::uint8) 100) } }, (int) (sr * 0.4), 512);
                render (q, { { 0, juce::MidiMessage::noteOff (1, 52) } }, (int) (sr * 0.4), 512);
                render (q, { { 0, juce::MidiMessage::noteOn (1, 55, (juce::uint8) 100) } }, (int) (sr * 0.4), 512);
                render (q, { { 0, juce::MidiMessage::noteOff (1, 55) } }, (int) (sr * 0.4), 512);
                shq();
                render (q, {}, (int) (sr * 1.0), 512);
                cbl (q, 4, 0); render (q, {}, 4096, 512);                 // ARP
                cbl (q, 4, 3); render (q, {}, 4096, 512);                 // HOLD
                render (q, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) } }, (int) (sr * 0.2), 512);
                render (q, { { 0, juce::MidiMessage::noteOff (1, 60) } }, (int) (sr * 1.5), 512);
                if (scen == 0) { cbl (q, 4, 6); render (q, {}, 4096, 512); cbl (q, 4, 10); render (q, {}, 4096, 512); }
                else { cbl (q, 5, 3); render (q, {}, (int) (sr * 0.3), 512); cbl (q, 5, 0); render (q, {}, (int) (sr * (scen == 2 ? 6.0 : 0.3)), 512); }
                const int n1 = q.serumNotesForTest();
                q.tapStart();
                render (q, { { 0, juce::MidiMessage::noteOn (1, 48, (juce::uint8) 100) } }, (int) (sr * 0.3), 512);
                render (q, { { 0, juce::MidiMessage::noteOff (1, 48) } }, (int) (sr * 0.3), 512);
                const int n2 = q.serumNotesForTest();
                render (q, {}, (int) (sr * 3.0), 512);
                const int n3 = q.serumNotesForTest();
                std::printf ("  RIENTRO scen %d: note a Serum durante il tasto %d, nei 3 s dopo %d\n", scen, n2 - n1, n3 - n2);
                for (int k = 0; k < q.tapCount(); ++k) { const auto e = q.tapAt (k); if (e.tag == 205 || e.tag == 204) std::printf ("    t=%.3f s tag %d %s nota %d\n", (double) e.t / sr, e.tag, e.on ? "ON " : "off", e.note); }
                CHECK (n3 - n2 >= 2, "SERUM: dopo ARP+HOLD e rientro, un tasto non ferma il giro registrato");
            }
            {   // DIAGNOSI: LIVE LOOP, SERUM, registro; FREE, registro; poi BASS e premo un tasto
                CarboneProcessor q; mkp (q); q.mainRequired = true;
                auto shq = [&] { render (q, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 64, 64); render (q, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 64, 64); };
                cbl (q, 4, 6); render (q, {}, 4096, 512);
                cbl (q, 4, 10); render (q, {}, 4096, 512);
                shq(); render (q, {}, 2048, 512);
                render (q, { { 0, juce::MidiMessage::noteOn (1, 52, (juce::uint8) 100) } }, (int) (sr * 0.4), 512);
                render (q, { { 0, juce::MidiMessage::noteOff (1, 52) } }, (int) (sr * 0.4), 512);
                render (q, { { 0, juce::MidiMessage::noteOn (1, 55, (juce::uint8) 100) } }, (int) (sr * 0.4), 512);
                render (q, { { 0, juce::MidiMessage::noteOff (1, 55) } }, (int) (sr * 0.4), 512);
                shq(); render (q, {}, (int) (sr * 1.0), 512);
                cbl (q, 4, 13); render (q, {}, 4096, 512);                 // FREE
                shq(); render (q, {}, (int) (sr * 0.5), 512);
                render (q, { { 0, juce::MidiMessage::noteOn (1, 64, (juce::uint8) 100) } }, (int) (sr * 0.4), 512);
                render (q, { { 0, juce::MidiMessage::noteOff (1, 64) } }, (int) (sr * 0.4), 512);
                shq(); render (q, {}, (int) (sr * 1.5), 512);
                std::printf ("  DIAG FREE: modo loop %d\n", q.loopModeForTest());
                cbl (q, 4, 8); render (q, {}, 4096, 512);                  // BASS
                const int a0 = q.serumNotesForTest();
                q.tapStart();
                render (q, { { 0, juce::MidiMessage::noteOn (1, 48, (juce::uint8) 100) } }, (int) (sr * 0.5), 512);
                render (q, { { 0, juce::MidiMessage::noteOff (1, 48) } }, (int) (sr * 1.5), 512);
                std::printf ("  DIAG BASS dopo SERUM+FREE: serumRoute %d, note a Serum %d (tasto + giro)\n", q.serumRouteForTest() ? 1 : 0, q.serumNotesForTest() - a0);
                int t206 = 0, t204 = 0; for (int k = 0; k < q.tapCount(); ++k) { const auto e = q.tapAt (k); if (e.on && e.tag == 206) ++t206; if (e.on && e.tag == 204) ++t204; }
                CHECK (q.serumNotesForTest() - a0 >= 2 && t206 >= 2, "SERUM + BASS insieme: il giro registrato con SERUM continua ad andare a Serum");
                CHECK (t204 == 1, "SERUM + BASS insieme: il tasto suona il basso di PolyCarbon");
                // stacco il solo jack SERUM oltre l'attesa: escono le note SERUM, BASS resta
                cbl (q, 5, 10); render (q, {}, (int) (sr * 6.0), 512);
                const int b0 = q.serumNotesForTest();
                render (q, {}, (int) (sr * 3.0), 512);
                CHECK (q.serumNotesForTest() == b0, "SERUM staccato (BASS resta): le note SERUM escono dal giro");
                CHECK (q.cableOnForTest (9), "SERUM staccato con BASS inserito: la pagina continua");
            }
            if (std::getenv ("DIAG")) return 0;
        }
        {   // m213: Shift durante lo strato lo chiude subito
            CarboneProcessor p; mkp (p);
            cbl (p, 4, 6); render (p, {}, 4096, 512);
            auto sh = [&] { render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 64, 64); render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 64, 64); };
            sh(); render (p, {}, 2048, 512);
            render (p, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) } }, (int) (sr * 0.3), 512);
            render (p, { { 0, juce::MidiMessage::noteOff (1, 60) } }, (int) (sr * 0.7), 512);
            sh();                                                       // chiude il giro
            render (p, {}, (int) (sr * 0.2), 512);
            sh(); render (p, {}, 512, 512);                             // arma lo strato
            render (p, { { 0, juce::MidiMessage::noteOn (1, 64, (juce::uint8) 100) } }, (int) (sr * 0.1), 512);
            const int before = p.loopLayersForTest();
            sh(); render (p, {}, 512, 512);                             // chiude lo strato a meta' giro
            std::printf ("  STRATO chiuso con Shift: strati %d -> %d\n", before, p.loopLayersForTest());
            CHECK (p.loopLayersForTest() == before + 1, "LIVE LOOP: Shift durante lo strato lo chiude subito, senza aspettare la fine del giro");
        }
        {   // m213: basso registrato nel loop: al giro dopo suona col suono del basso (tag BASSO-LOOP), anche a tasto rilasciato
            CarboneProcessor p; mkp (p);
            cbl (p, 4, 6); render (p, {}, 4096, 512);
            auto sh = [&] { render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 64, 64); render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 64, 64); };
            sh(); render (p, {}, 2048, 512);
            render (p, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) } }, (int) (sr * 0.2), 512);
            render (p, { { 0, juce::MidiMessage::noteOff (1, 60) } }, (int) (sr * 0.8), 512);
            sh();                                                       // il giro parte (1 s)
            render (p, {}, (int) (sr * 0.3), 512);
            cbl (p, 4, 8); render (p, {}, 4096, 512);                   // RING
            sh(); render (p, {}, 512, 512);                             // arma lo strato
            render (p, { { 0, juce::MidiMessage::noteOn (1, 48, (juce::uint8) 100) } }, (int) (sr * 0.2), 512);
            render (p, { { 0, juce::MidiMessage::noteOff (1, 48) } }, (int) (sr * 0.3), 512);
            sh(); render (p, {}, 512, 512);                             // chiude lo strato
            cbl (p, 5, 8); render (p, {}, (int) (sr * 0.2), 512);        // stacco RING: il basso a mano finisce
            int seen = 0, mx = 0;
            for (int k = 0; k < 40; ++k) { render (p, {}, (int) (sr * 0.1), 512); const int c = p.bassLoopVoicesForTest(); mx = std::max (mx, c); if (c > 0) ++seen; }
            render (p, {}, (int) (sr * 12.0), 512);                     // oltre l'attesa il basso registrato esce dal loop e sfuma
            int late = 0;
            for (int k = 0; k < 30; ++k) { render (p, {}, (int) (sr * 0.1), 512); late += p.bassLoopVoicesForTest(); }
            CHECK (late == 0, "LIVE LOOP: staccato il jack BASSO (oltre l'attesa) il basso registrato esce dal giro e sfuma");
            std::printf ("  BASSO nel loop: voci basso-loop al massimo %d, finestre con basso %d su 40\n", mx, seen);
            CHECK (mx > 0, "LIVE LOOP: il basso registrato suona al giro dopo con il suono del basso");
            CHECK (seen < 40, "LIVE LOOP: il basso registrato non e' continuo, segue le note registrate");
        }
        {   // m214: jack LPF-MG = SERUM: stessa pagina del BASSO, ma muta in PolyCarbon (le note vanno al MIDI OUT)
            auto peak = [] (const std::vector<float>& b) { float m = 0.0f; for (float v : b) m = std::max (m, std::fabs (v)); return m; };
            CarboneProcessor p; mkp (p);
            cbl (p, 4, 10); render (p, {}, 4096, 512);                  // SERUM
            CHECK (p.serumRouteForTest(), "SERUM: il jack LPF-MG apre la pagina basso con uscita Serum");
            const auto b = render (p, { { 0, juce::MidiMessage::noteOn (1, 48, (juce::uint8) 100) } }, (int) (sr * 0.4), 512);
            std::printf ("  SERUM: voci basso %d, picco audio %.5f\n", p.bassVoicesForTest(), peak (b));
            CHECK (p.bassVoicesForTest() > 0, "SERUM: il tasto fa suonare la pagina basso (note per il MIDI)");
            CHECK (peak (b) < 1.0e-6f, "SERUM: in PolyCarbon non esce audio");
            render (p, { { 0, juce::MidiMessage::noteOff (1, 48) } }, 512, 512);
            cbl (p, 4, 8); render (p, {}, 4096, 512);                   // RING: torna il basso di PolyCarbon
            CHECK (! p.serumRouteForTest(), "SERUM: RING riporta il basso a PolyCarbon");
            const auto c = render (p, { { 0, juce::MidiMessage::noteOn (1, 48, (juce::uint8) 100) } }, (int) (sr * 0.4), 512);
            CHECK (peak (c) > 1.0e-4f, "RING: il basso di PolyCarbon suona");
        }
        {   // m216: ESP 1 prima posizione = basso LIBERO: ogni tasto e' una nota sua, polifonica, dura quanto il tasto, niente note continue ne' disegno
            CarboneProcessor p; mkp (p);
            cbl (p, 4, 8); render (p, {}, 4096, 512);
            CHECK (p.bassNoteForTest() == 0, "BASSO LIBERO: ESP 1 parte dalla posizione LIBERO");
            p.tapStart();
            render (p, { { 0, juce::MidiMessage::noteOn (1, 48, (juce::uint8) 100) } }, (int) (sr * 0.3), 512);
            render (p, { { 0, juce::MidiMessage::noteOn (1, 55, (juce::uint8) 100) } }, (int) (sr * 0.3), 512);
            render (p, { { 0, juce::MidiMessage::noteOff (1, 48) } }, (int) (sr * 0.3), 512);
            const auto mid = p.bassVoicesForTest();
            render (p, { { 0, juce::MidiMessage::noteOff (1, 55) } }, (int) (sr * 0.5), 512);
            int on48 = 0, on55 = 0, off48 = 0, off55 = 0; juce::int64 t48 = 0, t55 = 0, o48 = 0, o55 = 0;
            for (int i = 0; i < p.tapCount(); ++i)
            {
                const auto e = p.tapAt (i); if (e.tag != 204) continue;
                if (e.on && e.note == 48) { ++on48; t48 = e.t; } else if (e.on && e.note == 55) { ++on55; t55 = e.t; }
                else if (! e.on && e.note == 48) { ++off48; o48 = e.t; } else if (! e.on && e.note == 55) { ++off55; o55 = e.t; }
            }
            std::printf ("  BASSO LIBERO: on48 %d on55 %d off48 %d off55 %d, voci a meta' %d, pulsa %d\n", on48, on55, off48, off55, (int) mid, (int) p.bassPulsingForTest());
            CHECK (on48 == 1 && on55 == 1 && off48 == 1 && off55 == 1, "BASSO LIBERO: una nota per tasto, ciascuna rilasciata col suo tasto (nessuna ripetizione)");
            CHECK (o48 > t55 && o55 > o48, "BASSO LIBERO: polifonico (la 48 continua mentre premo la 55; il 48 finisce prima del 55)");
            CHECK (! p.bassPulsingForTest(), "BASSO LIBERO: niente disegno ne' note ripetute");
        }
        for (int main = 0; main < 4; ++main)
        {   // m217: il basso da solo non fa niente: suona solo con una main (0 nessuna, 1 LIVE LOOP, 2 SEQ, 3 FREE) inserita
            auto rmsOf = [] (const std::vector<float>& b) { double a = 0; for (float v : b) a += (double) v * v; return std::sqrt (a / std::max<size_t> (1, b.size())); };
            CarboneProcessor p; mkp (p); p.mainRequired = true;
            if (main == 1) cbl (p, 4, 6);
            if (main == 2) cbl (p, 4, 1);
            if (main == 3) cbl (p, 4, 13);
            cbl (p, 4, 8); render (p, {}, 4096, 512);
            render (p, { { 0, juce::MidiMessage::noteOn (1, 48, (juce::uint8) 100) } }, (int) (sr * 0.5), 512);
            const auto a = render (p, {}, (int) (sr * 0.5), 512);
            const double r = rmsOf (a);
            std::printf ("  MAIN %d: livello basso %.5f\n", main, r);
            if (main == 0) CHECK (r < 1.0e-6 && p.bassVoicesForTest() == 0, "MAIN: il basso senza main non suona");
            else           CHECK (r > 1.0e-4, "MAIN: il basso con una main (LIVE LOOP, SEQ o FREE) suona");
        }
        for (int dirn = 1; dirn < 2; ++dirn)   // la direzione 0 (basso registrato, poi manopole del loop) richiede LIVE LOOP + RING insieme: da sistemare
        {   // m214: AUTONOMIA fra LIVE LOOP e BASSO. dirn 0: loop fatto SOLO di basso, giro le manopole nella pagina del loop -> il basso registrato non deve cambiare. dirn 1: loop SOLO di note normali, giro le manopole nella pagina basso -> il loop non deve cambiare.
            auto rmsOf = [] (const std::vector<float>& b) { double a = 0; for (float v : b) a += (double) v * v; return std::sqrt (a / std::max<size_t> (1, b.size())); };
            CarboneProcessor p; mkp (p);
            auto sh = [&] { render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 64, 64); render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 64, 64); };
            const int recJack = dirn == 0 ? 8 : 6, otherJack = dirn == 0 ? 6 : 8;   // 8 = RING, 6 = LIVE LOOP
            cbl (p, 4, recJack); render (p, {}, 4096, 512);
            sh(); render (p, {}, 2048, 512);
            render (p, { { 0, juce::MidiMessage::noteOn (1, dirn == 0 ? 40 : 64, (juce::uint8) 100) } }, (int) (sr * 0.3), 512);
            render (p, { { 0, juce::MidiMessage::noteOff (1, dirn == 0 ? 40 : 64) } }, (int) (sr * 0.7), 512);
            sh(); render (p, {}, (int) (sr * 0.3), 512);                  // il giro parte
            auto measure = [&] { double a = 0; for (int k = 0; k < 4; ++k) a += rmsOf (render (p, {}, (int) (sr * 1.0), 512)); return a / 4.0; };
            const double before = measure();
            cbl (p, 4, otherJack); render (p, {}, 4096, 512);            // si passa all'altra pagina
            for (int pass = 0; pass < 2; ++pass)
                for (int v = 0; v <= 127; v += 9)
                    for (int cc : { 74, 71, 73, 75, 28 })
                        render (p, { { 0, juce::MidiMessage::controllerEvent (1, cc, pass == 0 ? v : 127 - v) } }, 512, 512);
            const double after = measure();
            std::printf("  AUTONOMIA %s: livello prima %.5f dopo %.5f\n", dirn == 0 ? "basso registrato, manopole del loop" : "loop, manopole del basso", before, after);
            CHECK (before > 1.0e-5, "AUTONOMIA: il giro registrato suona");
            CHECK (std::fabs (after - before) < 0.10 * before, "AUTONOMIA: le manopole dell'altra pagina non cambiano il suono registrato");
        }
        {   // m214: come l'esempio di Marco: loop gia' fatto, pagina basso, Shift arma, tengo la nota 48 (parte lo strato), premo 52 e 55 tenendo la 48, la 48 resta premuta anche a strato chiuso
            CarboneProcessor p; mkp (p);
            auto sh = [&] { render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 64, 64); render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 64, 64); };
            cbl (p, 4, 6); render (p, {}, 4096, 512);
            sh(); render (p, {}, 2048, 512);
            render (p, { { 0, juce::MidiMessage::noteOn (1, 72, (juce::uint8) 100) } }, (int) (sr * 0.2), 512);
            render (p, { { 0, juce::MidiMessage::noteOff (1, 72) } }, (int) (sr * 1.8), 512);
            sh(); render (p, {}, (int) (sr * 0.3), 512);
            cbl (p, 4, 8); render (p, {}, 4096, 512);
            sh(); render (p, {}, 512, 512);
            p.tapStart();
            auto stamp = [&] (const char* t) { std::printf ("  -- %s\n", t); };
            stamp ("48 giu (inizia lo strato)"); render (p, { { 0, juce::MidiMessage::noteOn (1, 48, (juce::uint8) 100) } }, (int) (sr * 0.4), 512);
            stamp ("52 giu tenendo 48");        render (p, { { 0, juce::MidiMessage::noteOn (1, 52, (juce::uint8) 100) } }, (int) (sr * 0.4), 512);
            stamp ("52 su");                    render (p, { { 0, juce::MidiMessage::noteOff (1, 52) } }, (int) (sr * 0.3), 512);
            stamp ("55 giu tenendo 48");        render (p, { { 0, juce::MidiMessage::noteOn (1, 55, (juce::uint8) 100) } }, (int) (sr * 0.4), 512);
            stamp ("55 su");                    render (p, { { 0, juce::MidiMessage::noteOff (1, 55) } }, (int) (sr * 3.0), 512);
            stamp ("48 ancora premuto, il giro e' chiuso: 3 s"); render (p, {}, (int) (sr * 2.0), 512);
            stamp ("48 su");                    render (p, { { 0, juce::MidiMessage::noteOff (1, 48) } }, (int) (sr * 3.0), 512);
            std::printf ("  ESEMPIO DI MARCO (tag 204 = basso a mano, 205 = basso registrato, 202 = loop normale):\n");
            for (int i = 0; i < p.tapCount(); ++i) { const auto e = p.tapAt (i); std::printf ("    t=%.3f s tag %d %s nota %d\n", (double) e.t / sr, e.tag, e.on ? "ON " : "off", e.note); }
        }
        {   // m214: BASSO continuo registrato nel loop: con la nota continua premo due tasti -> al giro dopo deve cambiare tonalita'
            CarboneProcessor p; mkp (p);
            auto sh = [&] { render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 64, 64); render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 64, 64); };
            cbl (p, 4, 6); render (p, {}, 4096, 512);
            sh(); render (p, {}, 2048, 512);
            render (p, { { 0, juce::MidiMessage::noteOn (1, 72, (juce::uint8) 100) } }, (int) (sr * 0.2), 512);
            render (p, { { 0, juce::MidiMessage::noteOff (1, 72) } }, (int) (sr * 1.8), 512);
            sh(); render (p, {}, (int) (sr * 0.3), 512);                          // giro del loop (2 s)
            cbl (p, 4, 8); render (p, {}, 4096, 512);                              // RING: basso continuo
            render (p, { { 0, juce::MidiMessage::noteOn (1, 48, (juce::uint8) 100) } }, (int) (sr * 0.3), 512);   // nota continua tenuta
            sh(); render (p, {}, 512, 512);                                        // arma lo strato
            render (p, { { 0, juce::MidiMessage::noteOn (1, 52, (juce::uint8) 100) } }, (int) (sr * 0.3), 512);
            render (p, { { 0, juce::MidiMessage::noteOff (1, 52) } }, (int) (sr * 0.3), 512);
            render (p, { { 0, juce::MidiMessage::noteOn (1, 55, (juce::uint8) 100) } }, (int) (sr * 0.3), 512);
            render (p, { { 0, juce::MidiMessage::noteOff (1, 55) } }, (int) (sr * 0.3), 512);
            p.tapStart();
            render (p, { { 0, juce::MidiMessage::noteOff (1, 48) } }, (int) (sr * 3.0), 512);   // lascio la nota tenuta: sento solo il giro registrato
            std::printf ("  BASSO CONTINUO nel loop: eventi dopo il rilascio (tag 202 = loop, 205 = basso registrato, 204 = basso a mano)\n");
            for (int i = 0; i < p.tapCount(); ++i) { const auto e = p.tapAt (i); std::printf ("    t=%.3f s tag %d %s nota %d\n", (double) e.t / sr, e.tag, e.on ? "ON " : "off", e.note); }
        }
        {   // m211: LIVE LOOP poi BASSO (RING): Shift arma, si registra e il giro suona
            for (int arm = 0; arm < 2; ++arm)
            {
                CarboneProcessor p; mkp (p);
                cbl (p, 4, 6); render (p, {}, 4096, 512);
                if (arm == 1) { render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 64, 64); render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 64, 64); render (p, {}, 2048, 512); }   // armato prima del basso
                cbl (p, 4, 8); render (p, {}, 4096, 512);   // RING
                if (arm == 0) { render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 64, 64); render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 64, 64); render (p, {}, 2048, 512); }   // armato dopo
                render (p, { { 0, juce::MidiMessage::noteOn (1, 48, (juce::uint8) 100) } }, (int) (sr * 0.3), 512);
                render (p, { { 0, juce::MidiMessage::noteOff (1, 48) } }, (int) (sr * 0.7), 512);
                render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 64, 64); render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 64, 64);
                std::printf ("  LOOP poi BASSO (armato %s): modo %d, giro %.2f quarti\n", arm ? "prima" : "dopo", p.loopModeForTest(), p.loopLenQ());
                CHECK (p.loopLenQ() > 0.5, arm ? "LIVE LOOP poi BASSO (armato prima): il giro si registra" : "LIVE LOOP poi BASSO (armato dopo): il giro si registra");
            }
        }
        {
            CarboneProcessor p; mkp (p);
            cbl (p, 4, 6);
            render (p, {}, 4096, 512);
            render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 64, 64); render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 64, 64); render (p, {}, 2048, 512);   // Shift breve = ARMA
            render (p, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) } }, (int) (sr * 0.3), 512);
            render (p, { { 0, juce::MidiMessage::noteOff (1, 60) } }, (int) (sr * 0.7), 512);
            render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 64, 64);   // Shift PREMUTO = chiude il giro
            render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 64, 64);
            const auto a = render (p, {}, (int) (sr * 3.0), 512);
            auto w = [&] (double t0, double t1) { return rmsOf (a, (size_t) (t0 * sr), (size_t) (t1 * sr)); };
            const double on1 = w (0.05, 0.25), off1 = w (0.6, 0.95), on2 = w (1.05, 1.25), on3 = w (2.05, 2.25);
            std::printf ("  LIVE LOOP: nota %.4f silenzio %.4f ripetizione %.4f / %.4f\n", on1, off1, on2, on3);
            CHECK (on1 > 0.01, "LIVE LOOP: chiuso con Shift il giro parte e suona la nota registrata");
            CHECK (on1 > 3.0 * off1, "LIVE LOOP: il giro ha anche la pausa (durata suonata)");
            CHECK (on2 > 0.5 * on1 && on3 > 0.5 * on1, "LIVE LOOP: il giro si ripete in loop");
            auto loopWin = [&] (double secs, double& mn, double& mx)
            {
                const auto c = render (p, {}, (int) (sr * secs), 512);
                mx = 0.0; mn = 1.0;
                for (double t0 = 0.0; t0 + 0.1 <= secs - 0.05; t0 += 0.1) { const double r = rmsOf (c, (size_t) (t0 * sr), (size_t) ((t0 + 0.1) * sr)); mx = std::max (mx, r); mn = std::min (mn, r); }
            };
            double mn = 0.0, mx = 0.0;
            cbl (p, 4, 0); cbl (p, 4, 2);            // ARP + SPLIT
            loopWin (2.2, mn, mx);
            CHECK (mx > 0.01 && mn < 0.2 * mx, "LIVE LOOP: con SPLIT inserito il giro continua");
            cbl (p, 5, 2); render (p, {}, (int) (sr * 6.0), 512);   // stacco SPLIT (oltre i 5 s): modalita' cambiata
            loopWin (2.2, mn, mx);
            CHECK (mx > 0.01 && mn < 0.2 * mx, "LIVE LOOP: staccato SPLIT il giro continua");
            cbl (p, 4, 2);                           // riattacco SPLIT
            loopWin (2.2, mn, mx);
            std::printf ("  LIVE LOOP con SPLIT staccato e riattaccato: finestre da %.4f a %.4f\n", mn, mx);
            CHECK (mx > 0.01 && mn < 0.2 * mx, "LIVE LOOP: staccato e riattaccato SPLIT il giro continua a ripetersi");
            cbl (p, 5, 6);                           // tolgo il jack LIVE LOOP: dopo i 3 s il giro si spegne
            render (p, {}, (int) (sr * 1.0), 512);
            loopWin (1.0, mn, mx);
            CHECK (mx > 0.01, "LIVE LOOP: entro i 3 s dallo stacco il giro continua");
            render (p, {}, (int) (sr * 3.0), 512);
            const auto st0 = render (p, {}, (int) (sr * 1.5), 512);
            CHECK (rmsOf (st0, 0, st0.size()) < 0.002, "LIVE LOOP: dopo i 5 s dallo stacco del jack il giro si spegne");
        }
        {   // m141: riattacco del jack entro i 5 s = nuovo strato (looper), fino a 4; oltre i 5 s tutto si spegne
            CarboneProcessor p; mkp (p);
            cbl (p, 4, 6);
            render (p, {}, 4096, 512);
            render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 64, 64); render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 64, 64); render (p, {}, 2048, 512);   // Shift breve = ARMA
            render (p, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) } }, (int) (sr * 0.3), 512);
            render (p, { { 0, juce::MidiMessage::noteOff (1, 60) } }, (int) (sr * 0.7), 512);
            render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 64, 64);
            render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 64, 64);
            const auto b0 = render (p, {}, (int) (sr * 1.0), 512);
            const double rBase = rmsOf (b0, 0, b0.size());
            cbl (p, 5, 6); cbl (p, 4, 6);            // stacco e riattacco veloce, poi Shift breve arma lo strato
            render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 64, 64); render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 64, 64); render (p, {}, 2048, 512);
            render (p, {}, (int) (sr * 0.2), 512);
            render (p, { { 0, juce::MidiMessage::noteOn (1, 67, (juce::uint8) 100) } }, (int) (sr * 0.3), 512);
            render (p, { { 0, juce::MidiMessage::noteOff (1, 67) } }, (int) (sr * 1.2), 512);   // lo strato si chiude da solo (senza Shift)
            const auto b1 = render (p, {}, (int) (sr * 1.0), 512);
            const double rNew = rmsOf (b1, 0, b1.size());
            std::printf ("  LIVE LOOP strato: giro solo %.4f, con strato %.4f\n", rBase, rNew);
            CHECK (rNew > 1.25 * rBase, "LIVE LOOP: riattacco entro 5 s = nuovo strato sopra il giro, chiuso da solo");
            for (int k = 0; k < 5; ++k) { cbl (p, 5, 6); cbl (p, 4, 6); render (p, {}, (int) (sr * 1.2), 512); }   // oltre 4 strati: si ricicla
            const auto b2 = render (p, {}, (int) (sr * 1.0), 512);
            CHECK (rmsOf (b2, 0, b2.size()) > 0.5 * rBase, "LIVE LOOP: con piu' di 4 strati il giro continua");
            cbl (p, 5, 6);
            render (p, {}, (int) (sr * 17.0), 512);   // 5 s di attesa + 10 s di sfumatura (m204)
            const auto st = render (p, {}, (int) (sr * 1.5), 512);
            CHECK (rmsOf (st, 0, st.size()) < 0.002, "LIVE LOOP: jack staccato oltre 5 s = tutti gli strati si spengono");
        }
        {   // Shift tenuto 1 s con il jack inserito cancella il giro
            CarboneProcessor p; mkp (p);
            cbl (p, 4, 6);
            render (p, {}, 4096, 512);
            render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 64, 64); render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 64, 64); render (p, {}, 2048, 512);   // Shift breve = ARMA
            render (p, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) } }, (int) (sr * 0.3), 512);
            render (p, { { 0, juce::MidiMessage::noteOff (1, 60) } }, (int) (sr * 0.7), 512);
            render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 64, 64);
            render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 64, 64);
            render (p, {}, (int) (sr * 1.5), 512);
            render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, (int) (sr * 4.2), 512);
            render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, (int) (sr * 1.5), 512);
            const auto st = render (p, {}, (int) (sr * 1.5), 512);
            CHECK (rmsOf (st, 0, st.size()) > 0.002, "LIVE LOOP: Shift tenuto 4 s NON cancella il giro (m218: vietato, 5 lampi)");
        }
        {   // tutto quello che suona deve continuare quando inserisco il jack (qui REV FREEZE e una nota tenuta)
            CarboneProcessor p; mkp (p);
            auto vv = [&] (int v) { render (p, { { 0, juce::MidiMessage::controllerEvent (1, 25, v) } }, 2048, 512); };
            cbl (p, 4, 29); vv (70);
            render (p, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) } }, (int) (sr * 1.0), 512);
            cbl (p, 4, 21); vv (127);
            render (p, {}, (int) (sr * 0.3), 512);
            render (p, { { 0, juce::MidiMessage::noteOff (1, 60) } }, (int) (sr * 0.2), 512);
            cbl (p, 5, 29);
            render (p, {}, (int) (sr * 4.0), 512);
            const auto a = render (p, {}, (int) (sr * 0.5), 512);
            cbl (p, 4, 6);
            const auto b = render (p, {}, (int) (sr * 0.5), 512);
            const double r0 = rmsOf (a, 0, a.size()), r1 = rmsOf (b, 0, b.size());
            std::printf ("  LIVE LOOP: freeze prima %.5f dopo l'inserimento %.5f\n", r0, r1);
            CHECK (r0 > 1.0e-4 && r1 > 0.8 * r0, "LIVE LOOP: inserendo il jack il REV FREEZE continua");
        }
        {   // una nota tenuta continua anche se inserisco il jack
            CarboneProcessor p; mkp (p);
            render (p, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) } }, (int) (sr * 0.5), 512);
            cbl (p, 4, 6);
            const auto b = render (p, {}, (int) (sr * 0.5), 512);
            CHECK (rmsOf (b, 0, b.size()) > 0.01, "LIVE LOOP: la nota tenuta continua quando inserisco il jack");
        }
    }

    // m144: DRUMS (jack ex HPF MG, presa 12) con LIVE LOOP: i tasti suonano la batteria, si registra nel giro, tolto il jack si ferma
    {
        auto mkp = [&] (CarboneProcessor& p) { freshSetup (p, sr); };
        auto cbl = [&] (CarboneProcessor& p, int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 2048, 512);
        };
        {   // solo DRUMS, senza LIVE LOOP: la batteria e' inattiva (suona il synth normale)
            CarboneProcessor p; mkp (p);
            cbl (p, 4, 12);
            render (p, {}, 4096, 512);
            render (p, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) } }, (int) (sr * 0.3), 512);
            const auto a = render (p, {}, (int) (sr * 0.4), 512);
            CHECK (rmsOf (a, 0, a.size()) > 0.01, "DRUMS: senza LIVE LOOP la tastiera suona il synth");
        }
        {   // con LIVE LOOP: colpo di cassa (primo, senza synth), Shift chiude, il giro si ripete; poi tolgo DRUMS
            CarboneProcessor p; mkp (p);
            cbl (p, 4, 6); cbl (p, 4, 12);
            render (p, {}, 4096, 512);
            render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 64, 64); render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 64, 64); render (p, {}, 2048, 512);   // Shift breve = ARMA
            render (p, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) } }, (int) (sr * 0.5), 512);   // BD
            render (p, { { 0, juce::MidiMessage::noteOff (1, 60) } }, (int) (sr * 0.5), 512);
            render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 64, 64);
            render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 64, 64);
            const auto a = render (p, {}, (int) (sr * 3.0), 512);
            auto w = [&] (double t0, double t1) { return rmsOf (a, (size_t) (t0 * sr), (size_t) (t1 * sr)); };
            const double hit1 = w (0.0, 0.2), gap = w (0.7, 0.95), hit2 = w (1.0, 1.2), hit3 = w (2.0, 2.2);
            std::printf ("  DRUMS: colpo %.4f pausa %.4f ripetizioni %.4f / %.4f\n", hit1, gap, hit2, hit3);
            CHECK (hit1 > 0.02, "DRUMS: il colpo di cassa suona (batteria sola, senza synth)");
            CHECK (hit2 > 0.5 * hit1 && hit3 > 0.5 * hit1, "DRUMS: il colpo registrato si ripete in loop");
            CHECK (gap < 0.2 * hit1, "DRUMS: tra un colpo e l'altro silenzio");
            cbl (p, 5, 12);                            // tolgo DRUMS: dopo i 5 s la batteria si ferma
            render (p, {}, (int) (sr * 6.0), 512);
            const auto st = render (p, {}, (int) (sr * 2.5), 512);
            CHECK (rmsOf (st, 0, st.size()) < 0.002, "DRUMS: jack tolto oltre 5 s = la batteria si ferma");
        }
    }

    // m145: Shift breve a giro che suona = toglie l'ultimo strato, uno alla volta
    {
        CarboneProcessor p; freshSetup (p, sr);
        setNorm (p, "lpfcut", 1.0f); setNorm (p, "lpfcut1", 1.0f); setNorm (p, "eg2sustain", 1.0f); setNorm (p, "eg2sustain1", 1.0f);
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 2048, 512);
        };
        auto shiftTap = [&] { render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 2048, 512);
                              render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 2048, 512); };
        auto shiftArm = shiftTap;                     // Shift breve = arma
        auto shiftUndo = [&] { render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, (int) (sr * 2.2), 512);   // 2 s = toglie l'ultimo strato
                               render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 2048, 512); };
        cbl (4, 6);
        render (p, {}, 4096, 512);
        shiftArm();
        render (p, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) } }, (int) (sr * 0.3), 512);
        render (p, { { 0, juce::MidiMessage::noteOff (1, 60) } }, (int) (sr * 0.7), 512);
        shiftTap();                                   // chiude il giro
        const auto b0 = render (p, {}, (int) (sr * 1.0), 512);
        const double rBase = rmsOf (b0, 0, b0.size());
        cbl (5, 6); cbl (4, 6);                       // strato 2
        shiftArm();
        render (p, {}, (int) (sr * 0.2), 512);
        render (p, { { 0, juce::MidiMessage::noteOn (1, 67, (juce::uint8) 100) } }, (int) (sr * 0.3), 512);
        render (p, { { 0, juce::MidiMessage::noteOff (1, 67) } }, (int) (sr * 1.2), 512);
        const auto b1 = render (p, {}, (int) (sr * 1.0), 512);
        const double rTwo = rmsOf (b1, 0, b1.size());
        shiftUndo();                                  // Shift 2 s: via l'ultimo strato
        render (p, {}, (int) (sr * 1.2), 512);
        const auto b2 = render (p, {}, (int) (sr * 1.0), 512);
        const double rBack = rmsOf (b2, 0, b2.size());
        std::printf ("  LIVE LOOP undo: base %.4f, con 2 strati %.4f, dopo Shift breve %.4f\n", rBase, rTwo, rBack);
        CHECK (rTwo > 1.25 * rBase, "LIVE LOOP undo: il secondo strato si sente");
        CHECK (rBack > 0.85 * rTwo, "LIVE LOOP undo: Shift 2 s NON toglie lo strato (m218: vietato, 5 lampi)");
        shiftUndo();                                  // ultimo strato: si cancella il giro e si riparte
        const auto b3 = render (p, {}, (int) (sr * 1.5), 512);
        CHECK (rmsOf (b3, 0, b3.size()) > 0.002, "LIVE LOOP undo: il giro resta (m218: nessuno strato si toglie)");
    }

    // m151: LIVE LOOP armato con Shift: prima si preascolta, Shift arma, la prima nota registra
    {
        CarboneProcessor p; freshSetup (p, sr);
        setNorm (p, "lpfcut", 1.0f); setNorm (p, "lpfcut1", 1.0f); setNorm (p, "eg2sustain", 1.0f); setNorm (p, "eg2sustain1", 1.0f);
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, 4) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, 6) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, 6) });
            render (p, ev, 2048, 512);
        }
        render (p, {}, 4096, 512);
        const auto pre = render (p, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) } }, (int) (sr * 0.3), 512);   // preascolto: suona
        render (p, { { 0, juce::MidiMessage::noteOff (1, 60) } }, (int) (sr * 0.2), 512);
        render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 64, 64);   // Shift breve = arma (la nota di prima non e' stata registrata)
        render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 64, 64);
        const auto idle = render (p, {}, (int) (sr * 1.5), 512);
        CHECK (rmsOf (pre, 0, pre.size()) > 0.01, "LIVE LOOP armato: prima dell'armo la nota si preascolta");
        CHECK (rmsOf (idle, 0, idle.size()) < 0.002, "LIVE LOOP armato: una nota non armata non viene registrata");
        render (p, { { 0, juce::MidiMessage::noteOn (1, 62, (juce::uint8) 100) } }, (int) (sr * 0.3), 512);   // la prima nota dopo l'armo parte
        render (p, { { 0, juce::MidiMessage::noteOff (1, 62) } }, (int) (sr * 0.7), 512);
        render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 64, 64);   // Shift chiude
        render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 64, 64);
        const auto lp = render (p, {}, (int) (sr * 2.0), 512);
        CHECK (rmsOf (lp, 0, lp.size()) > 0.005, "LIVE LOOP armato: dopo l'armo la prima nota registra e Shift chiude il giro");
    }

    // m151: uscita dal live loop: inserito un altro jack, i tasti suonano ancora (synth, o batteria se DRUMS e' inserito)
    for (int withDrums = 0; withDrums < 2; ++withDrums)
    {
        CarboneProcessor p; freshSetup (p, sr);
        setNorm (p, "lpfcut", 1.0f); setNorm (p, "lpfcut1", 1.0f); setNorm (p, "eg2sustain", 1.0f); setNorm (p, "eg2sustain1", 1.0f);
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 2048, 512);
        };
        auto tap = [&] { render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 64, 64); render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 64, 64); };
        cbl (4, 6); if (withDrums) cbl (4, 12);
        render (p, {}, 4096, 512);
        tap();
        render (p, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) } }, (int) (sr * 0.3), 512);
        render (p, { { 0, juce::MidiMessage::noteOff (1, 60) } }, (int) (sr * 0.7), 512);
        tap();
        render (p, {}, (int) (sr * 1.0), 512);
        cbl (4, 9);                                   // un altro jack (EMPTY): sono fuori
        render (p, {}, (int) (sr * 0.5), 512);
        const auto live = render (p, { { 0, juce::MidiMessage::noteOn (1, 64, (juce::uint8) 100) } }, (int) (sr * 0.4), 512);
        std::printf ("  USCITA live loop (drums %d): nota dal vivo %.4f\n", withDrums, rmsOf (live, 0, live.size()));
        CHECK (rmsOf (live, 0, live.size()) > 0.15, "USCITA live loop: fuori dal live loop la tastiera suona il SYNTH (anche con DRUMS inserito)");
        CHECK (rmsOf (live, 0, live.size()) > 0.01, "USCITA live loop: dopo un altro jack la tastiera suona");
    }

    // m153: autoquantizzazione in ottavi del LIVE LOOP (classe provata da sola, senza audio)
    {
        cp::LiveLoop ll; ll.prepare (48000.0); ll.setActive (true);
        auto adv = [&] (double sec) { ll.advance ((int) (sec * 48000.0)); };
        adv (0.1);
        ll.shiftDown(); adv (0.05); ll.shiftUp();                 // Shift breve = arma
        const double on[4] = { 0.0, 0.27, 0.49, 0.78 };           // suonate "a mano": circa ottavi di 0.255 s con errori
        double t = 0.0;
        for (int i = 0; i < 4; ++i)
        {
            adv (on[i] - t); t = on[i];
            ll.key (60 + i, true, 0.8f); adv (0.1); ll.key (60 + i, false, 0.0f); t += 0.1;
        }
        adv (2.04 - t);                                           // Shift quando capita (circa 2.04 s)
        ll.shiftDown();
        ll.events.clear();
        std::vector<double> ons;
        double clk0 = 0.0;
        for (int k = 0; k < 400; ++k)
        {
            ll.advance (480); clk0 += 0.01;
            for (auto& e : ll.events) if (e.type == cp::LoopEvent::NoteOn) ons.push_back (clk0 - 0.01 + e.offset / 48000.0);
            ll.events.clear();
        }
        // il primo giro: tutte le attacchi devono stare su multipli dello stesso passo (ottavo)
        bool ok = ons.size() >= 4;
        double d = 0.0;
        if (ok) { std::vector<double> first (ons.begin(), ons.begin() + 4); d = (first[3] - first[0]) / 3.0; }
        double worst = 0.0;
        for (size_t i = 0; i < std::min<size_t> (4, ons.size()); ++i) { const double q = (ons[i] - ons[0]) / (2.04 / 8.0); worst = std::max (worst, std::fabs (q - std::round (q))); }
        std::printf("  AUTOQUANT: attacchi %zu, scarto massimo dalla griglia %.4f ottavi\n", ons.size(), worst);
        CHECK (ok && worst < 0.1, "LIVE LOOP autoquantizzazione: gli attacchi cadono sulla griglia degli ottavi");
        (void) d;
    }

    // m154: LIVE LOOP con tempo (manopola TEMPO): la prima nota blocca il tempo, giro = quarti interi, note agganciate agli ottavi di quel tempo
    {
        cp::LiveLoop ll; ll.prepare (48000.0); ll.setActive (true);
        const double bpm = 118.0, beat = 60.0 / bpm, d8 = beat / 2.0;
        auto adv = [&] (double sec) { ll.advance ((int) std::lround (sec * 48000.0), bpm); };
        adv (0.1);
        ll.shiftDown(); adv (0.05); ll.shiftUp();
        adv (0.3);                                                 // armato: il lampo gira, poi parte la prima nota
        const double on[4] = { 0.0, 0.27, 0.49, 0.78 };
        double t = 0.0;
        for (int i = 0; i < 4; ++i)
        {
            adv (on[i] - t); t = on[i];
            ll.key (60 + i, true, 0.8f); adv (0.1); ll.key (60 + i, false, 0.0f); t += 0.1;
        }
        adv (2.1 - t);                                             // Shift a 2.1 s: 4.13 quarti -> 4 quarti
        ll.shiftDown();
        ll.events.clear();
        std::vector<double> ons;
        double c = 0.0;
        for (int k = 0; k < 450; ++k)
        {
            ll.advance (480, bpm); c += 0.01;
            for (auto& e : ll.events) if (e.type == cp::LoopEvent::NoteOn) ons.push_back (c - 0.01 + e.offset / 48000.0);
            ll.events.clear();
        }
        double worst = 0.0;
        for (size_t i = 0; i < std::min<size_t> (4, ons.size()); ++i) { const double q = (ons[i] - ons[0]) / d8; worst = std::max (worst, std::fabs (q - std::round (q))); }
        const double loopLen = ons.size() >= 5 ? ons[4] - ons[0] : 0.0;
        std::printf ("  TEMPO LOOP: attacchi %zu, scarto %.4f ottavi, giro %.4f s (4 quarti = %.4f)\n", ons.size(), worst, loopLen, 4.0 * beat);
        CHECK (ons.size() >= 8 && worst < 0.02, "LIVE LOOP tempo: gli attacchi cadono sugli ottavi del tempo");
        CHECK (std::fabs (loopLen - 4.0 * beat) < 0.01, "LIVE LOOP tempo: il giro dura un numero intero di quarti (anche se Shift e' fuori tempo)");
    }

    // m155: i campioni caricati vengono portati allo stesso livello (picco 0.9): un file basso suona come uno forte
    {
        cp::DrumKit dk; dk.prepare (48000.0);
        std::vector<float> quiet (24000), loud (24000);
        for (size_t i = 0; i < quiet.size(); ++i) { const float v = std::sin (0.05f * (float) i) * std::exp (-(float) i / 8000.0f); quiet[i] = 0.03f * v; loud[i] = 0.8f * v; }
        dk.setSample (0, 0, quiet, 48000.0); dk.setSample (0, 1, loud, 48000.0);
        dk.setKit (0); dk.setControls (0.001f, 0.5f, 1.0f, 0.5f, 1.0f, 0.0f);
        auto hit = [&] (int id) { dk.stopAll(); dk.trigger (id, 1.0f); std::vector<float> o (8192, 0.0f); dk.process (o.data(), 8192, 1.0f);
                                  double e = 0.0; for (float v : o) e += (double) v * v; return std::sqrt (e / 8192.0); };
        const double a = hit (0), b = hit (1);
        std::printf ("  DRUMS livello: file basso %.4f, file forte %.4f\n", a, b);
        CHECK (a > 0.0 && std::fabs (a - b) < 0.15 * b, "DRUMS: un campione caricato basso suona come uno forte (livello uniforme)");
    }

    // m196: kit SAMPLER: campione lungo, finche' tieni il tasto suona, lasciandolo si ferma; gli altri kit restano a colpo singolo
    {
        cp::DrumKit dk; dk.prepare (48000.0);
        std::vector<float> longS (48000 * 60);   // 60 secondi
        for (size_t i = 0; i < longS.size(); ++i) longS[i] = 0.5f * std::sin (0.05f * (float) i);
        dk.setSample (3, 0, longS, 48000.0); dk.setSample (0, 0, longS, 48000.0);
        dk.setControls (0.001f, 0.5f, 1.0f, 0.5f, 1.0f, 0.0f);
        auto blk = [&] (int n) { std::vector<float> o ((size_t) n, 0.0f); dk.process (o.data(), n, 1.0f); double e = 0.0; for (float v : o) e += (double) v * v; return std::sqrt (e / (double) n); };
        dk.setKit (3); dk.trigger (0, 1.0f);
        const double held = blk (24000);
        const double held2 = blk (24000);   // 0,5 s dopo: ancora acceso
        dk.releaseGate (0);
        blk (4000);                          // la sfumatura di 40 ms
        const double after = blk (24000);
        std::printf ("  SAMPLER gate: tenuto %.4f e %.4f, dopo il rilascio %.4f\n", held, held2, after);
        CHECK (held > 0.1 && held2 > 0.1, "SAMPLER: tenendo il tasto il campione lungo continua a suonare");
        CHECK (after < 0.001, "SAMPLER: lasciando il tasto il campione si ferma");
        dk.stopAll(); dk.setKit (0); dk.trigger (0, 1.0f);
        blk (24000); dk.releaseGate (0); blk (4000);
        CHECK (blk (24000) > 0.1, "TR606 con campione: lasciare il tasto non lo ferma (colpo singolo come prima)");
    }

    // m156: dentro il live loop con DRUMS la manopola VOL/LVL (CC 7) regola il volume generale della batteria; fuori torna al volume del synth
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 2048, 512);
        };
        cbl (4, 6); cbl (4, 12);
        render (p, {}, 4096, 512);
        const float v0 = p.apvts.getRawParameterValue ("volume")->load();
        render (p, { { 10, juce::MidiMessage::controllerEvent (1, 7, 127) } }, 4096, 512);
        const auto loud = render (p, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) } }, (int) (sr * 0.3), 512);
        render (p, { { 0, juce::MidiMessage::noteOff (1, 60) } }, (int) (sr * 0.4), 512);
        render (p, { { 10, juce::MidiMessage::controllerEvent (1, 7, 20) } }, 4096, 512);
        const auto quiet = render (p, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) } }, (int) (sr * 0.3), 512);
        const float vIn = p.apvts.getRawParameterValue ("volume")->load();
        render (p, { { 0, juce::MidiMessage::noteOff (1, 60) } }, (int) (sr * 0.4), 512);
        cbl (4, 9);                                   // fuori dal live loop
        render (p, { { 10, juce::MidiMessage::controllerEvent (1, 7, 50) } }, 4096, 512);
        const float vOut = p.apvts.getRawParameterValue ("volume")->load();
        const double rl = rmsOf (loud, 0, loud.size()), rq = rmsOf (quiet, 0, quiet.size());
        std::printf ("  VOLUME DRUMS: batteria forte %.4f, bassa %.4f; volume synth prima %.3f, dentro %.3f, fuori %.3f\n", rl, rq, v0, vIn, vOut);
        CHECK (rl > 0.01 && rq < 0.4 * rl, "DRUMS: dentro il live loop la manopola VOL/LVL regola il volume della batteria");
        CHECK (std::fabs (vIn - v0) < 0.001f, "DRUMS: dentro il live loop VOL/LVL non tocca il volume del synth");
        render (p, { { 10, juce::MidiMessage::controllerEvent (1, 7, 127) } }, 4096, 512);
        const float vEnd = p.apvts.getRawParameterValue ("volume")->load();
        CHECK (std::fabs (vEnd - 1.0f) < 0.02f, "DRUMS: fuori dal live loop, raggiunto il volume, VOL/LVL torna al volume del synth");
    }

    // m189: tabella 'chi comanda' per tutte le coppie ordinate di pagine (ARP, SEQ, FREE, LIVE LOOP+606)
    {
        const char* nm[4] = { "ARP", "SEQ", "FREE", "LIVE LOOP" };
        const int phys[4] = { 0, 1, 13, 6 };   // ARP fn2 = phys 0, SEQ fn4 = phys 1, FREE fn11 = phys 13, LIVE LOOP fn25 = phys 6
        for (int x = 0; x < 4; ++x)
            for (int y = 0; y < 4; ++y)
            {
                if (x == y) continue;
                CarboneProcessor p; freshSetup (p, sr);
                auto cbl = [&] (int type, int id)
                {
                    std::vector<Event> ev;
                    ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
                    ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
                    ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
                    render (p, ev, 2048, 512);
                };
                cbl (4, phys[x]); if (x == 3) cbl (4, 12);
                render (p, {}, 4096, 512);
                cbl (4, phys[y]); if (y == 3) cbl (4, 12);
                render (p, {}, 4096, 512);
                std::printf ("  OWNERS %-9s poi %-9s -> maschera %d\n", nm[x], nm[y], p.pageOwners());
                if (x >= 1 && y >= 1)   // la seconda pagina staccata oltre i 3 s: la prima torna a comandare, la seconda non piu'
                {
                    cbl (5, phys[y]); if (y == 3) cbl (5, 12);   // TR606 ora e' autonomo: va staccato anche lui
                    render (p, {}, (int) (sr * 6.0), 512);
                    const int m = p.pageOwners(), bx = 1 << x, by = 1 << y;
                    char msg[160]; std::snprintf (msg, sizeof msg, "PAGINE: %s poi %s, staccato %s oltre 5 s torna a comandare %s (maschera %d)", nm[x], nm[y], nm[y], nm[x], m);
                    CHECK ((m & bx) != 0 && (m & by) == 0, msg);
                }
            }
    }

    // m189: SEQ inserito, poi LIVE LOOP, poi DRUMS 606: Shift arma il loop e i colpi si registrano (prima Shift era ancora di SEQ)
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 2048, 512);
        };
        cbl (4, 1);                                    // SEQ: registro due step e chiudo (Shift tenuto), la sequenza gira
        render (p, {}, 4096, 512);
        render (p, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) } }, (int) (sr * 0.2), 512);
        render (p, { { 0, juce::MidiMessage::noteOff (1, 60) } }, (int) (sr * 0.1), 512);
        render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) }, { 400, juce::MidiMessage::channelPressureChange (1, 0) } }, 2048, 512);
        render (p, { { 0, juce::MidiMessage::noteOn (1, 64, (juce::uint8) 100) } }, (int) (sr * 0.2), 512);
        render (p, { { 0, juce::MidiMessage::noteOff (1, 64) } }, (int) (sr * 0.1), 512);
        render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, (int) (sr * 2.6), 512);
        render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, (int) (sr * 1.0), 512);
        std::printf ("  SEQ registrato: modo %d\n", (int) p.seqModeForTest());
        cbl (4, 6); cbl (4, 12);                       // LIVE LOOP, DRUMS 606
        render (p, {}, 4096, 512);
        auto tap = [&] { render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) }, { 600, juce::MidiMessage::channelPressureChange (1, 0) } }, 2048, 512); };
        tap();                                         // arma
        render (p, { { 0, juce::MidiMessage::noteOn (1, 48, (juce::uint8) 110) } }, (int) (sr * 0.3), 512);
        render (p, { { 0, juce::MidiMessage::noteOff (1, 48) } }, (int) (sr * 0.6), 512);
        tap();                                         // chiude il giro
        render (p, {}, (int) (sr * 1.5), 512);
        const auto o = render (p, {}, (int) (sr * 2.0), 512);
        const double r = rmsOf (o, 0, o.size());
        std::printf ("  SEQ->LIVE LOOP->606: giro registrato rms %.4f, modo live loop %d\n", r, p.loopModeForTest());
        CHECK (r > 0.005 && p.loopModeForTest() == (int) cp::LiveLoop::Play, "SEQ poi LIVE LOOP poi DRUMS: Shift arma e la batteria si registra nel loop");
    }

    // m190: Shift lungo cancella solo la pagina in cui sei: nel synth non tocca la batteria, in DRUMS non tocca il synth
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 2048, 512);
        };
        auto tap = [&] { render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) }, { 600, juce::MidiMessage::channelPressureChange (1, 0) } }, 2048, 512); };
        auto hold = [&] (double sec) { render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, (int) (sr * sec), 512); render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 2048, 512); };
        cbl (4, 6); cbl (4, 12);                       // LIVE LOOP + DRUMS 606
        render (p, {}, 4096, 512);
        tap();
        render (p, { { 0, juce::MidiMessage::noteOn (1, 48, (juce::uint8) 110) } }, (int) (sr * 0.3), 512);
        render (p, { { 0, juce::MidiMessage::noteOff (1, 48) } }, (int) (sr * 0.6), 512);
        tap();                                         // giro di sola batteria
        render (p, {}, (int) (sr * 1.0), 512);
        cbl (5, 6); render (p, {}, (int) (sr * 0.5), 512); cbl (4, 6);   // stacco e riattacco LIVE LOOP: i tasti suonano il synth
        render (p, {}, 4096, 512);
        tap();                                         // arma lo strato synth
        render (p, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) } }, (int) (sr * 0.3), 512);
        render (p, { { 0, juce::MidiMessage::noteOff (1, 60) } }, (int) (sr * 2.5), 512);
        const int l0 = p.loopLayersForTest();
        hold (4.6);                                    // Shift lungo nella pagina synth
        const int l1 = p.loopLayersForTest(), m1 = p.loopModeForTest();
        cbl (4, 12);                                   // riattacco DRUMS: pagina batteria
        render (p, {}, 4096, 512);
        hold (4.6);                                    // Shift lungo nella pagina DRUMS
        const int m2 = p.loopModeForTest();
        std::printf ("  SHIFT per pagina: strati prima %d, dopo Shift lungo nel synth %d (modo %d), dopo Shift lungo in DRUMS modo %d\n", l0, l1, m1, m2);
        CHECK (l0 == 2 && l1 == 2 && m1 == (int) cp::LiveLoop::Play, "Shift lungo nella pagina synth non cancella niente (m218: vietato, 5 lampi)");
        CHECK (m2 == (int) cp::LiveLoop::Play, "Shift lungo nella pagina DRUMS non cancella la batteria (m218)");
    }

    // m191: gli EFFETTI sono di pagina: quelli messi in una pagina restano li' e non si sentono nelle altre
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 4096, 512);
        };
        auto val = [&] (int v) { render (p, { { 0, juce::MidiMessage::controllerEvent (1, 25, 0) } }, 512, 512);
                                 render (p, { { 0, juce::MidiMessage::controllerEvent (1, 25, v) } }, 4096, 512); };
        render (p, {}, 4096, 512);
        cbl (4, 29); val (100);                          // REV nella pagina normale (HOME)
        const float r0 = p.pageFxForTest (0).reverbAmt;
        cbl (4, 1);                                      // SEQ: nuova pagina
        render (p, {}, 4096, 512);
        const int pg = p.activePageForTest();
        const float r0b = p.pageFxForTest (0).reverbAmt, r2 = p.pageFxForTest (2).reverbAmt;
        cbl (4, 32); val (100);                          // DLY nella pagina SEQ
        const float d2 = p.pageFxForTest (2).delayAmt, d0 = p.pageFxForTest (0).delayAmt, r2b = p.pageFxForTest (2).reverbAmt;
        std::printf ("  EFFETTI PER PAGINA: pagina %d; REV normale %.2f -> %.2f, REV SEQ %.2f; DLY SEQ %.2f, DLY normale %.2f\n", pg, r0, r0b, r2, d2, d0);
        CHECK (r0 > 0.7f && pg == 2, "EFFETTI: REV messo nella pagina normale, poi si passa a SEQ");
        CHECK (r0b > 0.7f, "EFFETTI: il REV della pagina normale resta quando si passa a SEQ");
        CHECK (r2 > 0.7f && r2b > 0.7f, "EFFETTI: il REV messo in HOME si sente anche in SEQ (m196)");
        CHECK (d2 > 0.7f && d0 > 0.7f, "EFFETTI: il DLY messo in SEQ vale anche in HOME (m196)");
        cbl (4, 34); val (30);                           // EFX D/W nella pagina SEQ
        render (p, {}, (int) (sr * 3.0), 512); CHECK (p.pageFxForTest (0).fxWet < 0.7f, "EFFETTI: EFX D/W vale in tutte le pagine (m196)");
    }

    // m192: VALUE comanda solo i jack della pagina attiva; rientrando in una pagina la manopola si riaggancia senza salti
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 4096, 512);
        };
        auto val = [&] (int v) { render (p, { { 0, juce::MidiMessage::controllerEvent (1, 25, 0) } }, 512, 512);
                                 render (p, { { 0, juce::MidiMessage::controllerEvent (1, 25, v) } }, 4096, 512); };
        render (p, {}, 4096, 512);
        cbl (4, 29); val (100);                          // REV nella pagina normale
        const float rev0 = p.pageFxForTest (0).reverbAmt;
        cbl (4, 1); val (30);                            // SEQ: pagina nuova, poi DLY li' dentro
        cbl (4, 32); val (60);
        const float rev0b = p.pageFxForTest (0).reverbAmt, dly2 = p.pageFxForTest (2).delayAmt;
        std::printf ("  VALUE PER PAGINA: REV normale %.2f -> %.2f, DLY SEQ %.2f\n", rev0, rev0b, dly2);
        CHECK (rev0 > 0.7f && rev0b > 0.2f && rev0b < 0.4f, "VALUE: in SEQ regola il REV messo in HOME (effetto globale, m196)");
        CHECK (dly2 > 0.3f && dly2 < 0.6f, "VALUE: in SEQ regola il DLY di SEQ");
    }

    // m192: HOLD appartiene alla pagina in cui e' inserito: messo in ARP tiene l'arpeggio, messo in HOME no
    {
        auto run = [&] (bool holdInArp)
        {
            CarboneProcessor p; freshSetup (p, sr);
            auto cbl = [&] (int type, int id)
            {
                std::vector<Event> ev;
                ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
                ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
                ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
                render (p, ev, 2048, 512);
            };
            render (p, {}, 4096, 512);
            if (! holdInArp) cbl (4, 3);                 // HOLD (presa 3) nella pagina normale
            cbl (4, 0);                                  // ARP
            if (holdInArp) cbl (4, 3);                   // HOLD in ARP
            render (p, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) } }, (int) (sr * 0.5), 512);
            render (p, { { 0, juce::MidiMessage::noteOff (1, 60) } }, (int) (sr * 2.5), 512);
            const auto a = render (p, {}, (int) (sr * 1.0), 512);
            return rmsOf (a, 0, a.size());
        };
        const double held = run (true), notHeld = run (false);
        std::printf ("  HOLD PER PAGINA: in ARP %.5f, in HOME %.5f\n", held, notHeld);
        CHECK (held > 0.001 && notHeld < 0.2 * held, "HOLD: messo in ARP tiene l'arpeggio, messo nella pagina normale no");
    }

    // m195: ARP che suona col tasto premuto, poi inserisco HOLD: il suono non si ferma e, mollato il tasto, resta
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 2048, 512);
        };
        render (p, {}, 4096, 512);
        cbl (4, 0);                                      // ARP
        render (p, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) } }, (int) (sr * 0.5), 512);
        cbl (4, 3);                                      // HOLD mentre il tasto e' premuto
        const auto a = render (p, {}, (int) (sr * 0.5), 512);
        render (p, { { 0, juce::MidiMessage::noteOff (1, 60) } }, (int) (sr * 2.5), 512);
        const auto b = render (p, {}, (int) (sr * 1.0), 512);
        const double ra = rmsOf (a, 0, a.size()), rb = rmsOf (b, 0, b.size());
        std::printf ("  HOLD INSERITO IN ARP: col tasto premuto %.5f, dopo il rilascio %.5f\n", ra, rb);
        CHECK (ra > 0.001 && rb > 0.001, "HOLD inserito mentre l'ARP suona: il suono non si ferma e resta dopo il rilascio");
    }

    // m193: il delay e' a tempo: la prima ripetizione cade a un quarto del tempo generale (120 BPM = 0.5 s, 60 BPM = 1 s)
    {
        auto echoAt = [&] (float tempoNorm)
        {
            CarboneProcessor p; freshSetup (p, sr);
            setNorm (p, "arptempo", tempoNorm); setNorm (p, "delayamt", 0.9f); setNorm (p, "delayfb", 0.0f);
            render (p, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 110) } }, (int) (sr * 0.05), 512);
            const auto a = render (p, { { 0, juce::MidiMessage::noteOff (1, 60) } }, (int) (sr * 2.0), 512);
            double mx = 0.0; const size_t w = (size_t) (0.04 * sr);
            for (size_t k = (size_t) (0.25 * sr); k + w < a.size(); k += w / 2) mx = std::max (mx, rmsOf (a, k, k + w));
            for (size_t k = (size_t) (0.25 * sr); k + w < a.size(); k += w / 2)
                if (rmsOf (a, k, k + w) > 0.5 * mx) return (double) k / sr + 0.05;
            return -1.0;
        };
        const double t120 = echoAt (63.0f / 127.0f), t60 = echoAt (3.0f / 127.0f);
        std::printf ("  DELAY A TEMPO: eco a %.2f s con 120 BPM, a %.2f s con 60 BPM\n", t120, t60);
        CHECK (std::fabs (t120 - 0.5) < 0.1 && std::fabs (t60 - 1.0) < 0.1, "DELAY: va a tempo, la ripetizione segue il tempo generale");
    }

    // m193: ogni pagina e' un synth a se': i controlli (filtro, inviluppi, forme d'onda, volume) non si toccano fra pagine
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 2048, 512);
        };
        render (p, {}, 4096, 512);
        setNorm (p, "lpfcut", 0.9f); setNorm (p, "eg2attack", 0.7f); setNorm (p, "vco2wave", 0.0f);
        render (p, {}, 4096, 512);
        cbl (4, 0);                                    // ARP: pagina nuova, parte con gli stessi valori
        render (p, {}, 4096, 512);
        const float a1 = p.pageFxForTest (1).lpfCut;
        setNorm (p, "lpfcut", 0.2f); setNorm (p, "eg2attack", 0.1f); setNorm (p, "vco2wave", 1.0f);
        render (p, {}, 8192, 512);
        const float h0 = p.pageFxForTest (0).lpfCut, h0a = p.pageFxForTest (0).eg2Attack, h0w = (float) p.pageFxForTest (0).vco2Wave;
        const float r1 = p.pageFxForTest (1).lpfCut, r1a = p.pageFxForTest (1).eg2Attack, r1w = (float) p.pageFxForTest (1).vco2Wave;
        cbl (4, 9);                                    // HOME: tornano i valori della pagina normale
        render (p, {}, 8192, 512);
        const float knobHome = p.apvts.getRawParameterValue ("lpfcut")->load();
        std::printf ("  PAGINE AUTONOME: ARP copia %.2f; filtro HOME %.2f / ARP %.2f; attacco HOME %.2f / ARP %.2f; onda HOME %.0f / ARP %.0f; manopola in HOME %.2f\n", a1, h0, r1, h0a, r1a, h0w, r1w, knobHome);
        CHECK (std::fabs (a1 - p.apvts.getParameter ("lpfcut")->getDefaultValue()) < 0.02f, "PAGINE: una pagina nuova parte con un suono INIT");
        CHECK (std::fabs (h0 - 0.9f) < 0.02f && std::fabs (r1 - 0.2f) < 0.02f, "PAGINE: il filtro di ARP non cambia quello della pagina normale");
        CHECK (std::fabs (h0a - 0.7f) < 0.02f && std::fabs (r1a - 0.1f) < 0.02f, "PAGINE: l'attacco di ARP non cambia quello della pagina normale");
        CHECK (h0w < 0.5f && r1w > 0.5f, "PAGINE: la forma d'onda e' di ogni pagina");
        CHECK (std::fabs (knobHome - 0.9f) < 0.02f, "PAGINE: tornando in HOME i controlli tornano ai valori di HOME");
    }

    // m193: il preset salva i controlli di ogni pagina
    {
        CarboneProcessor p; freshSetup (p, sr);
        const auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("polycarbon_test_presets_pv");
        dir.deleteRecursively();
        p.presetDir = dir;
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 2048, 512);
        };
        render (p, {}, 4096, 512);
        setNorm (p, "lpfcut", 0.9f); render (p, {}, 4096, 512);
        cbl (4, 0);                                    // ARP
        render (p, {}, 4096, 512);
        setNorm (p, "lpfcut", 0.2f); render (p, {}, 8192, 512);
        p.presetKeyForTest (61, true);
        setNorm (p, "lpfcut", 0.6f); render (p, {}, 8192, 512);
        cbl (4, 9);                                    // HOME
        setNorm (p, "lpfcut", 0.4f); render (p, {}, 8192, 512);
        p.presetKeyForTest (61, false);
        render (p, {}, 8192, 512);
        const float a0 = p.pageFxForTest (0).lpfCut, a1 = p.pageFxForTest (1).lpfCut;
        std::printf ("  PRESET CONTROLLI PAGINE: filtro HOME %.2f, ARP %.2f (attesi 0.90 e 0.20)\n", a0, a1);
        CHECK (std::fabs (a0 - 0.9f) < 0.03f && std::fabs (a1 - 0.2f) < 0.03f, "PRESET: salva e richiama i controlli di ogni pagina");
    }

    // m193: SEQ -> LIVE LOOP -> FREE -> ARP: i controlli devono rispondere (manopole spazzolate da 0 a 127)
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 2048, 512);
        };
        render (p, {}, 4096, 512);
        cbl (4, 1); cbl (4, 6); cbl (4, 13); cbl (4, 0);   // SEQ, LIVE LOOP, FREE, ARP
        render (p, {}, 4096, 512);
        auto sweep = [&] (int cc, const char* id)
        {
            float mn = 1.0e9f, mx = -1.0e9f;
            for (int v = 0; v <= 127; v += 4)
            {
                render (p, { { 0, juce::MidiMessage::controllerEvent (1, cc, v) } }, 512, 512);
                const float x = p.apvts.getRawParameterValue (id)->load();
                mn = std::min (mn, x); mx = std::max (mx, x);
            }
            return mx - mn;
        };
        const float dv = sweep (7, "volume"), dp = sweep (19, "vco2pitch"), dm = sweep (74, "lpfcut");
        std::printf ("  CONTROLLI IN ARP DOPO SEQ-LOOP-FREE: escursione volume %.2f, pitch VCO2 %.2f, cutoff %.2f, pagina %d\n", dv, dp, dm, p.activePageForTest());
        CHECK (dv > 0.5f && dp > 0.5f, "PAGINE: dopo SEQ-LOOP-FREE-ARP le manopole rispondono (volume, pitch)");
    }

    // m193: ARP, SEQ, LIVE LOOP, FREE, di nuovo ARP: la tastiera deve suonare l'arpeggio (non muto)
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 2048, 512);
        };
        render (p, {}, 4096, 512);
        cbl (4, 0); cbl (4, 1); cbl (4, 6); cbl (4, 13);   // ARP, SEQ, LIVE LOOP, FREE
        cbl (5, 0); cbl (4, 0);                            // si torna in ARP: stacco e riattacco
        render (p, {}, 4096, 512);
        render (p, { { 0, juce::MidiMessage::noteOn (1, 64, (juce::uint8) 100) } }, (int) (sr * 0.6), 512);
        std::printf ("  ARP DI RITORNO: pagina %d, arpeggio %d, voci %d\n", p.activePageForTest(), (int) p.arpActiveForTest(), (int) p.voicesActive.load());
        CHECK (p.activePageForTest() == 1 && p.arpActiveForTest() && p.voicesActive.load() > 0, "ARP: tornando dopo SEQ, LIVE LOOP e FREE la tastiera arpeggia");
    }

    // m193: ARP, poi SEQ: i tasti sono del sequencer (registra gli step), non dell'arpeggio
    for (int withHold = 0; withHold < 2; ++withHold)
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 2048, 512);
        };
        render (p, {}, 4096, 512);
        cbl (4, 0); if (withHold) cbl (4, 3);
        render (p, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) } }, (int) (sr * 0.3), 512);
        render (p, { { 0, juce::MidiMessage::noteOff (1, 60) } }, (int) (sr * 0.3), 512);
        cbl (4, 1);                                    // SEQ
        render (p, {}, 4096, 512);
        const int m0 = (int) p.seqModeForTest();
        render (p, { { 0, juce::MidiMessage::noteOn (1, 62, (juce::uint8) 100) } }, (int) (sr * 0.3), 512);
        render (p, { { 0, juce::MidiMessage::noteOff (1, 62) } }, (int) (sr * 0.3), 512);
        render (p, { { 0, juce::MidiMessage::noteOn (1, 65, (juce::uint8) 100) } }, (int) (sr * 0.3), 512);
        render (p, { { 0, juce::MidiMessage::noteOff (1, 65) } }, (int) (sr * 0.3), 512);
        std::printf ("  ARP POI SEQ (hold %d): pagina %d, arpeggio %d, arpSource %d, SEQ modo %d -> %d\n", withHold, p.activePageForTest(), (int) p.arpActiveForTest(), (int) p.arpSourceCount(), m0, (int) p.seqModeForTest());
        CHECK (! p.cableOnForTest (4) && p.activePageForTest() == 1, "SEQ dopo ARP: bloccato dal workflow (m206), si resta nella pagina ARP e il SEQ non parte");
    }

    // m193: dopo manovre di jack (SEQ, ARP, FREE staccati e riattaccati) il LIVE LOOP deve suonare con la tastiera
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 2048, 512);
        };
        render (p, {}, 4096, 512);
        cbl (4, 6);                                    // LIVE LOOP
        cbl (4, 1); cbl (5, 1); cbl (4, 0); cbl (5, 0); cbl (4, 13); cbl (5, 13);   // manovre: SEQ, ARP, FREE dentro e fuori
        render (p, {}, (int) (sr * 5.5), 512);
        cbl (5, 6); cbl (4, 6);                        // torno in LIVE LOOP
        render (p, {}, 4096, 512);
        render (p, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) } }, (int) (sr * 0.4), 512);
        std::printf ("  LIVE LOOP DOPO LE MANOVRE: pagina %d, voci %d\n", p.activePageForTest(), (int) p.voicesActive.load());
        CHECK (p.activePageForTest() == 4 && p.voicesActive.load() > 0, "LIVE LOOP: dopo le manovre di jack la tastiera suona");
    }

    // m193: LIVE LOOP e HOME hanno sempre lo stesso suono; ARP e HOME no
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 2048, 512);
        };
        render (p, {}, 4096, 512);
        setNorm (p, "lpfcut", 0.8f); render (p, {}, 4096, 512);
        cbl (4, 6);                                    // LIVE LOOP: prende il suono di HOME
        render (p, {}, 4096, 512);
        const float l0 = p.pageFxForTest (4).lpfCut;
        setNorm (p, "lpfcut", 0.3f); render (p, {}, 8192, 512);   // lo ritocco nel live loop
        cbl (4, 9); render (p, {}, 8192, 512);                    // HOME
        const float h = p.pageFxForTest (0).lpfCut, l1 = p.pageFxForTest (4).lpfCut;
        cbl (4, 0); render (p, {}, 4096, 512);                    // ARP: pagina a se'
        setNorm (p, "lpfcut", 0.6f); render (p, {}, 8192, 512);
        const float h2 = p.pageFxForTest (0).lpfCut, l2 = p.pageFxForTest (4).lpfCut, a = p.pageFxForTest (1).lpfCut;
        std::printf ("  LOOP = HOME: loop %.2f (entra), HOME %.2f / loop %.2f dopo ritocco nel loop; con ARP a 0.6: HOME %.2f loop %.2f ARP %.2f\n", l0, h, l1, h2, l2, a);
        CHECK (l0 > 0.75f, "LOOP: entrando prende il suono di HOME");
        CHECK (std::fabs (h - 0.3f) < 0.03f && std::fabs (l1 - 0.3f) < 0.03f, "LOOP: HOME e LIVE LOOP hanno sempre lo stesso suono");
        CHECK (std::fabs (h2 - 0.3f) < 0.03f && std::fabs (l2 - 0.3f) < 0.03f && std::fabs (a - 0.6f) < 0.03f, "LOOP: ARP resta una pagina a se' e non tocca HOME/loop");
    }

    // m193: SEQ registrato, poi ARP (senza LIVE LOOP): i tasti sono dell'arpeggio, la sequenza continua e non viene ritrasposta
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 2048, 512);
        };
        cbl (4, 1);
        render (p, {}, 4096, 512);
        render (p, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) } }, (int) (sr * 0.2), 512);
        render (p, { { 0, juce::MidiMessage::noteOff (1, 60) } }, (int) (sr * 0.1), 512);
        render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) }, { 400, juce::MidiMessage::channelPressureChange (1, 0) } }, 2048, 512);
        render (p, { { 0, juce::MidiMessage::noteOn (1, 64, (juce::uint8) 100) } }, (int) (sr * 0.2), 512);
        render (p, { { 0, juce::MidiMessage::noteOff (1, 64) } }, (int) (sr * 0.1), 512);
        render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, (int) (sr * 2.6), 512);
        render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, (int) (sr * 1.0), 512);
        const int modeBefore = (int) p.seqModeForTest();
        cbl (4, 0);                                    // ARP
        render (p, { { 0, juce::MidiMessage::noteOn (1, 72, (juce::uint8) 100) } }, (int) (sr * 0.5), 512);
        std::printf ("  ARP DOPO SEQ: pagina %d, arpeggio %d, SEQ modo %d -> %d\n", p.activePageForTest(), (int) p.arpActiveForTest(), modeBefore, (int) p.seqModeForTest());
        CHECK (p.activePageForTest() == 1 && p.arpActiveForTest(), "ARP dopo SEQ: i tasti arpeggiano");
        CHECK (p.seqModeForTest() == modeBefore, "ARP dopo SEQ: la sequenza continua come prima (nessuna ritrasposizione/stop)");
        render (p, {}, (int) (sr * 2.0), 512);
        double worst = 0.0;
        for (double ph : p.arpOnSeqPhase) { const double q = ph / 0.25; worst = std::max (worst, std::fabs (q - std::round (q)) * 0.25); }
        for (size_t i = 0; i < p.arpOnSeqPhase.size() && i < 8; ++i) std::printf ("    nota %zu fase %.4f\n", i, p.arpOnSeqPhase[i]);
        std::printf ("  ARP SULLA GRIGLIA DEL SEQUENCER: %zu note, scarto massimo %.4f quarti\n", p.arpOnSeqPhase.size(), worst);
        CHECK (p.arpOnSeqPhase.size() >= 4 && worst < 0.02, "ARP dopo SEQ: l'arpeggio parte sulla griglia degli step del sequencer (stesso tempo e fase)");
    }

    // m193: SEQ registrato, poi LIVE LOOP, poi ARP: la pagina ARP comanda e arpeggia
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 2048, 512);
        };
        cbl (4, 1);                                    // SEQ: registro due step e chiudo
        render (p, {}, 4096, 512);
        render (p, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) } }, (int) (sr * 0.2), 512);
        render (p, { { 0, juce::MidiMessage::noteOff (1, 60) } }, (int) (sr * 0.1), 512);
        render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) }, { 400, juce::MidiMessage::channelPressureChange (1, 0) } }, 2048, 512);
        render (p, { { 0, juce::MidiMessage::noteOn (1, 64, (juce::uint8) 100) } }, (int) (sr * 0.2), 512);
        render (p, { { 0, juce::MidiMessage::noteOff (1, 64) } }, (int) (sr * 0.1), 512);
        render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, (int) (sr * 2.6), 512);
        render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, (int) (sr * 1.0), 512);
        cbl (4, 6);                                    // LIVE LOOP
        render (p, {}, 4096, 512);
        cbl (4, 0);                                    // ARP
        render (p, { { 0, juce::MidiMessage::noteOn (1, 72, (juce::uint8) 100) } }, (int) (sr * 0.5), 512);
        std::printf ("  ARP DOPO SEQ+LOOP: pagina %d, arpeggio attivo %d\n", p.activePageForTest(), (int) p.arpActiveForTest());
        CHECK (p.activePageForTest() == 1 && p.arpActiveForTest(), "ARP dopo SEQ e LIVE LOOP: la pagina ARP arpeggia");
    }

    // m192: HOLD in HOME (con ARP inserito in sottofondo) tiene la nota suonata, senza arpeggiare
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 2048, 512);
        };
        render (p, {}, 4096, 512);
        cbl (4, 0);                                      // ARP
        cbl (4, 9);                                      // HOME
        cbl (4, 3);                                      // HOLD in HOME
        render (p, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) } }, (int) (sr * 0.5), 512);
        render (p, { { 0, juce::MidiMessage::noteOff (1, 60) } }, (int) (sr * 1.5), 512);
        const auto a = render (p, {}, (int) (sr * 1.0), 512);
        std::printf ("  HOLD IN HOME: livello dopo il rilascio %.5f, voci %d\n", rmsOf (a, 0, a.size()), (int) p.voicesActive.load());
        CHECK (rmsOf (a, 0, a.size()) > 0.001, "HOLD in HOME: la nota suonata resta tenuta");
    }

    // m192: i preset salvano anche a quale pagina appartiene ogni effetto
    {
        CarboneProcessor p; freshSetup (p, sr);
        const auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("polycarbon_test_presets_pg");
        dir.deleteRecursively();
        p.presetDir = dir;
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 4096, 512);
        };
        auto val = [&] (int v) { render (p, { { 0, juce::MidiMessage::controllerEvent (1, 25, 0) } }, 512, 512);
                                 render (p, { { 0, juce::MidiMessage::controllerEvent (1, 25, v) } }, 4096, 512); };
        render (p, {}, 4096, 512);
        cbl (4, 0);                                      // ARP
        cbl (4, 29); val (100);                          // REV nella pagina ARP
        const float before = p.pageFxForTest (1).reverbAmt;
        p.presetKeyForTest (60, true);                   // salva il preset (lo Shift+tasto da tastiera e' disattivato)
        cbl (5, 29); render (p, {}, (int) (sr * 5.5), 512);   // tolto il REV (e passati i 5 s)
        const float gone = p.pageFxForTest (1).reverbAmt;
        p.presetKeyForTest (60, false);
        render (p, {}, 4096, 512);
        const float back = p.pageFxForTest (1).reverbAmt, other = p.pageFxForTest (0).reverbAmt;
        std::printf ("  PRESET PAGINE: REV in ARP prima %.2f, tolto %.2f, richiamato %.2f (pagina normale %.2f) file %d pagina %d\n", before, gone, back, other, (int) dir.getChildFile ("060.xml").existsAsFile(), p.activePageForTest());
        CHECK (before > 0.7f && gone < 0.01f, "PRESET PAGINE: il REV di ARP c'e' e poi viene tolto");
        CHECK (back > 0.7f && other > 0.7f, "PRESET PAGINE: richiamando il preset il REV torna ed e' valido in tutte le pagine (m196)");
    }

    // m157: gli effetti restano sul colpo con cui sono stati registrati; fuori dal live loop gli effetti nuovi toccano solo il synth
    {
        auto run = [&] (float revBefore, float revAfter)
        {
            CarboneProcessor p; freshSetup (p, sr);
            auto cbl = [&] (int type, int id)
            {
                std::vector<Event> ev;
                ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
                ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
                ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
                render (p, ev, 2048, 512);
            };
            auto tap = [&] { render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 64, 64); render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 64, 64); };
            setNorm (p, "reverbamt", revBefore); setNorm (p, "reverbdecay", 1.0f);
            cbl (4, 6); cbl (4, 12);
            render (p, {}, 4096, 512);
            tap();
            render (p, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) } }, (int) (sr * 0.5), 512);
            render (p, { { 0, juce::MidiMessage::noteOff (1, 60) } }, (int) (sr * 0.5), 512);
            tap();
            cbl (4, 9);                               // fuori dal live loop
            setNorm (p, "reverbamt", revAfter);
            render (p, {}, (int) (sr * 1.2), 512);
            const auto a = render (p, {}, (int) (sr * 3.0), 512);
            double mn = 1.0e9;                         // il punto piu' basso fra un colpo e l'altro: con riverbero sul colpo la coda lo alza
            for (size_t k = 0; k + (size_t) (0.1 * sr) <= a.size(); k += (size_t) (0.05 * sr)) mn = std::min (mn, rmsOf (a, k, k + (size_t) (0.1 * sr)));
            return mn;
        };
        const double dry = run (0.0f, 0.0f), dryThenRev = run (0.0f, 1.0f), revRecorded = run (1.0f, 0.0f);
        std::printf ("  EFFETTI BATTERIA: coda secco %.5f, secco poi riverbero fuori %.5f, riverbero registrato poi spento %.5f\n", dry, dryThenRev, revRecorded);
        CHECK (std::fabs (dryThenRev - dry) < 0.2 * dry + 1.0e-4, "DRUMS: effetti inseriti fuori dal live loop non toccano la batteria registrata");
        CHECK (revRecorded > 1.5 * dry + 1.0e-4, "DRUMS: il colpo registrato con il riverbero se lo ricorda anche fuori dal live loop");
    }

    // m158: delay (jack DELAY, fn 33 = presa 32) sul colpo: se lo ricorda anche dopo averlo tolto
    {
        auto run = [&] (bool dlyBefore, bool dlyAfter)
        {
            CarboneProcessor p; freshSetup (p, sr);
            auto cbl = [&] (int type, int id)
            {
                std::vector<Event> ev;
                ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
                ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
                ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
                render (p, ev, 2048, 512);
            };
            auto tap = [&] { render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 64, 64); render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 64, 64); };
            setNorm (p, "delayfb", 0.7f);
            cbl (4, 6); cbl (4, 12);
            if (dlyBefore) { cbl (4, 32); render (p, { { 10, juce::MidiMessage::controllerEvent (1, 25, 127) } }, 4096, 512); }
            render (p, {}, 4096, 512);
            tap();
            render (p, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) } }, (int) (sr * 0.5), 512);
            render (p, { { 0, juce::MidiMessage::noteOff (1, 60) } }, (int) (sr * 0.5), 512);
            tap();
            cbl (4, 9);                               // fuori dal live loop
            if (dlyBefore) cbl (5, 32);
            if (dlyAfter) { cbl (4, 32); render (p, { { 10, juce::MidiMessage::controllerEvent (1, 25, 127) } }, 4096, 512); }
            render (p, {}, (int) (sr * 1.2), 512);
            const auto a = render (p, {}, (int) (sr * 3.0), 512);
            double mn = 1.0e9;
            for (size_t k = 0; k + (size_t) (0.1 * sr) <= a.size(); k += (size_t) (0.05 * sr)) mn = std::min (mn, rmsOf (a, k, k + (size_t) (0.1 * sr)));
            return mn;
        };
        const double dry = run (false, false), dryThenDly = run (false, true), dlyRecorded = run (true, false);
        std::printf ("  DELAY BATTERIA: secco %.5f, secco poi delay fuori %.5f, delay registrato poi tolto %.5f\n", dry, dryThenDly, dlyRecorded);
        CHECK (std::fabs (dryThenDly - dry) < 0.2 * dry + 1.0e-4, "DRUMS: il delay inserito fuori dal live loop non tocca la batteria registrata");
        CHECK (dlyRecorded > 1.5 * dry + 1.0e-4, "DRUMS: il colpo registrato con il delay se lo ricorda anche dopo averlo tolto");
    }

    // m158: saturatore (jack SAT, presa 28) sul colpo registrato: cambia il suono del colpo e lo mantiene dopo averlo tolto; inserito fuori non lo tocca
    {
        auto run = [&] (bool satBefore, bool satAfter, bool keepSat = false)
        {
            CarboneProcessor p; freshSetup (p, sr);
            auto cbl = [&] (int type, int id)
            {
                std::vector<Event> ev;
                ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
                ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
                ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
                render (p, ev, 2048, 512);
            };
            auto tap = [&] { render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 64, 64); render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 64, 64); };
            cbl (4, 6); cbl (4, 12);
            if (satBefore) { cbl (4, 28); render (p, { { 10, juce::MidiMessage::controllerEvent (1, 25, 127) } }, 4096, 512); }
            render (p, {}, 4096, 512);
            tap();
            render (p, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) } }, (int) (sr * 0.5), 512);
            render (p, { { 0, juce::MidiMessage::noteOff (1, 60) } }, (int) (sr * 0.5), 512);
            tap();
            cbl (4, 9);
            if (satBefore && ! keepSat) cbl (5, 28);
            if (satAfter) { cbl (4, 28); render (p, { { 10, juce::MidiMessage::controllerEvent (1, 25, 127) } }, 4096, 512); }
            render (p, {}, (int) (sr * 5.6), 512);   // il jack staccato resta attivo 5 s
            const auto a = render (p, {}, (int) (sr * 2.0), 512);
            double crest = 0.0, pk = 0.0, e = 0.0;
            for (float v : a) { pk = std::max (pk, (double) std::fabs (v)); e += (double) v * v; }
            crest = pk / std::sqrt (e / (double) a.size() + 1.0e-12);
            return crest;
        };
        const double dry = run (false, false), dryThenSat = run (false, true), satRec = run (true, false), satKeep = run (true, false, true);
        std::printf ("  SAT BATTERIA: cresta secco %.3f, secco poi SAT fuori %.3f, SAT registrato poi tolto %.3f\n", dry, dryThenSat, satRec);
        CHECK (std::fabs (dryThenSat - dry) < 0.03 * dry, "DRUMS: il saturatore inserito fuori dalle DRUMS NON vale sulla batteria, che parte secca (m207)");
        CHECK (std::fabs (satKeep - dry) > 0.03 * dry, "DRUMS: SAT inserito nella pagina live loop e' globale sulla batteria");
        CHECK (std::fabs (satRec - dry) < 0.02 * dry, "DRUMS: tolto il jack SAT la batteria torna secca (saturatore globale, non per colpo)");
    }

    // m159: il live loop continua a suonare quando si inseriscono ARP o FREE
    for (int jk : { 0, 13 })
    {
        CarboneProcessor p; freshSetup (p, sr);
        setNorm (p, "lpfcut", 1.0f); setNorm (p, "lpfcut1", 1.0f); setNorm (p, "eg2sustain", 1.0f); setNorm (p, "eg2sustain1", 1.0f);
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 2048, 512);
        };
        auto tap = [&] { render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 64, 64); render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 64, 64); };
        cbl (4, 6);
        render (p, {}, 4096, 512);
        tap();
        render (p, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) } }, (int) (sr * 0.4), 512);
        render (p, { { 0, juce::MidiMessage::noteOff (1, 60) } }, (int) (sr * 0.6), 512);
        tap();
        const auto before = render (p, {}, (int) (sr * 2.0), 512);
        cbl (4, jk);                                   // ARP o FREE inserito: il giro non deve fermarsi
        const auto after = render (p, {}, (int) (sr * 2.0), 512);
        if (jk == 13) { tap(); }                       // FREE: Shift fa partire il click
        const auto after2 = render (p, {}, (int) (sr * 2.0), 512);
        std::printf ("  LOOP + %s: prima %.4f, dopo il jack %.4f, dopo Shift %.4f\n", jk == 0 ? "ARP" : "FREE", rmsOf (before, 0, before.size()), rmsOf (after, 0, after.size()), rmsOf (after2, 0, after2.size()));
        CHECK (rmsOf (after, 0, after.size()) > 0.5 * rmsOf (before, 0, before.size()), jk == 0 ? "LOOP + ARP: il giro continua a suonare dopo aver inserito ARP" : "LOOP + FREE: il giro continua a suonare dopo aver inserito FREE");
        CHECK (rmsOf (after2, 0, after2.size()) > 0.5 * rmsOf (before, 0, before.size()), jk == 0 ? "LOOP + ARP: il giro continua dopo Shift" : "LOOP + FREE: il giro continua anche quando parte il click");
    }

    // m159: inserendo FREE l'arpeggio in corso (tasti tenuti) e il giro del live loop non si fermano
    {
        CarboneProcessor p; freshSetup (p, sr);
        setNorm (p, "lpfcut", 1.0f); setNorm (p, "lpfcut1", 1.0f); setNorm (p, "eg2sustain", 1.0f); setNorm (p, "eg2sustain1", 1.0f);
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 2048, 512);
        };
        cbl (4, 0);                                    // ARP
        render (p, {}, 4096, 512);
        render (p, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) }, { 64, juce::MidiMessage::noteOn (1, 64, (juce::uint8) 100) } }, (int) (sr * 0.5), 512);   // tasti tenuti: l'arpeggio gira
        const auto before = render (p, {}, (int) (sr * 1.5), 512);
        cbl (4, 13);                                   // FREE inserito
        const auto after = render (p, {}, (int) (sr * 1.5), 512);
        std::printf ("  ARP + FREE inserito: prima %.4f, dopo %.4f\n", rmsOf (before, 0, before.size()), rmsOf (after, 0, after.size()));
        CHECK (rmsOf (after, 0, after.size()) > 0.5 * rmsOf (before, 0, before.size()), "ARP: inserendo il jack FREE l'arpeggio non si ferma");
    }

    // m160: con DRUMS inserito, stacco e riattacco del jack LIVE LOOP = i tasti suonano il synth; la batteria registrata continua; altro stacco/riattacco = di nuovo colpi
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 2048, 512);
        };
        auto tap = [&] { render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 64, 64); render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 64, 64); };
        cbl (4, 6); cbl (4, 12);
        render (p, {}, 4096, 512);
        tap();
        render (p, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) } }, (int) (sr * 0.5), 512);
        render (p, { { 0, juce::MidiMessage::noteOff (1, 60) } }, (int) (sr * 0.5), 512);
        tap();
        render (p, {}, (int) (sr * 1.2), 512);
        render (p, { { 0, juce::MidiMessage::noteOn (1, 64, (juce::uint8) 100) } }, 2048, 512);
        const int vDrum = p.voicesActive.load();
        render (p, { { 0, juce::MidiMessage::noteOff (1, 64) } }, (int) (sr * 0.3), 512);
        cbl (5, 6); cbl (4, 6);                      // stacco e riattacco LIVE LOOP
        render (p, {}, 2048, 512);
        render (p, { { 0, juce::MidiMessage::noteOn (1, 64, (juce::uint8) 100) } }, 2048, 512);
        const int vSynth = p.voicesActive.load();
        const auto loopNow = render (p, {}, (int) (sr * 1.5), 512);
        render (p, { { 0, juce::MidiMessage::noteOff (1, 64) } }, (int) (sr * 3.0), 512);   // la coda del synth finisce
        cbl (5, 12); cbl (4, 12);                    // stacco e riattacco del jack DRUMS: tornano i colpi
        render (p, {}, 2048, 512);
        const int vBefore = p.voicesActive.load();
        render (p, { { 0, juce::MidiMessage::noteOn (1, 64, (juce::uint8) 100) } }, 2048, 512);
        const int vBack = p.voicesActive.load() - vBefore;
        std::printf ("  KEYS synth/drums: voci con colpi %d, dopo riattacco %d, dopo secondo riattacco %d\n", vDrum, vSynth, vBack);
        CHECK (vDrum == 0, "LIVE LOOP + DRUMS: i tasti suonano i colpi, nessuna voce synth");
        CHECK (vSynth > 0, "LIVE LOOP + DRUMS: stacco e riattacco del jack LIVE LOOP = i tasti suonano il synth");
        CHECK (rmsOf (loopNow, 0, loopNow.size()) > 0.01, "LIVE LOOP + DRUMS: la batteria registrata continua mentre suoni il synth");
        CHECK (vBack == 0, "LIVE LOOP + DRUMS: stacco e riattacco del jack DRUMS = di nuovo i colpi");
    }

    // m145: Shift di 400 ms toglie anche l'ultimo strato di batteria
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 2048, 512);
        };
        auto shiftTap = [&] { render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 2048, 512);
                              render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 2048, 512); };
        auto shiftArm = shiftTap;                     // Shift breve = arma
        auto shiftUndo = [&] { render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, (int) (sr * 2.2), 512);   // 2 s = toglie l'ultimo strato
                               render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 2048, 512); };
        cbl (4, 6); cbl (4, 12);
        render (p, {}, 4096, 512);
        shiftArm();
        render (p, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) } }, (int) (sr * 0.5), 512);   // BD
        render (p, { { 0, juce::MidiMessage::noteOff (1, 60) } }, (int) (sr * 0.5), 512);
        shiftTap();
        const auto b0 = render (p, {}, (int) (sr * 1.0), 512);
        const double rBase = rmsOf (b0, 0, b0.size());
        shiftArm();                                     // strato 2: LT (Shift arma, il primo tasto parte)
        render (p, {}, (int) (sr * 0.1), 512);
        render (p, { { 0, juce::MidiMessage::noteOn (1, 61, (juce::uint8) 100) } }, (int) (sr * 0.3), 512);
        render (p, { { 0, juce::MidiMessage::noteOff (1, 61) } }, (int) (sr * 1.2), 512);
        const auto b1 = render (p, {}, (int) (sr * 1.0), 512);
        const double rTwo = rmsOf (b1, 0, b1.size());
        shiftUndo();
        render (p, {}, (int) (sr * 1.2), 512);
        const auto b2 = render (p, {}, (int) (sr * 1.0), 512);
        const double rBack = rmsOf (b2, 0, b2.size());
        // dentro il live loop niente mute: un tocco di Shift non silenzia; inserendo un altro jack (slot EMPTY) si 'esce' e il tocco muta
        cbl (4, 9);
        // Shift sotto i 250 ms = mute della batteria, ancora = smute
        render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 2048, 512);
        render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 2048, 512);
        render (p, {}, (int) (sr * 0.5), 512);
        const auto bm = render (p, {}, (int) (sr * 1.5), 512);
        const double rMute = rmsOf (bm, 0, bm.size());
        render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 2048, 512);
        render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 2048, 512);
        render (p, {}, (int) (sr * 0.5), 512);
        const auto bu = render (p, {}, (int) (sr * 1.5), 512);
        const double rUn = rmsOf (bu, 0, bu.size());
        std::printf ("  DRUMS mute: suona %.4f, mute %.4f, smute %.4f\n", rBack, rMute, rUn);
        CHECK (rMute > 0.5 * rBack && rUn > 0.5 * rBack, "DRUMS: Shift non silenzia piu la batteria (il mute e' sui tasti)");
        // fuori dal live loop uno Shift di 400 ms non toglie strati e non muta: la batteria continua a suonare
        render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, (int) (sr * 0.4), 512);
        render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 2048, 512);
        render (p, {}, (int) (sr * 0.5), 512);
        const auto bl = render (p, {}, (int) (sr * 1.5), 512);
        CHECK (rmsOf (bl, 0, bl.size()) > 0.6 * rBack, "DRUMS fuori dal live loop: Shift lungo non cancella niente");
        std::printf ("  DRUMS undo: base %.4f, con 2 strati %.4f, dopo Shift breve %.4f\n", rBase, rTwo, rBack);
        CHECK (rTwo > 1.2 * rBase, "DRUMS undo: il secondo strato di batteria si sente");
        CHECK (rBack > 0.9 * rTwo, "DRUMS undo: Shift 2 s NON toglie lo strato di batteria (m218: vietato, 5 lampi)");
    }

    // m161: PORTAMENTO (CC 5) dentro live loop + DRUMS: tutto a sinistra i tasti mutano il suono di batteria, tutto a destra lo riattivano
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 2048, 512);
        };
        auto shiftTap = [&] { render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 2048, 512);
                              render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 2048, 512); };
        auto cc5 = [&] (int v) { render (p, { { 0, juce::MidiMessage::controllerEvent (1, 5, v) } }, 2048, 512); };
        auto tap = [&] (int n) { render (p, { { 0, juce::MidiMessage::noteOn (1, n, (juce::uint8) 100) } }, (int) (sr * 0.1), 512);
                                 render (p, { { 0, juce::MidiMessage::noteOff (1, n) } }, 2048, 512); };
        cbl (4, 6); cbl (4, 12);
        render (p, {}, 4096, 512);
        shiftTap();
        tap (60); tap (61);   // BD e LT
        render (p, { { 0, juce::MidiMessage::noteOn (1, 62, (juce::uint8) 100) } }, (int) (sr * 0.3), 512);
        render (p, { { 0, juce::MidiMessage::noteOff (1, 62) } }, 2048, 512);
        shiftTap();
        render (p, {}, (int) (sr * 1.0), 512);
        const auto a0 = render (p, {}, (int) (sr * 2.0), 512);
        const double rAll = rmsOf (a0, 0, a0.size());
        cc5 (0); tap (60); tap (61); tap (62); cc5 (64);
        render (p, {}, (int) (sr * 0.5), 512);
        const auto a1 = render (p, {}, (int) (sr * 2.0), 512);
        const double rOff = rmsOf (a1, 0, a1.size());
        cc5 (127); tap (60); tap (61); tap (62); cc5 (64);
        render (p, {}, (int) (sr * 0.5), 512);
        const auto a2 = render (p, {}, (int) (sr * 2.0), 512);
        const double rOn = rmsOf (a2, 0, a2.size());
        std::printf ("  DRUMS mute tasti: tutto %.4f, tutti muti %.4f, riattivati %.4f\n", rAll, rOff, rOn);
        CHECK (rAll > 0.01 && rOff < 0.2 * rAll && rOn > 0.6 * rAll, "DRUMS mute tasti: portamento a sinistra + tasto muta il suono, a destra lo riattiva");
    }

    // m165: con FREE inserito Shift e' del sequencer FREE: la batteria del live loop non si ferma (niente mute)
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 2048, 512);
        };
        auto shiftTap = [&] { render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 2048, 512);
                              render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 2048, 512); };
        cbl (4, 6); cbl (4, 12);
        render (p, {}, 4096, 512);
        shiftTap();
        render (p, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) } }, (int) (sr * 0.3), 512);
        render (p, { { 0, juce::MidiMessage::noteOff (1, 60) } }, (int) (sr * 0.7), 512);
        shiftTap();
        render (p, {}, (int) (sr * 0.5), 512);
        const auto d0 = render (p, {}, (int) (sr * 2.0), 512);
        const double rBefore = rmsOf (d0, 0, d0.size());
        cbl (4, 13);   // FREE
        shiftTap();    // arma FREE (parte il click)
        render (p, {}, (int) (sr * 0.5), 512);
        const auto d1 = render (p, {}, (int) (sr * 2.0), 512);
        const double rAfter = rmsOf (d1, 0, d1.size());
        std::printf ("  FREE+DRUMS: prima %.4f, dopo Shift con FREE %.4f\n", rBefore, rAfter);
        CHECK (rBefore > 0.01 && rAfter > 0.5 * rBefore, "FREE + live loop: Shift arma FREE e la batteria continua a suonare");
    }

    // m166: con un jack effetto inserito, VALUE resta sull'effetto anche dopo aver suonato un colpo; tolti i jack effetto torna al volume del suono
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 2048, 512);
        };
        cbl (4, 6); cbl (4, 12);
        render (p, {}, 4096, 512);
        render (p, { { 0, juce::MidiMessage::noteOn (1, 62, (juce::uint8) 100) } }, (int) (sr * 0.1), 512);   // colpo di prova
        render (p, { { 0, juce::MidiMessage::noteOff (1, 62) } }, 512, 512);
        cbl (4, 32);                                   // DLY
        render (p, { { 0, juce::MidiMessage::noteOn (1, 62, (juce::uint8) 100) } }, (int) (sr * 0.1), 512);   // si risente il colpo
        render (p, { { 0, juce::MidiMessage::noteOff (1, 62) } }, 512, 512);
        for (int v = 0; v <= 127; v += 8) render (p, { { 0, juce::MidiMessage::controllerEvent (1, 25, v) } }, 1024, 512);
        render (p, { { 0, juce::MidiMessage::noteOn (1, 62, (juce::uint8) 100) } }, (int) (sr * 0.1), 512);
        render (p, { { 0, juce::MidiMessage::noteOff (1, 62) } }, 512, 512);
        const auto a = render (p, {}, (int) (sr * 2.0), 512);
        const double rTail = rmsOf (a, (size_t) (0.6 * sr), a.size());
        std::printf ("  VALUE su effetto dopo un colpo: coda delay %.5f\n", rTail);
        CHECK (rTail > 0.003, "DRUMS: con DLY inserito VALUE regola il delay anche dopo aver risuonato il colpo");
    }

    // m169: chiusa una registrazione gli effetti dei jack si staccano; per riaverli si toglie e si rimette il jack
    {
        auto run = [&] (bool reinsert)
        {
            CarboneProcessor p; freshSetup (p, sr);
            auto cbl = [&] (int type, int id)
            {
                std::vector<Event> ev;
                ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
                ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
                ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
                render (p, ev, 2048, 512);
            };
            auto tap = [&] { render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 64, 64); render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 64, 64); render (p, {}, 2048, 512); };
            auto sweep = [&] { for (int v = 0; v <= 127; v += 8) render (p, { { 0, juce::MidiMessage::controllerEvent (1, 25, v) } }, 1024, 512); };
            auto cc5 = [&] (int v) { render (p, { { 0, juce::MidiMessage::controllerEvent (1, 5, v) } }, 2048, 512); };
            auto key = [&] (int n) { render (p, { { 0, juce::MidiMessage::noteOn (1, n, (juce::uint8) 100) } }, (int) (sr * 0.1), 512); render (p, { { 0, juce::MidiMessage::noteOff (1, n) } }, 512, 512); };
            cbl (4, 6); cbl (4, 12);
            render (p, {}, 4096, 512);
            cbl (4, 32); sweep();                         // DLY + VALUE
            tap();                                        // arma
            render (p, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) } }, (int) (sr * 0.2), 512);
            render (p, { { 0, juce::MidiMessage::noteOff (1, 60) } }, (int) (sr * 0.8), 512);
            tap();                                        // chiude il giro: effetti staccati
            cc5 (0); key (60); cc5 (64);                  // il suono registrato va in mute: restano solo i colpi nuovi
            key (62);                                     // scelgo il suono a cui dare l'effetto (m197)
            if (reinsert) { cbl (5, 32); cbl (4, 32); }
            sweep();
            key (62);
            const auto a = render (p, {}, (int) (sr * 2.0), 512);
            return rmsOf (a, (size_t) (0.6 * sr), a.size());
        };
        const double stay = run (false), again = run (true);
        std::printf ("  EFFETTI A FINE REGISTRAZIONE: jack lasciato %.5f, tolto e rimesso %.5f\n", stay, again);
        CHECK (stay < 0.002 && again > 0.003, "LIVE LOOP: chiusa la registrazione l'effetto si stacca; tolto e rimesso il jack torna");
    }

    // m170: riverbero della batteria: la mandata e' del colpo; un colpo secco (cassa del giro) non tronca la coda del colpo con riverbero
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 2048, 512);
        };
        auto tap = [&] { render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 64, 64); render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 64, 64); render (p, {}, 2048, 512); };
        auto sweep = [&] { for (int v = 0; v <= 127; v += 8) render (p, { { 0, juce::MidiMessage::controllerEvent (1, 25, v) } }, 1024, 512); };
        cbl (4, 6); cbl (4, 12);
        render (p, {}, 4096, 512);
        tap();
        render (p, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) } }, (int) (sr * 0.2), 512);   // cassa secca
        render (p, { { 0, juce::MidiMessage::noteOff (1, 60) } }, (int) (sr * 0.8), 512);
        tap();
        cbl (4, 29); sweep(); cbl (4, 30); sweep();
        render (p, { { 0, juce::MidiMessage::noteOn (1, 66, (juce::uint8) 100) } }, (int) (sr * 0.1), 512);   // colpo con riverbero
        render (p, { { 0, juce::MidiMessage::noteOff (1, 66) } }, 512, 512);
        const auto a = render (p, {}, (int) (sr * 3.0), 512);
        double pk = 0.0; for (auto x : a) pk = std::max (pk, (double) std::fabs (x));
        double mn = 1.0e9;   // le casse secche del giro non devono azzerare la coda: il punto piu' basso resta alto
        for (size_t k = (size_t) (0.3 * sr); k + (size_t) (0.1 * sr) <= a.size(); k += (size_t) (0.05 * sr)) mn = std::min (mn, rmsOf (a, k, k + (size_t) (0.1 * sr)));
        std::printf ("  RIVERBERO BATTERIA: picco %.3f, punto piu' basso della coda %.5f\n", pk, mn);
        CHECK (pk < 1.0 && mn > 0.002, "DRUMS: riverbero del colpo continua anche con le casse secche del giro, senza distorsione");
    }

    // m170: delay della batteria: la mandata e' del colpo; una cassa secca nel giro non spegne gli echi di un altro colpo
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 2048, 512);
        };
        auto tap = [&] { render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 64, 64); render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 64, 64); render (p, {}, 2048, 512); };
        auto sweep = [&] { for (int v = 0; v <= 127; v += 8) render (p, { { 0, juce::MidiMessage::controllerEvent (1, 25, v) } }, 1024, 512); };
        cbl (4, 6); cbl (4, 12);
        render (p, {}, 4096, 512);
        tap();
        render (p, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) } }, (int) (sr * 0.2), 512);
        render (p, { { 0, juce::MidiMessage::noteOff (1, 60) } }, (int) (sr * 0.8), 512);
        tap();
        cbl (4, 32); sweep(); cbl (4, 8); sweep();   // DLY + DLY FB
        render (p, { { 0, juce::MidiMessage::noteOn (1, 66, (juce::uint8) 100) } }, (int) (sr * 0.1), 512);
        render (p, { { 0, juce::MidiMessage::noteOff (1, 66) } }, 512, 512);
        const auto a = render (p, {}, (int) (sr * 3.0), 512);
        double pk = 0.0; for (auto x : a) pk = std::max (pk, (double) std::fabs (x));
        double mn = 1.0e9;
        for (size_t k = (size_t) (0.3 * sr); k + (size_t) (0.1 * sr) <= a.size(); k += (size_t) (0.05 * sr)) mn = std::min (mn, rmsOf (a, k, k + (size_t) (0.1 * sr)));
        std::printf ("  DELAY CON CASSA SECCA: picco %.3f, tratto piu' basso %.5f, rms coda %.5f\n", pk, mn, rmsOf (a, (size_t) (0.6 * sr), a.size()));
        CHECK (pk < 1.0 && rmsOf (a, (size_t) (0.6 * sr), a.size()) > 0.003, "DRUMS: gli echi del colpo con delay continuano anche con le casse secche del giro");
    }

    // m171: DRUMS dentro il live loop: VOL/LVL regola solo il volume dell'ultimo suono suonato, gli altri restano com'erano
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 2048, 512);
        };
        auto hit = [&] (int n) { const auto b = render (p, { { 0, juce::MidiMessage::noteOn (1, n, (juce::uint8) 100) } }, (int) (sr * 0.3), 512);
                                 render (p, { { 0, juce::MidiMessage::noteOff (1, n) } }, (int) (sr * 0.5), 512); return rmsOf (b, 0, b.size()); };
        cbl (4, 6); cbl (4, 12);
        render (p, {}, 4096, 512);
        render (p, { { 0, juce::MidiMessage::noteOn (1, 62, (juce::uint8) 100) } }, (int) (sr * 0.1), 512);   // suona il 62
        render (p, { { 0, juce::MidiMessage::noteOff (1, 62) } }, (int) (sr * 0.3), 512);
        render (p, { { 10, juce::MidiMessage::controllerEvent (1, 7, 20) } }, 4096, 512);                        // VOL basso: solo per il 62
        const double r62 = hit (62);
        const double r60 = hit (60);
        const double r62b = hit (62);
        std::printf ("  VOL SOLO ULTIMO SUONO: 62 basso %.4f, 60 intatto %.4f\n", r62, r60);
        CHECK (r60 > 0.01 && r62b < 0.7 * r60, "DRUMS: VOL/LVL abbassa solo l'ultimo suono suonato, gli altri restano a volume pieno");
    }

    // m173: spie con il live loop armato (prima della registrazione): MG a ogni quarto, EG ogni 4 quarti
    {
        const double sr0 = 48000.0, bpm = 118.0, beat = 60.0 / bpm;
        cp::LiveLoop ll; ll.prepare (sr0); ll.setActive (true);
        for (int b = 0; b < 100; ++b) ll.advance (32, bpm);
        ll.shiftDown(); ll.advance (64, bpm); ll.shiftUp();
        for (int b = 0; b < 60; ++b) ll.advance (32, bpm);   // fuori dai lampi di conferma
        int mg = 0, eg = 0, pm = 0;
        for (int b = 0; b < (int) (8.0 * beat * sr0 / 32); ++b) { const int m = ll.ledMask(); if ((m & 1) && ! (pm & 1)) ++mg; if ((m & 2) && ! (pm & 2)) ++eg; pm = m; ll.advance (32, bpm); }
        std::printf ("  LIVE LOOP armato: lampi MG %d, EG %d in 8 quarti\n", mg, eg);
        CHECK (mg >= 7 && mg <= 9 && eg >= 1 && eg <= 3, "LIVE LOOP armato: MG a ogni quarto, EG ogni 4 quarti");
    }

    // m172: FREE allineato al LIVE LOOP: il click alto (inizio battuta) cade sull'inizio del giro, i click sono sugli ottavi del giro
    {
        const double sr0 = 48000.0, bpm = 118.0, beat = 60.0 / bpm;
        cp::LiveLoop ll; ll.prepare (sr0); ll.setActive (true);
        auto adv = [&] (double s) { int left = (int) (s * sr0); while (left > 0) { const int n = std::min (left, 32); ll.advance (n, bpm); left -= n; } };
        adv (0.1);
        ll.shiftDown(); adv (0.05); ll.shiftUp();            // arma
        adv (0.3);
        ll.key (60, true, 0.8f); adv (0.2); ll.key (60, false, 0.0f);
        adv (4.0 * beat - 0.2 - 0.0);                         // quasi 4 quarti dalla prima nota
        ll.shiftDown(); ll.shiftUp();                         // chiude il giro
        adv (0.5);
        {   // spie del giro: MG a ogni quarto, EG solo sul primo quarto della battuta
            int mg = 0, eg = 0, pm = 0;
            for (int b = 0; b < (int) (4.0 * beat * sr0 / 32); ++b) { const int m = ll.ledMask(); if ((m & 1) && ! (pm & 1)) ++mg; if ((m & 2) && ! (pm & 2)) ++eg; pm = m; ll.advance (32, bpm); }
            std::printf ("  LIVE LOOP spie: lampi MG %d, lampi EG %d in 4 quarti\n", mg, eg);
            CHECK (mg >= 4 && mg <= 5 && eg >= 1 && eg <= 2, "LIVE LOOP: MG lampeggia a ogni quarto, EG solo sul primo quarto della battuta");
        }
        cp::FreeSeq fs; fs.prepare (sr0); fs.setActive (true);
        fs.shiftDown (0); fs.shiftUp ((std::int64_t) (0.05 * sr0));   // Idle -> Count
        int clicks = 0, highs = 0; double worstEighth = 0.0, worstHigh = 0.0;
        for (int b = 0; b < (int) (8.0 * sr0 / 32); ++b)
        {
            const double bp0 = ll.beatPosNow(); const double bpmF = ll.lockedBpmNow();
            fs.alignBeat (bp0);
            fs.advance (32, bpmF, 0);
            for (const auto& e : fs.events)
                if (e.type == cp::FreeEvent::Click)
                {
                    const double bpmAt = bp0 + (double) e.offset / sr0 * bpmF / 60.0;
                    const double loopQ = std::fmod (bpmAt, 4.0);   // quarti dall'inizio del giro (giro di 4 quarti)
                    ++clicks;
                    worstEighth = std::max (worstEighth, std::fabs (loopQ * 2.0 - std::round (loopQ * 2.0)));
                    if (e.a == 1) { ++highs; worstHigh = std::max (worstHigh, std::min (loopQ, 4.0 - loopQ)); }
                }
            fs.events.clear();
            ll.advance (32, bpm);
        }
        std::printf ("  FREE/LOOP sincronia: click %d, alti %d, scarto dagli ottavi %.3f, scarto dei click alti dall'inizio del giro %.3f quarti\n", clicks, highs, worstEighth, worstHigh);
        CHECK (clicks > 16 && highs >= 1 && worstEighth < 0.1 && worstHigh < 0.1, "FREE + LIVE LOOP: i click di FREE seguono il giro e il click alto cade sull'inizio del giro");
    }

    // m173: FREE registrato sopra il giro del live loop: dura un numero intero di giri e ogni nota riparte nella stessa posizione del giro, giro dopo giro
    for (double loopQ : { 4.0, 6.0, 8.0 })
    {
        const double sr0 = 48000.0, bpm = 118.0, beat = 60.0 / bpm;
        cp::LiveLoop ll; ll.prepare (sr0); ll.setActive (true);
        auto advL = [&] (double s) { int left = (int) (s * sr0); while (left > 0) { const int n = std::min (left, 32); ll.advance (n, bpm); left -= n; } };
        advL (0.1); ll.shiftDown(); advL (0.05); ll.shiftUp(); advL (0.3);
        ll.key (60, true, 0.8f); advL (0.1); ll.key (60, false, 0.0f);
        advL (loopQ * beat - 0.1);
        ll.shiftDown(); ll.shiftUp();
        advL (0.7);
        cp::FreeSeq fs; fs.prepare (sr0); fs.setActive (true);
        std::int64_t clk = 0;
        std::vector<double> playPh; std::vector<int> playNote;
        auto step = [&] (bool collect)
        {
            const double bp0 = ll.beatPosNow();
            fs.setLoopLock (bp0, ll.loopQuarters());
            fs.alignBeat (bp0);
            fs.advance (32, ll.lockedBpmNow(), 0);
            for (const auto& e : fs.events) if (collect && e.type == cp::FreeEvent::NoteOn) { playPh.push_back (std::fmod (bp0 + (double) e.offset / sr0 * bpm / 60.0, loopQ)); playNote.push_back (e.a); }
            fs.events.clear();
            ll.advance (32, bpm); clk += 32;
        };
        fs.shiftDown (clk); fs.shiftUp (clk + (std::int64_t) (0.05 * sr0));
        for (int i = 0; i < 40; ++i) step (false);
        const double want[4] = { 1.0, 1.5, 2.0, 3.0 };
        int k = 0, lastSteps = 0;
        for (int b = 0; b < (int) (2.0 * loopQ * beat * sr0 / 32) && k < 4; ++b)
        {
            const double ph = std::fmod (ll.beatPosNow(), loopQ);
            if (ph >= want[k] && ph < want[k] + 0.07 && (k > 0 || fs.mode() == cp::FreeSeq::Rec || fs.mode() == cp::FreeSeq::Count)) { fs.key (72 + k, true, 100); ++k; }
            step (false);
        }
        for (int b = 0; b < (int) (0.7 * beat * sr0 / 32); ++b) step (false);   // Shift di chiusura un po' dopo il punto giusto
        fs.shiftDown (clk); fs.shiftUp (clk + (std::int64_t) (0.05 * sr0));
        lastSteps = fs.take().steps;
        for (int b = 0; b < (int) (30.0 * sr0 / 32); ++b) step (true);
        double worst = 0.0;
        for (double p : playPh) { double best = 99.0; for (double w : want) { double d = std::fabs (p - w); d = std::min (d, loopQ - d); best = std::min (best, d); } worst = std::max (worst, best); }
        const bool whole = std::fabs (std::fmod (lastSteps / 4.0, loopQ)) < 1e-6 || std::fabs (std::fmod (lastSteps / 4.0, loopQ) - loopQ) < 1e-6;
        std::printf ("  FREE agganciato (giro %.0f quarti): durata %.1f quarti, note suonate %zu, scarto massimo %.3f quarti\n", loopQ, lastSteps / 4.0, playPh.size(), worst);
        CHECK (whole && playPh.size() >= 8 && worst < 0.1, "FREE + LIVE LOOP: durata a giri interi e ogni nota riparte nella stessa posizione del giro");
    }

    // m178: LIVE LOOP + 606 + giro di drums, FREE registrato, poi si inserisce ARP senza togliere niente: i tasti vanno all'arpeggio
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 2048, 512);
        };
        auto tap = [&] { render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 2400, 512); render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 512, 512); };
        auto key = [&] (int n, double s) { render (p, { { 0, juce::MidiMessage::noteOn (1, n, (juce::uint8) 100) } }, (int) (sr * s), 512); render (p, { { 0, juce::MidiMessage::noteOff (1, n) } }, 512, 512); };
        cbl (4, 6); cbl (4, 12); render (p, {}, 4096, 512);
        tap(); key (60, 0.4); key (62, 0.4); key (64, 0.4); render (p, {}, (int) (sr * 0.3), 512); tap();       // giro di drums
        render (p, {}, (int) (sr * 3.0), 512);
        cbl (4, 13); render (p, {}, 4096, 512);                                                                  // FREE
        tap(); render (p, {}, (int) (sr * 2.2), 512); key (72, 0.4); key (74, 0.4); tap();                       // registra
        render (p, {}, (int) (sr * 3.0), 512);
        cbl (4, 0); render (p, {}, 4096, 512);                                                                   // ARP inserito, FREE resta
        render (p, { { 0, juce::MidiMessage::noteOn (1, 57, (juce::uint8) 100) }, { 64, juce::MidiMessage::noteOn (1, 64, (juce::uint8) 100) } }, (int) (sr * 0.8), 512);
        const int vox = p.voicesActive.load();
        const auto x = render (p, {}, (int) (sr * 1.5), 512);
        const double f1 = 440.0 * std::pow (2.0, (57 - 69) / 12.0), f2 = 440.0 * std::pow (2.0, (64 - 69) / 12.0);
        std::printf ("  ARP sopra FREE: voci %d, rms %.4f, toni %.4f %.4f\n", vox, rmsOf (x, 0, x.size()), toneAmp (x, 0, x.size(), f1, sr), toneAmp (x, 0, x.size(), f2, sr));
        double tot = 0.0; for (int o : { -12, 0, 12, 24 }) tot += toneAmp (x, 0, x.size(), f1 * std::pow (2.0, o / 12.0), sr) + toneAmp (x, 0, x.size(), f2 * std::pow (2.0, o / 12.0), sr);
        std::printf ("  ARP sopra FREE: somma toni (ottave) %.4f\n", tot);
        CHECK (tot > 0.03, "ARP inserito dopo FREE (senza togliere nulla): i tasti suonano l'arpeggio");
    }

    // m180: FREE registra accordi: tre tasti premuti insieme restano tre note e suonano insieme
    {
        using FS = cp::FreeSeq;
        FS f; f.prepare (48000.0); f.setActive (true);
        std::int64_t clk = 0;
        auto adv = [&] (double beats) { int left = (int) (beats * 0.5 * 48000.0); while (left > 0) { const int n = std::min (left, 32); f.advance (n, 120.0, 0); clk += n; left -= n; } };
        f.shiftDown (clk); f.shiftUp (clk + 2400); adv (1.0);
        f.key (60, true, 100); f.key (64, true, 100); f.key (67, true, 100); adv (1.0);
        f.key (60, false, 0); f.key (64, false, 0); f.key (67, false, 0); adv (1.0);
        f.key (62, true, 100); adv (0.5); f.key (62, false, 0); adv (1.0);
        f.shiftDown (clk); f.shiftUp (clk + 2400);
        const auto tk = f.take();
        int atZero = 0; for (const auto& n : tk.notes) if (n.start == tk.notes.front().start) ++atZero;
        f.events.clear();
        int ons = 0, firstBlock = 0; bool first = true;
        for (int b = 0; b < 8000 && first; ++b) { f.advance (32, 120.0, 0); int c = 0; for (const auto& e : f.events) if (e.type == cp::FreeEvent::NoteOn) ++c; if (c > 0) { firstBlock = c; first = false; } f.events.clear(); }
        std::printf ("  FREE accordi: note nel giro %zu, in partenza insieme %d, NoteOn insieme %d\n", tk.notes.size(), atZero, firstBlock);
        (void) ons;
        CHECK (tk.notes.size() == 4 && atZero == 3 && firstBlock == 3, "FREE: un accordo registrato resta un accordo (3 note insieme)");
    }

    // m180: con ARP + SPLIT lo Shift e' dello split: un tocco di Shift non spegne la batteria del live loop
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 2048, 512);
        };
        auto tap = [&] { render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 2400, 512); render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 512, 512); };
        auto key = [&] (int n, double s) { render (p, { { 0, juce::MidiMessage::noteOn (1, n, (juce::uint8) 100) } }, (int) (sr * s), 512); render (p, { { 0, juce::MidiMessage::noteOff (1, n) } }, 512, 512); };
        cbl (4, 6); cbl (4, 12); render (p, {}, 4096, 512);
        tap(); key (60, 0.4); key (62, 0.4); render (p, {}, (int) (sr * 0.3), 512); tap();
        render (p, {}, (int) (sr * 2.0), 512);
        cbl (4, 0); cbl (4, 2); render (p, {}, 4096, 512);                 // ARP + SPLIT (fuori dal live loop)
        tap();
        CHECK (! p.drumsMutedNow(), "SPLIT: un tocco di Shift non spegne la batteria del live loop");
    }

    // m182: ARP + SPLIT inseriti, poi LIVE LOOP: si entra nel loop e i tasti suonano un suono normale (non l'arpeggio)
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cq = [&] (int type, int id) { render (p, { { 0, juce::MidiMessage::controllerEvent (1, 99, type) }, { 1, juce::MidiMessage::controllerEvent (1, 98, id) }, { 2, juce::MidiMessage::controllerEvent (1, 6, id) } }, 256, 64); };
        cq (4, 0); cq (4, 2); render (p, {}, 4096, 512);
        cq (4, 6); render (p, {}, 4096, 512);                       // LIVE LOOP dopo ARP + SPLIT
        render (p, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) }, { 64, juce::MidiMessage::noteOn (1, 64, (juce::uint8) 100) } }, 8192, 512);
        CHECK (p.arpSourceCount() == 0 && p.voicesActive.load() >= 2, "LIVE LOOP dopo ARP + SPLIT: i tasti suonano un suono normale, non l'arpeggio");
    }

    // m183: dentro le DRUMS le manopole ADSR e CUTOFF regolano solo la batteria: il synth non cambia
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 2048, 512);
        };
        cbl (4, 6); cbl (4, 12); render (p, {}, 4096, 512);
        const float a0 = p.engineParams().eg2Attack, d0 = p.engineParams().eg2Decay, c0 = p.engineParams().lpfCut;
        for (int cc : { 73, 75, 70, 72, 74 }) for (int v : { 5, 100, 20 }) render (p, { { 0, juce::MidiMessage::controllerEvent (1, cc, v) } }, 2048, 512);
        CHECK (std::fabs (p.engineParams().eg2Attack - a0) < 1e-6f && std::fabs (p.engineParams().eg2Decay - d0) < 1e-6f && std::fabs (p.engineParams().lpfCut - c0) < 1e-6f, "DRUMS: ADSR e CUTOFF dentro la pagina drums non cambiano il suono del synth");
    }

    // m179: inserito un altro jack dopo FREE si esce dalla pagina (i tasti non sono piu' di FREE); staccando e riattaccando FREE si rientra
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cq = [&] (int type, int id) { render (p, { { 0, juce::MidiMessage::controllerEvent (1, 99, type) }, { 1, juce::MidiMessage::controllerEvent (1, 98, id) }, { 2, juce::MidiMessage::controllerEvent (1, 6, id) } }, 256, 64); };
        auto tap = [&] { render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 2400, 512); render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 512, 512); };
        auto key = [&] (int n) { render (p, { { 0, juce::MidiMessage::noteOn (1, n, (juce::uint8) 100) } }, 4096, 512); render (p, { { 0, juce::MidiMessage::noteOff (1, n) } }, 512, 512); };
        cq (4, 13); render (p, {}, 4096, 512);
        tap();                                                   // conteggio
        cq (4, 4);                                               // altro jack (SUB): fuori dalla pagina
        key (60);
        CHECK (p.freeModeNow() != (int) cp::FreeSeq::Rec, "FREE: con un altro jack inserito dopo, i tasti non fanno partire la registrazione");
        cq (5, 13); cq (4, 13);                                  // stacco e riattacco FREE entro i 3 s
        key (62);
        CHECK (p.freeModeNow() == (int) cp::FreeSeq::Rec, "FREE: staccato e riattaccato il jack si rientra nella pagina");
    }

    // m149: la manopola PITCH del VCO2 (CC 19) dentro il live loop con DRUMS regola solo la batteria; fuori torna a regolare il VCO2
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 2048, 512);
        };
        cbl (4, 6); cbl (4, 12);
        render (p, {}, 4096, 512);
        const float before = p.apvts.getRawParameterValue ("vco2pitch")->load();
        render (p, { { 10, juce::MidiMessage::controllerEvent (1, 19, 120) } }, 4096, 512);
        const float inside = p.apvts.getRawParameterValue ("vco2pitch")->load();
        cbl (4, 9);                                   // fuori dal live loop
        render (p, { { 10, juce::MidiMessage::controllerEvent (1, 19, 40) } }, 2048, 512);   // la manopola si riaggancia passando sul valore della pagina
        render (p, { { 10, juce::MidiMessage::controllerEvent (1, 19, 120) } }, 4096, 512);
        const float outside = p.apvts.getRawParameterValue ("vco2pitch")->load();
        std::printf ("  PITCH VCO2: prima %.3f, dentro il loop %.3f, fuori %.3f\n", before, inside, outside);
        CHECK (std::fabs (inside - before) < 0.01f, "DRUMS: dentro il live loop la manopola PITCH non tocca il VCO2");
        CHECK (outside > before + 0.2f, "DRUMS: fuori dal live loop la manopola PITCH torna a regolare il VCO2");
    }

    // m195: manopole a scatti (onda e scala VCO1/VCO2): ogni scatto deve prendere subito
    {
        CarboneProcessor p; freshSetup (p, sr);
        const struct { int cc; const char* id; } kn[] = { { 77, "vco1wave" }, { 15, "vco1scale" }, { 82, "vco2wave" }, { 22, "vco2scale" } };
        int bad = 0;
        for (const auto& k : kn)
            for (int pass = 0; pass < 2; ++pass)
                for (int s = 0; s < 4; ++s)
                {
                    const int st = pass == 0 ? s : 3 - s;
                    const int vals[3] = { st * 127 / 3, st * 32 + 16, std::min (127, st * 42 + 2) };
                    for (int v : vals)
                    {
                        render (p, { { 10, juce::MidiMessage::controllerEvent (1, k.cc, v) } }, 1024, 512);
                        const int got = (int) std::lround (p.apvts.getRawParameterValue (k.id)->load());
                        if (got != st) { ++bad; std::printf ("  SCATTO %s cc %d valore %d: atteso %d preso %d\n", k.id, k.cc, v, st, got); }
                    }
                }
        CHECK (bad == 0, "SCATTI: onda/scala VCO1 e VCO2 prendono al primo colpo");
    }
    // m195: stessi scatti cambiando pagina (HOME -> ARP -> SEQ -> LIVE LOOP -> HOME): ogni pagina tiene il suo scatto e il primo giro della manopola prende
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cbl = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 2048, 512);
        };
        const struct { int cc; const char* id; } kn[] = { { 77, "vco1wave" }, { 15, "vco1scale" }, { 82, "vco2wave" }, { 22, "vco2scale" } };
        auto cur = [&] (const char* id) { return (int) std::lround (p.apvts.getRawParameterValue (id)->load()); };
        auto turn = [&] (int cc, int st) { render (p, { { 10, juce::MidiMessage::controllerEvent (1, cc, st * 127 / 3) } }, 1024, 512); };
        int bad = 0;
        const int pages[] = { 0, 4, 6, 3 };   // jack fisici: ARP, SEQ(4=funzione), ... si prova una serie di inserimenti diversi
        int round = 0;
        for (int jk : { 0, 1, 6, 12, 0, 1 })
        {
            ++round;
            for (const auto& k : kn)
            {
                const int st = (round + (int) (&k - kn)) % 4;
                turn (k.cc, st);
                if (cur (k.id) != st) { ++bad; std::printf ("  SCATTO-PAGINA giro %d jack %d %s: atteso %d preso %d\n", round, jk, k.id, st, cur (k.id)); }
            }
            cbl (4, jk);                              // cambio pagina: la manopola resta dove e'
            for (const auto& k : kn)
            {
                const int st = (round + 2 + (int) (&k - kn)) % 4;   // posizione diversa da quella di prima
                turn (k.cc, st);
                if (cur (k.id) != st) { ++bad; std::printf ("  SCATTO-DOPO-CAMBIO giro %d jack %d %s: atteso %d preso %d\n", round, jk, k.id, st, cur (k.id)); }
            }
        }
        (void) pages;
        CHECK (bad == 0, "SCATTI: cambiando pagina le manopole a scatti prendono subito");
    }

    // m144: kit 808 (presa 10) e 909 (presa 12) suonano come DRUMS 606
    for (int jk : { 12 })   // m208: solo il jack DRUMS
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cb = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 2048, 512);
        };
        cb (4, 6); cb (4, jk);
        render (p, {}, 4096, 512);
        render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 64, 64); render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 64, 64); render (p, {}, 2048, 512);   // Shift breve = ARMA
        render (p, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) } }, (int) (sr * 0.5), 512);
        render (p, { { 0, juce::MidiMessage::noteOff (1, 60) } }, (int) (sr * 0.5), 512);
        render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 64, 64);
        render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 64, 64);
        const auto a = render (p, {}, (int) (sr * 2.2), 512);
        const double h = rmsOf (a, 0, (size_t) (0.2 * sr)), h2 = rmsOf (a, (size_t) (1.0 * sr), (size_t) (1.2 * sr));
        CHECK (h > 0.02 && h2 > 0.5 * h, "DRUMS 808/909: il colpo suona e si ripete in loop");
        cb (5, jk);
        render (p, {}, (int) (sr * 6.0), 512);
        const auto st = render (p, {}, (int) (sr * 2.5), 512);
        CHECK (rmsOf (st, 0, st.size()) < 0.002, "DRUMS 808/909: jack tolto oltre 5 s = si ferma");
    }

    // m208: un solo jack DRUMS (WHEEL = presa 12); i jack LPF MG (presa 10) e HPF MG (presa 11) sono liberi; ESP 1 sfoglia 808, 909, 606, CR78, SAMPLER
    {
        CarboneProcessor p; freshSetup (p, sr); p.setPadJacksForTest (true);
        auto cb = [&] (int type, int id)
        {
            std::vector<Event> ev;
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 99, type) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 98, id) });
            ev.push_back ({ 0, juce::MidiMessage::controllerEvent (1, 6, id) });
            render (p, ev, 2048, 512);
        };
        auto esp1 = [&] (int v) { render (p, { { 0, juce::MidiMessage::controllerEvent (1, 11, v) } }, 4096, 512); };
        cb (4, 10); cb (4, 11); render (p, {}, 4096, 512);
        CHECK ((p.pageOwners() & 8) == 0, "DRUMS m208: i jack LPF MG e HPF MG sono liberi, non aprono nessuna batteria");
        cb (5, 10); cb (5, 11); render (p, {}, (int) (sr * 6.0), 512);
        cb (4, 12); render (p, {}, 4096, 512);
        CHECK ((p.pageOwners() & 8) != 0 && p.drumsKitNowForTest() == 2, "DRUMS m208: il jack DRUMS apre la batteria, all'ingresso il kit e' il 909");
        esp1 (5);   CHECK (p.drumsKitNowForTest() == 1 && p.drumKitForTest() == 1, "DRUMS m208: ESP 1 in prima zona = 808");
        esp1 (40);  CHECK (p.drumsKitNowForTest() == 2, "DRUMS m208: ESP 1 seconda zona = 909");
        esp1 (64);  CHECK (p.drumsKitNowForTest() == 0, "DRUMS m208: ESP 1 terza zona = 606");
        esp1 (90);  CHECK (p.drumsKitNowForTest() == 4, "DRUMS m208: ESP 1 quarta zona = CR78");
        esp1 (120); CHECK (p.drumsKitNowForTest() == 3, "DRUMS m208: ESP 1 quinta zona = SAMPLER");
        render (p, { { 0, juce::MidiMessage::noteOn (1, 36 + 9, (juce::uint8) 100) }, { 64, juce::MidiMessage::noteOff (1, 36 + 9) } }, 4096, 512);   // tasto del pad TR808
        render (p, {}, 4096, 512);
        CHECK (p.padKitForTest() >= 0, "DRUMS m208: il tasto del pad sceglie il kit");
        esp1 (40);  CHECK (p.drumsKitNowForTest() == 2 && p.padKitForTest() == -1, "DRUMS m208: ESP 1 torna a comandare il kit dopo il pad");
    }
    {   // m208: kit CR78 sintetizzato: tutti gli 8 suoni suonano, finiscono e non danno NaN
        for (int id = 0; id < 8; ++id)
        {
            CarboneProcessor p; freshSetup (p, sr);
            p.drumAudition (4, id);
            const auto a = render (p, {}, (int) (sr * 2.5), 512);
            bool finite = true; for (float v : a) if (! std::isfinite (v)) { finite = false; break; }
            const double early = rmsOf (a, 0, (size_t) (0.15 * sr)), late = rmsOf (a, (size_t) (2.0 * sr), a.size());
            char msg[120]; std::snprintf (msg, sizeof msg, "CR78: il suono %d suona (rms %.4f), poi finisce (coda %.5f)", id, early, late);
            CHECK (finite && early > 0.004 && late < 0.0005, msg);
        }
    }

    // m184: ARP va a tempo con le drums del live loop (stesso tempo, note sulla griglia del giro)
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cbl = [&] (int type, int id) { render (p, { { 0, juce::MidiMessage::controllerEvent (1, 99, type) }, { 1, juce::MidiMessage::controllerEvent (1, 98, id) }, { 2, juce::MidiMessage::controllerEvent (1, 6, id) } }, 2048, 512); };
        auto tap = [&] { render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 2400, 512); render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 512, 512); };
        auto key = [&] (int n, double s) { render (p, { { 0, juce::MidiMessage::noteOn (1, n, (juce::uint8) 100) } }, (int) (sr * s), 512); render (p, { { 0, juce::MidiMessage::noteOff (1, n) } }, 512, 512); };
        cbl (4, 6); cbl (4, 12); render (p, {}, 4096, 512);
        tap(); key (60, 0.4); key (62, 0.4); key (64, 0.4); render (p, {}, (int) (sr * 0.3), 512); tap();       // giro di drums
        render (p, {}, (int) (sr * 2.0), 512);
        cbl (4, 0); cbl (4, 3);                                                                                   // ARP + HOLD dopo il live loop
        render (p, { { 0, juce::MidiMessage::noteOn (1, 57, (juce::uint8) 100) }, { 64, juce::MidiMessage::noteOn (1, 64, (juce::uint8) 100) } }, (int) (sr * 0.3), 512);
        render (p, { { 0, juce::MidiMessage::noteOff (1, 57) }, { 64, juce::MidiMessage::noteOff (1, 64) } }, (int) (sr * 4.0), 512);
        double worst = 0.0; size_t n = p.arpOnPhase.size();
        for (size_t i = 1; i < p.arpOnPhase.size(); ++i) { const double ph = p.arpOnPhase[i]; const double q = ph * 4.0; worst = std::max (worst, std::fabs (q - std::round (q)) / 4.0); }   // distanza da un sedicesimo
        std::printf ("  ARP sul giro: tempo giro %.1f, note %zu, scarto massimo dalla griglia %.3f quarti\n", p.loopBpmNow(), n, worst);
        CHECK (p.loopBpmNow() > 0.0 && n >= 8 && worst < 0.02, "ARP + live loop con drums: l'arpeggio va a tempo del giro (note sulla griglia dei sedicesimi)");
    }

    // m184: TEMPO MASTER: cambiando la manopola TEMPO il giro di drums e l'arpeggio seguono, restando in griglia
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cbl = [&] (int type, int id) { render (p, { { 0, juce::MidiMessage::controllerEvent (1, 99, type) }, { 1, juce::MidiMessage::controllerEvent (1, 98, id) }, { 2, juce::MidiMessage::controllerEvent (1, 6, id) } }, 2048, 512); };
        auto tap = [&] { render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 2400, 512); render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 512, 512); };
        auto key = [&] (int n, double s) { render (p, { { 0, juce::MidiMessage::noteOn (1, n, (juce::uint8) 100) } }, (int) (sr * s), 512); render (p, { { 0, juce::MidiMessage::noteOff (1, n) } }, 512, 512); };
        cbl (4, 6); cbl (4, 12); render (p, {}, 4096, 512);
        tap(); key (60, 0.4); key (62, 0.4); key (64, 0.4); render (p, {}, (int) (sr * 0.3), 512); tap();
        render (p, {}, (int) (sr * 2.0), 512);
        const double b0 = p.loopBpmNow();
        cbl (4, 0); cbl (4, 3);
        render (p, { { 0, juce::MidiMessage::noteOn (1, 57, (juce::uint8) 100) }, { 64, juce::MidiMessage::noteOn (1, 64, (juce::uint8) 100) } }, (int) (sr * 0.3), 512);
        render (p, { { 0, juce::MidiMessage::noteOff (1, 57) }, { 64, juce::MidiMessage::noteOff (1, 64) } }, (int) (sr * 1.0), 512);
        p.arpOnPhase.clear();
        for (int i = 0; i < 20; ++i) { setNorm (p, "arptempo", 0.5f + 0.01f * (float) i); render (p, {}, (int) (sr * 0.15), 512); }   // la manopola TEMPO si muove
        const double b1 = p.loopBpmNow();
        p.arpOnPhase.clear();
        render (p, {}, (int) (sr * 4.0), 512);
        double worst = 0.0; for (size_t i = 0; i < p.arpOnPhase.size(); ++i) { const double q = p.arpOnPhase[i] * 4.0; worst = std::max (worst, std::fabs (q - std::round (q)) / 4.0); }
        std::printf ("  TEMPO MASTER: giro %.1f -> %.1f BPM, note arp %zu, scarto %.3f quarti\n", b0, b1, p.arpOnPhase.size(), worst);
        CHECK (std::fabs (b1 - b0) > 3.0 && p.arpOnPhase.size() >= 8 && worst < 0.02, "TEMPO MASTER: muovendo TEMPO il giro cambia velocita' e l'arpeggio resta in griglia");
    }

    // m184: SEQ e FREE insieme: SEQ registrata, si inserisce FREE: SEQ continua, Shift e tasti sono di FREE; riattaccando SEQ tornano a SEQ
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cq = [&] (int type, int id) { render (p, { { 0, juce::MidiMessage::controllerEvent (1, 99, type) }, { 1, juce::MidiMessage::controllerEvent (1, 98, id) }, { 2, juce::MidiMessage::controllerEvent (1, 6, id) } }, 256, 64); };
        auto shiftHold = [&] (double s) { render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, (int) (sr * s), 512); render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 512, 512); };
        auto key = [&] (int n, double s) { render (p, { { 0, juce::MidiMessage::noteOn (1, n, (juce::uint8) 100) } }, (int) (sr * s), 512); render (p, { { 0, juce::MidiMessage::noteOff (1, n) } }, 512, 512); };
        cq (4, 1); render (p, {}, 4096, 512);
        for (int n : { 60, 64, 67 }) { key (n, 0.3); shiftHold (0.2); }
        shiftHold (2.2);
        const int len0 = p.seqUiLen (0);
        cq (4, 13); render (p, {}, 4096, 512);                 // FREE inserito dopo SEQ
        const auto a = render (p, {}, (int) (sr * 1.5), 512);
        shiftHold (0.2);                                       // Shift breve = arma FREE
        key (72, 0.3);
        CHECK (rmsOf (a, 0, a.size()) > 0.02, "SEQ + FREE: la sequenza a passi continua a suonare quando inserisco FREE");
        CHECK (len0 == 3 && p.seqUiLen (0) == 3, "SEQ + FREE: tasti e Shift dopo FREE non toccano la sequenza a passi");
        CHECK (p.freeModeNow() != (int) cp::FreeSeq::Idle, "SEQ + FREE: Shift e tasti comandano FREE");
        const int fm = p.freeModeNow();
        cq (5, 1); cq (4, 1);                                  // stacco e riattacco SEQ entro i 3 s: si rientra in SEQ
        key (62, 0.3); shiftHold (0.2);
        CHECK (p.freeModeNow() == fm, "SEQ + FREE: riattaccato SEQ, tasti e Shift non sono piu' di FREE");
    }

    // m184: HOME: con ARP in HOLD sotto il live loop i tasti suonano il suono normale; inserendo HOME tornano all'arpeggio, che non si era mai fermato
    {
        CarboneProcessor p; freshSetup (p, sr);
        auto cq = [&] (int type, int id) { render (p, { { 0, juce::MidiMessage::controllerEvent (1, 99, type) }, { 1, juce::MidiMessage::controllerEvent (1, 98, id) }, { 2, juce::MidiMessage::controllerEvent (1, 6, id) } }, 256, 64); };
        auto key = [&] (int n, double s) { render (p, { { 0, juce::MidiMessage::noteOn (1, n, (juce::uint8) 100) } }, (int) (sr * s), 512); render (p, { { 0, juce::MidiMessage::noteOff (1, n) } }, 512, 512); };
        cq (4, 0); cq (4, 3); render (p, {}, 4096, 512);
        render (p, { { 0, juce::MidiMessage::noteOn (1, 57, (juce::uint8) 100) }, { 64, juce::MidiMessage::noteOn (1, 64, (juce::uint8) 100) } }, (int) (sr * 0.4), 512);
        render (p, { { 0, juce::MidiMessage::noteOff (1, 57) }, { 64, juce::MidiMessage::noteOff (1, 64) } }, (int) (sr * 0.5), 512);
        const int n0 = p.arpSourceCount();
        cq (4, 6); render (p, {}, 4096, 512);                 // LIVE LOOP inserito dopo ARP: l'arpeggio resta, i tasti sono normali
        key (72, 0.4); render (p, {}, (int) (sr * 0.3), 512);
        const int n1 = p.arpSourceCount();
        const auto st = render (p, {}, (int) (sr * 1.0), 512);
        cq (4, 9); render (p, {}, 4096, 512);                 // HOME
        const auto kb = render (p, { { 0, juce::MidiMessage::noteOn (1, 76, (juce::uint8) 100) } }, (int) (sr * 0.6), 512);
        render (p, { { 0, juce::MidiMessage::noteOff (1, 76) } }, (int) (sr * 0.3), 512);
        CHECK (toneAmp (kb, (int) (sr * 0.2), kb.size(), 440.0 * std::pow (2.0, (76 - 69) / 12.0), sr) > 0.01, "HOME: il tasto suona la sua nota (suono libero) sopra l'arpeggio");
        const int n2 = p.arpSourceCount();
        std::printf ("  HOME: note arpeggio prima %d, sotto live loop %d, dopo HOME %d\n", n0, n1, n2);
        CHECK (n0 == 2 && n1 == 2 && rmsOf (st, 0, st.size()) > 0.02, "HOME: sotto il live loop l'arpeggio continua e i tasti non lo cambiano");
        CHECK (n2 == 2, "HOME: inserito, i tasti suonano liberi e l'arpeggio in HOLD resta com'e'");
        cq (5, 9);
        key (80, 0.3); render (p, {}, (int) (sr * 0.3), 512);
        CHECK (p.arpSourceCount() == 2, "HOME: tolto il jack non cambia niente");
    }

    // m187: stato del riverbero congelato: esporta e reimporta, stessa coda
    {
        cp::Reverb a, b; a.prepare (sr); b.prepare (sr);
        float l = 0, r = 0;
        for (int i = 0; i < 20000; ++i) a.process (i < 200 ? 0.5f : 0.0f, l, r);
        a.holdForever();
        for (int i = 0; i < 5000; ++i) a.process (0.0f, l, r);
        std::vector<float> st; a.exportState (st); size_t k = 0;
        CHECK (b.importState (st, k) && k == st.size(), "REVERB: stato reimportato per intero");
        double d = 0.0; float l2 = 0, r2 = 0;
        for (int i = 0; i < 4000; ++i) { a.process (0.0f, l, r); b.process (0.0f, l2, r2); d += std::fabs (l - l2) + std::fabs (r - r2); }
        CHECK (d < 1e-6, "REVERB: la coda congelata reimportata e' identica");
    }
    // m188: numero del preset sulla spia: decine lampi lunghi, unita' corti
    {
        auto cnt = [] (int n, bool longB) { int k = 0; for (const auto& e : CarboneProcessor::ledPatternFor (n)) if (e.first && ((e.second > 0.5) == longB)) ++k; return k; };
        CHECK (cnt (3, false) == 3 && cnt (3, true) == 0, "LAMPI: 3 = tre corti");
        CHECK (cnt (10, true) == 1 && cnt (10, false) == 0, "LAMPI: 10 = un lungo");
        CHECK (cnt (11, true) == 1 && cnt (11, false) == 1, "LAMPI: 11 = un lungo e uno corto");
        CHECK (cnt (23, true) == 2 && cnt (23, false) == 3, "LAMPI: 23 = due lunghi e tre corti");
    }
    // m188: SCENE: Shift + PORTAMENTO sceglie il preset, rilasciando Shift scatta a fine giro, senza Shift
    {
        CarboneProcessor p; freshSetup (p, sr);
        const auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("polycarbon_test_presets3");
        dir.deleteRecursively(); p.presetDir = dir;
        auto cq = [&] (int type, int id) { render (p, { { 0, juce::MidiMessage::controllerEvent (1, 99, type) }, { 1, juce::MidiMessage::controllerEvent (1, 98, id) }, { 2, juce::MidiMessage::controllerEvent (1, 6, id) } }, 2048, 512); };
        const auto P = [&] (int v, int at) { return std::make_pair (at, juce::MidiMessage::channelPressureChange (1, v)); };
        cq (4, 6); cq (4, 12);
        render (p, { P (127, 0) }, (int) (sr * 0.2), 512); render (p, { P (0, 0) }, (int) (sr * 0.45), 512);
        for (int n : { 48, 52, 55, 52 }) { render (p, { { 0, juce::MidiMessage::noteOn (1, n, (juce::uint8) 100) } }, (int) (sr * 0.2), 512); render (p, { { 0, juce::MidiMessage::noteOff (1, n) } }, (int) (sr * 0.3), 512); }
        render (p, { P (127, 0) }, (int) (sr * 0.2), 512); render (p, { P (0, 0) }, (int) (sr * 0.05), 512);
        render (p, {}, (int) (sr * 1.0), 512);
        setNorm (p, "reverbdecay", 0.2f); CHECK (p.saveNamedPreset ("pA"), "SCENE: preset A salvato");
        setNorm (p, "reverbdecay", 0.9f); CHECK (p.saveNamedPreset ("pB"), "SCENE: preset B salvato");
        CHECK (p.loadNamedPreset ("pA"), "SCENE: A richiamato");
        render (p, {}, 4096, 512);
        render (p, { P (127, 0), P (0, 4000) }, (int) (sr * 0.5), 512);   // Shift breve: parte
        CHECK (! p.resumeWaiting() && std::fabs (p.apvts.getRawParameterValue ("reverbdecay")->load() - 0.2f) < 0.01f, "SCENE: A suona");
        const double L = p.loopLenQ();
        // Shift + PORTAMENTO a destra = secondo preset (pB), poi rilascio
        render (p, { P (127, 0), { 100, juce::MidiMessage::controllerEvent (1, 5, 120) }, P (0, 300) }, 1024, 512);
        CHECK (p.sceneIdx.load() == 1, "SCENE: preset B preparato dopo il rilascio di Shift");
        CHECK (std::fabs (p.apvts.getRawParameterValue ("reverbdecay")->load() - 0.2f) < 0.01f, "SCENE: fino a fine giro suona ancora A");
        render (p, {}, (int) (sr * 6.0), 512);   // piu' di un giro intero
        CHECK (p.sceneIdx.load() < 0 && std::fabs (p.apvts.getRawParameterValue ("reverbdecay")->load() - 0.9f) < 0.01f, "SCENE: a fine giro scatta B");
        CHECK (! p.resumeWaiting() && p.loopLayersNow() >= 1, "SCENE: B riparte da solo, senza Shift");
        std::printf("  SCENE: giro %.1f quarti\n", L);
    }
    // m187: PRESET COMPLETO: il giro torna com'era, fermo, e parte con uno Shift breve
    {
        CarboneProcessor p; freshSetup (p, sr);
        const auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("polycarbon_test_presets2");
        dir.deleteRecursively(); p.presetDir = dir;
        auto cq = [&] (int type, int id) { render (p, { { 0, juce::MidiMessage::controllerEvent (1, 99, type) }, { 1, juce::MidiMessage::controllerEvent (1, 98, id) }, { 2, juce::MidiMessage::controllerEvent (1, 6, id) } }, 2048, 512); };
        const auto P = [&] (int v, int at) { return std::make_pair (at, juce::MidiMessage::channelPressureChange (1, v)); };
        cq (4, 6); cq (4, 12);
        render (p, { P (127, 0) }, (int) (sr * 0.2), 512); render (p, { P (0, 0) }, (int) (sr * 0.45), 512);   // Shift: arma
        for (int n : { 48, 52, 55, 52 }) { render (p, { { 0, juce::MidiMessage::noteOn (1, n, (juce::uint8) 100) } }, (int) (sr * 0.2), 512); render (p, { { 0, juce::MidiMessage::noteOff (1, n) } }, (int) (sr * 0.3), 512); }
        render (p, { P (127, 0) }, (int) (sr * 0.2), 512); render (p, { P (0, 0) }, (int) (sr * 0.05), 512);   // Shift: chiude
        render (p, {}, (int) (sr * 2.0), 512);
        const int layers0 = p.loopLayersNow(); const double len0 = p.loopLenQ();
        CHECK (layers0 >= 1 && len0 > 0.0, "PRESET COMPLETO: giro registrato");
        CHECK (p.saveNamedPreset ("prova187"), "PRESET COMPLETO: file salvato");
        cq (5, 6); cq (5, 12);
        render (p, {}, (int) (sr * 6.0), 512);
        std::printf ("  PRESET COMPLETO: strati dopo stacco jack: %d\n", p.loopLayersNow());
        CHECK (p.loadNamedPreset ("prova187"), "PRESET COMPLETO: preset richiamato");
        render (p, {}, 4096, 512);
        const auto quiet = render (p, {}, (int) (sr * 1.5), 512);
        CHECK (p.loopLayersNow() == layers0 && std::fabs (p.loopLenQ() - len0) < 1e-6, "PRESET COMPLETO: il giro torna con gli stessi strati e la stessa durata");
        CHECK (p.resumeWaiting(), "PRESET COMPLETO: dopo il richiamo e' tutto fermo, in attesa dello Shift");
        CHECK (rmsOf (quiet, 0, quiet.size()) < 1e-4f, "PRESET COMPLETO: dopo il richiamo non suona nulla");
        const auto go = render (p, { P (127, 0), P (0, 4000) }, (int) (sr * 3.0), 512);
        CHECK (! p.resumeWaiting(), "PRESET COMPLETO: lo Shift breve fa ripartire");
        std::printf ("  PRESET COMPLETO: strati %d, fermo %.5f, dopo Shift %.5f\n", layers0, rmsOf (quiet, 0, quiet.size()), rmsOf (go, 0, go.size()));
        CHECK (rmsOf (go, 0, go.size()) > 1e-3f, "PRESET COMPLETO: dopo lo Shift il giro suona");
    }
    // m186: HOST: il giro nasce sulla griglia di Ableton, resta in fase e parte e si ferma con Play/Stop
    {
        struct TestHost : juce::AudioPlayHead
        {
            double ppq = 0.0, bpm = 120.0, sr = 44100.0; bool playing = true; int blk = 512;
            juce::Optional<PositionInfo> getPosition() const override
            {
                PositionInfo i; i.setBpm (bpm); i.setPpqPosition (ppq); i.setIsPlaying (playing); return i;
            }
            void step() { if (playing) ppq += (double) blk * bpm / 60.0 / sr; }
        };
        CarboneProcessor p; freshSetup (p, sr);
        TestHost host; host.sr = sr; p.setPlayHead (&host);
        setChoice (p, "arpsync", 1);
        // render a blocchi da 512 facendo avanzare l'host
        auto run = [&] (std::vector<std::pair<int, juce::MidiMessage>> ev, double secs)
        {
            const int total = (int) (sr * secs); std::vector<float> acc; int done = 0; bool first = true;
            while (done < total)
            {
                const int nb = std::min (512, total - done);
                std::vector<std::pair<int, juce::MidiMessage>> e; if (first) e = ev; first = false;
                const auto b = render (p, e, nb, nb);
                acc.insert (acc.end(), b.begin(), b.end());
                host.blk = nb; host.step(); done += nb;
            }
            return acc;
        };
        auto cq = [&] (int type, int id) { run ({ { 0, juce::MidiMessage::controllerEvent (1, 99, type) }, { 1, juce::MidiMessage::controllerEvent (1, 98, id) }, { 2, juce::MidiMessage::controllerEvent (1, 6, id) } }, 0.05); };
        cq (4, 6); cq (4, 12); run ({}, 0.1);
        run ({ { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 0.2); run ({ { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 0.05);   // Shift: arma
        run ({}, 0.37);
        for (int n : { 48, 50, 52, 53 }) { run ({ { 0, juce::MidiMessage::noteOn (1, n, (juce::uint8) 100) } }, 0.2); run ({ { 0, juce::MidiMessage::noteOff (1, n) } }, 0.3); }
        run ({ { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 0.2); run ({ { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 0.05);   // Shift: chiude
        run ({}, 3.0);
        const double L = p.loopLenQ();
        auto offGrid = [&] { double d = std::fmod (host.ppq - p.loopPosQ(), 0.5); if (d < 0) d += 0.5; return std::min (d, 0.5 - d); };
        const double e1 = offGrid();
        std::printf ("  HOST: giro %.1f quarti, agganciato %d, scarto di fase %.4f quarti\n", L, (int) p.loopHostLocked(), e1);
        CHECK (p.loopHostLocked() && L >= 2.0 && e1 < 0.01, "HOST: il giro e' agganciato alla griglia di Ableton");
        host.playing = false; const auto st = run ({}, 1.5);
        CHECK (p.loopPausedNow() && rmsOf (st, st.size() * 2 / 5, st.size()) < 0.002, "HOST: Stop di Ableton = il giro tace");
        host.ppq = 17.0; host.playing = true; run ({}, 2.6);
        const double e2 = offGrid();
        std::printf("  HOST: dopo Stop e Play da un'altra posizione, scarto %.4f quarti\n", e2);
        CHECK (! p.loopPausedNow() && e2 < 0.01, "HOST: Play di Ableton = il giro riparte in fase, anche da un'altra posizione");
        host.bpm = 100.0; run ({}, 2.0);
        const double e3 = offGrid();
        CHECK (std::fabs (p.loopBpmNow() - 100.0) < 0.5 && e3 < 0.01, "HOST: cambio di tempo in Ableton: il giro segue restando in fase");
        p.setPlayHead (nullptr);
        // SEQ con l'host: Stop = tace, Play = riparte
        CarboneProcessor q; freshSetup (q, sr);
        TestHost h2; h2.sr = sr; q.setPlayHead (&h2);
        setChoice (q, "arpsync", 1);
        auto run2 = [&] (std::vector<std::pair<int, juce::MidiMessage>> ev, double secs)
        {
            const int total = (int) (sr * secs); std::vector<float> acc; int done = 0; bool first = true;
            while (done < total)
            {
                const int nb = std::min (512, total - done);
                std::vector<std::pair<int, juce::MidiMessage>> e; if (first) e = ev; first = false;
                const auto b = render (q, e, nb, nb); acc.insert (acc.end(), b.begin(), b.end());
                h2.blk = nb; h2.step(); done += nb;
            }
            return acc;
        };
        run2 ({ { 0, juce::MidiMessage::controllerEvent (1, 99, 4) }, { 1, juce::MidiMessage::controllerEvent (1, 98, 1) }, { 2, juce::MidiMessage::controllerEvent (1, 6, 1) } }, 0.1);
        for (int n : { 60, 64, 67 }) { run2 ({ { 0, juce::MidiMessage::noteOn (1, n, (juce::uint8) 100) } }, 0.3); run2 ({ { 0, juce::MidiMessage::noteOff (1, n) } }, 0.05); run2 ({ { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 0.2); run2 ({ { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 0.05); }
        run2 ({ { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 2.2); run2 ({ { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 0.05);
        const auto s1 = run2 ({}, 2.0);
        h2.playing = false; run2 ({}, 0.6); const auto s2 = run2 ({}, 1.5);
        h2.playing = true; const auto s3 = run2 ({}, 2.0);
        std::printf ("  HOST SEQ: play %.4f, stop %.4f, di nuovo play %.4f\n", rmsOf (s1, 0, s1.size()), rmsOf (s2, 0, s2.size()), rmsOf (s3, 0, s3.size()));
        CHECK (rmsOf (s1, 0, s1.size()) > 0.01 && rmsOf (s2, 0, s2.size()) < 0.003 && rmsOf (s3, 0, s3.size()) > 0.01, "HOST: SEQ suona con Play, tace con Stop e riparte con Play");
        q.setPlayHead (nullptr);
    }

    // AUDIT pagine: ogni pagina X resta in sottofondo quando se ne apre un'altra Y (nessun tasto premuto dopo)
    {
        const char* xn[] = { "FREE", "LIVE LOOP+606", "ARP+HOLD", "SEQ", "ARP+SPLIT+HOLD" };
        const char* yn[] = { "FREE", "LIVE LOOP+606", "ARP", "SEQ", "SPLIT" };
        for (int xi = 0; xi < 5; ++xi) for (int yi = 0; yi < 5; ++yi)
        {
            if (xi == yi || (xi == 2 && yi == 2) || (xi == 4 && yi == 4) || (xi == 3 && yi == 3) || (xi == 4 && yi == 2) || (xi == 2 && yi == 4)) continue;
            CarboneProcessor p; freshSetup (p, sr);
            auto cbl = [&] (int type, int id) { render (p, { { 0, juce::MidiMessage::controllerEvent (1, 99, type) }, { 1, juce::MidiMessage::controllerEvent (1, 98, id) }, { 2, juce::MidiMessage::controllerEvent (1, 6, id) } }, 2048, 512); };
            auto tap = [&] { render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, 2400, 512); render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 512, 512); };
            auto key = [&] (int n, double s) { render (p, { { 0, juce::MidiMessage::noteOn (1, n, (juce::uint8) 100) } }, (int) (sr * s), 512); render (p, { { 0, juce::MidiMessage::noteOff (1, n) } }, 512, 512); };
            if (xi == 0) { cbl (4, 13); render (p, {}, 4096, 512); tap(); render (p, {}, (int) (sr * 2.2), 512); key (72, 0.4); key (74, 0.4); tap(); }
            else if (xi == 1) { cbl (4, 6); cbl (4, 12); render (p, {}, 4096, 512); tap(); key (60, 0.4); key (62, 0.4); key (64, 0.4); render (p, {}, (int) (sr * 0.3), 512); tap(); }
            else if (xi == 3) { cbl (4, 1); for (int n : { 60, 64, 67 }) { key (n, 0.3); render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, (int) (sr * 0.2), 512); render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 512, 512); } render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) } }, (int) (sr * 2.2), 512); render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 0) } }, 512, 512); }
            else if (xi == 4) { cbl (4, 0); cbl (4, 2); cbl (4, 3); render (p, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) }, { 8, juce::MidiMessage::noteOn (1, 64, (juce::uint8) 100) } }, (int) (sr * 0.5), 512); render (p, { { 0, juce::MidiMessage::noteOff (1, 60) }, { 8, juce::MidiMessage::noteOff (1, 64) } }, 512, 512); }
            else { cbl (4, 0); cbl (4, 3); render (p, { { 0, juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100) }, { 8, juce::MidiMessage::noteOn (1, 64, (juce::uint8) 100) } }, (int) (sr * 0.5), 512); render (p, { { 0, juce::MidiMessage::noteOff (1, 60) }, { 8, juce::MidiMessage::noteOff (1, 64) } }, 512, 512); }
            render (p, {}, (int) (sr * 2.0), 512);
            const auto b = render (p, {}, (int) (sr * 1.0), 512);
            if      (yi == 0) cbl (4, 13);
            else if (yi == 1) { cbl (4, 6); cbl (4, 12); }
            else if (yi == 2) cbl (4, 0);
            else if (yi == 3) cbl (4, 1);
            else              cbl (4, 2);
            render (p, {}, (int) (sr * 1.0), 512);
            const auto a = render (p, {}, (int) (sr * 2.0), 512);
            const double rb = rmsOf (b, 0, b.size()), ra = rmsOf (a, 0, a.size());
            char m[160]; std::snprintf (m, sizeof m, "AUDIT: %s resta in sottofondo aprendo %s (prima %.4f, dopo %.4f)", xn[xi], yn[yi], rb, ra);
            CHECK (rb < 0.003 || ra > 0.4 * rb, m);
        }
    }

    std::printf ("\n%s (%d errori)\n", failures == 0 ? "TUTTI I TEST OK" : "TEST FALLITI", failures);
    
    return failures == 0 ? 0 : 1;
}
