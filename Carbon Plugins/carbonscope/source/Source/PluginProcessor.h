#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>
#include "Engine/CarbonScopeEngine.h"

namespace ids
{
    inline constexpr const char* lineGain  = "line_gain";
    inline constexpr const char* micGain   = "mic_gain";
    inline constexpr const char* atten     = "attenuator";
    inline constexpr const char* selector  = "selector";
    inline constexpr const char* scaleSw1  = "scale_sw1";
    inline constexpr const char* scaleSw2  = "scale_sw2";
    inline constexpr const char* integSw1  = "integ_sw1";
    inline constexpr const char* integSw2  = "integ_sw2";
    inline constexpr const char* power     = "power";
    // Impostazioni interne (NON hanno controlli sul pannello; si raggiungono dalla lista parametri dell'host)
    inline constexpr const char* detector  = "detector";
    inline constexpr const char* refDbfs   = "ref_dbfs";
}

class CarbonScopeProcessor : public juce::AudioProcessor
{
public:
    CarbonScopeProcessor();
    ~CarbonScopeProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "CarbonScope"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    // Stato di visualizzazione letto dall'editor (thread GUI)
    struct DisplayState
    {
        std::array<std::atomic<float>, carbonscope::kNumColumns> levelDb;
        std::atomic<int> scaleIndex { 0 };
        std::atomic<bool> autoMode { true };
        std::atomic<bool> powered { true };
        DisplayState() { for (auto& l : levelDb) l.store (-200.0f); }
    } display;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void publish (const carbonscope::Frame& f);

    carbonscope::Engine engine;
    double currentSampleRate = 0.0;
    bool wasPowered = true;

    std::atomic<float> *pLineGain, *pMicGain, *pAtten, *pSelector, *pScale1, *pScale2,
                       *pInteg1, *pInteg2, *pPower, *pDetector, *pRef;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CarbonScopeProcessor)
};
