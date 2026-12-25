#pragma once
// MIDI in uscita verso altri synth (standalone o plugin). Il thread audio scrive solo eventi in un buffer circolare;
// l'invio vero avviene in un thread a parte, che apre le porte MIDI scelte dal pannello (nome o identificatore Windows).
// Sorgenti: Live (tasti suonati a mano + mod wheel e sustain), Arp, Seq, Bass (basso dello split), Clock (clock + start/stop).
// Ogni sorgente ha: porta, canale, flag acceso/spento. Le scelte stanno in AppData\PolyCarbon\midiout.xml (non nei preset).
#include <atomic>
#include <array>
#include <map>
#include <memory>
#include <vector>
#include <juce_audio_devices/juce_audio_devices.h>

namespace cp
{
class MidiOut : private juce::Thread
{
public:
    enum Src { Live = 0, Arp = 1, Seq = 2, Bass = 3, Clock = 4, Serum = 5, Serum2 = 6, Serum3 = 7, Serum4 = 8, Serum5 = 9, Serum6 = 10, Serum7 = 11, kNumSrc = 12 };   // m219: sette strumenti Serum (SERUM 1-7)   // m214: Serum = pagina SERUM (jack LPF-MG)

    struct Route
    {
        juce::String id, name;   // porta di uscita: identificatore Windows e nome mostrato
        int channel = 1;         // 1..16
        bool on = false;
    };

    MidiOut() : juce::Thread ("PolyCarbon MIDI out") { for (int i = Serum; i < kNumSrc; ++i) routes[(size_t) i].channel = 1 + (i - Serum); startThread(); }   // m219: SERUM 1..7 = canali 1..7 di default
    ~MidiOut() override { stopThread (2000); }

    // ritardo applicato agli eventi: compensa la latenza della scheda audio (stessa idea delle spie)
    void setDelayMs (int ms) { delayMs.store (juce::jlimit (0, 500, ms)); }
    // ritardo in piu' scelto dal pannello (ms): serve ad allineare il synth esterno al suono di PolyCarbon
    void setExtraMs (int ms) { extraMs.store (juce::jlimit (0, 500, ms)); }
    int getExtraMs() const { return extraMs.load(); }

    // ---- thread audio (un solo produttore) ----
    void note (int src, bool on, int noteNum, float vel, double atMs)
    {
        const int n = juce::jlimit (0, 127, noteNum);
        const int v = on ? juce::jlimit (1, 127, (int) std::lround (vel * 127.0f)) : 0;
        push ({ atMs, (juce::uint8) (on ? 1 : 0), (juce::uint8) src, (juce::uint8) n, (juce::uint8) v });
    }
    std::array<std::atomic<int>, kNumSrc> ccSent {};   // solo per i test: CC mandati per sorgente
    void cc (int src, int ccNum, int val, double atMs)
    {
        ++ccSent[(size_t) src];
        push ({ atMs, 2, (juce::uint8) src, (juce::uint8) juce::jlimit (0, 127, ccNum), (juce::uint8) juce::jlimit (0, 127, val) });
    }
    void clockTick (double atMs) { push ({ atMs, 3, (juce::uint8) Clock, 0, 0 }); }
    void clockStart (double atMs) { push ({ atMs, 4, (juce::uint8) Clock, 0, 0 }); }
    void clockStop (double atMs)  { push ({ atMs, 5, (juce::uint8) Clock, 0, 0 }); }
    bool wantsClock() const { return clockOn.load (std::memory_order_relaxed); }

    // ---- thread messaggi (pannello) ----
    static juce::Array<juce::MidiDeviceInfo> devices() { return juce::MidiOutput::getAvailableDevices(); }

    Route getRoute (int src) const
    {
        const juce::ScopedLock sl (cfgLock);
        return routes[(size_t) src];
    }

    void setRoute (int src, Route r)
    {
        r.channel = juce::jlimit (1, 16, r.channel);
        {
            const juce::ScopedLock sl (cfgLock);
            const Route old = routes[(size_t) src];
            const bool changed = old.on && (! r.on || old.id != r.id || old.channel != r.channel);
            if (changed && src != Clock)
                panics.push_back (old);                 // note ancora accese sulla vecchia porta: tutte spente
            routes[(size_t) src] = r;
            clockOn.store (routes[(size_t) Clock].on && routes[(size_t) Clock].id.isNotEmpty());
        }
        panicFlag.store (true);
    }

    // chiude le porte aperte: al prossimo evento vengono riaperte (utile dopo aver collegato o scollegato un synth)
    void reopenPorts() { reopenFlag.store (true); }

    // 0 = non ancora usata, 1 = aperta, 2 = occupata o non trovata
    int status (int src) const { return state[(size_t) src].load(); }

    void setFile (const juce::File& f) { file = f; }

    void load()
    {
        if (! file.existsAsFile()) return;
        if (auto xml = juce::XmlDocument::parse (file))
            if (xml->hasTagName ("MIDIOUT"))
            {
                setExtraMs (xml->getIntAttribute ("extra", 0));
                for (int i = 0; i < kNumSrc; ++i)
                    if (auto* e = xml->getChildByName ("SRC" + juce::String (i)))
                    {
                        Route r;
                        r.id = e->getStringAttribute ("id");
                        r.name = e->getStringAttribute ("name");
                        r.channel = e->getIntAttribute ("ch", 1);
                        r.on = e->getBoolAttribute ("on", false);
                        setRoute (i, r);
                    }
            }
    }

    void save() const
    {
        if (file == juce::File()) return;
        juce::XmlElement root ("MIDIOUT");
        root.setAttribute ("extra", getExtraMs());
        for (int i = 0; i < kNumSrc; ++i)
        {
            const Route r = getRoute (i);
            auto* e = root.createNewChildElement ("SRC" + juce::String (i));
            e->setAttribute ("id", r.id);
            e->setAttribute ("name", r.name);
            e->setAttribute ("ch", r.channel);
            e->setAttribute ("on", r.on);
        }
        file.getParentDirectory().createDirectory();
        root.writeTo (file);
    }

private:
    struct Entry { double t; juce::uint8 kind, src, d1, d2; };
    static constexpr int kRing = 4096;

    void push (const Entry& e)
    {
        const int h = head.load (std::memory_order_relaxed);
        const int n = (h + 1) % kRing;
        if (n == tail.load (std::memory_order_acquire)) return;   // pieno: perde l'evento
        ring[(size_t) h] = e;
        head.store (n, std::memory_order_release);
    }

    juce::MidiOutput* deviceFor (const Route& r, double now, int src)
    {
        auto it = devs.find (r.id);
        if (it != devs.end() && it->second != nullptr)
            return it->second.get();

        double& last = lastTry[r.id];
        if (now - last < 3000.0) return nullptr;
        last = now;

        std::unique_ptr<juce::MidiOutput> d = juce::MidiOutput::openDevice (r.id);
        if (d == nullptr && r.name.isNotEmpty())          // l'identificatore puo' cambiare: riprova per nome
            for (const auto& info : juce::MidiOutput::getAvailableDevices())
                if (info.name == r.name) { d = juce::MidiOutput::openDevice (info.identifier); if (d != nullptr) break; }

        state[(size_t) src].store (d != nullptr ? 1 : 2);
        if (d == nullptr) return nullptr;
        auto* raw = d.get();
        devs[r.id] = std::move (d);
        return raw;
    }

    void dispatch (const Entry& e, double now)
    {
        Route r;
        {
            const juce::ScopedLock sl (cfgLock);
            r = routes[(size_t) e.src];
        }
        if (! r.on || r.id.isEmpty()) return;
        auto* out = deviceFor (r, now, e.src);
        if (out == nullptr) return;
        state[(size_t) e.src].store (1);

        switch (e.kind)
        {
            case 0: out->sendMessageNow (juce::MidiMessage::noteOff (r.channel, e.d1)); break;
            case 1: out->sendMessageNow (juce::MidiMessage::noteOn (r.channel, e.d1, (juce::uint8) e.d2)); break;
            case 2: out->sendMessageNow (juce::MidiMessage::controllerEvent (r.channel, e.d1, e.d2)); break;
            case 3: out->sendMessageNow (juce::MidiMessage::midiClock()); break;
            case 4: out->sendMessageNow (juce::MidiMessage::midiStart()); break;
            case 5: out->sendMessageNow (juce::MidiMessage::midiStop()); break;
            default: break;
        }
    }

    void sendAllNotesOff (const Route& r, double now)
    {
        if (r.id.isEmpty()) return;
        auto it = devs.find (r.id);
        juce::MidiOutput* out = (it != devs.end()) ? it->second.get() : nullptr;
        if (out == nullptr) return;
        (void) now;
        out->sendMessageNow (juce::MidiMessage::allNotesOff (r.channel));
    }

    void run() override
    {
        while (! threadShouldExit())
        {
            const double now = juce::Time::getMillisecondCounterHiRes();

            if (reopenFlag.exchange (false))
            {
                devs.clear();
                lastTry.clear();
                for (auto& s : state) s.store (0);
            }

            if (panicFlag.exchange (false))
            {
                std::vector<Route> list;
                {
                    const juce::ScopedLock sl (cfgLock);
                    list.swap (panics);
                }
                for (const auto& r : list) sendAllNotesOff (r, now);
            }

            for (;;)
            {
                const int tl = tail.load (std::memory_order_relaxed);
                if (tl == head.load (std::memory_order_acquire)) break;
                const Entry e = ring[(size_t) tl];
                if (now < e.t + (double) (delayMs.load() + extraMs.load())) break;
                tail.store ((tl + 1) % kRing, std::memory_order_release);
                dispatch (e, now);
            }
            wait (1);
        }

        // uscita: spegne tutto sulle porte aperte
        for (int i = 0; i < kNumSrc; ++i)
            if (i != Clock)
            {
                Route r;
                {
                    const juce::ScopedLock sl (cfgLock);
                    r = routes[(size_t) i];
                }
                sendAllNotesOff (r, 0.0);
            }
    }

    std::array<Entry, kRing> ring {};
    std::atomic<int> head { 0 }, tail { 0 };
    std::atomic<int> delayMs { 0 }, extraMs { 0 };
    std::atomic<bool> clockOn { false }, panicFlag { false }, reopenFlag { false };
    std::array<std::atomic<int>, kNumSrc> state {};

    mutable juce::CriticalSection cfgLock;
    std::array<Route, kNumSrc> routes {};
    std::vector<Route> panics;
    juce::File file;

    // usati solo dal thread di invio
    std::map<juce::String, std::unique_ptr<juce::MidiOutput>> devs;
    std::map<juce::String, double> lastTry;
};
} // namespace cp
