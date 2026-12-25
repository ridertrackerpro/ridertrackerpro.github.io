#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

class MidiOutWindow;
class DrumsPage;

// Interfaccia minima: solo il logo PolyCarbon e la barra dei preset. Tutto il resto si controlla dal Korg
// (e i parametri restano visibili/automatizzabili dall'host). La versione con pannello completo e' nello zip m53.
class CarboneEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit CarboneEditor (CarboneProcessor&);
    ~CarboneEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override {}
    void mouseDown (const juce::MouseEvent&) override;   // bandierine IT / EN
    void paintOverChildren (juce::Graphics&) override;   // schema dei jack del preset

private:
    void timerCallback() override;
    void refreshPresets (const juce::String& select);
    void stepPreset (int dir);
    void askPresetName();
    void applyLang();   // nomi delle schede nella lingua scelta

    CarboneProcessor& proc;
    juce::TextButton midiBtn { "MIDI OUT" };
    std::unique_ptr<MidiOutWindow> midiWin;
    juce::TextButton presetPrev { "<" }, presetNext { ">" }, presetSave { "SAVE" }, presetSaveAs { "SAVE AS" }, presetDel { "DEL" };
    juce::ComboBox presetBox;
    juce::TextButton tabBtn[8];   // 7 = PATCHES (a fianco di SPIE E BIP)
    std::unique_ptr<DrumsPage> drumsPage;
    int tab = 0;
    juce::String ovName, ovState; int ovNum = 0; bool ovShow = false;
    std::array<bool, cp::kNumJacks> ovOn {};
    std::array<bool, cp::kNumJacks> patOn {}; juce::String patName;   // m211: scheda PATCHES (cavi del preset in uso, sempre visibile)
    void drawPatches (juce::Graphics& g, int x0, int y0, int pw, int ph, const juce::String& head, const juce::String& sub, const std::array<bool, cp::kNumJacks>& on);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CarboneEditor)
};
