#pragma once
// m214: pagina SERUM. Ogni manopola del Korg (CC in ingresso) diventa un CC verso Serum 2 (MIDI OUT "SERUM PAGE").
// I numeri di uscita vanno da 50 a 87 senza i numeri riservati (64-69 pedali, 98-101 NRPN/RPN); in Ableton si associano una volta al parametro di Serum indicato.
namespace cp
{
struct SerumCC { int korgCC, outCC; const char* korg; const char* serum; };
constexpr SerumCC kSerumMap[] = {
    { 77, 50, "VCO1 WAVEFORM",     "OSC A  Wavetable Position" },
    { 14, 51, "VCO1 PULSE WIDTH",  "OSC A  Warp 1" },
    { 15, 52, "VCO1 SCALE",        "OSC A  Octave" },
    { 20, 53, "VCO1 LEVEL",        "OSC A  Level" },
    { 82, 54, "VCO2 WAVEFORM",     "OSC B  Wavetable Position" },
    { 19, 55, "VCO2 PITCH",        "OSC B  Coarse / Fine" },
    { 22, 56, "VCO2 SCALE",        "OSC B  Octave" },
    { 21, 57, "VCO2 LEVEL",        "OSC B  Level" },
    { 5,  58, "PORTAMENTO",        "Portamento Time" },
    // m223: MASTER TUNE (CC 18) nella pagina SERUM sceglie lo strumento SERUM 1..7 (non manda CC); il numero di uscita 59 resta libero
    { 12, 60, "FM MG",             "LFO 1 -> Pitch (amount)" },
    { 93, 61, "FM EG1/EXT",        "ENV 2 -> Pitch (amount)" },
    { 28, 62, "HPF CUTOFF",        "Filter HP  Cutoff" },
    { 29, 63, "HPF PEAK",          "Filter HP  Resonance" },
    { 30, 70, "HPF MOD MG",        "LFO 1 -> HP Cutoff" },
    { 31, 71, "HPF MOD EG2/EXT",   "ENV 2 -> HP Cutoff" },
    { 74, 72, "LPF CUTOFF",        "Filter LP  Cutoff" },
    { 71, 73, "LPF PEAK",          "Filter LP  Resonance" },
    { 85, 74, "LPF MOD MG",        "LFO 1 -> LP Cutoff" },
    { 79, 75, "LPF MOD EG2/EXT",   "ENV 2 -> LP Cutoff" },
    { 76, 76, "MG WAVEFORM",       "LFO 1  Shape" },
    { 27, 77, "MG FREQUENCY",      "LFO 1  Rate" },
    { 24, 78, "EG1 DELAY",         "ENV 2  Hold" },
    { 23, 79, "EG1 ATTACK",        "ENV 2  Attack" },
    { 26, 80, "EG1 RELEASE",       "ENV 2  Release" },
    { 73, 81, "EG2 ATTACK",        "ENV 1  Attack (volume)" },
    { 75, 82, "EG2 DECAY",         "ENV 1  Decay" },
    { 70, 83, "EG2 SUSTAIN",       "ENV 1  Sustain" },
    { 72, 84, "EG2 RELEASE",       "ENV 1  Release" },
    { 7,  85, "VOLUME",            "Master Volume" },
};
inline int serumOutCC (int korgCC)
{
    for (const auto& m : kSerumMap) if (m.korgCC == korgCC) return m.outCC;
    return -1;
}
} // namespace cp
