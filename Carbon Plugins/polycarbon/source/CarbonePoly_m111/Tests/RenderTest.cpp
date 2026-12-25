// Test offline del plugin (senza host, senza scheda audio).
#include <juce_audio_processors/juce_audio_processors.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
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
        e->showMidiMonitor (true);
        e->pumpMidiMonitor();
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        const juce::File f = juce::File::getCurrentWorkingDirectory().getChildFile (juce::String (argv[2]));
        f.deleteFile();
        juce::FileOutputStream out (f);
        juce::PNGImageFormat png;
        png.writeImageToStream (img, out);
        std::printf ("snapshot monitor %dx%d -> %s\n", img.getWidth(), img.getHeight(), argv[2]);
        return 0;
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
        auto after = render (p, {}, (int) (2 * sr));
        CHECK (peak (after, (size_t) (1.5 * sr), after.size()) < 1.0e-4f, "tornando a POLY il latch si spegne");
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
        run (juce::MidiMessage::controllerEvent (1, 11, 127));
        CHECK ((int) std::lround (p.apvts.getRawParameterValue ("arporder")->load()) == cp::kArpTypeCount - 1, "ESP: CC 11 a fondo = ultimo tipo di arpeggio, sempre");
        run (juce::MidiMessage::controllerEvent (1, 15, 0));
        CHECK ((int) std::lround (p.apvts.getRawParameterValue ("vco1scale")->load()) == 0, "KORG: CC 15 = scala VCO1");
        run (juce::MidiMessage::controllerEvent (1, 88, 127)); // manopola 2 = tipo accordo, in qualunque pagina
        const int nTypes = (int) cp::choiceDefs()[(size_t) cp::choiceIndex ("chordtype")].options.size();
        CHECK ((int) std::lround (p.apvts.getRawParameterValue ("chordtype")->load()) == nTypes - 1, "ESP: CC 88 a fondo = ultimo tipo di accordo");
        run (juce::MidiMessage::controllerEvent (1, 91, 127));
        CHECK (p.apvts.getRawParameterValue ("arptempo")->load() > 0.99f && (int) std::lround (p.apvts.getRawParameterValue ("arpsync")->load()) == 0, "ESP: CC 91 = tempo libero dell'arpeggio");
        run (juce::MidiMessage::controllerEvent (1, 91, 0));
        CHECK ((int) std::lround (p.apvts.getRawParameterValue ("arpsync")->load()) == 1, "ESP: CC 91 a zero = sync con Ableton");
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
        CHECK (distinct == cp::kArpTypeCount, "ARP: 21 type, 21 sequenze tutte diverse");
        bool inside = true;
        for (int type = 4; type < cp::kArpTypeCount; ++type)
            for (int n : seqs[(size_t) type])
                inside = inside && (((n - 48) % 12 == 0) || ((n - 48) % 12 == 4) || ((n - 48) % 12 == 7) || ((n - 48) % 12 == 11));
        CHECK (inside, "ARP: i type 4..19 suonano solo le note dell'accordo tenuto");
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
        // Shift + CC 73 (ATTACK) regola solo il VCO2, con presa
        CarboneProcessor p; freshSetup (p, sr);
        setNorm (p, "eg2attack", 0.30f);
        render (p, { { 0, juce::MidiMessage::controllerEvent (1, 73, 50) } }, 1024, 512);
        CHECK (std::fabs (p.apvts.getRawParameterValue ("eg2attack")->load() - 50.0f / 127.0f) < 0.02f, "ATTACK: senza Shift la manopola regola il VCO1");
        const float v2 = p.apvts.getRawParameterValue ("vco2attack")->load();
        render (p, { { 0, juce::MidiMessage::channelPressureChange (1, 127) }, { 10, juce::MidiMessage::controllerEvent (1, 73, 0) },
                     { 20, juce::MidiMessage::controllerEvent (1, 73, 127) } }, 1024, 512);
        CHECK (std::fabs (p.apvts.getRawParameterValue ("eg2attack")->load() - 50.0f / 127.0f) < 0.02f, "ATTACK: con Shift il VCO1 non cambia");
        CHECK (p.apvts.getRawParameterValue ("vco2attack")->load() > 0.95f && v2 < 0.1f, "ATTACK: con Shift la manopola regola il VCO2, dopo la presa");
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
    std::printf ("\n%s (%d errori)\n", failures == 0 ? "TUTTI I TEST OK" : "TEST FALLITI", failures);
    
    return failures == 0 ? 0 : 1;
}
