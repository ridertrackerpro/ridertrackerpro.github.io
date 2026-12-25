#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

// Pannello CarbonScope: coordinate di progetto 2048 x 768 (misurate sul PNG fornito), scalabili.
// Il pannello (PNG) e' usato com'e'; vengono ridisegnati in codice solo: area LED (32 x 12), etichette
// di colonna e scala dB, le 4 spie in alto, la rotazione delle manopole, lo stato dei tasti e il led power.
class CarbonScopeEditor : public juce::AudioProcessorEditor,
                          private juce::Timer
{
public:
    explicit CarbonScopeEditor (CarbonScopeProcessor&);
    ~CarbonScopeEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

    // usato dal tool di verifica per disegnare senza timer
    void renderForSnapshot() { timerCallback(); stopTimer(); }

private:
    enum class KnobKind { Gain, Attenuator, Selector };
    struct Knob
    {
        juce::Point<float> centre;
        KnobKind kind;
        juce::Image sprite;
        juce::RangedAudioParameter* param = nullptr;
        std::unique_ptr<juce::ParameterAttachment> attachment;
        float norm = 0.5f;
        int numSteps = 0;       // 0 = continua
        float dragStartNorm = 0, dragStartY = 0;
    };
    struct Toggle
    {
        juce::Rectangle<float> area;
        juce::RangedAudioParameter* param = nullptr;
        std::unique_ptr<juce::ParameterAttachment> attachment;
        bool on = false;
    };

    void timerCallback() override;
    void buildLedSprites();
    float knobAngleDegrees (const Knob&) const;
    void drawDisplay (juce::Graphics&);
    void drawIndicators (juce::Graphics&);
    void setKnobNorm (Knob&, float newNorm, bool asPartOfGesture);
    juce::Point<float> toDesign (juce::Point<float> p) const;
    juce::Rectangle<int> displayRegionInPixels() const;

    CarbonScopeProcessor& processor;
    juce::ComponentBoundsConstrainer constrainer;

    juce::Image panel, panelScaled;
    juce::Image ledLit[3], ledUnlit[3];     // 0 = verde, 1 = giallo, 2 = rosso
    std::array<Knob, 4> knobs;              // line, mic, attenuator, selector
    Toggle scaleBtn[2], integBtn[2], powerSw;

    carbonscope::Frame lastFrame;           // copia locale letta dal processore
    bool powered = true;
    int activeKnob = -1;
    float scale = 0.5f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CarbonScopeEditor)
};
