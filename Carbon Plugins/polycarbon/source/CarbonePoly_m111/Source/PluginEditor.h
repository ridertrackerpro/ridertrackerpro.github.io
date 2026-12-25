#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

class MidiOutWindow;

// Interfaccia minima: solo il logo PolyCarbon e la barra dei preset. Tutto il resto si controlla dal Korg
// (e i parametri restano visibili/automatizzabili dall'host). La versione con pannello completo e' nello zip m53.
class CarboneEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit CarboneEditor (CarboneProcessor&);
    ~CarboneEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override {}

private:
    void timerCallback() override;
    void refreshPresets (const juce::String& select);
    void stepPreset (int dir);
    void askPresetName();

    CarboneProcessor& proc;
    juce::TextButton midiBtn { "MIDI OUT" };
    std::unique_ptr<MidiOutWindow> midiWin;
    juce::TextButton presetPrev { "<" }, presetNext { ">" }, presetSave { "SAVE" }, presetSaveAs { "SAVE AS" }, presetDel { "DEL" };
    juce::ComboBox presetBox;
    juce::TextButton tabBtn[6];
    int tab = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CarboneEditor)
};
