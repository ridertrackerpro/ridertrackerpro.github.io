#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>
#include <vector>
#include "Arp.h"
#include "Chords.h"
#include "Engine.h"
#include "Cables.h"
#include "MidiMonitor.h"
#include "Reverb.h"
#include "Phaser.h"
#include "Flanger.h"
#include "ParamList.h"
#include "Sequencer.h"
#include "LedOut.h"
#include "MidiOut.h"

class CarboneProcessor : public juce::AudioProcessor
{
public:
    CarboneProcessor();
    ~CarboneProcessor() override { aliveFlag->store (false); }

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
    const cp::EngineParams& engineParams() const { return params; }
    juce::File presetDir; // cartella dei preset (%APPDATA%\PolyCarbon\presets)

    // preset dal plugin (barra in alto): un file XML per preset, nome libero
    juce::String currentPresetName;
    juce::StringArray presetNames() const;
    bool saveNamedPreset (const juce::String& name);
    bool loadNamedPreset (const juce::String& name);
    void syncOsc1IfMissing (const juce::ValueTree& tree);
    void loadInit();   // preset INIT: parametri di default, sequenze vuote, nessun cavo
    bool deleteNamedPreset (const juce::String& name);

    // sequenza dello step sequencer (jack 4): letta e scritta dai preset
    void getSeqBank (std::array<int, 128>& steps, std::array<int, 8>& lens) const;
    void setSeqBank (const std::array<int, 128>& steps, const std::array<int, 8>& lens);
    // per l'interfaccia: modo (0 off, 1 rec, 2 stop, 3 play, 4 revisione), slot mostrato, contenuto degli slot
    int seqUiMode() const { return seqPubMode.load(); }
    int seqUiSlot() const { return seqPubSlot.load(); }
    int seqUiLen (int slot) const { return seqPubLen[(size_t) juce::jlimit (0, 7, slot)].load(); }
    int seqUiStep (int slot, int i) const { return seqPub[(size_t) (juce::jlimit (0, 7, slot) * 16 + juce::jlimit (0, 15, i))].load(); }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void refreshChoices();
    void updateEngineParams();
    float splitGainS = 1.0f;
    int rawKeyNow = -1, bassRaw = -1, bassOct = 0;   // tasto fisico premuto / del basso, senza trasposizione
    float bassVel = 0.79f;
    void handleCC (int cc, int value);
    void applyCables();
    void logMidi (const juce::MidiMessage&);

    // ---- gioco: poly / accordi / arpeggio / latch ----
    void resetPerformance();
    void keyDown (int key, float velocity, juce::int64 timeSamples);
    void keyUp (int key);
    void releaseOrgan();
    void refreshArpSource();
    cp::NoteList<8> chordFor (int key) const;

    static constexpr int kArpTag = 200;
    static constexpr int kSeqTag = 201;

    // ---- step sequencer (jack 4 = SEQ) ----
    cp::Sequencer seq;
    cp::LedOut ledOut;
public:
    cp::MidiOut midiOut;      // MIDI in uscita verso altri synth (pannello MIDI OUT)
private:
    double midiBlockMs = 0.0; // istante di inizio del blocco audio corrente
    int midiOffs = 0;         // campione del blocco a cui si riferiscono le note che partono adesso
    double midiNowMs() const { return midiBlockMs + 1000.0 * (double) midiOffs / sampleRate; }
    bool clkRunning = false, clkGridPrev = false;
    double clkBeats = 0.0;    // battiti accumulati quando il clock gira libero (senza host)
    long long clkNextTick = 0;
    std::array<bool, 128> seqKeyDown {};
    bool ledEverOn = false;
    std::array<bool, 128> keyBass {};   // tasto premuto come basso a mano (split senza Shift)
    // feedback sulla spia TRIG: impulso singolo o lampi (ottave); solo thread audio
    bool fxOn[24] {}; int fxLen[24] {}; int fxN = 0, fxPos = 0; long fxLeft = 0; int lastOctFx = 0; bool fxAllLeds = false;
    void fxAdd (bool on, double sec) { if (fxN < 24) { fxOn[fxN] = on; fxLen[fxN] = std::max (1, (int) (sec * sampleRate)); ++fxN; } }
    void fxStart() { fxPos = 0; fxLeft = fxN > 0 ? fxLen[0] : 0; }
    void ledPulse() { fxN = 0; fxAllLeds = false; fxAdd (true, 0.08); fxStart(); }
    void ledAllBlink() { fxN = 0; fxAllLeds = true; fxAdd (true, 0.5); fxAdd (false, 0.5); fxStart(); }   // tutte le spie: mezzo secondo accese, mezzo spente
    void ledCount (int n)   // n lampi lenti; 0 = strobo di 5 lampi veloci
    {
        fxN = 0; fxAllLeds = false;
        if (n <= 0) for (int i = 0; i < 5; ++i) { fxAdd (true, 0.04); fxAdd (false, 0.04); }
        else for (int i = 0; i < std::min (n, 3); ++i) { fxAdd (true, 0.25); fxAdd (false, 0.25); }
        fxStart();
    }
    // spie del sequencer; in modo ARP la spia volume lampeggia piu' veloce (circa 4 volte al secondo)
    int seqLedMask() const
    {
        int m = seq.ledMask();
        if (seqArpMode)
        {
            const long long per = std::max (4LL, (long long) sampleRate / 4);
            m = (m & ~16) | ((sampleClock % per) < per / 2 ? 16 : 0);
        }
        return m;
    }
    bool fxActive() const { return fxPos < fxN; }
    bool fxLevel() const { return fxPos < fxN && fxOn[fxPos]; }
    void fxAdvance (int n)
    {
        while (n > 0 && fxPos < fxN)
        {
            const int m = (int) std::min<long> ((long) n, fxLeft);
            fxLeft -= m; n -= m;
            if (fxLeft <= 0) { ++fxPos; if (fxPos < fxN) fxLeft = fxLen[fxPos]; }
        }
    }
    std::array<std::atomic<int>, 128> seqPub {};
    std::array<std::atomic<int>, 8> seqPubLen {};
    std::atomic<int> seqPubSlot { 0 }, seqPubMode { 0 };
    std::array<int, 128> pendingSeq {};
    std::array<int, 8> pendingSeqLen {};
    std::atomic<bool> seqPending { false };
    void applySeqEvent (const cp::SeqEvent& e);
    void applySeqEvents();
    void publishSeq();
    void seqBeep (int type);
    void queueBeep (std::initializer_list<std::pair<float, int>> segs);
    struct BeepSeg { float f = 0.0f; int len = 0; };
    std::array<BeepSeg, 4> beepSegs {};
    int beepN = 0, beepIdx = 0;

    cp::SynthEngine engine;
    cp::Reverb reverb;
    cp::Flanger flanger, flangerR; float flangerAmt = 0.0f;   // mod wheel: flanger (stereo)
    cp::Phaser phaser, phaserR; // L e R: LFO in opposizione di fase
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
    std::array<signed char, 128> keyOct {};      // ottave di trasposizione applicate a ogni tasto quando e' stato premuto (il rilascio usa la stessa)
    int bassKey = -1;                           // nota del basso a mano (tastiera divisa): resta finche' non ne suoni un'altra
    static constexpr int kSplitNote = 65;       // F3 (3 tasti bianchi sopra C3): sotto = basso a mano, da qui in su = arpeggio
    bool splitActive() const { return splitJack && params.playMode != 0; }   // split dell'arpeggio: cavo 26 inserito
    bool splitJack = false;
    int octBass = 0, octArp = 0, lastJackOct = 0; bool octSplit = false; std::array<int, 128> arpOff {};   // split: ottave separate di basso e arpeggio (Shift + VALUE = arpeggio)
    bool seqArpMode = false;   // ESP 1 oltre lo split: il sequencer continua a girare e i tasti = basso, Shift + tasto = arpeggio
    std::array<cp::NoteList<8>, 128> keyNotes; // note generate da ogni tasto (modo poly)
    std::array<int, 128> keyTag {};
    int lastPlayMode = 0;
    int lastLiveSig = -1;
    cp::CableDecoder cableDec;
    std::array<bool, cp::kNumJacks> cableOn {};
    float wheelValue = 0.0f;
    bool volumePicked = false;
    bool layerArmed = false;   // GROWL e' l'ultima manopola mossa: la manopola VALUE (CC25, ex HOLD) regola il volume dello sweep; VOL/LVL e' sempre il volume generale
    bool layerPicked = false;
    float lastKnob7 = 0.5f;
    std::array<float, 128> lastKnobCc {};   // ultima posizione delle manopole EG2/CUTOFF (per Shift + manopola, relativo)
    bool attackPicked = false;
    float lastKnob14 = 0.5f;
    bool morphPicked = false;
    float potValue = 0.5f;                       // manopola VOLUME (CC 7) = potenziometro generico
    std::array<float, cp::kNumJacks> potAtInsert {};
    std::array<bool, cp::kNumJacks> engaged {};
    std::array<bool, cp::kNumJacks> needPickup {};   // valore ripreso da preset: la manopola lo riprende passandoci sopra
    std::array<float, cp::kNumJacks> jackValue {};   // valore memorizzato di ogni jack
    std::array<long, cp::kNumJacks> insertStamp {};
    long stampCounter = 0;
    int activeJack() const;
    void potMoved();

    // ---- preset: Shift + tasto = richiama, Shift tenuto 10 s + tasto = salva ----
    std::shared_ptr<std::atomic<bool>> aliveFlag = std::make_shared<std::atomic<bool>> (true);
    cp::JackState pendingJacks;
    std::atomic<bool> jackPending { false };
    std::atomic<int> beepReq { 0 };
    int beepLeft = 0, beepTotal = 1;
    float beepFreq = 800.0f, beepPhase = 0.0f;
    juce::int64 shiftDownAt = 0;
    bool shiftArmed = false;
    std::array<bool, 128> noteConsumed {};
    cp::JackState jackSnapshot() const;
    void applyJackState (const cp::JackState&);
    void presetKey (int slot, bool save);
    void savePresetFile (int slot, const cp::JackState&);
    bool writePresetFile (const juce::File&, const cp::JackState&);
    bool readPresetFile (const juce::File&);
    void loadPresetFile (int slot);
    juce::File presetFile (int slot) const { return presetDir.getChildFile (juce::String (slot).paddedLeft ('0', 3) + ".xml"); }
    void cableEvent (const cp::CableEvent& e);
    void rebuildOrgan();
    juce::int64 sampleClock = 0, lastKeyDownTime = -1000000;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CarboneProcessor)
};
