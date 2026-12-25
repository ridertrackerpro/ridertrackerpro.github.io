#pragma once

#include <array>
#include <atomic>
#include <cstdint>

// Registro dei messaggi MIDI in arrivo (monitor).
// Scrive il thread audio, legge l'editor: nessun lock, nessuna allocazione.
namespace cp
{
struct MidiEvent
{
    std::uint8_t status = 0, d1 = 0, d2 = 0; // status include il canale (0x90 | ch)
    std::uint32_t seq = 0;
    std::uint16_t len = 0;                    // lunghezza vera del messaggio (anche i SysEx lunghi)
    std::uint8_t bytes[48] = {};              // i primi byte del messaggio, interi
};

class MidiLog
{
public:
    static constexpr std::uint32_t kSize = 1024; // potenza di 2
    static constexpr std::uint32_t kMargin = 16; // slot lasciati liberi per non leggere mentre si scrive

    void push (const std::uint8_t* raw, int size)
    {
        const auto n = head.load (std::memory_order_relaxed);
        MidiEvent& e = buf[n & (kSize - 1)];
        e.status = size > 0 ? raw[0] : 0;
        e.d1 = size > 1 ? raw[1] : 0;
        e.d2 = size > 2 ? raw[2] : 0;
        e.seq = n;
        e.len = (std::uint16_t) (size > 65535 ? 65535 : size);
        for (int i = 0; i < 48; ++i)
            e.bytes[i] = i < size ? raw[i] : 0;
        head.store (n + 1, std::memory_order_release);
    }

    void push (std::uint8_t status, std::uint8_t d1, std::uint8_t d2)
    {
        const std::uint8_t raw[3] = { status, d1, d2 };
        push (raw, 3);
    }

    std::uint32_t total() const { return head.load (std::memory_order_acquire); }

    // Chiama f(evento) per ogni evento da 'from' in poi; ritorna la nuova posizione di lettura.
    // Se ne sono stati scritti troppi nel frattempo, i piu' vecchi vengono saltati.
    template <class F>
    std::uint32_t readFrom (std::uint32_t from, F&& f) const
    {
        const auto h = total();
        if (h - from > kSize - kMargin)
            from = h - (kSize - kMargin);
        for (; from != h; ++from)
        {
            const MidiEvent e = buf[from & (kSize - 1)];
            if (e.seq == from)
                f (e);
        }
        return h;
    }

private:
    std::array<MidiEvent, kSize> buf {};
    std::atomic<std::uint32_t> head { 0 };
};
} // namespace cp
