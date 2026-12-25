#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>
#include <vector>
#include "Arp.h"
#include "BassPulse.h"
#include "Chords.h"
#include "Engine.h"
#include "Cables.h"
#include "MidiMonitor.h"
#include "Reverb.h"
#include "Phaser.h"
#include "Wider.h"
#include "Flanger.h"
#include "ParamList.h"
#include "Sequencer.h"
#include "FreeSeq.h"
#include "LiveLoop.h"
#include "Drums.h"
#include "LedOut.h"
#include "MidiOut.h"
#include "SerumMap.h"

class CarboneProcessor : public juce::AudioProcessor, private juce::AudioProcessorParameter::Listener
{
public:
    CarboneProcessor();
    ~CarboneProcessor() override { aliveFlag->store (false); for (auto* po : paramObjs) if (po != nullptr) po->removeListener (this); }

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
    int lastPressure = 0;   // Shift: stato immediato (tasti, split, sequencer, GROWL)
    // Il tasto Shift del Korg rimbalza (impulsi fino a ~26 ms misurati): per le manopole doppie
    // il cambio vale solo se resta stabile, cosi' l'aggancio non si azzera a meta' movimento.
    int knobShift = 0;
    bool knobShiftPend = false, knobShiftPendOn = false; juce::int64 knobShiftPendAt = 0;
    std::array<int, 128> pendKnob = [] { std::array<int, 128> a; a.fill (-1); return a; }();
    void knobShiftEvent (bool on, juce::int64 when);
    void knobShiftSettle (juce::int64 now);
    bool dualKnobEvent (int ccn, int value);
    void replayKnobs();
    std::atomic<int> voicesActive { 0 };

    std::vector<double> arpOnSeqPhase;   // test (m193): fase in quarti rispetto alla griglia del sequencer
    std::vector<double> arpOnPhase;   // test: fase (in quarti del giro) di ogni nota dell'arpeggio agganciato al live loop
    double loopPosQ() const { return liveLoop.beatPosNow(); }
    double loopLenQ() const { return liveLoop.loopQuarters(); }
    bool loopHostLocked() const { return liveLoop.lockedToHost(); }
    bool loopPausedNow() const { return liveLoop.pausedByHost(); }
    double loopBpmNow() const { return liveLoop.lockedBpmNow(); }
    int arpSourceCount() const { return arpSource.n; } // note che l'arpeggio sta usando
    cp::EngineParams engineParams() const { return pageFxParams[(size_t) activePageNow()]; }   // parametri con gli effetti della pagina che comanda
    juce::File presetDir; // cartella dei preset (%APPDATA%\PolyCarbon\presets)

    // preset dal plugin (barra in alto): un file XML per preset, nome libero
    juce::String currentPresetName;
    juce::StringArray presetNames() const;
    // ---- DRUMS: libreria dei campioni (pagina DRUMS): 3 kit x 37 tasti, ogni campione suona intonato come e' stato caricato
    juce::String drumPath[5][37];   // [kit][tasto]: 0 = 606, 1 = 808, 2 = 909, 3 = SAMPLER, 4 = CR78
    juce::String drumPresetName;
    juce::File drumDir() const { return presetDir.getSiblingFile ("drumkits"); }
    bool drumLoadFile (int kit, int slot, const juce::File& f);
    void drumClear (int kit, int slot);
    void drumAudition (int kit, int slot) { drums.trigger (slot, 1.0f, kit); }
    void drumReloadAll();
    juce::StringArray drumPresetNames() const;
    bool saveDrumPreset (const juce::String& name);
    bool loadDrumPreset (const juce::String& name);
    bool deleteDrumPreset (const juce::String& name);
    bool saveDrumDefault();
    juce::String drumsToXml() const;
    void drumsFromXml (const juce::String& xml);
    bool drumsInit = false;
    bool saveNamedPreset (const juce::String& name);
    bool loadNamedPreset (const juce::String& name);
    void syncOsc1IfMissing (const juce::ValueTree& tree);
    void loadInit();   // preset INIT: parametri di default, sequenze vuote, nessun cavo
    bool deleteNamedPreset (const juce::String& name);

    // sequenza dello step sequencer (jack 4): letta e scritta dai preset
    using SeqBankArr = std::array<int, 8 * cp::Sequencer::kMax>;
    void getSeqBank (SeqBankArr& steps, std::array<int, 8>& lens) const;
    void setSeqBank (const SeqBankArr& steps, const std::array<int, 8>& lens);
    // per l'interfaccia: modo (0 off, 1 rec, 2 stop, 3 play, 4 revisione), slot mostrato, contenuto degli slot
    int seqUiMode() const { return seqPubMode.load(); }
    int seqUiSlot() const { return seqPubSlot.load(); }
    int seqUiLen (int slot) const { return seqPubLen[(size_t) juce::jlimit (0, 7, slot)].load(); }
    int seqUiStep (int slot, int i) const { return seqPub[(size_t) (juce::jlimit (0, 7, slot) * cp::Sequencer::kMax + juce::jlimit (0, cp::Sequencer::kMax - 1, i))].load(); }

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
    void resetPerformance (bool fade = false);   // fade: fine di una funzione, le voci di funzione sfumano (m204)
    void keyDown (int key, float velocity, juce::int64 timeSamples);
    void keyUp (int key);
    void releaseOrgan();
    void refreshArpSource();
    cp::NoteList<8> chordFor (int key) const;

    static constexpr int kArpTag = 200;
    static constexpr int kSeqTag = 201;
    static constexpr int kFreeTag = 203;   // FREE (prima usava kSeqTag insieme a SEQ)
    static constexpr int kLoopTag = 202;   // LIVE LOOP
    static constexpr int kSerumLoopTag = 206;   // m218/m219: note SERUM registrate nel LIVE LOOP: tag 206..212 (uno per strumento), escono solo sul MIDI (voce muta), anche se poi inserisci BASS
    static constexpr int kBassLoopTag = 205;   // m213: note del basso registrate nel LIVE LOOP: suonano col suono del basso
    static constexpr int kBassTag = 204;   // m200: BASSO (jack RING), pagina 5

    // ---- step sequencer (jack 4 = SEQ) ----
    cp::Sequencer seq;
    cp::LedOut ledOut;
    int lastLed = -1;
    void pushLed (int m);
public:
    bool freeOnNow() const { return freeSeq.active(); }
    bool drumsMutedNow() const { return liveLoop.drumMuted(); }
    int freeModeNow() const { return (int) freeSeq.mode(); }
    int ledNow() const { return lastLed; }   // ultima maschera delle spie (per i test)
    bool cableOnForTest (int fn) const { return cableOn[(size_t) fn]; }   // funzione attiva (per i test)
    float pageReverbForTest (int pg) const { return pageFxParams[(size_t) pg].reverbAmt; }
private:

    // ---- sequencer a mano libera (jack FREE = funzione 11, slot ex EG1 ATK) ----
    cp::FreeSeq freeSeq;
    cp::LiveLoop liveLoop;
    cp::DrumKit drums;
    bool drumsWas = false;
    bool arpOverFree = false;
    long homeStamp = 0;     // HOME: ultimo inserimento del jack che riporta i comandi su ARP/SPLIT
    bool seqHeldByHost = false;   // sequencer fermo perche' l'host e' in Stop
    int loopLeaveFn = -1, freeOutFn = -1;   // jack di pagina (ARP, SPLIT, SEQ, FREE, LIVE LOOP) che ha coperto il loop / FREE: staccato oltre i 3 s la pagina sotto torna a comandare
    bool seqUnderLoop = false;   // LIVE LOOP inserito dopo SEQ: Shift e tasti sono del loop
    bool seqOut = false;    // FREE e' la pagina attiva: il sequencer a passi gira in sottofondo senza rispondere a tasti, Shift e ESP
    bool arpOut = false;    // ARP/SPLIT in HOLD con un'altra pagina inserita dopo: l'arpeggio continua, i tasti suonano un suono normale
    bool arpOverSeqLoop = false, arpActiveNow = false;   // m193
    double hostBpmSeen = 0.0;
    bool arpUnderSeq = false; // SEQ inserito dopo ARP/SPLIT in HOLD: l'arpeggio resta in sottofondo
    std::array<bool, 128> keyPoly {};   // tasto suonato come suono normale mentre l'arpeggio e' in sottofondo
    bool freeOut = false;   // un altro jack e' stato inserito dopo FREE: il giro suona ma tasti e Shift non sono piu' suoi
    int lastDrum = 0;
    float drumSatAmt = 0.0f, drumPhAmt = 0.0f, drumFlAmt = 0.0f, drumWideAmt = 0.0f, wideRatio = 0.0f;   // ultimi valori di saturazione, phaser, flanger, wider: cambiano solo con colpi che li hanno
    float drumRevDecay = 0.5f, drumRevDamp = 0.5f;   // ultimi decadimento / smorzamento del riverbero della batteria (cambiano solo con colpi con riverbero)
    bool volPickup = false; float lastVolCC = 0.0f;   // dopo VOL/LVL usato come master drums: fuori dal loop il volume del synth riparte solo quando la manopola lo raggiunge (niente salti)
    bool drumPadMute[37] = {};   // mute dei singoli suoni di batteria (tasti) dentro il live loop
    int padMuteMode = 0;         // portamento tutto a sinistra = -1 (i tasti mutano), tutto a destra = +1 (i tasti riattivano)
    std::array<float, 6> drumKn {};  std::array<bool, 6> drumKnSet {};   // ATK DEC SUS REL CUT mosse dentro le drums
    float drumPitch = 0.0f;   // semitoni, dalla manopola PITCH del VCO2 dentro il live loop   // LIVE LOOP (jack ex OCT UP): registra al volo senza tempo e ripete; non tocca arpeggio, freeze e altri jack
    static constexpr float kDrumBoost = 1.995f;   // +6 dB sulle drums (m193)
    // m205: MIXER di HOME. In HOME le ESP sono i volumi delle pagine: 1 ARP/SPLIT, 2 SEQ+FREE, 3 LIVE LOOP, 4 BASSO (anche il basso dello SPLIT), 5 DRUMS; il portamento e' il TEMPO.
    // Ogni manopola agisce solo dopo l'aggancio (passa sul valore attuale); uscendo e rientrando in HOME si riaggancia. Non si salva nei preset.
    std::array<float, 7> mixVal { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f };   // m209: ARP, SEQ, FREE, LOOP, BASSO, SUB, DRUMS;   // 1 = livello di sempre; il volume e' mixVal^2
    std::array<bool, 7> mixMute { false, false, false, false, false, false, false };   // m209: mute dei canali dai tasti di HOME
    std::array<bool, 7> mixHook { false, false, false, false, false, false, false };
    std::array<int, 7> mixLast { -1, -1, -1, -1, -1, -1, -1 };
    bool mixHomeWas = false;
    bool shiftHome = false;   // m209: lo Shift premuto in HOME e' solo della regia (conferma la scena)
    int homeZone = 0;         // m209: scena scelta con LPF CUTOFF in HOME (1-10, 0 = nessuna)
    float mixDrums = 1.0f;
    float mixSub = 1.0f;   // m209: volume del SUB (separato dal basso)
    // m210: SIDECHAIN. Sorgente = campioni della batteria col nome "kick"; abbassa tutto il synth (non la batteria). Attacco 0 ms, rilascio 100 ms.
    float masterVal = 1.0f, masterG = 1.0f;   // m211: in HOME la manopola VOLUME e' il volume master di tutto (volume = valore^2, tutta a destra = livello pieno)
    float drumDuck = 1.0f;   // m226: abbassamento della cassa per i suoni delle drums con SIDECHAIN
    bool scWas = false;   // m226: il sidechain stava scattando (per il lampo della spia)
    float scThr = 1.0f;    // soglia 0..1 (ESP 1 in HOME): 0 = -60 dB (scatta sempre), 1 = 0 dB = spento
    float scEnv = 0.0f;    // inseguitore di picco del segnale kick
    float scGain = 1.0f;   // guadagno applicato al synth (1 = nessuna riduzione)
    void mixKnob (int ch, int value);
    void applyMix();
    void applyTempoCc (int value);
    float drumMaster = 1.0f;   // volume generale della batteria (manopola VOL/LVL dentro il live loop con DRUMS; 1 = livello di base)
    std::array<bool, 128> freeKeyDown {};
    bool applyingFree = false;
    juce::Thread::ThreadID audioThreadId = nullptr;
    std::vector<int> paramIdxOfJuce;           // indice del parametro JUCE -> indice in paramObjs
    int iArpTempo = -1, iArpSync = -1;
    std::vector<float> freeSnapBuf;
    std::array<int, 32> clickOff {}; std::array<int, 32> clickAcc {}; int clickN = 0;   // click del metronomo: campione del blocco e accento
    int clickLeft = 0, clickTotal = 1; float clickFreq = 1000.0f, clickPhase = 0.0f;
    mutable juce::SpinLock freeLock;
    juce::String freeTextPub, freeTextPending;
    std::atomic<bool> freePending { false };
    void parameterValueChanged (int index, float newValue) override;
    void parameterGestureChanged (int, bool) override {}
    void applyFreeEvent (const cp::FreeEvent& e, int at);
    void applyFreeEvents (int at);
    void applyLoopEvents (int at);
    void publishFreeTake();
    juce::String freeTakeToText (const cp::FreeTake& t) const;
    cp::FreeTake freeTakeFromText (const juce::String& s) const;
public:
    juce::String getFreeText() const { const juce::SpinLock::ScopedLockType l (freeLock); return freeTextPub; }
    void setFreeText (const juce::String& t) { { const juce::SpinLock::ScopedLockType l (freeLock); freeTextPub = t; freeTextPending = t; } freePending.store (true, std::memory_order_release); }
private:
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
    std::atomic<bool> serumRoute { false };   // m214: pagina BASSO aperta dal jack LPF-MG (SERUM): il basso suona Serum via MIDI OUT, muto in PolyCarbon
    std::array<bool, 128> keyBass {};   // tasto premuto come basso a mano (split senza Shift)
    // feedback sulla spia TRIG: impulso singolo o lampi (ottave); solo thread audio
    bool fxOn[64] {}; int fxLen[64] {}; int fxN = 0, fxPos = 0; long fxLeft = 0; int lastOctFx = 0; bool fxAllLeds = false;
    void fxAdd (bool on, double sec) { if (fxN < 64) { fxOn[fxN] = on; fxLen[fxN] = std::max (1, (int) (sec * sampleRate)); ++fxN; } }
    void fxStart() { fxPos = 0; fxLeft = fxN > 0 ? fxLen[0] : 0; }
    void ledPulse() { fxN = 0; fxAllLeds = false; fxAdd (true, 0.08); fxStart(); }
    bool valueIdle = false;
    int lastArpBpm = -1, lastDlyBpm = -1;
    void ledStrobe() { fxN = 0; fxAllLeds = true; for (int i = 0; i < 10; ++i) { fxAdd (true, 0.05); fxAdd (false, 0.05); } fxStart(); }   // 1 secondo di strobo su tutte le spie: il valore e' tornato a 120 BPM
    void ledAllBlink() { fxN = 0; fxAllLeds = true; fxAdd (true, 0.5); fxAdd (false, 0.5); fxStart(); }   // tutte le spie: mezzo secondo accese, mezzo spente
    std::atomic<int> blockedCount { 0 };   // m218: quante volte e' partito il blocco (per i test)
    void ledBlocked() { ++blockedCount; fxN = 0; fxAllLeds = true; for (int i = 0; i < 5; ++i) { fxAdd (true, 0.04); fxAdd (false, 0.04); } fxStart(); }   // m206: funzione bloccata dal workflow = 5 lampeggi di tutte le spie
    void ledPickup() { fxN = 0; fxAllLeds = false; for (int i = 0; i < 3; ++i) { fxAdd (true, 0.08); fxAdd (false, 0.0867); } fxStart(); }   // m133: la manopola ha agganciato il valore: 3 lampi in mezzo secondo sulla spia TRIG
    void ledCount (int n)   // n lampi lenti; 0 = strobo di 5 lampi veloci
    {
        fxN = 0; fxAllLeds = false;
        if (n <= 0) for (int i = 0; i < 5; ++i) { fxAdd (true, 0.04); fxAdd (false, 0.04); }
        else for (int i = 0; i < std::min (n, 3); ++i) { fxAdd (true, 0.25); fxAdd (false, 0.25); }
        fxStart();
    }
    void ledDest (int n)   // m219: strumento SERUM scelto con ESP 1: n lampi (1..7) di tutte le spie, ogni volta che cambia
    {
        fxN = 0; fxAllLeds = false;
        for (int i = 0; i < std::max (1, n); ++i) { fxAdd (true, 0.12); fxAdd (false, 0.12); }
        fxStart();
    }
    // numero del preset sulla spia TRIG: decine = lampi lunghi, unita' = lampi corti (11 = 1 lungo + 1 corto)
    static std::vector<std::pair<bool, double>> presetLedPattern (int n)
    {
        std::vector<std::pair<bool, double>> v;
        const int t = std::min (9, n / 10), u = n % 10;
        for (int i = 0; i < t; ++i) { v.push_back ({ true, 0.7 }); v.push_back ({ false, 0.3 }); }
        if (t > 0 && u > 0) v.push_back ({ false, 0.4 });
        for (int i = 0; i < u; ++i) { v.push_back ({ true, 0.15 }); v.push_back ({ false, 0.25 }); }
        return v;
    }
    void ledPresetNumber (int n)
    {
        fxN = 0; fxAllLeds = false;
        for (const auto& e : presetLedPattern (n)) fxAdd (e.first, e.second);
        if (fxN > 0) fxStart();
    }
    int selLast = -1; bool selPendingLed = false; double selChangeAt = 0.0;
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
    std::array<std::atomic<int>, 8 * cp::Sequencer::kMax> seqPub {};
    std::array<std::atomic<int>, 8> seqPubLen {};
    std::atomic<int> seqPubSlot { 0 }, seqPubMode { 0 };
    SeqBankArr pendingSeq {};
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
    struct FadeScope   // m204: dentro questo blocco i rilasci delle voci di funzione (tag >= 200) diventano sfumature da 10 s
    {
        cp::SynthEngine& e; bool old;
        FadeScope (cp::SynthEngine& en, bool on) : e (en), old (en.fadeOnEnd) { e.fadeOnEnd = on || old; }
        ~FadeScope() { e.fadeOnEnd = old; }
    };
    // REV FREEZE (m134, a strati): copie congelate del riverbero (coda infinita), indipendenti da quello principale; fino a 4 insieme.
    // Ogni inserimento del jack crea uno strato nuovo; staccando, lo strato resta e sfuma in 15 s col livello che aveva.
    struct RvFrz { cp::Reverb rev; bool active = false, held = false, fading = false; float lev = 0.0f, fade = 0.0f; };
    // m191: ogni pagina (0 normale, 1 ARP, 2 SEQ, 3 FREE, 4 LIVE LOOP) ha la sua catena di effetti: riverbero e freeze, phaser, flanger, wider
    struct PageFx
    {
        cp::Reverb reverb;
        std::array<RvFrz, 4> rvFrz;
        float rvAbsent = 0.0f;   // secondi con il jack REV FREEZE staccato
        int rvFrzCur = -1, rvFrzIns = 0, rvFrzInsSeen = 0;
        bool rvFrzOn = false;
        float rvFrzLevel = 0.0f;
        cp::Wider wider;
        cp::Flanger flanger, flangerR;
        cp::Phaser phaser, phaserR;
        float phAmt = 0.0f, flAmt = 0.0f;   // phaser e flanger della pagina (restano come erano quando esci)
    };
    std::array<PageFx, cp::SynthEngine::kPages> pgx;
    std::array<cp::EngineParams, cp::SynthEngine::kPages> pageFxParams;
    std::array<bool, cp::kNumJacks> fxDrums {};   // m210: jack inserito mentre si era in DRUMS: il suo effetto vale solo per la batteria, mai per le altre pagine
    std::array<int, cp::kNumJacks> fxOwner {};   // pagina a cui appartiene ogni jack di effetto (quella attiva quando e' stato inserito)
    std::array<int, cp::SynthEngine::kPages> dlyFrzInsP {};
    int activePageNow() const;   // pagina che comanda adesso (0 normale, 1 ARP, 2 SEQ, 3 FREE, 4 LIVE LOOP)
    int loopLeave = 0, loopLeaveSeen = 0, loopCloseSeen = 0;
    std::array<bool, cp::kNumJacks> fxDead {};   // jack effetto ancora inseriti dopo la chiusura di una registrazione: spenti finche' non si tolgono e rimettono
    // m196: pad MIDI (porta separata, note 36..47 = 12 tasti = jack virtuali; click encoder 1 = filtro DJ sul master)
    int padKit = -1;                         // tasto batteria del pad (0 = 606, 1 = 808, 2 = 909, 3 = SAMPLER): quel kit comanda; -1 = decide ESP 1
    int drumKit = 2;                         // m208: kit scelto con ESP 1 nella pagina DRUMS (0 = 606, 1 = 808, 2 = 909, 3 = SAMPLER, 4 = CR78); all'avvio 909
    bool padJacksOn = false;                 // m196: i tasti del pad come jack virtuali sono SPENTI (tornati alla logica dei soli jack veri); i test li accendono
    bool djMode = false;                     // CC22 (click encoder 1): CC20 comanda il filtro DJ del master invece del MIX VCO1
    int djLastCc = -1; float djPos = 0.0f;   // posizione relativa -1 (low pass chiuso) .. 0 (piatto) .. +1 (high pass chiuso)
    float djLp[2][2] = {}, djHp[2][2] = {};   // stati dei filtri del master [canale][stadio] (2 stadi = 12 dB/ott)
    void padPress (int n);
    int loopEnter = 0, loopEnterSeen = 0;   // m195: inserire una batteria (TR606/808/909) fa rientrare il loop anche se un altro jack l'aveva coperto
    int loopIns = 0, loopInsSeen = 0;   // LIVE LOOP: conta gli inserimenti del jack (riattacco entro i 5 s = nuovo strato)
    float flangerAmt = 0.0f;   // mod wheel: flanger (stereo)
    // BATTERIA: catena di effetti propria (fase, flanger, riverbero, apertura stereo). Ogni colpo registrato porta l'istantanea degli effetti con cui e' stato suonato
    // e la rimette al suo ritorno: fuori dal live loop gli effetti nuovi toccano solo il synth.
    struct DrumFx { float phaser = 0.0f, flanger = 0.0f, send = 0.0f, wide = 0.0f, decay = 0.5f, damp = 0.5f, sat = 0.0f, dTime = 0.5f, dFb = 0.3f, dWow = 0.2f, dTone = 0.6f, dAmt = 0.0f, fxWet = 1.0f; int dPP = 0; int kit = -1; };   // kit = il kit con cui e' stato suonato il colpo (-1 = quello attuale)
    std::vector<DrumFx> drumFxTab { DrumFx {} };
    DrumFx drumFxNow;
    DrumFx drumDlyFx;   // ultimi parametri del delay della batteria (tempo, feedback, tono...)
    void drumHit (int id, float level, const DrumFx& f);
    // m197: effetti per suono, regolabili anche dopo la registrazione: riverbero, delay e wider dell'ultimo tasto premuto valgono per tutti i suoi colpi
    struct DrumOv { bool rev = false, dly = false, wide = false; DrumFx fx; };
    std::array<DrumOv, 40> drumOv {};
    int drumOvMask = 0, drumAnyOv = 0; bool drumSelSet = false;
    void applyDrumOv();
    static int ovGroup (int fn) { return (fn == 29 || fn == 20 || fn == 28) ? 1 : (fn == 33 || fn == 8 || fn == 10 || fn == 22 || fn == 15) ? 2 : fn == 19 ? 4 : 0; }
    cp::SynthEngine engineD;   // solo per saturatore e delay della batteria
    cp::Saturator satDrumL, satDrumR; cp::Ds1 distDrumL, distDrumR;   // m191: DRIVE e SAT sono GLOBALI sulla batteria (riverbero e delay restano colpo per colpo)
    bool drumFxDirty = true;
    bool keysSynth = false;   // dentro il live loop con DRUMS: true = i tasti suonano il synth (stacco/riattacco del jack LIVE LOOP), la batteria registrata continua
    bool valueToFx = false;   // dentro il live loop con DRUMS: l'ultimo jack inserito e' un effetto, VALUE regola lui invece del volume del colpo
    cp::Reverb reverbD; cp::Wider widerD; cp::Flanger flangerD, flangerDR; cp::Phaser phaserD, phaserDR;
    float drumTail = 0.0f;   // secondi di coda ancora da elaborare dopo l'ultimo colpo
    int drumFxId (const DrumFx& f);
    DrumFx liveDrumFx() const;
    cp::EngineParams params;

    std::vector<std::atomic<float>*> rawFloat, rawChoice;
    std::vector<juce::RangedAudioParameter*> paramObjs; // ordine = cp::paramId(i)
    std::vector<float> smoothed;
    float smoothK = 0.05f;
    float fxK = 0.01f; // master effetti: scorrimento lento (circa 0,35 s)
    std::array<float, cp::SynthEngine::kPages> fxSlowP { -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f }, fxWetSP { 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f };   // per pagina
    void applyFxFor (cp::EngineParams& p, int page, bool ownOnly = false);
    cp::EngineParams drumFxP;   // m207: effetti delle DRUMS = solo i jack inseriti mentre sei in DRUMS (pagina 4); quelli di altre pagine non arrivano alla batteria
    // m193: ogni pagina e' un synth a se': ha il suo set di controlli (oscillatori, mixer, filtri, inviluppi, modulazioni, volume)
    std::vector<int> pageParamIdx;                                      // parametri che cambiano con la pagina (indici in paramObjs)
    std::vector<bool> isPageParam;
    std::array<std::vector<float>, cp::SynthEngine::kPages> pageVals;   // valori (0..1) di ogni pagina quando non e' quella attiva
    std::array<bool, cp::SynthEngine::kPages> pageInit {};
    int curPage = 0;
    std::array<bool, 128> pickArm {};                                   // manopola da riagganciare dopo un cambio di pagina
    std::array<std::vector<float>, cp::SynthEngine::kPages> pendingPageVals;
    std::array<bool, cp::SynthEngine::kPages> pendingPageInit {};
    std::atomic<bool> pagesPending { false };
    void initPageParams();
    void switchPage (int np);
    void fillSound (cp::EngineParams& ep, int pg) const;
    void applyJackSynthFor (cp::EngineParams& p, int pg);
    double sampleRate = 44100.0;

    std::array<std::atomic<int>, 128> ccToParam;

    // stato di gioco
    cp::ArpRunner arp;
    // m200: PAGINA BASSO (jack RING) = pagina 5, un secondo "arpeggiatore" che suona da basso con i suoi due oscillatori e il suo suono.
    // I tasti vanno al basso quando RING e' l'ultima pagina inserita; HOLD (se inserito) tiene il basso; il disegno e il tempo sono quelli dell'arpeggio.
    cp::BassPulse bassPulse; std::vector<cp::BassPulse::Event> bassEvents;
    double bassFreeBeat = 0.0, bassStepSamp = 0.0; bool bassPulsingWas = false;
    bool bassPatFresh = true; int bassPatBase = 0;   // m207: il disegno di note riparte dalla prima nota a ogni tasto nuovo
    int bassNote = 0, bassRhy = 0, bassDiv = 0; float bassGate = 0.6f;   // disegno di note, disegno ritmico, divisione (0 continuo, 1 = 1/4, 2 = 1/8, 3 = 1/16), lunghezza della nota
    cp::NoteList<8> bassKeys; int bassRoot = -1; float bassVel2 = 0.79f; bool bassLatched = false;   // tasti del basso premuti, nota che suona, tenuta da HOLD
    std::array<bool, 128> keyIsBass {};
    bool bassJackIn = false, serumJackIn = false;   // m218: i due jack della pagina 5 (BASS presa 8, SERUM presa 10) uno per uno
    long bassJackLeft = 0, serumJackLeft = 0;       // attesa di 5 s dopo lo stacco: poi le sue note escono dal giro
    int serumDest = 0;   // m219: strumento Serum scelto con ESP 1 nella pagina SERUM (0..6)
    int bassFx() const { return serumRoute.load() ? 2 + serumDest : 1; }   // cosa registro nel giro: 1 = BASS, 2..8 = SERUM 1..7
    std::array<bool, 128> bassIgnoreUp {};   // m218: tasti tenuti prima di registrare: il loro rilascio non tocca piu' il basso
    std::array<bool, 128> bassFreeOn {};   // m216: note del basso che suonano in modo LIBERO (ESP 1 al minimo): una voce per tasto, tutte quante
    bool bassFree() const { return bassNote == 0; }   // m216: ESP 1 = prima posizione: il basso e' libero (polifonico, dura quanto il tasto); dalla seconda parte il disegno e i tasti restano attivi
    bool bassEdit() const { return activePageNow() == 5; }   // RING e' l'ultima pagina inserita: ESP e manopole comandano il basso
    void bassKeyDown (int key, float velocity);
    void bassNoteOn (int note, float vel);
    void bassNoteOff();
    int bassRecNote = -1;   // m213: nota del basso che sta suonando e va nel loop
    void bassKeyUp (int key);
    void bassStopAll();
    void bassCutHeld();   // m218: inizia una registrazione: la nota di prova tenuta prima non resta sotto

    std::vector<cp::ArpRunner::Event> arpEvents;
    cp::NoteList<16> heldKeys, latchSet, organKeys;
    cp::NoteList<16> arpSource;
    std::array<signed char, 128> keyOct {};      // ottave di trasposizione applicate a ogni tasto quando e' stato premuto (il rilascio usa la stessa)
    bool followNow = false;                     // jack FOLLOW con SEQ e ARP: tonalita' unica da tasto
    int followBassRaw = -1;                     // tasto fisico che suona il basso FOLLOW
    bool followFreeWas = false;                 // l'arpeggio sta suonando le note del giro FREE
    bool followWas = false;                     // m199: FOLLOW era inserito; allo stacco le note dell'arpeggio (HOLD) tornano
    bool followGate() const { return (freeSeq.active() ? freeSeq.anyLiveHeld() : seq.anyLiveHeld()) || cableOn[(size_t) 32]; }
    bool followPlaying() const { return followNow && (freeSeq.active() ? freeSeq.mode() == cp::FreeSeq::Play : seq.mode() == cp::Sequencer::Play); }   // senza HOLD suona solo con un tasto premuto
    int bassKey = -1;                           // nota del basso a mano (tastiera divisa): resta finche' non ne suoni un'altra
    static constexpr int kSplitNote = 65;       // F3 (3 tasti bianchi sopra C3): sotto = basso a mano, da qui in su = arpeggio
    bool splitActive() const { return splitJack && params.playMode != 0; }   // split dell'arpeggio: cavo 26 inserito
    bool splitJack = false;
    int octBass = 0, octArp = 0, lastJackOct = 0; bool octSplit = false; std::array<int, 128> arpOff {};   // split: ottave separate di basso e arpeggio (Shift + VALUE = arpeggio)
    bool seqArpMode = false;   // ESP 1 oltre lo split: il sequencer continua a girare e i tasti = basso, Shift + tasto = arpeggio
    std::array<cp::NoteList<8>, 128> keyNotes; // note generate da ogni tasto (modo poly)
    std::array<int, 128> keyTag {};
    bool holdOnly = false, lastHoldOnly = false;   // jack HOLD da solo: le note restano suonate dopo aver lasciato i tasti (senza arpeggio)
    std::array<bool, 128> holdSounding {}, physDown {};
    void releaseHold()
    {
        for (int k = 0; k < 128; ++k)
            if (holdSounding[(size_t) k])
            {
                auto& notes = keyNotes[(size_t) k];
                for (int i = 0; i < notes.n; ++i) engine.noteOff (notes.v[(size_t) i], keyTag[(size_t) k]);
                notes.clear(); holdSounding[(size_t) k] = false;
            }
    }
    int lastPlayMode = 0;
    int lastLiveSig = -1;
    cp::CableDecoder cableDec;
    std::array<bool, cp::kNumJacks> cableOn {};
    float wheelValue = 0.0f;
    int wheelCC = 64, wheelOct = 0;           // rotella: valore e ottava (-1/0/+1) mentre il sequencer registra
    bool wheelWasActive = false;
    bool wheelOctActive() const;
    void applyWheel();
    std::array<int, 128> freeKeyNote {};
    std::array<int, 128> loopKeyNote {};
    bool volumePicked = false;
    bool layerArmed = false;   // GROWL e' l'ultima manopola mossa: la manopola VALUE (CC25, ex HOLD) regola il volume dello sweep; VOL/LVL e' sempre il volume generale
    bool layerPicked = false;
    float lastKnob7 = 0.5f;
    // manopole doppie EG2/CUTOFF: riferimento della presa in consegna (VCO2 e, con Shift, VCO1)
    std::array<bool, 128> knobPicked {}, knobPickedS {}, knobSeen {};
    std::array<float, 128> takeK0, takeV0, takeK0S, takeV0S;
    void armTakeover()
    {
        knobPicked.fill (false); knobPickedS.fill (false);
        takeK0.fill (-1.0f); takeK0S.fill (-1.0f); takeV0.fill (0.0f); takeV0S.fill (0.0f);
    }
    std::array<float, 128> lastKnobCc {};   // ultima posizione delle manopole EG2/CUTOFF (per Shift + manopola, relativo)
    std::array<int, 128> ccLastSeen = [] { std::array<int, 128> a {}; a.fill (-1); return a; }();   // m195: ultimo valore accettato di ogni CC (filtro del tremolio a fine corsa)
    std::array<int, 128> ccLastDir {};   // m195: direzione dell ultimo movimento accettato (+1 / -1)
    bool attackPicked = false;
    float lastKnob14 = 0.5f;
    bool morphPicked = false;
    float potValue = 0.5f;                       // manopola VOLUME (CC 7) = potenziometro generico
    std::array<float, cp::kNumJacks> potAtInsert {};
    std::array<bool, cp::kNumJacks> engaged {};
    std::array<long, cp::kNumJacks> graceLeft {};     // campioni mancanti ai 5 s di attesa dopo lo stacco del cavo
    struct TapRec { juce::int64 t; int tag; bool on; int note; };   // test: istante (campioni) di ogni nota che parte, per misurare la sincronia fra arpeggio e basso
    std::array<TapRec, 1024> tapLog {}; int tapN = 0; bool tapLogOn = false;
    public: void tapStart() { tapN = 0; tapLogOn = true; } int tapCount() const { return tapN; } TapRec tapAt (int i) const { return tapLog[(size_t) i]; }
    private:
    bool startedWithSeq = false;                      // m206: workflow. La prima funzione attivata (da zero) decide: se non e' il SEQ, il SEQ e' bloccato finche' non stacchi tutto
    bool anyStarterOn() const { return cableOn[2] || cableOn[4] || cableOn[26] || cableOn[11] || cableOn[25] || cableOn[9]; }   // ARP, SEQ, SPLIT, FREE, LIVE LOOP, RING (basso); batterie, HOLD ed effetti non contano
    std::array<bool, cp::kNumJacks> held {};         // jack tolto con Shift: la funzione resta attiva col suo valore, senza cavo
    std::array<float, cp::kNumJacks> pickPrev {};   // m192: ultima posizione della manopola vista mentre aspetta di riagganciare il valore
    int lastValueJackSeen = -2;                      // m192: jack che comandava VALUE al blocco precedente (cambia con la pagina)
    std::array<bool, cp::kNumJacks> needPickup {};   // valore ripreso da preset: la manopola lo riprende passandoci sopra
    std::array<float, cp::kNumJacks> jackValue {};   // valore memorizzato di ogni jack
    std::array<long, cp::kNumJacks> insertStamp {};
    long stampCounter = 0;
    int activeJack() const;
    void potMoved();

    // ---- preset: Shift + tasto = richiama, Shift tenuto 10 s + tasto = salva ----
    std::shared_ptr<std::atomic<bool>> aliveFlag = std::make_shared<std::atomic<bool>> (true);
    cp::JackState pendingJacks;
    // PRESET COMPLETO: giro del live loop, freeze di riverbero e delay; al richiamo tutto resta fermo finche' non arriva uno Shift breve
    struct Perf { std::vector<double> loop; std::vector<float> rv, df, rvx, dfx; };   // rv/df = pagina 0; rvx/dfx = pagine 1..4 una dopo l'altra
    Perf pendingPerf, perfSnap;
    std::atomic<bool> perfPending { false }, perfReq { false }, perfReady { false };
    bool resumeHold = false, resumeShiftArmed = false; juce::int64 resumeShiftAt = 0;
    Perf capturePerf() const;
    void applyPerf (const Perf&);
    void resumePerf();
public:
    bool resumeWaiting() const { return resumeHold; }
    static std::vector<std::pair<bool, double>> ledPatternFor (int n) { return presetLedPattern (n); }
    // SCENE: Shift + PORTAMENTO sceglie il preset, rilasciando Shift scatta a fine giro (o battuta dell'host)
    std::atomic<int> selIdx { -1 }, sceneIdx { -1 }, curIdx { -1 };
    std::atomic<bool> selActive { false };
    juce::int64 sceneMoveAt = -1;   // m211: istante dell'ultimo movimento della manopola scene in HOME (fermo 1 s = scena confermata, senza Shift)
    std::atomic<juce::uint32> recallMs { 0 };
    juce::StringArray presetCache; juce::SpinLock presetCacheLock;
    void refreshPresetCache();
    juce::String presetNameAt (int i) const { const juce::SpinLock::ScopedLockType l (presetCacheLock); return i >= 0 && i < presetCache.size() ? presetCache[i] : juce::String(); }
    bool presetJacksOn (const juce::String& name, std::array<bool, cp::kNumJacks>& on) const;
    // chi comanda tasti e Shift: bit0 ARP/SPLIT, bit1 SEQ, bit2 FREE, bit3 LIVE LOOP (per i test: normalmente ne e' acceso uno solo)
    // m195: momento dell'ultimo inserimento fra LIVE LOOP e le batterie TR606/808/909 (0 = nessuno inserito): le batterie sono pagine autonome
    long loopStampNow() const
    {
        long s = 0;
        for (int f : { 25, 13, 17, 27 }) if (cableOn[(size_t) f]) s = std::max (s, (long) insertStamp[(size_t) f]);
        return s;
    }
    int pageOwners() const
    {
        return (((cableOn[(size_t) 2] || cableOn[(size_t) 26]) && ! arpOut) ? 1 : 0)
             | ((seq.active() && ! seqOut) ? 2 : 0)
             | ((freeSeq.active() && ! freeOut) ? 4 : 0)
             | ((liveLoop.jackOn() && ! liveLoop.isOutside()) ? 8 : 0)
             | (cableOn[(size_t) 9] ? 16 : 0);
    }
    cp::EngineParams pageFxForTest (int page) const { return pageFxParams[(size_t) page]; }
    bool arpActiveForTest() const { return arpActiveNow; }
    int bassKeyForTest() const { return bassKey; }
    int bassRootForTest() const { return bassRoot; }
    bool samplerKitForTest() const { return padKit == 3; }
    int padKitForTest() const { return padKit; }
    int drumKitForTest() const { return drumKit; }   // m208: kit scelto con ESP 1
    void drumKitSetForTest (int k) { drumKit = k; }
    int drumsKitNowForTest() const { return drums.getKit(); }
    float drumReverbForTest() const { return drumFxP.reverbAmt; }   // quantita' di riverbero che arriva alle DRUMS (test)
    float drumOvSendForTest (int id) const { return drumOv[(size_t) id].rev ? drumOv[(size_t) id].fx.send : -1.0f; }
    void setPadJacksForTest (bool b) { padJacksOn = b; }
    float djPosForTest() const { return djPos; }
    bool djModeForTest() const { return djMode; }
    int freeModeForTest() const { return (int) freeSeq.mode(); }
    int activePageForTest() const { return activePageNow(); }
    float mixValForTest (int ch) const { return mixVal[(size_t) ch]; }
    bool mainRequired = true;   // m217: basso e SERUM suonano solo se c'e' una main (LIVE LOOP, SEQ o FREE inserito); spento solo dai test del motore
    bool mainOn() const { return ! mainRequired || cableOn[(size_t) 25] || cableOn[(size_t) 4] || cableOn[(size_t) 11]; }   // m217: le tre main che registrano
    bool homeKeysOn = true;   // m209: i tasti di HOME (scene, mute); spenti solo dai test del motore
    bool mixMuteForTest (int ch) const { return mixMute[(size_t) ch]; }
    bool mixHookForTest (int ch) const { return mixHook[(size_t) ch]; }
    bool bassPulsingForTest() const { return bassPulsingWas; }
    int bassDivForTest() const { return bassDiv; }
    int bassNoteForTest() const { return bassNote; }
    void presetKeyForTest (int slot, bool save) { presetKey (slot, save); }
    int bassRhyForTest() const { return bassRhy; }
    void bassSetForTest (int n, int r, int d, float g) { bassNote = n; bassRhy = r; bassDiv = d; bassGate = g; }
    bool bassEditForTest() const { return bassEdit(); }
    int seqModeForTest() const { return (int) seq.mode(); }
    int loopModeForTest() const { return (int) liveLoop.mode(); }
    int loopLayersForTest() const { return liveLoop.layers(); }
    int bassLoopVoicesForTest() const { return engine.countTag (kBassLoopTag); }
    bool serumRouteForTest() const { return serumRoute.load(); }
    bool loopOutsideForTest() const { return liveLoop.isOutside(); }
    long long clockForTest() const { return (long long) sampleClock; }
    int serumDestForTest() const { return serumDest; }
    float drumSidechainForTest (int id) const { return drums.slotSidechain (id); }
    int ccSentForTest (int src) const { return midiOut.ccSent[(size_t) src].load(); }
    int blockedCountForTest() const { return blockedCount.load(); }
    // m218: quali suoni "che girano" ci sono adesso (bit): 0 loop in riproduzione, 1 note synth nel loop, 2 BASS nel loop, 3 SERUM nel loop, 4 batteria nel loop, 5 SEQ in riproduzione, 6 FREE in riproduzione, 7 ARP in hold
    int soundMaskForTest() const
    {
        int m = 0;
        if (liveLoop.mode() == cp::LiveLoop::Play) m |= 1;
        if (liveLoop.hasKind (0)) m |= 2; if (liveLoop.hasKind (1)) m |= 4; if (liveLoop.hasKind (2)) m |= 8; if (liveLoop.hasKind (3)) m |= 16;
        if (seq.mode() == cp::Sequencer::Play) m |= 32;
        if (freeSeq.mode() == cp::FreeSeq::Play) m |= 64;
        if (arpActiveNow && params.playMode == 2) m |= 128;
        return m;
    }
    int serumNotesForTest() const { return serumNotes.load(); }   // m218: note partite verso Serum (solo per i test)
    std::atomic<int> serumNotes { 0 };   // m214
    int bassVoicesForTest() const { return engine.countTag (kBassTag); }
    bool cableNowOn (int fn) const { return fn >= 0 && fn < cp::kNumJacks && cableOn[(size_t) fn]; }
    bool sceneAutoStart = false; double lastLoopQ = -1.0; long lastBar = -1;
    int loopLayersNow() const { return liveLoop.layers(); }
private:
    struct SceneExtra { bool has = false; std::array<float, 7> mix {}; int bassNote = 0, bassRhy = 0, bassDiv = 0; float bassGate = 0.6f; int mute = 0; } pendingExtra;   // m209: mixer di HOME e basso salvati nelle scene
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
