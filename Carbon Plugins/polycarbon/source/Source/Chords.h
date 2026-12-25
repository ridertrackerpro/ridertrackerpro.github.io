// Creatore di accordi: un tasto = un accordo aperto, distribuito su 1-4 ottave.
// Nessuna dipendenza da JUCE.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace cp
{
// Elenco di note senza allocazioni (usabile nel thread audio).
template <int N>
struct NoteList
{
    std::array<int, N> v {};
    int n = 0;

    void clear() { n = 0; }
    bool has (int x) const { for (int i = 0; i < n; ++i) if (v[(size_t) i] == x) return true; return false; }
    void add (int x) { if (n < N && ! has (x)) v[(size_t) n++] = x; }
    void remove (int x)
    {
        for (int i = 0; i < n; ++i)
            if (v[(size_t) i] == x)
            {
                for (int j = i; j < n - 1; ++j) v[(size_t) j] = v[(size_t) j + 1];
                --n;
                return;
            }
    }
    int lowest() const { int m = 127; for (int i = 0; i < n; ++i) m = std::min (m, v[(size_t) i]); return m; }
};

// Toni in ordine di RUOLO (non di altezza): radice, quinta, poi colore. Il 9 e' scritto come 14.
// Nel voicing aperto i ruoli salgono di ottava uno dopo l'altro: radice sotto, colore in alto.
struct ChordDef
{
    const char* name;
    std::vector<int> tones;
};

inline const std::vector<ChordDef>& chordDefs()
{
    static const std::vector<ChordDef> defs = {
        { "Major",      { 0, 7, 4 } },
        { "Minor",      { 0, 7, 3 } },
        { "Maj7",       { 0, 7, 4, 11 } },
        { "Min7",       { 0, 7, 3, 10 } },
        { "Maj9",       { 0, 7, 4, 11, 14 } },
        { "Min9",       { 0, 7, 3, 10, 14 } },
        { "Add9",       { 0, 7, 4, 14 } },
        { "Min add9",   { 0, 7, 3, 14 } },
        { "Sus2",       { 0, 7, 2 } },
        { "Sus4",       { 0, 7, 5 } },
        // maggiore "scuro": radice, quinta e nona in basso, la terza sola in alto
        { "Major dark", { 0, 7, 14, 4 } },
        // solo la nota di basso: il tasto premuto un'ottava sotto (con ARP + CHORD: basso fisso sul VCO1)
        { "Bass",       { -12 } },
        // tastiera divisa (con ARP/LATCH): sotto C3 il basso si suona a mano sul VCO1, da C3 in su solo arpeggio sul VCO2
        { "Split bass", { -12 } },
    };
    return defs;
}

inline int splitChordIndex() { return (int) chordDefs().size() - 1; }

// spread = 1..4 ottave di apertura.
inline NoteList<8> voiceChord (int root, int typeIndex, int spread)
{
    NoteList<8> out;
    const auto& defs = chordDefs();
    const auto& tones = defs[(size_t) std::clamp (typeIndex, 0, (int) defs.size() - 1)].tones;
    const int n = (int) tones.size();
    const int s = std::clamp (spread, 1, 4);
    const int limit = root + 12 * s + 7;

    for (int i = 0; i < n; ++i)
    {
        const int t = tones[(size_t) i];
        const int k = n > 1 ? (int) std::lround ((double) i * (s - 1) / (double) (n - 1)) : 0;
        int note = root + (t % 12) + 12 * (k + t / 12);
        while (note > limit) note -= 12;
        while (note > 120) note -= 12;
        while (note < 0) note += 12;
        out.add (note);
    }

    std::sort (out.v.begin(), out.v.begin() + out.n);
    return out;
}

} // namespace cp
