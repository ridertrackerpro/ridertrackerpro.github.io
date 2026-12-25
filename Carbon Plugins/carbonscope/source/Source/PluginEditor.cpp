#include "PluginEditor.h"
#include "BinaryData.h"

using namespace carbonscope;

namespace
{
    constexpr float kW = 2048.0f, kH = 768.0f;

    // Griglia LED misurata sul PNG: 32 colonne (passo 41.99), righe distribuite sulla stessa altezza dell'area LED
    constexpr float kCol0X = 174.5f, kColStep = (1476.2f - 174.5f) / 31.0f;
    constexpr float kRowBottomY = 612.7f, kRowTopY = 189.9f;
    constexpr float kLedRadius = 12.5f;
    inline float colX (int c) { return kCol0X + kColStep * (float) c; }
    inline float rowY (int r) { return kRowBottomY - (kRowBottomY - kRowTopY) * (float) r / (float) (kNumRows - 1); }

    // Colori per riga (dal basso): 8 verdi, 1 giallo, 3 rossi (descrizione del 2813 da Musicoff.com)
    inline int rowColourIndex (int r) { return r <= 7 ? 0 : (r == 8 ? 1 : 2); }

    // Spie in alto: 1, 2, 3 dB, AUTO
    constexpr float kLampX[4] = { 1685.7f, 1748.5f, 1811.3f, 1882.2f };
    constexpr float kLampY = 84.4f;

    const juce::Point<float> kKnobCentres[4] = { { 1670.2f, 245.9f }, { 1868.9f, 245.9f },
                                                 { 1670.3f, 464.1f }, { 1868.7f, 464.1f } };
    constexpr float kKnobHitRadius = 62.0f;

    // Posizioni del selettore: la lancetta punta le 6 etichette (angoli misurati sul pannello, gradi dalle ore 12)
    constexpr float kSelectorAngles[6] = { 57.0f, 73.0f, 92.0f, 110.0f, 125.0f, 136.0f };
    // Attenuatore: scala 0 .. -40 dB lungo l'arco -135..+135 gradi; le 4 posizioni (0,-10,-20,-30) cadono ogni 67.5 gradi
    constexpr float kAttAngles[4] = { -135.0f, -67.5f, 0.0f, 67.5f };

    // Mostra l'etichetta dB per ogni riga (valore del LED sulla scala attiva). Impostare a false per non mostrarle.
    constexpr bool kShowRowLabels = true;

    juce::Colour ledColour (int idx)
    {
        static const juce::Colour c[3] = { juce::Colour::fromRGB (70, 255, 10), juce::Colour::fromRGB (255, 250, 10),
                                           juce::Colour::fromRGB (236, 10, 6) };
        return c[idx];
    }

    juce::Image makeLed (juce::Colour base, bool lit, int px)
    {
        juce::Image img (juce::Image::ARGB, px, px, true);
        juce::Graphics g (img);
        const float c = (float) px * 0.5f, R = (float) px / 70.0f * kLedRadius;   // 70 unita' di progetto per sprite
        if (lit)
        {
            juce::ColourGradient glow (base.withAlpha (0.55f), c, c, base.withAlpha (0.0f), c + R * 2.4f, c, true);
            g.setGradientFill (glow); g.fillEllipse (c - R * 2.4f, c - R * 2.4f, R * 4.8f, R * 4.8f);
        }
        const juce::Colour body = lit ? base : base.withMultipliedBrightness (0.30f).withMultipliedSaturation (0.9f);
        juce::ColourGradient grad ((lit ? base.brighter (0.7f) : body.brighter (0.25f)), c - R * 0.3f, c - R * 0.35f,
                                   (lit ? base.darker (0.35f) : body.darker (0.7f)), c + R, c + R, true);
        g.setGradientFill (grad); g.fillEllipse (c - R, c - R, R * 2.0f, R * 2.0f);
        g.setColour (juce::Colours::black.withAlpha (0.55f)); g.drawEllipse (c - R, c - R, R * 2.0f, R * 2.0f, 1.2f * (float) px / 70.0f);
        g.setColour (juce::Colours::white.withAlpha (lit ? 0.55f : 0.14f));
        g.fillEllipse (c - R * 0.55f, c - R * 0.7f, R * 0.7f, R * 0.45f);
        return img;
    }

    juce::Font labelFont (float h, float hscale = 0.88f)
    {
        juce::Font f (juce::FontOptions (h, juce::Font::bold));
        f.setHorizontalScale (hscale);
        return f;
    }

    juce::String rowText (int value)
    {
        return value > 0 ? "+" + juce::String (value) : juce::String (value);
    }
}

// ============================================================================================
CarbonScopeEditor::CarbonScopeEditor (CarbonScopeProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    panel = juce::ImageCache::getFromMemory (BinaryData::panel_clean_png, BinaryData::panel_clean_pngSize);
    jassert (panel.isValid());

    const char* knobIds[4] = { ids::lineGain, ids::micGain, ids::atten, ids::selector };
    const void* spriteData[4] = { BinaryData::knob_line_png, BinaryData::knob_mic_png, BinaryData::knob_att_png, BinaryData::knob_sel_png };
    const int spriteSize[4] = { BinaryData::knob_line_pngSize, BinaryData::knob_mic_pngSize, BinaryData::knob_att_pngSize, BinaryData::knob_sel_pngSize };
    const KnobKind kinds[4] = { KnobKind::Gain, KnobKind::Gain, KnobKind::Attenuator, KnobKind::Selector };
    const int steps[4] = { 0, 0, 4, 6 };

    for (int i = 0; i < 4; ++i)
    {
        auto& k = knobs[(size_t) i];
        k.centre = kKnobCentres[i]; k.kind = kinds[i]; k.numSteps = steps[i];
        k.sprite = juce::ImageCache::getFromMemory (spriteData[i], spriteSize[i]);
        k.param = processor.apvts.getParameter (knobIds[i]);
        Knob* kp = &k;
        k.attachment = std::make_unique<juce::ParameterAttachment> (*k.param, [this, kp] (float v)
        {
            kp->norm = kp->param->convertTo0to1 (v);
            repaint();
        });
        k.attachment->sendInitialUpdate();
    }

    auto makeToggle = [this] (Toggle& t, const char* id, juce::Rectangle<float> area)
    {
        t.area = area; t.param = processor.apvts.getParameter (id);
        Toggle* tp = &t;
        t.attachment = std::make_unique<juce::ParameterAttachment> (*t.param, [this, tp] (float v) { tp->on = v > 0.5f; repaint(); });
        t.attachment->sendInitialUpdate();
    };
    // Aree dei tasti (coordinate di progetto)
    makeToggle (scaleBtn[0], ids::scaleSw1, { 1648.0f, 624.0f, 44.0f, 64.0f });
    makeToggle (scaleBtn[1], ids::scaleSw2, { 1697.0f, 624.0f, 44.0f, 64.0f });
    makeToggle (integBtn[0], ids::integSw1, { 1776.0f, 624.0f, 44.0f, 64.0f });
    makeToggle (integBtn[1], ids::integSw2, { 1824.0f, 624.0f, 44.0f, 64.0f });
    makeToggle (powerSw,      ids::power,    { 1576.0f, 612.0f, 46.0f, 78.0f });

    constrainer.setFixedAspectRatio ((double) kW / (double) kH);
    constrainer.setMinimumSize (512, 192);
    constrainer.setMaximumSize (4096, 1536);
    setConstrainer (&constrainer);
    setResizable (true, true);
    setSize (1280, 480);

    buildLedSprites();
    startTimerHz (60);
}

CarbonScopeEditor::~CarbonScopeEditor() { stopTimer(); }

void CarbonScopeEditor::buildLedSprites()
{
    for (int i = 0; i < 3; ++i)
    {
        ledLit[i]   = makeLed (ledColour (i), true, 140);
        ledUnlit[i] = makeLed (ledColour (i), false, 140);
    }
}

void CarbonScopeEditor::resized()
{
    scale = (float) getWidth() / kW;
    panelScaled = panel.rescaled (getWidth(), getHeight(), juce::Graphics::highResamplingQuality);
}

juce::Point<float> CarbonScopeEditor::toDesign (juce::Point<float> p) const { return p / scale; }

juce::Rectangle<int> CarbonScopeEditor::displayRegionInPixels() const
{
    return juce::Rectangle<float> (40.0f, 150.0f, 1500.0f, 540.0f).transformedBy (juce::AffineTransform::scale (scale)).getSmallestIntegerContainer();
}

// ---------------------------------------------------------------------------------- disegno
float CarbonScopeEditor::knobAngleDegrees (const Knob& k) const
{
    switch (k.kind)
    {
        case KnobKind::Gain:       return -135.0f + 270.0f * k.norm;
        case KnobKind::Attenuator: return kAttAngles[juce::jlimit (0, 3, (int) std::lround (k.norm * 3.0f))];
        case KnobKind::Selector:   return kSelectorAngles[juce::jlimit (0, 5, (int) std::lround (k.norm * 5.0f))];
    }
    return 0.0f;
}

void CarbonScopeEditor::drawDisplay (juce::Graphics& g)
{
    // etichette di colonna (posizione e testo come da manuale)
    // ogni etichetta viene stretta (solo se serve) per stare nella larghezza di una colonna, qualunque sia il font del sistema
    g.setColour (juce::Colour::fromRGB (232, 232, 228));
    for (int c = 0; c < kNumColumns; ++c)
    {
        juce::GlyphArrangement ga;
        ga.addLineOfText (labelFont (24.0f, 1.0f), kColumnLabels[c], 0.0f, 0.0f);
        const float natural = juce::jmax (1.0f, ga.getBoundingBox (0, -1, true).getWidth());
        const float hs = juce::jmin (0.86f, 0.86f * (kColStep - 4.0f) / (natural * 0.86f));
        g.setFont (labelFont (24.0f, hs));
        g.drawText (kColumnLabels[c], juce::Rectangle<float> (colX (c) - kColStep * 0.5f, 640.0f, kColStep, 32.0f), juce::Justification::centred, false);
    }

    // intestazione e scala dB a sinistra
    g.setFont (labelFont (27.0f, 0.95f));
    g.drawText ("dB", juce::Rectangle<float> (60.0f, 133.0f, 70.0f, 34.0f), juce::Justification::centred, false);

    const int si = lastFrame.scaleIndex;
    if (kShowRowLabels)
    {
        g.setFont (labelFont (24.0f, 0.9f));
        for (int r = 0; r < kNumRows; ++r)
        {
            const int value = kScales[si].lowestDb + r * kScales[si].dbPerLed;
            g.setColour (juce::Colour::fromRGB (232, 232, 228));
            g.drawText (rowText (value), juce::Rectangle<float> (50.0f, rowY (r) - 14.0f, 74.0f, 28.0f), juce::Justification::centredRight, false);
            g.fillRect (juce::Rectangle<float> (128.0f, rowY (r) - 1.2f, 14.0f, 2.4f));
        }
    }

    // LED
    const float spr = 70.0f;
    for (int c = 0; c < kNumColumns; ++c)
    {
        const int lit = powered ? ledCount ((double) lastFrame.levelDb[(size_t) c], si) : 0;
        for (int r = 0; r < kNumRows; ++r)
        {
            if (! powered) continue;
            const int ci = rowColourIndex (r);
            const auto& img = (r < lit) ? ledLit[ci] : ledUnlit[ci];
            g.drawImage (img, juce::Rectangle<float> (colX (c) - spr * 0.5f, rowY (r) - spr * 0.5f, spr, spr));
        }
    }
}

void CarbonScopeEditor::drawIndicators (juce::Graphics& g)
{
    const juce::Colour yellow = juce::Colour::fromRGB (253, 252, 10), green = juce::Colour::fromRGB (7, 242, 1);
    for (int i = 0; i < 4; ++i)
    {
        const bool lit = powered && (i < 3 ? (lastFrame.scaleIndex == i) : lastFrame.autoMode);
        const juce::Colour base = (i < 3) ? yellow : green;
        const float cx = kLampX[i], cy = kLampY, R = 8.3f;
        if (lit)
        {
            juce::ColourGradient glow (base.withAlpha (0.5f), cx, cy, base.withAlpha (0.0f), cx + 22.0f, cy, true);
            g.setGradientFill (glow); g.fillEllipse (cx - 22.0f, cy - 22.0f, 44.0f, 44.0f);
        }
        const juce::Colour body = lit ? base : base.withMultipliedBrightness (0.28f);
        juce::ColourGradient grad (lit ? base.brighter (0.6f) : body.brighter (0.2f), cx - 2.5f, cy - 3.0f,
                                   lit ? base.darker (0.3f) : body.darker (0.7f), cx + R, cy + R, true);
        g.setGradientFill (grad); g.fillEllipse (cx - R, cy - R, R * 2.0f, R * 2.0f);
        g.setColour (juce::Colours::black.withAlpha (0.6f)); g.drawEllipse (cx - R, cy - R, R * 2.0f, R * 2.0f, 1.2f);
    }
}

void CarbonScopeEditor::paint (juce::Graphics& g)
{
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImageAt (panelScaled, 0, 0);

    g.saveState();
    g.addTransform (juce::AffineTransform::scale (scale));

    drawDisplay (g);
    drawIndicators (g);

    // manopole: lo sprite circolare ruota, le tacche del pannello restano ferme
    for (auto& k : knobs)
    {
        const auto t = juce::AffineTransform::translation (-64.0f, -64.0f)
                           .rotated (juce::degreesToRadians (knobAngleDegrees (k)))
                           .translated (k.centre.x, k.centre.y);
        g.drawImageTransformed (k.sprite, t, false);
    }

    // tasti premuti: incavo scuro sopra il rilievo disegnato nel pannello
    auto drawPressed = [&g] (const Toggle& t)
    {
        if (! t.on) return;
        auto r = t.area.reduced (5.0f, 5.0f);
        g.setColour (juce::Colours::black.withAlpha (0.34f));
        g.fillRoundedRectangle (r, 5.0f);
        juce::ColourGradient sh (juce::Colours::black.withAlpha (0.55f), r.getX(), r.getY(),
                                 juce::Colours::black.withAlpha (0.0f), r.getX(), r.getY() + 22.0f, false);
        g.setGradientFill (sh); g.fillRoundedRectangle (r, 5.0f);
    };
    for (auto& t : scaleBtn) drawPressed (t);
    for (auto& t : integBtn) drawPressed (t);

    // interruttore ON/OFF: spento = parte rossa illuminata oscurata
    if (! powerSw.on)
    {
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.fillRoundedRectangle (juce::Rectangle<float> (1583.0f, 620.0f, 34.0f, 34.0f), 4.0f);
    }
    // spia power
    {
        const float cx = 1920.5f, cy = 615.0f, R = 12.0f;
        const juce::Colour red = juce::Colour::fromRGB (255, 20, 12);
        if (powerSw.on)
        {
            juce::ColourGradient glow (red.withAlpha (0.45f), cx, cy, red.withAlpha (0.0f), cx + 30.0f, cy, true);
            g.setGradientFill (glow); g.fillEllipse (cx - 30.0f, cy - 30.0f, 60.0f, 60.0f);
        }
        juce::ColourGradient grad (powerSw.on ? red.brighter (0.6f) : juce::Colour::fromRGB (70, 8, 6), cx - 3.5f, cy - 4.0f,
                                   powerSw.on ? red.darker (0.4f) : juce::Colour::fromRGB (28, 3, 3), cx + R, cy + R, true);
        g.setGradientFill (grad); g.fillEllipse (cx - R, cy - R, R * 2.0f, R * 2.0f);
        g.setColour (juce::Colours::black.withAlpha (0.5f)); g.drawEllipse (cx - R, cy - R, R * 2.0f, R * 2.0f, 1.5f);
    }
    g.restoreState();
}

void CarbonScopeEditor::timerCallback()
{
    auto& d = processor.display;
    Frame f;
    for (int c = 0; c < kNumColumns; ++c) f.levelDb[(size_t) c] = d.levelDb[(size_t) c].load (std::memory_order_relaxed);
    f.scaleIndex = d.scaleIndex.load();
    f.autoMode = d.autoMode.load();
    const bool p = d.powered.load();

    bool changed = (p != powered) || f.scaleIndex != lastFrame.scaleIndex || f.autoMode != lastFrame.autoMode;
    if (! changed)
        for (int c = 0; c < kNumColumns; ++c)
            if (ledCount ((double) f.levelDb[(size_t) c], f.scaleIndex) != ledCount ((double) lastFrame.levelDb[(size_t) c], f.scaleIndex))
            { changed = true; break; }

    lastFrame = f; powered = p;
    if (changed) repaint();      // ridisegno solo se un LED cambia
}

// ---------------------------------------------------------------------------------- interazione
void CarbonScopeEditor::setKnobNorm (Knob& k, float newNorm, bool asPartOfGesture)
{
    newNorm = juce::jlimit (0.0f, 1.0f, newNorm);
    if (k.numSteps > 0)
        newNorm = std::round (newNorm * (float) (k.numSteps - 1)) / (float) (k.numSteps - 1);
    const float denorm = k.param->convertFrom0to1 (newNorm);
    if (asPartOfGesture) k.attachment->setValueAsPartOfGesture (denorm);
    else                 k.attachment->setValueAsCompleteGesture (denorm);
}

void CarbonScopeEditor::mouseDown (const juce::MouseEvent& e)
{
    const auto p = toDesign (e.position);
    activeKnob = -1;
    for (int i = 0; i < 4; ++i)
        if (p.getDistanceFrom (knobs[(size_t) i].centre) <= kKnobHitRadius)
        {
            activeKnob = i;
            auto& k = knobs[(size_t) i];
            k.dragStartNorm = k.norm; k.dragStartY = e.position.y;
            k.attachment->beginGesture();
            return;
        }
    for (auto* t : { &scaleBtn[0], &scaleBtn[1], &integBtn[0], &integBtn[1], &powerSw })
        if (t->area.contains (p)) { t->attachment->setValueAsCompleteGesture (t->on ? 0.0f : 1.0f); return; }
}

void CarbonScopeEditor::mouseDrag (const juce::MouseEvent& e)
{
    if (activeKnob < 0) return;
    auto& k = knobs[(size_t) activeKnob];
    const float pxPerFullRange = 220.0f * scale * (e.mods.isShiftDown() ? 4.0f : 1.0f);
    setKnobNorm (k, k.dragStartNorm + (k.dragStartY - e.position.y) / pxPerFullRange, true);
}

void CarbonScopeEditor::mouseUp (const juce::MouseEvent&)
{
    if (activeKnob >= 0) knobs[(size_t) activeKnob].attachment->endGesture();
    activeKnob = -1;
}

void CarbonScopeEditor::mouseDoubleClick (const juce::MouseEvent& e)
{
    const auto p = toDesign (e.position);
    for (auto& k : knobs)
        if (p.getDistanceFrom (k.centre) <= kKnobHitRadius)
        {
            k.attachment->setValueAsCompleteGesture (k.param->convertFrom0to1 (k.param->getDefaultValue()));
            return;
        }
}

void CarbonScopeEditor::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    const auto p = toDesign (e.position);
    for (auto& k : knobs)
        if (p.getDistanceFrom (k.centre) <= kKnobHitRadius)
        {
            const float dir = (w.deltaY > 0 ? 1.0f : -1.0f) * (w.isReversed ? -1.0f : 1.0f);
            const float stepSize = k.numSteps > 0 ? 1.0f / (float) (k.numSteps - 1) : 0.02f;
            setKnobNorm (k, k.norm + dir * stepSize, false);
            return;
        }
}
