#pragma once
// Spie dell'MS-20ic via SysEx: F0 42 40 6E 01 01 <spia> <3F = accesa, 1F = spenta> F7
// (messaggio e regole di tempo letti nella repo pubblica di Twenty Engine: almeno 10 ms tra due messaggi, una spia
// viene rimandata ogni mezzo secondo per riprendersi da uno scollegamento).
// Spie: 0 MG rate, 1 EG, 2 ESP PEAK, 3 ESP TRIG, 4 volume.
// Il thread audio scrive solo la maschera desiderata; l'invio avviene in un thread a parte.
#include <atomic>
#include <array>
#include <juce_audio_devices/juce_audio_devices.h>

namespace cp
{
class LedOut : private juce::Thread
{
public:
    LedOut() : juce::Thread ("PolyCarbon LED") { startThread(); }
    ~LedOut() override { stopThread (2000); }

    // ritardo applicato alle spie: compensa la latenza della scheda audio (le spie partono quando il suono e' ancora nel buffer)
    void setDelayMs (int ms) { delayMs.store (juce::jlimit (0, 500, ms)); }

    // dal thread audio. mask: bit0..4 = spie; -1 = non pilotare le spie.
    void push (int mask)
    {
        if (mask == lastPushed) return;
        lastPushed = mask;
        const int h = head.load (std::memory_order_relaxed);
        const int n = (h + 1) % kRing;
        if (n == tail.load (std::memory_order_acquire)) return; // pieno: perde questo cambio, il prossimo lo recupera
        ring[(size_t) h] = { juce::Time::getMillisecondCounterHiRes(), mask };
        head.store (n, std::memory_order_release);
    }

    bool connected() const { return isOpen.load(); }

private:
    struct Entry { double t; int mask; };
    static constexpr int kRing = 256;
    std::array<Entry, kRing> ring {};
    std::atomic<int> head { 0 }, tail { 0 };
    std::atomic<int> delayMs { 0 };
    std::atomic<bool> isOpen { false };
    int lastPushed = -2;

    std::unique_ptr<juce::MidiOutput> dev;

    void run() override
    {
        int target = -1;                 // maschera attuale (dopo il ritardo)
        std::array<int, 5> sent { 2, 2, 2, 2, 2 };   // 2 = sconosciuto: viene rimandata
        double lastSend = 0.0, lastRefresh = 0.0, lastOpenTry = -10000.0, showStart = -1.0;
        int rr = 0, ri = 0;
        bool showDone = false;

        while (! threadShouldExit())
        {
            const double now = juce::Time::getMillisecondCounterHiRes();

            // prende dal buffer le richieste arrivate da abbastanza tempo
            for (;;)
            {
                const int tl = tail.load (std::memory_order_relaxed);
                if (tl == head.load (std::memory_order_acquire)) break;
                const Entry e = ring[(size_t) tl];
                if (now < e.t + (double) delayMs.load()) break;
                target = e.mask;
                tail.store ((tl + 1) % kRing, std::memory_order_release);
            }

            if (target >= 0 && dev == nullptr && now - lastOpenTry > 3000.0)
            {
                lastOpenTry = now;
                for (const auto& d : juce::MidiOutput::getAvailableDevices())
                    if (d.name.containsIgnoreCase ("MS-20") || d.name.containsIgnoreCase ("MS20"))
                    {
                        dev = juce::MidiOutput::openDevice (d.identifier);
                        if (dev != nullptr) break;
                    }
                isOpen = dev != nullptr;
                if (dev != nullptr) { sent.fill (2); if (! showDone) showStart = now; }
            }

            if (dev != nullptr && target >= 0)
            {
                int want = target;
                if (showStart >= 0.0)    // piccola corsa delle cinque spie alla prima accensione: serve a vedere che arrivano
                {
                    const double el = now - showStart;
                    if (el < 5 * 130.0) want = 1 << (int) (el / 130.0);
                    else if (el < 5 * 130.0 + 120.0) want = 0;
                    else { showStart = -1.0; showDone = true; }
                }

                if (now - lastRefresh > 500.0) { lastRefresh = now; sent[(size_t) ri] = 2; ri = (ri + 1) % 5; }

                if (now - lastSend >= 12.0)
                    for (int j = 0; j < 5; ++j)
                    {
                        const int k = (rr + j) % 5;
                        const int w = (want >> k) & 1;
                        if (sent[(size_t) k] != w)
                        {
                            const juce::uint8 d[7] = { 0x42, 0x40, 0x6E, 0x01, 0x01, (juce::uint8) k, (juce::uint8) (w ? 0x3F : 0x1F) };
                            dev->sendMessageNow (juce::MidiMessage::createSysExMessage (d, 7));
                            sent[(size_t) k] = w; lastSend = now; rr = k + 1;
                            break;
                        }
                    }
            }
            wait (2);
        }
    }
};
} // namespace cp
