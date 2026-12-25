#include "PluginEditor.h"
#include <vector>

namespace
{
const juce::Colour kTextHi (0xfff4f1e8), kTextLo (0xffdcd8cb);

// m112: lingua della finestra (0 = italiano, 1 = inglese), ricordata in un file accanto ai dati dell'utente
int gLang = -1;
juce::File langFile() { return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("PolyCarbon").getChildFile ("lang.txt"); }
void loadLang()
{
    if (gLang >= 0) return;
    gLang = 0;
    const auto f = langFile();
    if (f.existsAsFile() && f.loadFileAsString().trim().startsWithIgnoreCase ("en")) gLang = 1;
}
void saveLang()
{
    const auto f = langFile();
    f.getParentDirectory().createDirectory();
    f.replaceWithText (gLang == 1 ? "en" : "it");
}
const char* tr (const char* it, const char* en) { return gLang == 1 ? en : it; }

// bandierine nella barra in alto: 0 = Italia, 1 = Regno Unito
juce::Rectangle<int> flagRect (int i, int barRight, int barY) { return { barRight - 72 + i * 36, barY + 8, 30, 20 }; }

void drawFlag (juce::Graphics& g, juce::Rectangle<int> r, int which, bool selected)
{
    juce::Graphics::ScopedSaveState ss (g);
    g.reduceClipRegion (r);
    if (which == 0)
    {
        const int w = r.getWidth() / 3;
        g.setColour (juce::Colour (0xff009246)); g.fillRect (r.getX(), r.getY(), w, r.getHeight());
        g.setColour (juce::Colours::white);      g.fillRect (r.getX() + w, r.getY(), w, r.getHeight());
        g.setColour (juce::Colour (0xffce2b37)); g.fillRect (r.getX() + 2 * w, r.getY(), r.getWidth() - 2 * w, r.getHeight());
    }
    else
    {
        const auto f = r.toFloat();
        g.setColour (juce::Colour (0xff012169)); g.fillRect (f);
        g.setColour (juce::Colours::white);
        g.drawLine (f.getX(), f.getY(), f.getRight(), f.getBottom(), 4.0f);
        g.drawLine (f.getX(), f.getBottom(), f.getRight(), f.getY(), 4.0f);
        g.setColour (juce::Colour (0xffc8102e));
        g.drawLine (f.getX(), f.getY(), f.getRight(), f.getBottom(), 1.5f);
        g.drawLine (f.getX(), f.getBottom(), f.getRight(), f.getY(), 1.5f);
        g.setColour (juce::Colours::white);
        g.fillRect (f.getX(), f.getCentreY() - 3.5f, f.getWidth(), 7.0f);
        g.fillRect (f.getCentreX() - 3.5f, f.getY(), 7.0f, f.getHeight());
        g.setColour (juce::Colour (0xffc8102e));
        g.fillRect (f.getX(), f.getCentreY() - 2.0f, f.getWidth(), 4.0f);
        g.fillRect (f.getCentreX() - 2.0f, f.getY(), 4.0f, f.getHeight());
    }
    g.setColour (selected ? juce::Colour (0xffe8b04a) : juce::Colour (0xff77766f));
    g.drawRect (r, selected ? 2 : 1);
}
}


// Pannello MIDI OUT: sceglie dove mandare le note (porta + canale) e il clock. Si apre dal pulsante accanto ai preset.
class MidiOutPanel : public juce::Component, private juce::Timer
{
public:
    explicit MidiOutPanel (CarboneProcessor& p) : proc (p)
    {
        static const char* labels[cp::MidiOut::kNumSrc] = { "LIVE NOTES", "ARPEGGIO", "SEQUENCER", "SPLIT BASS", "CLOCK + START/STOP", "SERUM 1", "SERUM 2", "SERUM 3", "SERUM 4", "SERUM 5", "SERUM 6", "SERUM 7" };
        for (int i = 0; i < cp::MidiOut::kNumSrc; ++i)
        {
            auto& r = row[i];
            r.name.setText (labels[i], juce::dontSendNotification);
            r.name.setColour (juce::Label::textColourId, kTextHi);
            r.name.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
            r.on.setButtonText ("ON");
            r.on.setColour (juce::ToggleButton::textColourId, kTextHi);
            r.status.setColour (juce::Label::textColourId, kTextLo);
            r.status.setFont (juce::Font (juce::FontOptions (11.0f)));
            for (int c = 1; c <= 16; ++c) r.ch.addItem (juce::String (c), c);
            addAndMakeVisible (r.name); addAndMakeVisible (r.on); addAndMakeVisible (r.dev); addAndMakeVisible (r.status);
            if (i != cp::MidiOut::Clock) addAndMakeVisible (r.ch);
            r.on.onClick = [this, i] { apply (i); };
            r.dev.onChange = [this, i] { apply (i); };
            r.ch.onChange = [this, i] { apply (i); };
        }
        refreshBtn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff2a2e35));
        refreshBtn.setColour (juce::TextButton::textColourOffId, kTextHi);
        refreshBtn.onClick = [this] { proc.midiOut.reopenPorts(); fillDevices(); };
        addAndMakeVisible (refreshBtn);
        delayLbl.setText ("DELAY (ms)", juce::dontSendNotification);
        delayLbl.setColour (juce::Label::textColourId, kTextHi);
        delaySl.setRange (0.0, 300.0, 1.0);
        delaySl.setValue (proc.midiOut.getExtraMs(), juce::dontSendNotification);
        delaySl.setSliderStyle (juce::Slider::LinearHorizontal);
        delaySl.setTextBoxStyle (juce::Slider::TextBoxRight, false, 50, 22);
        delaySl.onValueChange = [this] { proc.midiOut.setExtraMs ((int) delaySl.getValue()); proc.midiOut.save(); };
        addAndMakeVisible (delayLbl); addAndMakeVisible (delaySl);
        note.setText ("Mod wheel and sustain follow LIVE NOTES. BUSY = another program has the port open. DELAY: raise it until the external synth lines up with PolyCarbon.", juce::dontSendNotification);
        note.setColour (juce::Label::textColourId, kTextLo);
        note.setFont (juce::Font (juce::FontOptions (11.0f)));
        addAndMakeVisible (note);
        setSize (640, 16 + 32 * cp::MidiOut::kNumSrc + 84);   // m222: 12 righe (LIVE, ARP, SEQ, BASS, CLOCK, SERUM 1..7) dentro la finestra
        fillDevices();
        startTimerHz (4);
    }

    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff1b1b1a)); }

    void resized() override
    {
        int y = 16;
        for (int i = 0; i < cp::MidiOut::kNumSrc; ++i)
        {
            auto& r = row[i];
            r.name.setBounds (14, y, 150, 28);
            r.on.setBounds (166, y, 52, 28);
            r.dev.setBounds (222, y, 250, 28);
            r.ch.setBounds (478, y, 56, 28);
            r.status.setBounds (540, y, 90, 28);
            y += 32;
        }
        refreshBtn.setBounds (14, y + 6, 100, 26);
        delayLbl.setBounds (130, y + 6, 80, 26);
        delaySl.setBounds (214, y + 6, 300, 26);
        note.setBounds (14, y + 38, 616, 26);
    }

private:
    struct Row
    {
        juce::Label name, status;
        juce::ToggleButton on;
        juce::ComboBox dev, ch;
    };

    void fillDevices()
    {
        devs = cp::MidiOut::devices();
        for (int i = 0; i < cp::MidiOut::kNumSrc; ++i)
        {
            auto& r = row[i];
            const auto route = proc.midiOut.getRoute (i);
            r.dev.clear (juce::dontSendNotification);
            r.dev.addItem ("- none -", 1);
            int sel = 1;
            for (int d = 0; d < devs.size(); ++d)
            {
                r.dev.addItem (devs[d].name, d + 2);
                if (route.id.isNotEmpty() && (devs[d].identifier == route.id || (sel == 1 && devs[d].name == route.name))) sel = d + 2;
            }
            if (route.id.isNotEmpty() && sel == 1)
            {
                r.dev.addItem (route.name + " (not found)", 1000);
                sel = 1000;
            }
            r.dev.setSelectedId (sel, juce::dontSendNotification);
            r.ch.setSelectedId (route.channel, juce::dontSendNotification);
            r.on.setToggleState (route.on, juce::dontSendNotification);
        }
    }

    void apply (int i)
    {
        auto& r = row[i];
        cp::MidiOut::Route route = proc.midiOut.getRoute (i);
        const int id = r.dev.getSelectedId();
        if (id >= 2 && id < 1000 && id - 2 < devs.size())
        {
            route.id = devs[id - 2].identifier;
            route.name = devs[id - 2].name;
        }
        else if (id == 1)
        {
            route.id.clear(); route.name.clear();
        }
        route.channel = juce::jlimit (1, 16, r.ch.getSelectedId() > 0 ? r.ch.getSelectedId() : route.channel);
        route.on = r.on.getToggleState();
        proc.midiOut.setRoute (i, route);
        proc.midiOut.save();
    }

    void timerCallback() override
    {
        for (int i = 0; i < cp::MidiOut::kNumSrc; ++i)
        {
            const int st = proc.midiOut.status (i);
            const auto route = proc.midiOut.getRoute (i);
            row[i].status.setText (! route.on || route.id.isEmpty() ? "" : st == 1 ? "OPEN" : st == 2 ? "BUSY" : "", juce::dontSendNotification);
        }
    }

    CarboneProcessor& proc;
    juce::Array<juce::MidiDeviceInfo> devs;
    Row row[cp::MidiOut::kNumSrc];
    juce::TextButton refreshBtn { "REFRESH" };
    juce::Label note, delayLbl;
    juce::Slider delaySl;
};

class MidiOutWindow : public juce::DocumentWindow
{
public:
    explicit MidiOutWindow (CarboneProcessor& p)
        : juce::DocumentWindow ("MIDI OUT", juce::Colour (0xff1b1b1a), juce::DocumentWindow::closeButton)
    {
        setUsingNativeTitleBar (true);
        setContentOwned (new MidiOutPanel (p), true);
        setResizable (false, false);
        centreWithSize (getWidth(), getHeight());
    }
    void closeButtonPressed() override { setVisible (false); }
};

// ---------------------------------------------------------------- pagina DRUMS: 5 kit x 37 tasti, i file si trascinano dal PC sui quadratini
class DrumsPage : public juce::Component, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    explicit DrumsPage (CarboneProcessor& p) : proc (p)
    {
        static const char* kn[5] = { "606", "808", "909", "SAMPLER", "CR78" };
        for (int i = 0; i < 5; ++i)
        {
            auto& b = kitBtn[i];
            b.setButtonText (kn[i]);
            b.setClickingTogglesState (true);
            b.setRadioGroupId (91);
            b.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff2a2e35));
            b.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xffe8b04a));
            b.setColour (juce::TextButton::textColourOffId, kTextHi);
            b.setColour (juce::TextButton::textColourOnId, juce::Colour (0xff1b1b1a));
            b.onClick = [this, i] { kit = i; repaint(); };
            addAndMakeVisible (b);
        }
        kitBtn[0].setToggleState (true, juce::dontSendNotification);
        for (auto* b : { &save, &saveAs, &del, &setDefault })
        {
            b->setColour (juce::TextButton::buttonColourId, juce::Colour (0xff2a2e35));
            b->setColour (juce::TextButton::textColourOffId, kTextHi);
            addAndMakeVisible (b);
        }
        presetBox.setTextWhenNothingSelected ("DRUM PRESET");
        presetBox.onChange = [this]
        {
            if (presetBox.getSelectedId() > 0) { proc.loadDrumPreset (presetBox.getText()); repaint(); }
        };
        addAndMakeVisible (presetBox);
        save.onClick = [this]
        {
            if (proc.drumPresetName.isEmpty()) { askName(); return; }
            proc.saveDrumPreset (proc.drumPresetName);
            note = tr ("PRESET SALVATO", "PRESET SAVED"); repaint();
        };
        saveAs.onClick = [this] { askName(); };
        del.onClick = [this]
        {
            const auto name = proc.drumPresetName;
            if (name.isEmpty()) return;
            proc.deleteDrumPreset (name);
            refreshPresets();
        };
        setDefault.onClick = [this]
        {
            note = proc.saveDrumDefault() ? tr ("SALVATO COME DEFAULT: SI CARICA A OGNI AVVIO", "SAVED AS DEFAULT: LOADED AT EVERY START")
                                          : tr ("ERRORE NEL SALVATAGGIO", "SAVE ERROR");
            repaint();
        };
        refreshPresets();
        startTimerHz (4);
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced (10, 8);
        for (int i = 0; i < 5; ++i) kitBtn[i].setBounds (r.getX() + i * 84, r.getY(), 80, 26);
        int x = r.getX() + 5 * 84 + 20;
        presetBox.setBounds (x, r.getY(), 170, 26); x += 174;
        save.setBounds (x, r.getY(), 50, 26); x += 54;
        saveAs.setBounds (x, r.getY(), 66, 26); x += 70;
        del.setBounds (x, r.getY(), 42, 26); x += 46;
        setDefault.setBounds (x, r.getY(), r.getRight() - x, 26);
    }

    juce::Rectangle<int> padRect (int i) const
    {
        const int cols = 8, gap = 4, top = 74;
        const int w = (getWidth() - 20 - (cols - 1) * gap) / cols, h = 56;
        return { 10 + (i % cols) * (w + gap), top + (i / cols) * (h + gap), w, h };
    }
    int padAt (juce::Point<int> p) const { for (int i = 0; i < 37; ++i) if (padRect (i).contains (p)) return i; return -1; }

    void paint (juce::Graphics& g) override
    {
        const juce::Colour amber (0xffe8b04a), cardLine (0xff3a3a38), chipBg (0xff2f343c);
        g.setColour (amber);
        g.setFont (juce::Font (juce::FontOptions (11.5f, juce::Font::bold)));
        g.drawFittedText (note.isNotEmpty() ? note : juce::String (tr ("TRASCINA I FILE (WAV, AIF, FLAC) SUI QUADRATI: CLIC = ASCOLTA, DOPPIO CLIC = SCEGLI FILE, CLIC DESTRO = SVUOTA. OGNI CAMPIONE SUONA INTONATO COME LO CARICHI.",
                                                                 "DRAG FILES (WAV, AIF, FLAC) ONTO THE SQUARES: CLICK = PLAY, DOUBLE CLICK = CHOOSE FILE, RIGHT CLICK = CLEAR. EACH SAMPLE PLAYS AT THE PITCH YOU LOAD IT.")),
                          10, 40, getWidth() - 20, 28, juce::Justification::centredLeft, 2);
        static const char* nn[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        for (int i = 0; i < 37; ++i)
        {
            const auto r = padRect (i).toFloat();
            const bool full = proc.drumPath[kit][i].isNotEmpty();
            g.setColour (full ? juce::Colour (0xff3a5a34) : chipBg);
            g.fillRoundedRectangle (r, 4.0f);
            g.setColour (i == dropPad ? amber : (full ? juce::Colour (0xff6a9a5c) : cardLine));
            g.drawRoundedRectangle (r.reduced (0.5f), 4.0f, i == dropPad ? 2.5f : 1.0f);
            const int midi = 48 + i;
            g.setColour (amber);
            g.setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
            g.drawText (juce::String (nn[midi % 12]) + juce::String (midi / 12 - 1), r.toNearestInt().removeFromTop (16).reduced (5, 0), juce::Justification::centredLeft);
            g.setColour (kTextHi);
            g.setFont (juce::Font (juce::FontOptions (11.0f)));
            const auto name = full ? juce::File (proc.drumPath[kit][i]).getFileNameWithoutExtension() : juce::String ("-");
            g.drawFittedText (name, r.toNearestInt().reduced (5, 0).withTrimmedTop (16), juce::Justification::centredLeft, 2);
        }
    }

    // ---- mouse
    void mouseDown (const juce::MouseEvent& e) override
    {
        const int i = padAt (e.getPosition());
        if (i < 0) return;
        if (e.mods.isPopupMenu()) { proc.drumClear (kit, i); repaint(); return; }
        if (e.getNumberOfClicks() >= 2) { chooseFile (i); return; }
        proc.drumAudition (kit, i);
    }

    // ---- drag and drop
    static bool audioFile (const juce::String& f)
    {
        const auto e = juce::File (f).getFileExtension().toLowerCase();
        return e == ".wav" || e == ".aif" || e == ".aiff" || e == ".flac";
    }
    bool isInterestedInFileDrag (const juce::StringArray& files) override { for (auto& f : files) if (audioFile (f)) return true; return false; }
    void fileDragMove (const juce::StringArray&, int x, int y) override { const int p = padAt ({ x, y }); if (p != dropPad) { dropPad = p; repaint(); } }
    void fileDragExit (const juce::StringArray&) override { dropPad = -1; repaint(); }
    void filesDropped (const juce::StringArray& files, int x, int y) override
    {
        int i = padAt ({ x, y });
        dropPad = -1;
        if (i < 0) { repaint(); return; }
        juce::StringArray sorted;
        for (auto& f : files) if (audioFile (f)) sorted.add (f);
        sorted.sortNatural();
        int loaded = 0;
        for (auto& f : sorted)   // piu' file insieme: riempiono i quadrati uno dopo l'altro
        {
            if (i > 36) break;
            if (proc.drumLoadFile (kit, i, juce::File (f))) { ++loaded; ++i; }
        }
        note = loaded > 0 ? juce::String (loaded) + tr (" CAMPIONI CARICATI", " SAMPLES LOADED") : juce::String (tr ("FILE NON LEGGIBILE", "FILE NOT READABLE"));
        repaint();
    }

private:
    void chooseFile (int slot)
    {
        chooser = std::make_unique<juce::FileChooser> (tr ("Scegli un campione", "Choose a sample"), juce::File(), "*.wav;*.aif;*.aiff;*.flac");
        juce::Component::SafePointer<DrumsPage> safe (this);
        const int k = kit;
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [safe, slot, k] (const juce::FileChooser& fc)
        {
            if (safe == nullptr) return;
            const auto f = fc.getResult();
            if (f.existsAsFile()) { safe->proc.drumLoadFile (k, slot, f); safe->repaint(); }
        });
    }
    void askName()
    {
        const auto names = proc.drumPresetNames();
        int n = names.size() + 1;
        juce::String suggestion = "Drums " + juce::String (n).paddedLeft ('0', 3);
        while (names.contains (suggestion)) suggestion = "Drums " + juce::String (++n).paddedLeft ('0', 3);
        auto* w = new juce::AlertWindow (tr ("Salva preset batteria", "Save drum preset"), tr ("Nome del preset:", "Preset name:"), juce::MessageBoxIconType::NoIcon);
        w->addTextEditor ("name", suggestion);
        w->addButton (tr ("Salva", "Save"), 1, juce::KeyPress (juce::KeyPress::returnKey));
        w->addButton (tr ("Annulla", "Cancel"), 0, juce::KeyPress (juce::KeyPress::escapeKey));
        juce::Component::SafePointer<DrumsPage> safe (this);
        w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, w] (int r)
        {
            if (r != 1 || safe == nullptr) return;
            if (safe->proc.saveDrumPreset (w->getTextEditorContents ("name"))) { safe->note = tr ("PRESET SALVATO", "PRESET SAVED"); safe->refreshPresets(); }
        }), true);
    }
    void refreshPresets()
    {
        const auto names = proc.drumPresetNames();
        presetBox.clear (juce::dontSendNotification);
        int sel = 0;
        for (int i = 0; i < names.size(); ++i) { presetBox.addItem (names[i], i + 1); if (names[i] == proc.drumPresetName) sel = i + 1; }
        presetBox.setSelectedId (sel, juce::dontSendNotification);
        shown = proc.drumPresetName;
        repaint();
    }
    void timerCallback() override { if (proc.drumPresetName != shown) refreshPresets(); }

    CarboneProcessor& proc;
    juce::TextButton kitBtn[5], save { "SAVE" }, saveAs { "SAVE AS" }, del { "DEL" }, setDefault { "SET AS DEFAULT" };
    juce::ComboBox presetBox;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::String note, shown;
    int kit = 0, dropPad = -1;
};

CarboneEditor::CarboneEditor (CarboneProcessor& p)
    : juce::AudioProcessorEditor (&p), proc (p)
{
    const int W = 780, H = 600;
    setSize (W, H);

    // barra preset sotto il logo
    const int y = 52, h = 26;
    int x = 14;
    auto place = [&] (juce::Component& c, int w) { c.setBounds (x, y, w, h); x += w + 4; addAndMakeVisible (c); };
    place (presetPrev, 28);
    place (presetBox, 210);
    place (presetNext, 28);
    place (presetSave, 54);
    place (presetSaveAs, 70);
    place (presetDel, 46);
    x += 4;
    place (midiBtn, 90);
    midiBtn.onClick = [this]
    {
        if (midiWin == nullptr) midiWin = std::make_unique<MidiOutWindow> (proc);
        midiWin->setVisible (true);
        midiWin->toFront (true);
    };
    for (auto* b : { &presetPrev, &presetNext, &presetSave, &presetSaveAs, &presetDel, &midiBtn })
    {
        b->setColour (juce::TextButton::buttonColourId, juce::Colour (0xff2a2e35));
        b->setColour (juce::TextButton::textColourOffId, kTextHi);
    }
    presetBox.setTextWhenNothingSelected ("PRESET");
    presetBox.setTextWhenNoChoicesAvailable ("nessun preset");
    presetBox.onChange = [this]
    {
        const auto name = presetBox.getText();
        if (name == "INIT" && presetBox.getSelectedId() == 1) proc.loadInit();
        else if (name.isNotEmpty() && presetBox.getSelectedId() > 1) proc.loadNamedPreset (name);
    };
    presetPrev.onClick = [this] { stepPreset (-1); };
    presetNext.onClick = [this] { stepPreset (1); };
    presetSave.onClick = [this]
    {
        if (proc.currentPresetName.isEmpty() || proc.currentPresetName == "INIT") { askPresetName(); return; }
        proc.saveNamedPreset (proc.currentPresetName);
    };
    presetSaveAs.onClick = [this] { askPresetName(); };
    presetDel.onClick = [this]
    {
        const auto name = proc.currentPresetName;
        if (name.isEmpty() || name == "INIT") return;
        juce::Component::SafePointer<CarboneEditor> safe (this);
        juce::AlertWindow::showAsync (juce::MessageBoxOptions::makeOptionsOkCancel (juce::MessageBoxIconType::QuestionIcon,
                                          tr ("Elimina preset", "Delete preset"), juce::String (tr ("Eliminare \"", "Delete \"")) + name + "\"?", tr ("Elimina", "Delete"), tr ("Annulla", "Cancel")),
                                      [safe, name] (int r)
                                      {
                                          if (r != 1 || safe == nullptr) return;
                                          safe->proc.deleteNamedPreset (name);
                                          safe->refreshPresets ({});
                                      });
    };
    // schede "come si fa"
    loadLang();
    for (int i = 0; i < 8; ++i)
    {
        auto& b = tabBtn[i];
        b.setClickingTogglesState (true);
        b.setRadioGroupId (77);
        b.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff2a2e35));
        b.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xffe8b04a));
        b.setColour (juce::TextButton::textColourOffId, kTextHi);
        b.setColour (juce::TextButton::textColourOnId, juce::Colour (0xff1b1b1a));
        { static const int slotOf[8] = { 0, 1, 2, 3, 4, 6, 7, 5 };   // PATCHES subito dopo SPIE E BIP
          b.setBounds (10 + slotOf[i] * 95, 142, 91, 26); }
        b.onClick = [this, i] { tab = i; if (drumsPage != nullptr) drumsPage->setVisible (i == 6); repaint(); };
        addAndMakeVisible (b);
    }
    drumsPage = std::make_unique<DrumsPage> (proc);
    drumsPage->setBounds (10, 176, W - 20, H - 176 - 10);
    addChildComponent (*drumsPage);
    applyLang();
    tabBtn[0].setToggleState (true, juce::dontSendNotification);
    refreshPresets (proc.currentPresetName);
    startTimerHz (10);
}

CarboneEditor::~CarboneEditor()
{
    stopTimer();
}

void CarboneEditor::applyLang()
{
    static const char* namesIt[8] = { "SEQUENCER", "SLOT", "ARPEGGIO", "ESP 1-5", "SPIE E BIP", "CAVI", "DRUMS", "PATCHES" };
    static const char* namesEn[8] = { "SEQUENCER", "SLOT", "ARPEGGIO", "ESP 1-5", "LEDS & BEEPS", "CABLES", "DRUMS", "PATCHES" };
    for (int i = 0; i < 8; ++i) tabBtn[i].setButtonText (gLang == 1 ? namesEn[i] : namesIt[i]);
    repaint();
}

void CarboneEditor::mouseDown (const juce::MouseEvent& e)
{
    const int barRight = 8 + getWidth() - 16;
    for (int i = 0; i < 2; ++i)
        if (flagRect (i, barRight, 8).expanded (3).contains (e.getPosition()))
        {
            if (gLang != i) { gLang = i; saveLang(); applyLang(); }
            return;
        }
}

void CarboneEditor::refreshPresets (const juce::String& select)
{
    const auto names = proc.presetNames();
    presetBox.clear (juce::dontSendNotification);
    int sel = 0;
    presetBox.addItem ("INIT", 1);
    if (select == "INIT") sel = 1;
    for (int i = 0; i < names.size(); ++i)
    {
        presetBox.addItem (names[i], i + 2);
        if (names[i] == select) sel = i + 2;
    }
    presetBox.setSelectedId (sel, juce::dontSendNotification);
}

void CarboneEditor::stepPreset (int dir)
{
    const int n = presetBox.getNumItems();
    if (n == 0) return;
    int idx = presetBox.getSelectedItemIndex();
    idx = idx < 0 ? (dir > 0 ? 0 : n - 1) : (idx + dir + n) % n;
    presetBox.setSelectedItemIndex (idx, juce::sendNotificationSync);
}

void CarboneEditor::askPresetName()
{
    const auto names = proc.presetNames();
    int n = names.size() + 1;
    juce::String suggestion = "Preset " + juce::String (n).paddedLeft ('0', 3);
    while (names.contains (suggestion)) suggestion = "Preset " + juce::String (++n).paddedLeft ('0', 3);

    auto* w = new juce::AlertWindow (tr ("Salva preset", "Save preset"), tr ("Nome del preset:", "Preset name:"), juce::MessageBoxIconType::NoIcon);
    w->addTextEditor ("name", suggestion);
    w->addButton (tr ("Salva", "Save"), 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton (tr ("Annulla", "Cancel"), 0, juce::KeyPress (juce::KeyPress::escapeKey));
    juce::Component::SafePointer<CarboneEditor> safe (this);
    w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, w] (int r)
    {
        if (r != 1 || safe == nullptr) return;
        const auto name = w->getTextEditorContents ("name");
        if (safe->proc.saveNamedPreset (name))
            safe->refreshPresets (safe->proc.currentPresetName);
    }), true);
}

void CarboneEditor::timerCallback()
{
    if (proc.currentPresetName != presetBox.getText()) refreshPresets (proc.currentPresetName); // preset cambiato da Program Change
    {   // schema dei jack: mentre scegli con Shift + PORTAMENTO, mentre aspetta la fine del giro, e per 10 s dopo un richiamo
        juce::String nm, st; int num = 0;
        if (proc.selActive.load() && proc.selIdx.load() >= 0) { num = proc.selIdx.load() + 1; nm = proc.presetNameAt (num - 1); st = tr ("SCELTO", "SELECTED"); }
        else if (proc.sceneIdx.load() >= 0) { num = proc.sceneIdx.load() + 1; nm = proc.presetNameAt (num - 1); st = tr ("PARTE A FINE GIRO", "STARTS AT END OF LOOP"); }
        else if (juce::Time::getMillisecondCounter() - proc.recallMs.load() < 10000 && proc.curIdx.load() >= 0) { num = proc.curIdx.load() + 1; nm = proc.currentPresetName; st = tr ("RICHIAMATO", "RECALLED"); }
        const bool show = nm.isNotEmpty();
        if (show && (nm != ovName || ! ovShow)) proc.presetJacksOn (nm, ovOn);
        if (show != ovShow || nm != ovName || st != ovState || show) { ovShow = show; ovName = nm; ovState = st; ovNum = num; repaint(); }
    }
    if (tab == 7)
    {   // PATCHES: i cavi del preset in uso, sempre a disposizione (verde = inserito, rosso = da inserire)
        if (patName != proc.currentPresetName) { patName = proc.currentPresetName; proc.presetJacksOn (patName, patOn); }
        repaint();
    }
    repaint (0, 84, getWidth(), 54);   // stato del sequencer
}

void CarboneEditor::paintOverChildren (juce::Graphics& g)
{
    if (tab == 7) { drawPatches (g, 14, 176, getWidth() - 28, 414, patName.isEmpty() ? juce::String ("INIT") : patName, tr ("ROSSO = DA INSERIRE   VERDE = GIA' INSERITO", "RED = INSERT   GREEN = ALREADY IN"), patOn); return; }
    if (! ovShow) return;
    drawPatches (g, 14, 90, getWidth() - 28, 470, juce::String (ovNum) + "   " + ovName, ovState + "   -   " + tr ("ROSSO = DA INSERIRE   VERDE = GIA' INSERITO", "RED = INSERT   GREEN = ALREADY IN"), ovOn);
}

void CarboneEditor::drawPatches (juce::Graphics& g, int x0, int y0, int pw, int ph, const juce::String& head, const juce::String& sub, const std::array<bool, cp::kNumJacks>& on)
{
    static const char* J[35] = { "ARP", "SEQ", "SPLIT", "HOLD", "SUB", "OCT", "LIVE LOOP", "FOLLOW", "RING", "HOME",
        "LPF MG", "HPF MG", "DRUMS", "FREE", "KICK LFO", "WIDER", "BOTH", "PING PONG", "UNISON", "DETUNE",
        "WHITE", "REV FREEZE", "DLY FREEZE", "DLY DARK", "DLY FB", "DRIVE", "DRIVE TONE", "DRIVE MIX", "SAT", "REV",
        "REV L", "REV DARK", "DLY", "DLY TIME", "EFX D/W" };
    g.setColour (juce::Colour (0xf4141413));
    g.fillRoundedRectangle ((float) x0, (float) y0, (float) pw, (float) ph, 6.0f);
    g.setColour (juce::Colour (0xff77766f));
    g.drawRoundedRectangle ((float) x0 + 0.5f, (float) y0 + 0.5f, (float) pw - 1.0f, (float) ph - 1.0f, 6.0f, 1.0f);
    g.setColour (juce::Colours::white);
    g.setFont (juce::Font (juce::FontOptions (24.0f, juce::Font::bold)));
    g.drawText (head, x0 + 16, y0 + 8, pw - 32, 34, juce::Justification::centredLeft);
    g.setColour (kTextLo);
    g.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
    g.drawText (sub, x0 + 16, y0 + 40, pw - 32, 20, juce::Justification::centredLeft);
    const int cols = 3, rowsN = 12, cw = (pw - 32) / cols, rowH = std::min (32, (ph - 78) / rowsN);
    for (int n = 0; n < 35; ++n)
    {
        const int x = x0 + 16 + (n / rowsN) * cw, yy = y0 + 70 + (n % rowsN) * rowH;
        const int fn = cp::kPhysToFunc[n];
        const bool inPreset = fn >= 0 && on[(size_t) fn], nowIn = proc.cableNowOn (fn);
        const juce::Colour col = ! inPreset ? juce::Colour (0xff2e2e2c) : (nowIn ? juce::Colour (0xff3fa34d) : juce::Colour (0xffd93a2f));
        g.setColour (col);
        g.fillRoundedRectangle ((float) x, (float) yy, (float) cw - 10.0f, 26.0f, 4.0f);
        g.setColour (inPreset ? juce::Colours::white : kTextLo);
        g.setFont (juce::Font (juce::FontOptions (13.5f, inPreset ? juce::Font::bold : juce::Font::plain)));
        g.drawText (J[n], x + 10, yy, cw - 30, 26, juce::Justification::centredLeft);
    }
}

void CarboneEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff1b1b1a));
    const auto bar = juce::Rectangle<float> (8.0f, 8.0f, (float) getWidth() - 16.0f, 34.0f);
    g.setColour (juce::Colour (0xff232322));
    g.fillRoundedRectangle (bar, 3.0f);
    g.setColour (juce::Colour (0xff77766f));
    g.drawRoundedRectangle (bar.reduced (0.5f), 3.0f, 1.0f);
    g.setColour (juce::Colours::white);
    g.setFont (juce::Font (juce::FontOptions (22.0f, juce::Font::bold)));
    g.drawText ("POLYCARBON", (int) bar.getX() + 10, (int) bar.getY(), 200, (int) bar.getHeight(), juce::Justification::centredLeft);
    g.setColour (kTextLo);
    g.setFont (juce::Font (juce::FontOptions (11.0f)));
    g.drawText ("32-VOICE POLYPHONIC SYNTHESIZER", (int) bar.getX() + 200, (int) bar.getY(), 300, (int) bar.getHeight(), juce::Justification::centredLeft);
    for (int i = 0; i < 2; ++i)
        drawFlag (g, flagRect (i, (int) bar.getRight(), (int) bar.getY()), i, gLang == i);

    const juce::Colour amber (0xffe8b04a), cardBg (0xff232322), cardLine (0xff3a3a38), chipBg (0xff2f343c);
    auto font = [] (float h, bool bold) { return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain)); };
    const int W = getWidth();

    // ---------------------------------------------------------------- stato del sequencer (slot 1-8 e note dello slot attivo)
    {
        const char* modeName[5] = { tr ("SEQUENCER SPENTO (CAVO SEQ NON INSERITO)", "SEQUENCER OFF (SEQ CABLE NOT PLUGGED)"), tr ("REGISTRAZIONE", "RECORDING"), "STOP", "PLAY", tr ("REVISIONE", "REVIEW") };
        const int mode = juce::jlimit (0, 4, proc.seqUiMode());
        const int sl = proc.seqUiSlot();
        g.setColour (cardBg);
        g.fillRoundedRectangle (10.0f, 88.0f, (float) W - 20.0f, 50.0f, 4.0f);
        g.setColour (cardLine);
        g.drawRoundedRectangle (10.5f, 88.5f, (float) W - 21.0f, 49.0f, 4.0f, 1.0f);
        g.setColour (amber);
        g.setFont (font (13.0f, true));
        g.drawText (juce::String ("SLOT ") + juce::String (sl + 1) + "/8  -  " + modeName[mode], 20, 91, 420, 20, juce::Justification::centredLeft);
        for (int k = 0; k < 8; ++k)
        {
            const bool full = proc.seqUiLen (k) > 0, cur = k == sl && mode != 0;
            const juce::Rectangle<float> r ((float) (W - 20 - 8 * 34 + k * 34), 93.0f, 30.0f, 20.0f);
            g.setColour (full ? juce::Colour (0xff4a6a3a) : chipBg);
            g.fillRoundedRectangle (r, 3.0f);
            g.setColour (cur ? amber : cardLine);
            g.drawRoundedRectangle (r, 3.0f, cur ? 2.0f : 1.0f);
            g.setColour (kTextHi);
            g.setFont (font (12.0f, true));
            g.drawText (juce::String (k + 1), r.toNearestInt(), juce::Justification::centred);
        }
        static const char* nnIt[12] = { "DO", "DO#", "RE", "RE#", "MI", "FA", "FA#", "SOL", "SOL#", "LA", "LA#", "SI" };
        static const char* nnEn[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        const char** nn = gLang == 1 ? nnEn : nnIt;
        juce::String notes;
        const int len = proc.seqUiLen (sl);
        for (int i = 0; i < len; ++i)
        {
            const int v = proc.seqUiStep (sl, i);
            notes << (v < 0 ? juce::String ("-") : juce::String (nn[v % 12]) + juce::String (v / 12 - 1)) << "  ";
        }
        g.setColour (kTextLo);
        g.setFont (font (12.5f, false));
        g.drawFittedText (len > 0 ? juce::String (tr ("NOTE: ", "NOTES: ")) + notes : juce::String (tr ("SLOT VUOTO", "EMPTY SLOT")), 20, 113, W - 40, 20, juce::Justification::centredLeft, 1);
    }

    // ---------------------------------------------------------------- schede "PER FARE QUESTO / FAI COSI'"
    struct Row { const char* what; const char* how; const char* whatEn; const char* howEn; };
    static const std::vector<Row> TAB[6] = {
        { // SEQUENCER
            { "ATTIVARE IL SEQUENCER", "INSERISCI IL CAVO SEQ NEL PANNELLO PATCH",
              "TURN ON THE SEQUENCER", "PLUG A CABLE INTO THE SEQ JACK ON THE PATCH PANEL" },
            { "REGISTRARE UNA SEQUENZA", "CON LO SLOT VUOTO PREMI UNA NOTA PER OGNI STEP",
              "RECORD A SEQUENCE", "WITH AN EMPTY SLOT, PLAY ONE NOTE FOR EACH STEP" },
            { "ANDARE ALLO STEP SUCCESSIVO", "TOCCO BREVE DI SHIFT: BIP SUBITO",
              "GO TO THE NEXT STEP", "SHORT TAP OF SHIFT: BEEP RIGHT AWAY" },
            { "INSERIRE UNA PAUSA", "TOCCO BREVE DI SHIFT SU UNO STEP SENZA NOTA",
              "INSERT A REST", "SHORT TAP OF SHIFT ON A STEP WITH NO NOTE" },
            { "CHIUDERE E FAR PARTIRE", "TIENI SHIFT 2 SECONDI: DOPPIO BIP ACUTO, POI RILASCIA. A 16 STEP SI CHIUDE DA SOLA",
              "CLOSE AND START", "HOLD SHIFT FOR 2 SECONDS: DOUBLE HIGH BEEP, THEN RELEASE. AT 16 STEPS IT CLOSES BY ITSELF" },
            { "FERMARE E RIPARTIRE", "CLICK SHIFT (0,1-1 S): IN PLAY = STOP, IN STOP = PLAY DALLO STEP 1",
              "STOP AND RESTART", "SHIFT CLICK (0.1-1 S): IN PLAY = STOP, IN STOP = PLAY FROM STEP 1" },
            { "TRASPORRE LA SEQUENZA", "IN PLAY PREMI UN TASTO: RESTA FINO AL TASTO DOPO. LA PRIMA NOTA REGISTRATA TORNA ALL'ORIGINALE",
              "TRANSPOSE THE SEQUENCE", "IN PLAY, PRESS A KEY: IT STAYS UNTIL THE NEXT KEY. THE FIRST RECORDED NOTE GOES BACK TO THE ORIGINAL" },
            { "CORREGGERE UNA NOTA", "CLICK SHIFT (STOP), POI DO3 / DO6 PER SCORRERE, UNA NOTA PER SOSTITUIRE",
              "EDIT A NOTE", "SHIFT CLICK (STOP), THEN C3 / C6 TO SCROLL, PLAY A NOTE TO REPLACE" },
            { "TRASFORMARE UNO STEP IN PAUSA", "IN REVISIONE TIENI SHIFT 4 SECONDI",
              "TURN A STEP INTO A REST", "IN REVIEW, HOLD SHIFT FOR 4 SECONDS" },
            { "RIFARE LA SEQUENZA", "IN STOP PREMI UNA NOTA: LA VECCHIA RESTA FINCHE' NON CHIUDI LA NUOVA",
              "REDO THE SEQUENCE", "IN STOP, PLAY A NOTE: THE OLD ONE STAYS UNTIL YOU CLOSE THE NEW ONE" },
            { "ARPEGGIARE SOPRA LA SEQUENZA", "ESP 1 ALL'ESTREMO (MODO ARP): LA SEQUENZA CONTINUA. TASTI = BASSO, SHIFT + TASTO = ARPEGGIO, CHE RESTA IN HOLD DA SOLO. PER FERMARLO TOGLI IL CAVO SEQ",
              "ARPEGGIATE OVER THE SEQUENCE", "ESP 1 AT THE END (ARP MODE): THE SEQUENCE KEEPS PLAYING. KEYS = BASS, SHIFT + KEY = ARPEGGIO, WHICH HOLDS BY ITSELF. TO STOP IT, UNPLUG THE SEQ CABLE" } },
        { // SLOT
            { "SCEGLIERE LO SLOT (1-8)", "GIRA ESP 2: 8 ZONE. IL NUMERO E' IN ALTO NELLA FINESTRA",
              "CHOOSE THE SLOT (1-8)", "TURN ESP 2: 8 ZONES. THE NUMBER IS AT THE TOP OF THE WINDOW" },
            { "REGISTRARE IN UNO SLOT VUOTO", "CLICK SHIFT PER FERMARE, SCEGLI LO SLOT (TRIG FISSA), PREMI UNA NOTA",
              "RECORD INTO AN EMPTY SLOT", "SHIFT CLICK TO STOP, CHOOSE THE SLOT (TRIG STEADY), PLAY A NOTE" },
            { "CAMBIARE SLOT MENTRE SUONA", "IL CAMBIO AVVIENE ALLA FINE DEL GIRO. SE LO SLOT E' VUOTO LA SEQUENZA CONTINUA",
              "CHANGE SLOT WHILE PLAYING", "THE CHANGE HAPPENS AT THE END OF THE LOOP. IF THE SLOT IS EMPTY THE SEQUENCE KEEPS PLAYING" },
            { "SAPERE QUALE SLOT E' ATTIVO", "LA SPIA TRIG LAMPEGGIA TANTE VOLTE QUANT'E' IL NUMERO",
              "SEE WHICH SLOT IS ACTIVE", "THE TRIG LED FLASHES AS MANY TIMES AS THE SLOT NUMBER" },
            { "CORREGGERE O REGISTRARE", "ESP 2 CAMBIA SLOT SOLO A REGISTRAZIONE ANCORA VUOTA. CON LA REGISTRAZIONE INIZIATA O IN REVISIONE NON FA NIENTE",
              "EDIT OR RECORD", "ESP 2 CHANGES SLOT ONLY WHILE THE RECORDING IS STILL EMPTY. ONCE RECORDING HAS STARTED, OR IN REVIEW, IT DOES NOTHING" },
            { "SALVARE TUTTI GLI SLOT", "SAVE O SAVE AS: I PRESET CONTENGONO TUTTI E 8 GLI SLOT",
              "SAVE ALL SLOTS", "SAVE OR SAVE AS: PRESETS CONTAIN ALL 8 SLOTS" },
            { "CAMBIARE L'ORDINE DELLE NOTE", "GIRA ESP 1: 20 POSIZIONI, LA PRIMA E' L'ORDINE REGISTRATO. OLTRE L'ULTIMA = MODO ARP",
              "CHANGE THE NOTE ORDER", "TURN ESP 1: 20 POSITIONS, THE FIRST IS THE RECORDED ORDER. BEYOND THE LAST = ARP MODE" },
            { "SUONARE IL BASSO A MANO (SPLIT)", "ESP 1 SULLA POSIZIONE 20: SOTTO IL FA3 BASSO, SOPRA LA SEQUENZA CHE SI TRASPONE",
              "PLAY THE BASS BY HAND (SPLIT)", "ESP 1 ON POSITION 20: BELOW F3 = BASS, ABOVE IT = THE SEQUENCE, TRANSPOSED" },
            { "CAMBIARE LA VELOCITA'", "GIRA ESP 3 (1/8, 1/16, 1/16 TERZINA, 1/32)",
              "CHANGE THE SPEED", "TURN ESP 3 (1/8, 1/16, 1/16 TRIPLET, 1/32)" },
            { "ACCORCIARE O ALLUNGARE LE NOTE", "GIRA ESP 4 (GATE)",
              "SHORTEN OR LENGTHEN THE NOTES", "TURN ESP 4 (GATE)" },
            { "CAMBIARE IL TEMPO", "GIRA ESP 5: 0 = SYNC ABLETON, DA 1 = BPM LIBERI 3-12000",
              "CHANGE THE TEMPO", "TURN ESP 5: 0 = ABLETON SYNC, FROM 1 = FREE BPM 3-12000" } },
        { // ARPEGGIO
            { "ACCENDERE L'ARPEGGIO", "INSERISCI IL CAVO ARP (CON IL CAVO SEQ TOLTO)",
              "TURN ON THE ARPEGGIO", "PLUG A CABLE INTO THE ARP JACK (WITH THE SEQ CABLE UNPLUGGED)" },
            { "SCEGLIERE IL TIPO DI ARPEGGIO", "GIRA ESP 1: 20 TIPI",
              "CHOOSE THE ARPEGGIO TYPE", "TURN ESP 1: 20 TYPES" },
            { "OTTAVE DELL'ARPEGGIO", "GIRA ESP 2: DA 1 A 4 OTTAVE",
              "ARPEGGIO OCTAVES", "TURN ESP 2: 1 TO 4 OCTAVES" },
            { "BASSO A MANO (SPLIT)", "INSERISCI I CAVI ARP E SPLIT: TASTI = BASSO, SHIFT + TASTO = ARPEGGIO",
              "BASS BY HAND (SPLIT)", "PLUG THE ARP AND SPLIT CABLES: KEYS = BASS, SHIFT + KEY = ARPEGGIO" },
            { "TENERE LE NOTE SENZA TASTI", "INSERISCI IL CAVO HOLD",
              "HOLD THE NOTES WITHOUT KEYS", "PLUG A CABLE INTO THE HOLD JACK" },
            { "CAMBIARE L'ORDINE DELLE NOTE", "GIRA ESP 3: 12 VARIANTI SULLE STESSE NOTE",
              "CHANGE THE NOTE ORDER", "TURN ESP 3: 12 VARIATIONS ON THE SAME NOTES" },
            { "ACCORCIARE O ALLUNGARE IL CICLO", "GIRA ESP 4: DA 3 A 16 STEP",
              "SHORTEN OR LENGTHEN THE CYCLE", "TURN ESP 4: 3 TO 16 STEPS" },
            { "CAMBIARE IL TEMPO", "GIRA ESP 5: 0 = SYNC ABLETON, DA 1 = BPM LIBERI 3-12000",
              "CHANGE THE TEMPO", "TURN ESP 5: 0 = ABLETON SYNC, FROM 1 = FREE BPM 3-12000" },
            { "ALZARE O ABBASSARE DI OTTAVA", "CAVO OCT E VALUE: TUTTO A SINISTRA -1, CENTRO 0, TUTTO A DESTRA +1",
              "RAISE OR LOWER BY AN OCTAVE", "OCT CABLE AND VALUE: FULLY LEFT -1, CENTRE 0, FULLY RIGHT +1" },
            { "OTTAVE IN SPLIT (BASSO / ARPEGGIO)", "CAVO OCT + VALUE = BASSO, SHIFT + VALUE = ARPEGGIO. SI SENTONO SUBITO E RESTANO FINCHE' LO SPLIT E' ATTIVO",
              "OCTAVES IN SPLIT (BASS / ARPEGGIO)", "OCT CABLE + VALUE = BASS, SHIFT + VALUE = ARPEGGIO. YOU HEAR THEM AT ONCE AND THEY STAY WHILE THE SPLIT IS ON" },
            { "LIVE LOOP", "CAVO LIVE LOOP: LA PRIMA NOTA FA PARTIRE LA REGISTRAZIONE (SENZA CLICK), SHIFT PREMUTO LA CHIUDE E IL GIRO PARTE IN LOOP. SHIFT TENUTO 1 S CANCELLA",
              "LIVE LOOP", "LIVE LOOP CABLE: THE FIRST NOTE STARTS RECORDING (NO CLICK), PRESSING SHIFT CLOSES IT AND THE TAKE LOOPS. HOLD SHIFT 1 S TO CLEAR" },
            { "DRUMS (WHEEL)", "CAVO DRUMS (WHEEL) + LIVE LOOP: I TASTI SUONANO LA BATTERIA, SI REGISTRA NEL LIVE LOOP FINO A 20 STRATI. ESP 1 SFOGLIA I KIT: 808, 909, 606, CR78, SAMPLER. VALUE = VOLUME DELL'ULTIMO SUONO",
              "DRUMS (WHEEL)", "DRUMS CABLE (WHEEL) + LIVE LOOP: KEYS PLAY DRUMS, RECORDED IN THE LOOP UP TO 20 LAYERS. ESP 1 BROWSES THE KITS: 808, 909, 606, CR78, SAMPLER. VALUE = LEVEL OF THE LAST SOUND" },
            { "PHASER E FLANGER", "MOD WHEEL: AL CENTRO NIENTE. GIU' = PHASER POI + FLANGER. SU = FLANGER POI + PHASER",
              "PHASER AND FLANGER", "MOD WHEEL: CENTRE = NOTHING. DOWN = PHASER THEN + FLANGER. UP = FLANGER THEN + PHASER" } },
        { }, // ESP 1-5 (tabella disegnata a parte)
        { // SPIE E BIP
            { "SPIA PEAK", "SI ACCENDE A OGNI STEP",
              "PEAK LED", "LIGHTS UP ON EVERY STEP" },
            { "SPIA VOLUME", "LAMPEGGIA PIANO FINCHE' IL CAVO SEQ E' INSERITO, VELOCE IN MODO ARP",
              "VOLUME LED", "BLINKS SLOWLY WHILE THE SEQ CABLE IS PLUGGED IN, FAST IN ARP MODE" },
            { "SPIA TRIG", "FISSA = REGISTRAZIONE O SLOT VUOTO, LAMPEGGIA = REVISIONE",
              "TRIG LED", "STEADY = RECORDING OR EMPTY SLOT, BLINKING = REVIEW" },
            { "SPIA TRIG (N LAMPI)", "DOPO ESP 2: TANTI LAMPI QUANT'E' IL NUMERO DELLO SLOT",
              "TRIG LED (N FLASHES)", "AFTER ESP 2: AS MANY FLASHES AS THE SLOT NUMBER" },
            { "SPIA TRIG (IMPULSO)", "UN IMPULSO QUANDO CAMBIA UN KNOB ESP A SCATTI (NON COL SEQUENCER)",
              "TRIG LED (PULSE)", "ONE PULSE WHEN A STEPPED ESP KNOB CHANGES (NOT WITH THE SEQUENCER)" },
            { "SPIA TRIG (OTTAVE)", "N LAMPI LENTI = N OTTAVE. TORNANDO A 0: STROBO DI 5 LAMPI VELOCI",
              "TRIG LED (OCTAVES)", "N SLOW FLASHES = N OCTAVES. BACK TO 0: STROBE OF 5 FAST FLASHES" },
            { "BIP BREVE 1000 HZ", "STEP SUCCESSIVO (TOCCO DI SHIFT)",
              "SHORT BEEP 1000 HZ", "NEXT STEP (SHIFT TAP)" },
            { "DUE BIP", "PAUSA IN REVISIONE (SHIFT 4 SECONDI)",
              "TWO BEEPS", "REST IN REVIEW (SHIFT 4 SECONDS)" },
            { "BIP LUNGO ACUTO 1600 / GRAVE 500 HZ", "PLAY / STOP",
              "LONG BEEP HIGH 1600 / LOW 500 HZ", "PLAY / STOP" },
            { "DOPPIO BIP 2000 HZ", "GIRO COMPLETO IN REVISIONE; IN REGISTRAZIONE: SHIFT A 2 SECONDI, PUOI RILASCIARE",
              "DOUBLE BEEP 2000 HZ", "FULL LOOP IN REVIEW; WHILE RECORDING: SHIFT AT 2 SECONDS, YOU CAN RELEASE" },
            { "BIP 700 HZ / BIP 300 HZ", "STEP VUOTO IN REVISIONE / ERRORE (CHIUSURA SENZA NOTE)",
              "BEEP 700 HZ / BEEP 300 HZ", "EMPTY STEP IN REVIEW / ERROR (CLOSING WITH NO NOTES)" } },
        { } // CAVI (griglia disegnata a parte)
    };

    const int cy = 176, ch = getHeight() - cy - 10;
    g.setColour (cardBg);
    g.fillRoundedRectangle (10.0f, (float) cy, (float) W - 20.0f, (float) ch, 4.0f);
    g.setColour (cardLine);
    g.drawRoundedRectangle (10.5f, (float) cy + 0.5f, (float) W - 21.0f, (float) ch - 1.0f, 4.0f, 1.0f);

    auto header = [&] (const char* a, const char* b, int x2)
    {
        g.setColour (amber);
        g.setFont (font (12.5f, true));
        g.drawText (a, 24, cy + 6, 280, 20, juce::Justification::centredLeft);
        g.drawText (b, x2, cy + 6, W - x2 - 20, 20, juce::Justification::centredLeft);
        g.setColour (cardLine);
        g.drawLine (20.0f, (float) cy + 28, (float) W - 20.0f, (float) cy + 28);
    };

    if (tab == 7) return;   // PATCHES: la disegna paintOverChildren
    if (tab == 6) return;   // pagina DRUMS: la disegna il suo componente

    if (tab == 3)
    {
        const int c1 = 100, c2 = 430;
        header ("KNOB", tr ("SENZA SEQUENCER (ARPEGGIO)", "WITHOUT SEQUENCER (ARPEGGIO)"), c1);
        g.setColour (amber);
        g.setFont (font (12.5f, true));
        g.drawText (tr ("CON SEQUENCER (CAVO SEQ)", "WITH SEQUENCER (SEQ CABLE)"), c2, cy + 6, W - c2 - 20, 20, juce::Justification::centredLeft);
        const char* T[5][3] = {
            { "ESP 1", tr ("TIPO DI ARPEGGIO (20 TIPI)", "ARPEGGIO TYPE (20 TYPES)"), tr ("ORDINE DELLE NOTE (20, LA 20 = SPLIT; OLTRE = MODO ARP)", "NOTE ORDER (20, THE 20TH = SPLIT; BEYOND = ARP MODE)") },
            { "ESP 2", tr ("OTTAVE DELL'ARPEGGIO (1-4)", "ARPEGGIO OCTAVES (1-4)"), tr ("SCEGLIE LO SLOT 1-8", "CHOOSES SLOT 1-8") },
            { "ESP 3", tr ("ORDINE DELLE NOTE (12 VARIANTI)", "NOTE ORDER (12 VARIATIONS)"), tr ("VELOCITA' DEGLI STEP", "STEP SPEED") },
            { "ESP 4", tr ("LUNGHEZZA DEL CICLO (3-16 STEP)", "CYCLE LENGTH (3-16 STEPS)"), tr ("DURATA DELLA NOTA (GATE)", "NOTE LENGTH (GATE)") },
            { "ESP 5", tr ("TEMPO: 0 = SYNC ABLETON, 1+ = BPM", "TEMPO: 0 = ABLETON SYNC, 1+ = BPM"), tr ("TEMPO: 0 = SYNC ABLETON, 1+ = BPM", "TEMPO: 0 = ABLETON SYNC, 1+ = BPM") } };
        for (int r = 0; r < 5; ++r)
        {
            const int yy = cy + 38 + r * 38;
            g.setColour (chipBg);
            g.fillRoundedRectangle (24.0f, (float) yy, 62.0f, 28.0f, 3.0f);
            g.setColour (kTextHi);
            g.setFont (font (13.0f, true));
            g.drawText (T[r][0], 24, yy, 62, 28, juce::Justification::centred);
            g.setColour (kTextLo);
            g.setFont (font (13.0f, false));
            g.drawFittedText (T[r][1], c1, yy, c2 - c1 - 12, 28, juce::Justification::centredLeft, 2);
            g.drawFittedText (T[r][2], c2, yy, W - c2 - 24, 28, juce::Justification::centredLeft, 2);
        }
        return;
    }

    if (tab == 5)
    {
        // m112: elenco per presa fisica (nell'ordine dei jack del controller), con l'etichetta scritta sul Korg
        static const char* J[35] = { "ARP", "SEQ", "SPLIT", "HOLD", "SUB", "OCT", "LIVE LOOP", "FOLLOW", "RING", "HOME",
            "LPF MG", "HPF MG", "DRUMS", "FREE", "KICK LFO", "WIDER", "BOTH", "PING PONG", "UNISON", "DETUNE",
            "WHITE", "REV FREEZE", "DLY FREEZE", "DLY DARK", "DLY FB", "DRIVE", "DRIVE TONE", "DRIVE MIX", "SAT", "REV",
            "REV L", "REV DARK", "DLY", "DLY TIME", "EFX D/W" };
        static const int contF[35] = { 1,1,0,1,0,1,1,1,1,0,1,0,0,0,1,1,1,0,1,1,1,1,1,1,1,0,0,0,1,1,1,1,0,1,1 };   // per funzione
        g.setColour (amber);
        g.setFont (font (12.5f, true));
        g.drawText (tr ("CAVI DEL PANNELLO PATCH   (QUADRATO PIENO = LA QUANTITA' SI REGOLA CON VALUE, VUOTO = INTERRUTTORE)", "PATCH PANEL CABLES   (FILLED SQUARE = AMOUNT SET WITH VALUE, EMPTY = SWITCH)"), 24, cy + 6, W - 48, 20, juce::Justification::centredLeft);
        g.setColour (cardLine);
        g.drawLine (20.0f, (float) cy + 28, (float) W - 20.0f, (float) cy + 28);
        const int cols = 3, rowsN = 12, cw = (W - 40) / cols;
        for (int n = 0; n < 35; ++n)
        {
            const int x = 24 + (n / rowsN) * cw, yy = cy + 36 + (n % rowsN) * 30;
            g.setColour (chipBg);
            g.fillRoundedRectangle ((float) x, (float) yy, 34.0f, 24.0f, 3.0f);
            g.setColour (kTextHi);
            g.setFont (font (12.5f, true));
            g.drawText (juce::String (n), x, yy, 34, 24, juce::Justification::centred);
            const int fnN = cp::kPhysToFunc[n];
            const bool contN = fnN >= 0 && contF[fnN];
            g.setColour (contN ? amber : cardLine);
            if (contN) g.fillRect ((float) x + 42, (float) yy + 8, 8.0f, 8.0f);
            else g.drawRect ((float) x + 42, (float) yy + 8, 8.0f, 8.0f, 1.0f);
            g.setColour (kTextLo);
            g.setFont (font (13.0f, false));
            g.drawFittedText (J[n], x + 58, yy, cw - 68, 24, juce::Justification::centredLeft, 1);
        }
        return;
    }

    header (tr ("PER FARE QUESTO", "TO DO THIS"), tr ("FAI COSI'", "DO THIS"), 330);
    const auto& list = TAB[tab];
    const int rh = std::min (34, (ch - 40) / std::max<int> (1, (int) list.size()));
    int yy = cy + 34;
    for (const auto& r : list)
    {
        g.setColour (kTextHi);
        g.setFont (font (13.0f, true));
        g.drawFittedText (tr (r.what, r.whatEn), 24, yy, 296, rh - 2, juce::Justification::centredLeft, 2);
        g.setColour (kTextLo);
        g.setFont (font (13.0f, false));
        g.drawFittedText (tr (r.how, r.howEn), 330, yy, W - 350, rh - 2, juce::Justification::centredLeft, 2);
        g.setColour (juce::Colour (0xff2e2e2c));
        g.drawLine (20.0f, (float) yy + rh - 1, (float) W - 20.0f, (float) yy + rh - 1);
        yy += rh;
    }
}
