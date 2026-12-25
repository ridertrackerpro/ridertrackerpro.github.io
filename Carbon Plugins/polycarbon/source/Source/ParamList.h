// Elenco unico di tutti i parametri: viene usato dal motore, dal processore (host/automazione),
// dalla GUI e dal MIDI Learn. Aggiungere una manopola = aggiungere una riga qui + una nel pannello.
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>
#include "Chords.h"
#include "Engine.h"

namespace cp
{
struct FloatDef
{
    const char* id;
    const char* name;
    float EngineParams::* member;
};

struct ChoiceDef
{
    const char* id;
    const char* name;
    int EngineParams::* member;
    std::vector<juce::String> options;
};

inline const std::vector<FloatDef>& floatDefs()
{
    static const std::vector<FloatDef> defs = {
        { "vco1pw",     "Growl",  &EngineParams::vco1Pw },
        { "porta",      "Portamento",        &EngineParams::porta },
        { "vco2pitch",  "VCO2 Pitch",        &EngineParams::vco2Pitch },
        { "tune",       "Master Tune",       &EngineParams::tune },
        { "mixvco1",    "Mixer VCO1",        &EngineParams::mixVco1 },
        { "mixvco2",    "Mixer VCO2",        &EngineParams::mixVco2 },
        { "hpfcut",     "HPF Cutoff",        &EngineParams::hpfCut },
        { "hpfpeak",    "HPF Peak",          &EngineParams::hpfPeak },
        { "lpfcut",     "LPF Cutoff",        &EngineParams::lpfCut },
        { "lpfcut1",    "LPF Cutoff VCO1",   &EngineParams::lpfCut1 },
        { "lpfpeak1",   "LPF Peak VCO1",     &EngineParams::lpfPeak1 },
        { "lpfpeak",    "LPF Peak",          &EngineParams::lpfPeak },
        { "fmmg",       "Freq Mod MG",       &EngineParams::fmMg },
        { "fmeg1",      "Freq Mod EG1",      &EngineParams::fmEg1 },
        { "hpfmodmg",   "HPF Mod MG",        &EngineParams::hpfModMg },
        { "hpfmodeg2",  "HPF Mod EG2",       &EngineParams::hpfModEg2 },
        { "lpfmodmg",   "LPF Mod MG",        &EngineParams::lpfModMg },
        { "lpfmodeg2",  "LPF Mod EG2",       &EngineParams::lpfModEg2 },
        { "mgwave",     "MG Wave",           &EngineParams::mgWave },
        { "mgfreq",     "MG Frequency",      &EngineParams::mgFreq },
        { "eg1delay",   "EG1 Delay",         &EngineParams::eg1Delay },
        { "eg1attack",  "EG1 Attack",        &EngineParams::eg1Attack },
        { "eg1release", "EG1 Release",       &EngineParams::eg1Release },
        { "eg2attack",  "EG2 Attack",        &EngineParams::eg2Attack },
        { "eg2decay",   "EG2 Decay",         &EngineParams::eg2Decay },
        { "eg2sustain", "EG2 Sustain",       &EngineParams::eg2Sustain },
        { "eg2release", "EG2 Release",       &EngineParams::eg2Release },
        { "eg2attack1", "EG2 Attack VCO1",   &EngineParams::eg2Attack1 },
        { "eg2decay1",  "EG2 Decay VCO1",    &EngineParams::eg2Decay1 },
        { "eg2sustain1","EG2 Sustain VCO1",  &EngineParams::eg2Sustain1 },
        { "eg2release1","EG2 Release VCO1",  &EngineParams::eg2Release1 },
        { "volume",     "Volume",            &EngineParams::volume },
        { "delaytime",  "Delay Time",        &EngineParams::delayTime },
        { "delayfb",    "Delay Feedback",    &EngineParams::delayFb },
        { "delaywow",   "Delay Wow/Flutter", &EngineParams::delayWow },
        { "delaytone",  "Delay Tone",        &EngineParams::delayTone },
        { "delayamt",   "Delay Amount",      &EngineParams::delayAmt },
        { "arptempo",   "Arp Tempo",         &EngineParams::arpTempo },
        { "distdrive",  "Dist Drive",        &EngineParams::distDrive },
        { "disttone",   "Dist Tone",         &EngineParams::distTone },
        { "distlevel",  "Dist Level",        &EngineParams::distLevel },
        { "reverbdecay","Reverb Decay",      &EngineParams::reverbDecay },
        { "reverbdamp", "Reverb Damp",       &EngineParams::reverbDamp },
        { "reverbamt",  "Reverb Amount",     &EngineParams::reverbAmt },
        { "espfx",      "FX Master",         &EngineParams::espFx },
        { "vco2attack", "VCO2 Attack",       &EngineParams::vco2Attack },
        { "phaser",     "Phaser",             &EngineParams::phaser },
        { "growllevel", "Growl Level",        &EngineParams::growlLevel },
        { "kickpunch",  "Kick Punch",         &EngineParams::kickPunch },   // m131: Shift + VALUE col jack KICK LFO
    };
    return defs;
}

inline const std::vector<ChoiceDef>& choiceDefs()
{
    static const std::vector<ChoiceDef> defs = []
    {
    std::vector<juce::String> chordNames;
    for (auto& c : chordDefs()) chordNames.push_back (c.name);
    return std::vector<ChoiceDef> {
        { "vco1wave",  "VCO1 Wave",  &EngineParams::vco1Wave,  { "Triangle", "Saw", "Square", "Noise" } },
        { "vco1scale", "VCO1 Scale", &EngineParams::vco1Scale, { "32'", "16'", "8'", "4'" } },
        { "vco2wave",  "VCO2 Wave",  &EngineParams::vco2Wave,  { "Triangle", "Saw", "Square", "Ring" } },
        // Modifica rispetto all'originale: VCO2 scende fino a 32' (come VCO1), niente 2'.
        { "vco2scale", "VCO2 Scale", &EngineParams::vco2Scale, { "32'", "16'", "8'", "4'" } },
        { "disten",    "Distortion", &EngineParams::distOn,    { "Off", "On" } },
        { "esppage",   "ESP Page",  &EngineParams::espPage,   { "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12" } },
        // Accordi
        { "chordmode",   "Chord Mode",   &EngineParams::chordMode,   { "Off", "On" } },
        { "chordtype",   "Chord Type",   &EngineParams::chordType,   chordNames },
        { "chordspread", "Chord Spread", &EngineParams::chordSpread, { "1 oct", "2 oct", "3 oct", "4 oct" } },
        { "chordoct",    "Chord Octave", &EngineParams::chordOct,    { "-3", "-2", "-1", "0", "+1", "+2", "+3" } },
        // Arpeggiatore
        { "playmode",  "Play Mode",  &EngineParams::playMode,  { "Poly", "Arp", "Latch" } },
        { "arporder",  "Arp Order",  &EngineParams::arpOrder,  { "Pedal", "Pedal Walk", "Variant", "Phrase", "Up", "Down", "Up-Down", "Down-Up", "Up-Down Rpt", "Converge",
                                                                              "Diverge", "Thumb Up", "Pinky Up", "Skip", "Walk Pairs", "Octave Pulse", "Leapfrog",
                                                                              "Random", "Shuffle", "Cascade", "As Played", "Moroder" } },
        { "arpoct",    "Arp Octaves",&EngineParams::arpOct,    { "1", "2", "3", "4" } },
        { "arplen",    "Arp Length", &EngineParams::arpLen,   { "3", "4", "5", "6", "7", "8", "9", "10", "12", "16" } },
        { "arpseq",    "Arp Note Order", &EngineParams::arpSeq,
          { "As is", "Reverse", "Rotate 1", "Rotate 2", "Rotate 3", "Rotate 4", "Zigzag",
            "Shuffle A", "Shuffle B", "Shuffle C", "Shuffle D", "Random" } },
        { "arpshift",  "Arp Octave Shift", &EngineParams::arpShift, { "-3", "-2", "-1", "0", "+1", "+2", "+3" } },
        { "arpdiv",    "Arp Rate",   &EngineParams::arpDiv,    { "1/8", "1/16", "1/16T", "1/32" } },
        { "arpsync",   "Arp Sync",   &EngineParams::arpSync,   { "Free", "Host" } },
        { "arptarget", "Arp Target", &EngineParams::arpTarget, { "Both VCOs", "VCO2+Chord" } },
    };
    }();
    return defs;
}

inline int paramCount() { return (int) (floatDefs().size() + choiceDefs().size()); }

inline const char* paramId (int i)
{
    const int nf = (int) floatDefs().size();
    return i < nf ? floatDefs()[(size_t) i].id : choiceDefs()[(size_t) (i - nf)].id;
}

// indice del parametro a scelta (0..) dentro choiceDefs(), -1 se non esiste
inline int choiceIndex (const juce::String& id)
{
    const auto& cd = choiceDefs();
    for (size_t i = 0; i < cd.size(); ++i)
        if (id == cd[i].id)
            return (int) i;
    return -1;
}

inline int findParam (const juce::String& id)
{
    for (int i = 0; i < paramCount(); ++i)
        if (id == paramId (i))
            return i;
    return -1;
}

// numero di valori di un parametro a scelta, 0 per un parametro continuo
inline int paramSteps (int paramIdx)
{
    const int nf = (int) floatDefs().size();
    return paramIdx < nf ? 0 : (int) choiceDefs()[(size_t) (paramIdx - nf)].options.size();
}

} // namespace cp
