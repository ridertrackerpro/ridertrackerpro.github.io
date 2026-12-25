#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>
#include <vector>
#include "Arp.h"
#include "Chords.h"
#include "Engine.h"
#include "MidiMonitor.h"
#include "Reverb.h"
#include "ParamList.h"

class CarboneProcessor : public juce::AudioProcessor
{
public:
    CarboneProcessor();
    ~CarboneProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "PolyCarbon"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 12.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    // ---- MIDI Learn (ogni manopola) ----
    void startLearn (int paramIndex) { learnIndex.store (paramIndex); }
    void cancelLearn() { learnIndex.store (-1); }
    int getCCForParam (int paramIndex) const;
    void clearMapping (int paramIndex);
    juce::RangedAudioParameter* getParamObject (int paramIndex) const { return paramObjs[(size_t) paramIndex]; }

    // ---- monitor MIDI (tutto cio' che arriva, prima di qualsiasi altra elaborazione) ----
    cp::MidiLog midiLog;
    juce::MidiKeyboardState keyboardState; // tastiera sullo schermo del plugin

    std::atomic<int> learnIndex { -1 };
    int lastPressure = 0;
    std::atomic<int> voicesActive { 0 };

    int arpSourceCount() const { return arpSource.n; } // note che l'arpeggio sta usando

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void refreshChoices();
    void updateEngineParams();
    void handleCC (int cc, int value);
    void logMidi (const juce::MidiMessage&);

    // ---- gioco: poly / accordi / arpeggio / latch ----
    void resetPerformance();
    void keyDown (int key, float velocity, juce::int64 timeSamples);
    void keyUp (int key);
    void releaseOrgan();
    void refreshArpSource();
    cp::NoteList<8> chordFor (int key) const;

    static constexpr int kArpTag = 200;

    cp::SynthEngine engine;
    cp::Reverb reverb;
    cp::EngineParams params;

    std::vector<std::atomic<float>*> rawFloat, rawChoice;
    std::vector<juce::RangedAudioParameter*> paramObjs; // ordine = cp::paramId(i)
    std::vector<float> smoothed;
    float smoothK = 0.05f;
    float fxK = 0.01f, fxSlow = -1.0f; // master effetti: scorrimento lento (circa 0,35 s)
    double sampleRate = 44100.0;

    std::array<std::atomic<int>, 128> ccToParam;

    // stato di gioco
    cp::ArpRunner arp;
    std::vector<cp::ArpRunner::Event> arpEvents;
    cp::NoteList<16> heldKeys, latchSet, organKeys;
    cp::NoteList<16> arpSource;
    std::array<cp::NoteList<8>, 128> keyNotes; // note generate da ogni tasto (modo poly)
    std::array<int, 128> keyTag {};
    int lastPlayMode = 0;
    int lastLiveSig = -1;
    void rebuildOrgan();
    int patternDegrees = 0;      // note (gradi) del disegno dell'arpeggio, fissate dal primo accordo
    bool patternLocked = false;  // true dopo il primo accordo: i nuovi accordi riusano lo stesso disegno
    juce::int64 sampleClock = 0, lastKeyDownTime = -1000000;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CarboneProcessor)
};
