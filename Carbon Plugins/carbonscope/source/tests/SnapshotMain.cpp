// Strumento di verifica: renderizza l'editor in un PNG con segnale sintetico (senza host, senza finestra).
// Uso: CarbonScopeSnapshot <out.png> <scena> [larghezza]   scene: pink | sine | hold | off | m1 | m3
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include <cmath>

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const juce::String out = argc > 1 ? argv[1] : "snapshot.png", scene = argc > 2 ? argv[2] : "pink";
    const int width = argc > 3 ? juce::String (argv[3]).getIntValue() : 2048;

    CarbonScopeProcessor proc;
    proc.setPlayConfigDetails (2, 2, 48000.0, 512);
    proc.prepareToPlay (48000.0, 512);
    auto set = [&] (const char* id, float v) { auto* p = proc.apvts.getParameter (id); p->setValueNotifyingHost (p->convertTo0to1 (v)); };

    if (scene == "pink") { set (ids::selector, 1); set (ids::scaleSw1, 0); set (ids::scaleSw2, 0); }
    if (scene == "sine" || scene == "hold" || scene == "m1" || scene == "m3") { set (ids::selector, 4); }
    if (scene == "m1") { set (ids::scaleSw1, 0); set (ids::scaleSw2, 0); }
    if (scene == "m3") { set (ids::scaleSw1, 1); set (ids::scaleSw2, 0); }
    if (scene == "off") set (ids::power, 0);
    if (scene == "hold") { set (ids::integSw1, 0); set (ids::integSw2, 0); }

    juce::AudioBuffer<float> buf (2, 512); juce::MidiBuffer midi;
    juce::Random rnd (7);
    double ph[4] = { 0, 0, 0, 0 };
    const double fr[4] = { 100.0, 1000.0, 3150.0, 10000.0 }, am[4] = { 0.08, 0.1, 0.06, 0.02 };
    for (int b = 0; b < 48000 * 6 / 512; ++b)
    {
        for (int i = 0; i < 512; ++i)
        {
            double s = 0;
            for (int k = 0; k < 4; ++k) { s += am[k] * std::sin (ph[k]); ph[k] += 2.0 * juce::MathConstants<double>::pi * fr[k] / 48000.0; }
            s += 0.01 * (rnd.nextFloat() * 2.0f - 1.0f);
            buf.setSample (0, i, (float) s); buf.setSample (1, i, (float) s);
        }
        proc.processBlock (buf, midi);
    }
    std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
    ed->setSize (width, width * 768 / 2048);
    if (auto* e = dynamic_cast<CarbonScopeEditor*> (ed.get())) e->renderForSnapshot();
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
    juce::File f (juce::File::getCurrentWorkingDirectory().getChildFile (out));
    f.deleteFile();
    juce::FileOutputStream os (f);
    juce::PNGImageFormat().writeImageToStream (img, os);
    return 0;
}
