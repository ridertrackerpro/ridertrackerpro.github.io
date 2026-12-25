#include "PluginEditor.h"
#include <vector>

namespace
{
const juce::Colour kTextHi (0xfff4f1e8), kTextLo (0xffdcd8cb);
}


// Pannello MIDI OUT: sceglie dove mandare le note (porta + canale) e il clock. Si apre dal pulsante accanto ai preset.
class MidiOutPanel : public juce::Component, private juce::Timer
{
public:
    explicit MidiOutPanel (CarboneProcessor& p) : proc (p)
    {
        static const char* labels[cp::MidiOut::kNumSrc] = { "LIVE NOTES", "ARPEGGIO", "SEQUENCER", "SPLIT BASS", "CLOCK + START/STOP" };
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
        setSize (640, 330);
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
            y += 40;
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
                                          "Elimina preset", "Eliminare \"" + name + "\"?", "Elimina", "Annulla"),
                                      [safe, name] (int r)
                                      {
                                          if (r != 1 || safe == nullptr) return;
                                          safe->proc.deleteNamedPreset (name);
                                          safe->refreshPresets ({});
                                      });
    };
    // schede "come si fa"
    static const char* names[6] = { "SEQUENCER", "SLOT", "ARPEGGIO", "ESP 1-5", "SPIE E BIP", "CAVI" };
    for (int i = 0; i < 6; ++i)
    {
        auto& b = tabBtn[i];
        b.setButtonText (names[i]);
        b.setClickingTogglesState (true);
        b.setRadioGroupId (77);
        b.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff2a2e35));
        b.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xffe8b04a));
        b.setColour (juce::TextButton::textColourOffId, kTextHi);
        b.setColour (juce::TextButton::textColourOnId, juce::Colour (0xff1b1b1a));
        b.setBounds (10 + i * 126, 142, 122, 26);
        b.onClick = [this, i] { tab = i; repaint(); };
        addAndMakeVisible (b);
    }
    tabBtn[0].setToggleState (true, juce::dontSendNotification);
    refreshPresets (proc.currentPresetName);
    startTimerHz (10);
}

CarboneEditor::~CarboneEditor()
{
    stopTimer();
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

    auto* w = new juce::AlertWindow ("Salva preset", "Nome del preset:", juce::MessageBoxIconType::NoIcon);
    w->addTextEditor ("name", suggestion);
    w->addButton ("Salva", 1, juce::KeyPress (juce::KeyPress::returnKey));
    w->addButton ("Annulla", 0, juce::KeyPress (juce::KeyPress::escapeKey));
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
    repaint (0, 84, getWidth(), 54);   // stato del sequencer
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

    const juce::Colour amber (0xffe8b04a), cardBg (0xff232322), cardLine (0xff3a3a38), chipBg (0xff2f343c);
    auto font = [] (float h, bool bold) { return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain)); };
    const int W = getWidth();

    // ---------------------------------------------------------------- stato del sequencer (slot 1-8 e note dello slot attivo)
    {
        static const char* modeName[5] = { "SEQUENCER SPENTO (CAVO 4 NON INSERITO)", "REGISTRAZIONE", "STOP", "PLAY", "REVISIONE" };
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
        static const char* nn[12] = { "DO", "DO#", "RE", "RE#", "MI", "FA", "FA#", "SOL", "SOL#", "LA", "LA#", "SI" };
        juce::String notes;
        const int len = proc.seqUiLen (sl);
        for (int i = 0; i < len; ++i)
        {
            const int v = proc.seqUiStep (sl, i);
            notes << (v < 0 ? juce::String ("-") : juce::String (nn[v % 12]) + juce::String (v / 12 - 1)) << "  ";
        }
        g.setColour (kTextLo);
        g.setFont (font (12.5f, false));
        g.drawFittedText (len > 0 ? "NOTE: " + notes : juce::String ("SLOT VUOTO"), 20, 113, W - 40, 20, juce::Justification::centredLeft, 1);
    }

    // ---------------------------------------------------------------- schede "PER FARE QUESTO / FAI COSI'"
    struct Row { const char* what; const char* how; };
    static const std::vector<Row> TAB[6] = {
        { // SEQUENCER
            { "ATTIVARE IL SEQUENCER", "INSERISCI IL CAVO 4 NEL PANNELLO PATCH" },
            { "REGISTRARE UNA SEQUENZA", "CON LO SLOT VUOTO PREMI UNA NOTA PER OGNI STEP" },
            { "ANDARE ALLO STEP SUCCESSIVO", "TOCCO BREVE DI SHIFT: BIP SUBITO" },
            { "INSERIRE UNA PAUSA", "TOCCO BREVE DI SHIFT SU UNO STEP SENZA NOTA" },
            { "CHIUDERE E FAR PARTIRE", "TIENI SHIFT 2 SECONDI: DOPPIO BIP ACUTO, POI RILASCIA. A 16 STEP SI CHIUDE DA SOLA" },
            { "FERMARE E RIPARTIRE", "CLICK SHIFT (0,1-1 S): IN PLAY = STOP, IN STOP = PLAY DALLO STEP 1" },
            { "TRASPORRE LA SEQUENZA", "IN PLAY PREMI UN TASTO: RESTA FINO AL TASTO DOPO. LA PRIMA NOTA REGISTRATA TORNA ALL'ORIGINALE" },
            { "CORREGGERE UNA NOTA", "CLICK SHIFT (STOP), POI DO3 / DO6 PER SCORRERE, UNA NOTA PER SOSTITUIRE" },
            { "TRASFORMARE UNO STEP IN PAUSA", "IN REVISIONE TIENI SHIFT 4 SECONDI" },
            { "RIFARE LA SEQUENZA", "IN STOP PREMI UNA NOTA: LA VECCHIA RESTA FINCHE' NON CHIUDI LA NUOVA" },
            { "ARPEGGIARE SOPRA LA SEQUENZA", "ESP 1 ALL'ESTREMO (MODO ARP): LA SEQUENZA CONTINUA. TASTI = BASSO, SHIFT + TASTO = ARPEGGIO" } },
        { // SLOT
            { "SCEGLIERE LO SLOT (1-8)", "GIRA ESP 2: 8 ZONE. IL NUMERO E' IN ALTO NELLA FINESTRA" },
            { "REGISTRARE IN UNO SLOT VUOTO", "CLICK SHIFT PER FERMARE, SCEGLI LO SLOT (TRIG FISSA), PREMI UNA NOTA" },
            { "CAMBIARE SLOT MENTRE SUONA", "IL CAMBIO AVVIENE ALLA FINE DEL GIRO. SE LO SLOT E' VUOTO LA SEQUENZA CONTINUA" },
            { "SAPERE QUALE SLOT E' ATTIVO", "LA SPIA TRIG LAMPEGGIA TANTE VOLTE QUANT'E' IL NUMERO" },
            { "CORREGGERE O REGISTRARE", "ESP 2 CAMBIA SLOT SOLO A REGISTRAZIONE ANCORA VUOTA. CON LA REGISTRAZIONE INIZIATA O IN REVISIONE NON FA NIENTE" },
            { "SALVARE TUTTI GLI SLOT", "SAVE O SAVE AS: I PRESET CONTENGONO TUTTI E 8 GLI SLOT" },
            { "CAMBIARE L'ORDINE DELLE NOTE", "GIRA ESP 1: 20 POSIZIONI, LA PRIMA E' L'ORDINE REGISTRATO. OLTRE L'ULTIMA = MODO ARP" },
            { "SUONARE IL BASSO A MANO (SPLIT)", "ESP 1 SULLA POSIZIONE 20: SOTTO IL FA3 BASSO, SOPRA LA SEQUENZA CHE SI TRASPONE" },
            { "CAMBIARE LA VELOCITA'", "GIRA ESP 3 (1/8, 1/16, 1/16 TERZINA, 1/32)" },
            { "ACCORCIARE O ALLUNGARE LE NOTE", "GIRA ESP 4 (GATE)" },
            { "CAMBIARE IL TEMPO", "GIRA ESP 5: 0 = SYNC ABLETON, DA 1 = BPM LIBERI 3-12000" } },
        { // ARPEGGIO
            { "ACCENDERE L'ARPEGGIO", "INSERISCI IL CAVO 2 (CON IL CAVO 4 TOLTO)" },
            { "SCEGLIERE IL TIPO DI ARPEGGIO", "GIRA ESP 1: 20 TIPI" },
                        { "OTTAVE DELL'ARPEGGIO", "GIRA ESP 2: DA 1 A 4 OTTAVE" },
            { "BASSO A MANO (SPLIT)", "INSERISCI IL CAVO 26: TASTI = BASSO, SHIFT + TASTO = ARPEGGIO" },
            { "TENERE LE NOTE SENZA TASTI", "INSERISCI IL CAVO 32 (LATCH)" },
            { "CAMBIARE L'ORDINE DELLE NOTE", "GIRA ESP 3: 12 VARIANTI SULLE STESSE NOTE" },
            { "ACCORCIARE O ALLUNGARE IL CICLO", "GIRA ESP 4: DA 3 A 16 STEP" },
            { "CAMBIARE IL TEMPO", "GIRA ESP 5: 0 = SYNC ABLETON, DA 1 = BPM LIBERI 3-12000" },
            { "ALZARE O ABBASSARE DI OTTAVA", "CAVO 0 E VALUE: TUTTO A SINISTRA -1, CENTRO 0, TUTTO A DESTRA +1" },
            { "OTTAVE IN SPLIT (BASSO / ARPEGGIO)", "CAVO 0 + VALUE = BASSO, SHIFT + VALUE = ARPEGGIO. SI SENTONO SUBITO E RESTANO FINCHE' LO SPLIT E' ATTIVO" },
            { "ALZARE DI UN'OTTAVA", "CAVO 25 (OCT UP)" },
            { "PHASER E FLANGER", "MOD WHEEL: AL CENTRO NIENTE. GIU' = PHASER POI + FLANGER. SU = FLANGER POI + PHASER" } },
        { }, // ESP 1-5 (tabella disegnata a parte)
        { // SPIE E BIP
            { "SPIA PEAK / EG / MG", "PEAK = OGNI STEP, EG = LA NOTA CHE SUONA, MG = STEP DI PAUSA" },
            { "SPIA VOLUME", "LAMPEGGIA PIANO FINCHE' IL CAVO 4 E' INSERITO, VELOCE IN MODO ARP" },
            { "SPIA TRIG", "FISSA = REGISTRAZIONE O SLOT VUOTO, LAMPEGGIA = REVISIONE" },
            { "SPIA TRIG (N LAMPI)", "DOPO ESP 2: TANTI LAMPI QUANT'E' IL NUMERO DELLO SLOT" },
            { "SPIA TRIG (IMPULSO)", "UN IMPULSO QUANDO CAMBIA UN KNOB ESP A SCATTI (NON COL SEQUENCER)" },
            { "SPIA TRIG (OTTAVE)", "N LAMPI LENTI = N OTTAVE. TORNANDO A 0: STROBO DI 5 LAMPI VELOCI" },
            { "BIP BREVE 1000 HZ", "STEP SUCCESSIVO (TOCCO DI SHIFT)" },
            { "DUE BIP", "PAUSA IN REVISIONE (SHIFT 4 SECONDI)" },
            { "BIP LUNGO ACUTO 1600 / GRAVE 500 HZ", "PLAY / STOP" },
            { "DOPPIO BIP 2000 HZ", "GIRO COMPLETO IN REVISIONE; IN REGISTRAZIONE: SHIFT A 2 SECONDI, PUOI RILASCIARE" },
            { "BIP 700 HZ / BIP 300 HZ", "STEP VUOTO IN REVISIONE / ERRORE (CHIUSURA SENZA NOTE)" } },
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

    if (tab == 3)
    {
        const int c1 = 100, c2 = 430;
        header ("KNOB", "SENZA SEQUENCER (ARPEGGIO)", c1);
        g.setColour (amber);
        g.setFont (font (12.5f, true));
        g.drawText ("CON SEQUENCER (CAVO 4)", c2, cy + 6, W - c2 - 20, 20, juce::Justification::centredLeft);
        const char* T[5][3] = {
            { "ESP 1", "TIPO DI ARPEGGIO (20 TIPI)", "ORDINE DELLE NOTE (20, LA 20 = SPLIT; OLTRE = MODO ARP)" },
            { "ESP 2", "OTTAVE DELL'ARPEGGIO (1-4)", "SCEGLIE LO SLOT 1-8" },
            { "ESP 3", "ORDINE DELLE NOTE (12 VARIANTI)", "VELOCITA' DEGLI STEP" },
            { "ESP 4", "LUNGHEZZA DEL CICLO (3-16 STEP)", "DURATA DELLA NOTA (GATE)" },
            { "ESP 5", "TEMPO: 0 = SYNC ABLETON, 1+ = BPM", "TEMPO: 0 = SYNC ABLETON, 1+ = BPM" } };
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
        static const char* J[35] = { "OCT TRANSPOSE", "MG TRI", "ARP", "DRIVE", "SEQUENCER", "PITCH EG", "MG SQR", "SATURATOR", "DELAY FB", "RING",
            "DELAY TIME", "EG1 ATK", "BOTH", "HPF MG", "EG2 SUS", "DELAY DARK", "EG2 DEC", "LPF MG", "EG1 LOOP", "VOLUME",
            "REVERB LONG", "LPF EG2", "EG2 REL", "WHITE NOISE", "SUB", "OCT UP", "SPLIT", "WHEEL", "REVERB DAMP", "REVERB",
            "DIST TONE", "DIST MIX", "LATCH", "DELAY", "FX SEND" };
        static const int cont[35] = { 1,0,0,1,0,1,0,1,1,0,1,1,0,1,0,1,1,1,0,1,1,1,1,1,1,0,0,0,1,1,1,1,0,1,1 };
        g.setColour (amber);
        g.setFont (font (12.5f, true));
        g.drawText ("CAVI DEL PANNELLO PATCH   (QUADRATO PIENO = LA QUANTITA' SI REGOLA CON VALUE, VUOTO = INTERRUTTORE)", 24, cy + 6, W - 48, 20, juce::Justification::centredLeft);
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
            g.setColour (cont[n] ? amber : cardLine);
            if (cont[n]) g.fillRect ((float) x + 42, (float) yy + 8, 8.0f, 8.0f);
            else g.drawRect ((float) x + 42, (float) yy + 8, 8.0f, 8.0f, 1.0f);
            g.setColour (kTextLo);
            g.setFont (font (13.0f, false));
            g.drawFittedText (J[n], x + 58, yy, cw - 68, 24, juce::Justification::centredLeft, 1);
        }
        return;
    }

    header ("PER FARE QUESTO", "FAI COSI'", 330);
    const auto& list = TAB[tab];
    const int rh = std::min (34, (ch - 40) / std::max<int> (1, (int) list.size()));
    int yy = cy + 34;
    for (const auto& r : list)
    {
        g.setColour (kTextHi);
        g.setFont (font (13.0f, true));
        g.drawFittedText (r.what, 24, yy, 296, rh - 2, juce::Justification::centredLeft, 2);
        g.setColour (kTextLo);
        g.setFont (font (13.0f, false));
        g.drawFittedText (r.how, 330, yy, W - 350, rh - 2, juce::Justification::centredLeft, 2);
        g.setColour (juce::Colour (0xff2e2e2c));
        g.drawLine (20.0f, (float) yy + rh - 1, (float) W - 20.0f, (float) yy + rh - 1);
        yy += rh;
    }
}
