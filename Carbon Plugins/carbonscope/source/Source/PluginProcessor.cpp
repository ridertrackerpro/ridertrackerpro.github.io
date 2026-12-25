#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace carbonscope;

static juce::String gainText (float p)
{
    const double db = knobToGainDb (p);
    if (db < -200.0) return "-inf dB";
    return juce::String (db, 1) + " dB";
}

juce::AudioProcessorValueTreeState::ParameterLayout CarbonScopeProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    auto gainAttr = AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return gainText (v); });
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ids::lineGain, 1 }, "Line Gain",  NormalisableRange<float> (0.0f, 1.0f), 0.5f, gainAttr));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ids::micGain,  1 }, "Micro Gain", NormalisableRange<float> (0.0f, 1.0f), 0.5f, gainAttr));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ids::atten, 1 }, "Inputs Attenuator",
                                                        StringArray { "0 dB", "-10 dB", "-20 dB", "-30 dB" }, 0));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ids::selector, 1 }, "Inputs Selector",
                                                        StringArray { "Micro", "Pink Noise", "Line L", "Line R", "Line L+R", "Line L-R" }, 4));

    // Tasti a incastro (tabelle del manuale). Predefiniti: scala AUTO, integrazione FAST+ [SCELTA di avvio]
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { ids::scaleSw1, 1 }, "LED Scale Switch 1", true));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { ids::scaleSw2, 1 }, "LED Scale Switch 2", true));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { ids::integSw1, 1 }, "Integration Switch 1", true));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { ids::integSw2, 1 }, "Integration Switch 2", true));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { ids::power, 1 }, "Power", true));

    // Impostazioni interne CarbonScope (scelte progettuali, non presenti sul pannello originale)
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ids::detector, 1 }, "Detector (RMS/Peak)",
                                                        StringArray { "RMS", "Peak" }, 0));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ids::refDbfs, 1 }, "Reference 0 dB (dBFS)",
                                                        NormalisableRange<float> (-60.0f, 0.0f, 0.1f), -18.0f));
    return layout;
}

CarbonScopeProcessor::CarbonScopeProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "CarbonScopeState", createLayout())
{
    pLineGain = apvts.getRawParameterValue (ids::lineGain);
    pMicGain  = apvts.getRawParameterValue (ids::micGain);
    pAtten    = apvts.getRawParameterValue (ids::atten);
    pSelector = apvts.getRawParameterValue (ids::selector);
    pScale1   = apvts.getRawParameterValue (ids::scaleSw1);
    pScale2   = apvts.getRawParameterValue (ids::scaleSw2);
    pInteg1   = apvts.getRawParameterValue (ids::integSw1);
    pInteg2   = apvts.getRawParameterValue (ids::integSw2);
    pPower    = apvts.getRawParameterValue (ids::power);
    pDetector = apvts.getRawParameterValue (ids::detector);
    pRef      = apvts.getRawParameterValue (ids::refDbfs);
}

bool CarbonScopeProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    return in == out && (in == juce::AudioChannelSet::stereo() || in == juce::AudioChannelSet::mono());
}

void CarbonScopeProcessor::prepareToPlay (double sampleRate, int)
{
    if (sampleRate != currentSampleRate)
    {
        engine.prepare (sampleRate);
        currentSampleRate = sampleRate;
    }
    else engine.reset();
    wasPowered = true;
}

void CarbonScopeProcessor::publish (const Frame& f)
{
    for (int c = 0; c < kNumColumns; ++c) display.levelDb[(size_t) c].store (f.levelDb[(size_t) c], std::memory_order_relaxed);
    display.scaleIndex.store (f.scaleIndex);
    display.autoMode.store (f.autoMode);
}

void CarbonScopeProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const bool powered = pPower->load() > 0.5f;

    if (! powered)
    {
        if (wasPowered) { engine.reset(); publish (Frame()); display.powered.store (false); }
        wasPowered = false;
        return;                                  // l'audio passa inalterato
    }
    if (! wasPowered) { engine.reset(); wasPowered = true; }
    display.powered.store (true);

    engine.setSource ((Source) juce::jlimit (0, 5, (int) std::lround (pSelector->load())));
    engine.setLineGainDb (knobToGainDb (pLineGain->load()));
    engine.setMicGainDb  (knobToGainDb (pMicGain->load()));
    engine.setAttenuatorDb (-attenuatorDb ((int) std::lround (pAtten->load())));
    engine.setDetector (pDetector->load() > 0.5f ? Detector::Peak : Detector::RMS);
    engine.setReferenceDbfs (pRef->load());
    engine.setScaleSwitches (pScale1->load() > 0.5f, pScale2->load() > 0.5f);
    engine.setIntegrationSwitches (pInteg1->load() > 0.5f, pInteg2->load() > 0.5f);

    const float* l = buffer.getReadPointer (0);
    const float* r = buffer.getNumChannels() > 1 ? buffer.getReadPointer (1) : l;
    engine.process (l, r, n);                    // analizzatore: l'audio non viene modificato
    publish (engine.getFrame());
}

juce::AudioProcessorEditor* CarbonScopeProcessor::createEditor() { return new CarbonScopeEditor (*this); }

void CarbonScopeProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, destData);
}

void CarbonScopeProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType())) apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new CarbonScopeProcessor(); }
