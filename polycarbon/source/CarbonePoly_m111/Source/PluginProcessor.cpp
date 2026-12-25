#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Macro.h"

using namespace cp;

juce::AudioProcessorValueTreeState::ParameterLayout CarboneProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    const EngineParams defaults;

    for (auto& d : floatDefs())
    {
        const bool isTempo = juce::String (d.id) == "arptempo";
        auto attrs = juce::AudioParameterFloatAttributes()
                         .withStringFromValueFunction ([isTempo] (float v, int)
                         {
                             if (! isTempo) return juce::String (juce::roundToInt (v * 100.0f));
                             const double b = cp::arpFreeBpm (v);
                             return (b < 100.0 ? juce::String (b, 1) : juce::String (juce::roundToInt (b))) + " BPM";
                         })
                         .withValueFromStringFunction ([isTempo] (const juce::String& s)
                         {
                             return isTempo ? (float) cp::arpFreeBpmToNorm (s.getDoubleValue()) : s.getFloatValue() / 100.0f;
                         });

        layout.add (std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { d.id, 1 }, d.name,
                                                                 juce::NormalisableRange<float> (0.0f, 1.0f),
                                                                 defaults.*(d.member), attrs));
    }

    for (auto& d : choiceDefs())
    {
        juce::StringArray options;
        for (auto& o : d.options)
            options.add (o);

        layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { d.id, 1 }, d.name,
                                                                  options, defaults.*(d.member)));
    }

    return layout;
}

CarboneProcessor::CarboneProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    presetDir = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("PolyCarbon").getChildFile ("presets");
    currentPresetName = "INIT";   // ogni nuova istanza parte pulita
    midiOut.setFile (presetDir.getSiblingFile ("midiout.xml"));
    midiOut.load();
    engine.noteTap = [this] (bool on, int note, float vel, int tag, bool bass)
    {
        const int src = bass ? cp::MidiOut::Bass : tag == kArpTag ? cp::MidiOut::Arp : tag == kSeqTag ? cp::MidiOut::Seq : cp::MidiOut::Live;
        midiOut.note (src, on, note, vel, midiNowMs());
    };
    for (auto& a : ccToParam)
        a.store (-1);
    {
        // Mappa CC ufficiale del Korg MS-20ic (canale 1); il MIDI Learn la puo' sempre cambiare
        static const struct { int cc; const char* id; } korg[] = {
            { 77, "vco1wave" }, { 14, "vco1pw" }, { 15, "vco1scale" },
            { 82, "vco2wave" }, { 19, "vco2pitch" }, { 22, "vco2scale" },
            { 5, "porta" }, { 18, "tune" }, { 12, "fmmg" }, { 93, "fmeg1" },
            { 20, "mixvco1" }, { 21, "mixvco2" },
            { 28, "hpfcut" }, { 29, "hpfpeak" }, { 30, "hpfmodmg" }, { 31, "hpfmodeg2" },
            { 74, "lpfcut" }, { 71, "lpfpeak" }, { 85, "lpfmodmg" }, { 79, "lpfmodeg2" },
            { 76, "mgwave" }, { 27, "mgfreq" },
            { 24, "eg1delay" }, { 23, "eg1attack" }, { 26, "eg1release" },
            { 73, "eg2attack" }, { 75, "eg2decay" }, { 70, "eg2sustain" }, { 72, "eg2release" },
            { 7, "volume" },
        };
        for (auto& k : korg)
        {
            const int idx = cp::findParam (k.id);
            if (idx >= 0)
                ccToParam[(size_t) k.cc].store (idx);
        }
    }

    for (auto& d : floatDefs())
    {
        rawFloat.push_back (apvts.getRawParameterValue (d.id));
        paramObjs.push_back (dynamic_cast<juce::RangedAudioParameter*> (apvts.getParameter (d.id)));
    }
    for (auto& d : choiceDefs())
    {
        rawChoice.push_back (apvts.getRawParameterValue (d.id));
        paramObjs.push_back (dynamic_cast<juce::RangedAudioParameter*> (apvts.getParameter (d.id)));
    }

    smoothed.assign (floatDefs().size(), 0.0f);
    for (size_t i = 0; i < smoothed.size(); ++i)
        smoothed[i] = rawFloat[i]->load();

    arpEvents.reserve (256);
    keyTag.fill (0);
    refreshChoices();
    lastPlayMode = params.playMode;
}

bool CarboneProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void CarboneProcessor::prepareToPlay (double sr, int blockSize)
{
    sampleRate = sr;
    seq.prepare (sr);
    {   // spie del Korg: ritardo = un blocco audio + eventuale correzione in AppData\PolyCarbon\led_delay_ms.txt
        int extra = 0;
        const auto f = presetDir.getSiblingFile ("led_delay_ms.txt");
        if (f.existsAsFile()) extra = f.loadFileAsString().trim().getIntValue();
        ledOut.setDelayMs ((int) (1000.0 * (double) blockSize / sr) + extra);
        midiOut.setDelayMs ((int) (1000.0 * (double) blockSize / sr) + extra);   // i synth esterni restano allineati al suono
    }
    engine.prepare (sr);
    reverb.prepare (sr);
    phaser.prepare (sr, 0.0f);
    phaserR.prepare (sr, 0.5f);
    flanger.prepare (sr, 0.0f);
    flangerR.prepare (sr, 0.5f);
    smoothK = 1.0f - std::exp (-32.0f / ((float) sr * 0.01f)); // ~10 ms, per blocchi da 32 campioni
    fxK = 1.0f - std::exp (-32.0f / ((float) sr * 0.35f));     // master effetti: ~0,35 s
    fxSlow = -1.0f;
    for (size_t i = 0; i < smoothed.size(); ++i)
        smoothed[i] = rawFloat[i]->load();
    updateEngineParams();
    resetPerformance();
}

void CarboneProcessor::refreshChoices()
{
    const auto& cd = choiceDefs();
    for (size_t i = 0; i < cd.size(); ++i)
        params.*(cd[i].member) = (int) std::lround (rawChoice[i]->load());
    applyCables();
}

namespace
{
// jack con valore continuo: la manopola VOLUME ne regola il valore (0..1)
bool jackIsContinuous (int id)
{
    static const bool c[cp::kNumJacks] = { 1,0,0,1,0,1,0,1,1,0,1,1,0,1,0,1,1,1,0,1,1,1,1,1,1,0,0,0,1,1,1,1,0,1,1 };
    return id >= 0 && id < cp::kNumJacks && c[id];
}
}

int CarboneProcessor::activeJack() const
{
    int best = -1;
    for (int i = 0; i < cp::kNumJacks; ++i)
        if (cableOn[(size_t) i] && jackIsContinuous (i) && (best < 0 || insertStamp[(size_t) i] > insertStamp[(size_t) best]))
            best = i;
    return best;
}

void CarboneProcessor::potMoved()
{
    const int a = activeJack();
    if (a < 0) return;
    const auto i = (size_t) a;
    if (needPickup[i]) // valore salvato (preset): la manopola lo riprende solo passandoci sopra, senza salti
    {
        const float d = jackValue[i];
        if (std::fabs (potValue - d) <= 2.0f / 127.0f || (lastKnob7 - d) * (potValue - d) <= 0.0f)
            needPickup[i] = false;
        else
            return;
    }
    if (! engaged[i] && std::fabs (potValue - potAtInsert[i]) >= 2.0f / 127.0f)
        engaged[i] = true;
    if (engaged[i])
        jackValue[i] = potValue; // ogni jack ricorda il suo valore anche quando ne inserisci un altro
}

cp::JackState CarboneProcessor::jackSnapshot() const
{
    cp::JackState s;
    s.on = cableOn; s.engaged = engaged; s.value = jackValue; s.stamp = insertStamp;
    return s;
}

void CarboneProcessor::applyJackState (const cp::JackState& s)
{
    cableOn = s.on; engaged = s.engaged; jackValue = s.value; insertStamp = s.stamp;
    for (auto v : s.stamp) stampCounter = std::max (stampCounter, v);
    for (size_t i = 0; i < (size_t) cp::kNumJacks; ++i) { potAtInsert[i] = potValue; needPickup[i] = s.on[i] && s.engaged[i]; }
}

void CarboneProcessor::presetKey (int slot, bool save)
{
    auto alive = aliveFlag;
    const bool direct = juce::MessageManager::getInstance()->isThisTheMessageThread(); // solo nei test offline
    if (direct)
    {
        if (save) savePresetFile (slot, jackSnapshot()); else loadPresetFile (slot);
        return;
    }
    if (save)
    {
        const auto js = jackSnapshot();
        juce::MessageManager::callAsync ([this, alive, slot, js] { if (alive->load()) savePresetFile (slot, js); });
    }
    else
        juce::MessageManager::callAsync ([this, alive, slot] { if (alive->load()) loadPresetFile (slot); });
}

namespace
{
juce::String seqToString (const int* s, int len)
{
    juce::StringArray a;
    for (int i = 0; i < len; ++i) a.add (juce::String (s[i]));
    return a.joinIntoString (",");
}
void seqBankToTree (juce::ValueTree& sq, const std::array<int, 128>& st, const std::array<int, 8>& lens)
{
    for (int sl = 0; sl < 8; ++sl)
        sq.setProperty (sl == 0 ? juce::String ("steps") : "steps" + juce::String (sl), seqToString (st.data() + sl * 16, lens[(size_t) sl]), nullptr);
}
bool seqBankFromTree (const juce::ValueTree& t, std::array<int, 128>& st, std::array<int, 8>& lens)
{
    if (! t.isValid()) return false;
    st.fill (-1);
    lens.fill (0);
    for (int sl = 0; sl < 8; ++sl)
    {
        juce::StringArray a;
        a.addTokens (t.getProperty (sl == 0 ? juce::String ("steps") : "steps" + juce::String (sl)).toString(), ",", "");
        a.removeEmptyStrings();
        lens[(size_t) sl] = std::min (16, a.size());
        for (int i = 0; i < lens[(size_t) sl]; ++i) st[(size_t) (sl * 16 + i)] = juce::jlimit (-1, 127, a[i].getIntValue());
    }
    return true;
}
}

bool CarboneProcessor::writePresetFile (const juce::File& f, const cp::JackState& js)
{
    auto tree = apvts.copyState();
    juce::ValueTree jacks ("JACKS");
    for (int i = 0; i < cp::kNumJacks; ++i)
    {
        juce::ValueTree e ("J");
        e.setProperty ("id", i, nullptr);
        e.setProperty ("on", js.on[(size_t) i], nullptr);
        e.setProperty ("eng", js.engaged[(size_t) i], nullptr);
        e.setProperty ("val", (double) js.value[(size_t) i], nullptr);
        e.setProperty ("stamp", (juce::int64) js.stamp[(size_t) i], nullptr);
        jacks.appendChild (e, nullptr);
    }
    tree.appendChild (jacks, nullptr);
    {
        std::array<int, 128> st {}; std::array<int, 8> lens {};
        getSeqBank (st, lens);
        juce::ValueTree sq ("SEQ");
        seqBankToTree (sq, st, lens);
        tree.appendChild (sq, nullptr);
    }
    presetDir.createDirectory();
    bool ok = false;
    if (auto xml = tree.createXml())
        ok = xml->writeTo (f);
    return ok;
}

// Preset vecchi (senza i valori del VCO1): il VCO1 prende gli stessi valori del VCO2, cosi' il suono resta com'era
void CarboneProcessor::syncOsc1IfMissing (const juce::ValueTree& tree)
{
    static const char* pairs[][2] = { { "lpfcut", "lpfcut1" }, { "lpfpeak", "lpfpeak1" }, { "eg2attack", "eg2attack1" }, { "eg2decay", "eg2decay1" },
                                      { "eg2sustain", "eg2sustain1" }, { "eg2release", "eg2release1" } };
    for (auto& pr : pairs)
    {
        bool has = false;
        for (auto e : tree)
            if (e.getProperty ("id").toString() == pr[1]) { has = true; break; }
        if (has) continue;
        const int a = cp::findParam (pr[0]), b = cp::findParam (pr[1]);
        if (a >= 0 && b >= 0)
            paramObjs[(size_t) b]->setValueNotifyingHost (paramObjs[(size_t) a]->getValue());
    }
}

bool CarboneProcessor::readPresetFile (const juce::File& f)
{
    auto xml = f.existsAsFile() ? juce::XmlDocument::parse (f) : nullptr;
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return false;
    auto tree = juce::ValueTree::fromXml (*xml);
    cp::JackState js;
    if (auto jacks = tree.getChildWithName ("JACKS"); jacks.isValid())
    {
        for (auto e : jacks)
        {
            const int i = (int) e.getProperty ("id", -1);
            if (i < 0 || i >= cp::kNumJacks) continue;
            js.on[(size_t) i] = (bool) e.getProperty ("on", false);
            js.engaged[(size_t) i] = (bool) e.getProperty ("eng", false);
            js.value[(size_t) i] = (float) (double) e.getProperty ("val", 0.0);
            js.stamp[(size_t) i] = (long) (juce::int64) e.getProperty ("stamp", 0);
        }
        tree.removeChild (jacks, nullptr);
    }
    if (auto sq = tree.getChildWithName ("SEQ"); sq.isValid())
    {
        std::array<int, 128> st {}; std::array<int, 8> lens {};
        if (seqBankFromTree (sq, st, lens)) setSeqBank (st, lens);
        tree.removeChild (sq, nullptr);
    }
    apvts.replaceState (tree);
    syncOsc1IfMissing (tree);
    pendingJacks = js;
    jackPending.store (true, std::memory_order_release);
    return true;
}

void CarboneProcessor::savePresetFile (int slot, const cp::JackState& js)
{
    beepReq.store (writePresetFile (presetFile (slot), js) ? 2 : 4);
}

void CarboneProcessor::loadPresetFile (int slot)
{
    beepReq.store (readPresetFile (presetFile (slot)) ? 3 : 4); // 4 = slot vuoto
}

juce::StringArray CarboneProcessor::presetNames() const
{
    juce::StringArray names;
    for (const auto& f : presetDir.findChildFiles (juce::File::findFiles, false, "*.xml"))
        names.add (f.getFileNameWithoutExtension());
    names.sortNatural();
    return names;
}

void CarboneProcessor::loadInit()
{
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            rp->setValueNotifyingHost (rp->getDefaultValue());
    std::array<int, 128> st {}; std::array<int, 8> lens {};
    st.fill (-1);
    setSeqBank (st, lens);
    pendingJacks = cp::JackState {};
    jackPending.store (true, std::memory_order_release);
    currentPresetName = "INIT";
}

bool CarboneProcessor::saveNamedPreset (const juce::String& name)
{
    const auto clean = juce::File::createLegalFileName (name.trim());
    if (clean.isEmpty() || clean.equalsIgnoreCase ("INIT")) return false;   // INIT e' riservato
    const bool ok = writePresetFile (presetDir.getChildFile (clean + ".xml"), jackSnapshot());
    if (ok) currentPresetName = clean;
    return ok;
}

bool CarboneProcessor::loadNamedPreset (const juce::String& name)
{
    const bool ok = readPresetFile (presetDir.getChildFile (name + ".xml"));
    if (ok) currentPresetName = name;
    return ok;
}

bool CarboneProcessor::deleteNamedPreset (const juce::String& name)
{
    const bool ok = presetDir.getChildFile (name + ".xml").deleteFile();
    if (ok && currentPresetName == name) currentPresetName.clear();
    return ok;
}

void CarboneProcessor::cableEvent (const cp::CableEvent& e)
{
    if (e.id < 0 || e.id >= cp::kNumJacks) return;
    const auto i = (size_t) e.id;
    if (e.insert)
    {
        const bool keep = cableOn[i] && engaged[i]; // gia' attivo da un preset: tiene il suo valore
        cableOn[i] = true;
        if (! keep) engaged[i] = false;
        needPickup[i] = keep;
        insertStamp[i] = ++stampCounter;
        potAtInsert[i] = potValue;
    }
    else
    {
        cableOn[i] = false; engaged[i] = false; needPickup[i] = false;
    }
}

// Funzioni dei 35 jack (indice = ID del controller). Finche' il cavo e' inserito la funzione
// si sovrappone alla manopola; tolto il cavo torna il valore della manopola.
void CarboneProcessor::applyCables()
{
    auto on = [this] (int id) { return cableOn[(size_t) id]; };
    auto up = [] (float& v, float to) { v = std::max (v, to); };
    auto dn = [] (float& v, float to) { v = std::min (v, to); };
    auto& p = params;
    const int act = activeJack();
    // jack con valore: parte da zero (nessun effetto) e cambia solo quando si muove la manopola VOL/LVL
    (void) act;
    auto eng = [&] (int id) { return engaged[(size_t) id]; };
    auto pot = [&] (int id, float& v, float lo, float hi) -> bool
    {
        if (! eng (id)) return false;
        v = lo + (hi - lo) * jackValue[(size_t) id];
        return true;
    };
    // TRASPOSIZIONE (era VIBRATO): con il cavo la tastiera e' trasposta in ottave; VALUE sceglie: tutto a sinistra -1, centro 0, tutto a destra +1 (parte da 0)
    p.octShift = 0;
    int jackOct = 0;
    if (on (0))
    {
        float v = 0.5f;
        pot (0, v, 0.0f, 1.0f);
        jackOct = v < 0.2f ? -1 : (v > 0.8f ? 1 : 0);   // 3 posizioni: tutto a sinistra -1, ore 12 = 0, tutto a destra +1
        p.octShift = jackOct;
    }
    if (on (1))  p.mgWave = 0.0f;
    if (on (2) && p.playMode == 0) p.playMode = 1;
    if (on (3))  { if (pot (3, p.distDrive, 0.0f, 1.0f)) p.distOn = 1; }
    if (on (5))  { pot (5, p.fmEg1, 0.0f, 1.0f); }
    if (on (6))  p.mgWave = 0.5f;
    p.satAmt = 0.0f;
    if (on (7))  { pot (7, p.satAmt, 0.0f, 1.0f); } // SATURATORE di armoniche (era ARP FAST): suono totale, prima degli effetti, livello con VOL/LVL
    if (on (8))  { if (pot (8, p.delayFb, 0.0f, 1.0f)) up (p.delayAmt, 0.3f); }
    p.ringAmt = 1.0f;
    if (on (9))  { p.vco2Wave = 3; pot (9, p.ringAmt, 0.0f, 1.0f); }
    if (on (10)) { if (pot (10, p.delayTime, 0.0f, 1.0f)) up (p.delayAmt, 0.3f); }   // DELAY TIME (ex EG1 REL)
    if (on (11)) { pot (11, p.eg1Attack, 0.0f, 1.0f); }
    // jack 12 = BOTH: nessun effetto qui, vedi la gestione dei CC (le manopole EG2 e CUTOFF muovono tutti e due i VCO)
    if (on (13)) { pot (13, p.hpfModMg, 0.0f, 1.0f); }
    if (on (14)) { pot (14, p.eg2Sustain, 0.0f, 1.0f); }
    if (on (14) && eng (14)) p.eg2Sustain1 = p.eg2Sustain;   // il cavo regola anche il VCO1
    if (on (15)) { if (pot (15, p.delayTone, 0.0f, 1.0f)) up (p.delayAmt, 0.3f); }
    if (on (16)) { pot (16, p.eg2Decay, 0.0f, 1.0f); }
    if (on (16) && eng (16)) p.eg2Decay1 = p.eg2Decay;   // il cavo regola anche il VCO1
    if (on (17)) { pot (17, p.lpfModMg, 0.0f, 1.0f); }
    p.eg1Loop = on (18) ? 1 : 0;
    p.noiseAdd = 0.0f;
    if (on (19)) { pot (19, p.volume, 0.0f, 1.0f); }   // VOLUME master (ex PINK)
    if (on (20)) { if (pot (20, p.reverbDecay, 0.0f, 1.0f)) up (p.reverbAmt, 0.7f); }
    if (on (21)) { pot (21, p.lpfModEg2, 0.0f, 1.0f); }
    if (on (22)) { pot (22, p.eg2Release, 0.0f, 1.0f); }
    if (on (22) && eng (22)) p.eg2Release1 = p.eg2Release;   // il cavo regola anche il VCO1
    if (on (23)) { pot (23, p.noiseAdd, 0.0f, 0.6f); }
    p.subLevel = 0.0f;
    if (on (24)) { p.subLevel = 0.5f; pot (24, p.subLevel, 0.0f, 1.0f); } // SUB (era VCO2 +8): su tutte le voci col VCO1, livello con VOL/LVL
    if (on (25)) { p.vco1Scale = std::min (3, p.vco1Scale + 1); p.vco2Scale = std::min (3, p.vco2Scale + 1); }
    splitJack = on (26);   // il cavo 26 non fa piu' accordi: attiva lo split (basso a mano + arpeggio)
    if (seqArpMode && on (4)) { if (p.playMode == 0) p.playMode = 1; splitJack = true; }   // dal sequencer all'arpeggio con lo split a Shift, senza toccare i cavi
    // ottave dello split: VALUE (jack 0) da solo = basso, Shift + VALUE = arpeggio; restano finche' lo split non finisce, anche togliendo il jack 0
    octSplit = splitJack && p.playMode != 0;
    if (octSplit)
    {
        p.octShift = 0;
        if (on (0) && jackOct != lastJackOct)
        {
            if (lastPressure > 0) octArp = jackOct;
            else
            {
                octBass = jackOct;
                if (bassKey >= 0)   // il basso gia' suonato si sposta subito, senza toccare tasti
                {
                    engine.releaseTag (1 + bassKey);
                    engine.noteOn (juce::jlimit (0, 127, bassKey + 12 * octBass), bassVel, 1, 1 + bassKey, true);
                }
            }
            ledCount (std::abs (jackOct));
        }
        lastOctFx = 0;
    }
    else
    {
        octBass = octArp = 0;
        if (p.octShift != lastOctFx) { lastOctFx = p.octShift; ledCount (std::abs (p.octShift)); }   // lampi d'ottava sulla spia TRIG
    }
    lastJackOct = on (0) ? jackOct : 0;
    p.chordMode = 0;       // niente accordi generati
    p.arpTarget = 0;
    if (on (27)) up (p.fmMg, wheelValue * (eng (27) ? jackValue[27] : 0.5f));
    if (on (28)) { if (pot (28, p.reverbDamp, 0.0f, 1.0f)) up (p.reverbAmt, 0.7f); }
    if (on (29)) { pot (29, p.reverbAmt, 0.0f, 1.0f); }
    if (on (30)) { p.distOn = 1; pot (30, p.distTone, 0.0f, 1.0f); }   // DIST TONE (prima: Level)
    if (on (31)) p.distOn = 1;   // DIST MIX (ex GLIDE): il valore si applica dopo i macro, vedi sotto
    if (on (32)) p.playMode = 2;
    if (on (33)) { pot (33, p.delayAmt, 0.0f, 1.0f); }
    if (on (34)) { pot (34, p.espFx, 0.0f, 1.0f); }
}

void CarboneProcessor::updateEngineParams()
{
    const auto& fd = floatDefs();
    for (size_t i = 0; i < fd.size(); ++i)
    {
        smoothed[i] += (rawFloat[i]->load() - smoothed[i]) * smoothK;
        params.*(fd[i].member) = smoothed[i];
    }
    refreshChoices();
    const bool inSplit = splitActive() || (seq.active() && seq.splitMode());
    splitGainS += ((inSplit ? 1.4f : 1.0f) - splitGainS) * 0.002f; // split: +3 dB, con passaggio morbido
    params.splitGain = splitGainS;
    if (fxSlow < 0.0f) fxSlow = params.espFx;
    fxSlow += (params.espFx - fxSlow) * fxK; // gli effetti entrano e escono piano piano
    params.espFx = fxSlow;
    cp::applyMacros (params);
    if (cableOn[31] && engaged[31])
        params.distAmt = jackValue[31];   // jack 31 DIST MIX: quanta distorsione entra nel suono (i macro rimettono distAmt a 1)
    // Qualunque scelta di arpeggio/accordo cambiata mentre suona (anche in Latch) agisce subito
    // sulle note tenute, senza dover risuonare i tasti.
    const int sig = params.chordMode | (params.chordType << 2) | (params.chordSpread << 9)
                    | (params.chordOct << 12) | (params.arpShift << 15) | (params.arpTarget << 18);
    if (sig != lastLiveSig)
    {
        lastLiveSig = sig;
        if (params.playMode != 0)
        {
            rebuildOrgan();
            refreshArpSource();
        }
    }
    engine.setParams (params);
}

int CarboneProcessor::getCCForParam (int paramIndex) const
{
    for (int cc = 0; cc < 128; ++cc)
        if (ccToParam[(size_t) cc].load() == paramIndex)
            return cc;
    return -1;
}

void CarboneProcessor::clearMapping (int paramIndex)
{
    for (auto& a : ccToParam)
        if (a.load() == paramIndex)
            a.store (-1);
    if (learnIndex.load() == paramIndex)
        learnIndex.store (-1);
}

void CarboneProcessor::handleCC (int cc, int value)
{
    // ESP 5 (CC 91) = tempo dell'arpeggio: a zero segue Ableton (Host), da 1 in su tempo libero 3-12000 BPM (scala esponenziale)
    if (cc == 91 && learnIndex.load() < 0)
    {
        const int si = cp::findParam ("arpsync"), ti = cp::findParam ("arptempo");
        if (si >= 0 && ti >= 0)
        {
            paramObjs[(size_t) si]->setValueNotifyingHost (value == 0 ? 1.0f : 0.0f);
            if (value > 0)
                paramObjs[(size_t) ti]->setValueNotifyingHost ((float) (value - 1) / 126.0f);
        }
        return;
    }
    // ESP del Korg: CC 11, 88, 89, 90 = manopole 1-4 della pagina attiva
    {
        static const int espCc[4] = { 11, 88, 89, 90 };
        for (int k = 0; k < 4; ++k)
            if (cc == espCc[k] && learnIndex.load() < 0)
            {
                if (cableOn[4] && k == 0)
                {   // con il sequencer attivo ESP 1 = variazione d'ordine (0 = registrato, 19 = split); oltre lo split: arpeggio (basso + Shift)
                    const int zone = std::min (cp::Sequencer::kPatterns, value * (cp::Sequencer::kPatterns + 1) / 128);
                    const bool arpNow = zone >= cp::Sequencer::kPatterns;
                    if (arpNow != seqArpMode) { seqArpMode = arpNow; if (! arpNow) ledPulse(); }
                    if (! arpNow) seq.setPattern (zone);
                    return;
                }
                if (seq.active() && k == 1)
                {   // con il sequencer attivo ESP 2 = slot (8 zone)
                    const int target = std::min (cp::Sequencer::kSlots - 1, value * cp::Sequencer::kSlots / 128);
                    const int shown = seq.shownSlot();
                    // isteresi: per cambiare zona bisogna entrare di 3 valori nella nuova, cosi' vicino ai confini non rimbalza
                    const int zone = 128 / cp::Sequencer::kSlots;
                    const bool ok = target == shown || (target > shown && value >= target * zone + 3) || (target < shown && value <= target * zone + zone - 1 - 3);
                    if (ok) seq.selectSlot (target);
                    return;
                }
                const char* id = (seq.active() && k == 2) ? "arpdiv" : cp::espTarget (0, k);   // ESP 3 = velocita' degli step
                if (id != nullptr)
                {
                    const int idx = cp::findParam (id);
                    if (idx >= 0)
                    {
                        const int n = cp::paramSteps (idx);
                        const float norm = n > 1 ? (float) std::min (n - 1, value * n / 128) / (float) (n - 1)
                                                 : (float) value / 127.0f;
                        const int oldStep = n > 1 ? (int) std::lround (paramObjs[(size_t) idx]->getValue() * (float) (n - 1)) : 0;
                        paramObjs[(size_t) idx]->setValueNotifyingHost (norm);
                        const int newStep = n > 1 ? std::min (n - 1, value * n / 128) : 0;
                        if (n > 1 && newStep != oldStep && ! seq.active())
                        {   // la spia TRIG segnala il cambio di valore; per le ottave conta i lampi
                            const std::string sid (id);
                            if (sid == "arpshift" || sid == "chordoct") ledCount (std::abs (newStep - 3));
                            else if (sid == "arpoct") ledCount (newStep);
                            else ledPulse();
                        }
                    }
                }
                return;
            }
    }
    const int li = learnIndex.load();
    if (li >= 0 && cc < 120)
    {
        for (auto& a : ccToParam)
            if (a.load() == li)
                a.store (-1);
        ccToParam[(size_t) cc].store (li);
        learnIndex.store (-1);
    }

    const int idx = ccToParam[(size_t) cc].load();
    if (idx >= 0)
        paramObjs[(size_t) idx]->setValueNotifyingHost ((float) value / 127.0f);
}

//==============================================================================
// Gioco: poly, accordi, arpeggio, latch

void CarboneProcessor::resetPerformance()
{
    engine.allNotesOff();
    arp.reset();
    heldKeys.clear();
    latchSet.clear();
    organKeys.clear();
    keyBass.fill (false);
    bassKey = -1;
    arpSource.clear();
    for (auto& k : keyNotes) k.clear();
    keyTag.fill (0);
}

void CarboneProcessor::releaseOrgan()
{
    for (int i = 0; i < organKeys.n; ++i)
        engine.releaseTag (1 + organKeys.v[(size_t) i]);
    organKeys.clear();
}

// Accordo del tasto 'key', spostato di CHORD OCTAVE ottave (indice 3 = nessuno spostamento).
cp::NoteList<8> CarboneProcessor::chordFor (int key) const
{
    const int root = juce::jlimit (0, 120, key + 12 * (params.chordOct - 3));
    return voiceChord (root, params.chordType, params.chordSpread + 1);
}

// Rifa l'accordo "organo" (VCO1) sui tasti tenuti o in Latch, con le scelte attuali
void CarboneProcessor::rebuildOrgan()
{
    releaseOrgan();
    if (params.arpTarget != 1 || splitActive())
        return;
    const auto& keys = (params.playMode == 2) ? latchSet : heldKeys;
    for (int k = 0; k < keys.n; ++k)
    {
        const int key = keys.v[(size_t) k];
        organKeys.add (key);
        if (params.chordMode == 1)
        {
            const auto chord = chordFor (key);
            for (int i = 0; i < chord.n; ++i)
                engine.noteOn (chord.v[(size_t) i], 0.79f, 1, 1 + key);
        }
        else
            engine.noteOn (key, 0.79f, 1, 1 + key);
    }
}

void CarboneProcessor::refreshArpSource()
{
    arpSource.clear();
    const auto& keys = (params.playMode == 2) ? latchSet : heldKeys;
    if (keys.n == 0)
        return;

    // ARP OCTAVE SHIFT sposta tutto l'arpeggio; CHORD OCTAVE sposta solo l'accordo che suona
    const int shift = 12 * (params.arpShift - 3);
    const auto put = [&] (int note) { arpSource.add (juce::jlimit (0, 115, note + shift)); };

    if (params.chordMode == 1)
    {
        const auto chord = voiceChord (keys.lowest(), params.chordType, params.chordSpread + 1);
        for (int i = 0; i < chord.n; ++i)
            put (chord.v[(size_t) i]);
    }
    else
        for (int i = 0; i < keys.n; ++i)
            put (keys.v[(size_t) i]);

}

void CarboneProcessor::keyDown (int key, float velocity, juce::int64 timeSamples)
{
    const bool chordOn = params.chordMode == 1;

    if (seq.active() && ! seqArpMode && seq.splitMode())
    {   // sequencer in SPLIT: i tasti che il sequencer non prende (sotto il Fa3) sono il basso a mano sul VCO1
        if (bassKey >= 0)
            engine.releaseTag (1 + bassKey);
        engine.noteOn (key, velocity, 1, 1 + key, true);
        bassKey = key; bassRaw = rawKeyNow >= 0 ? rawKeyNow : key; bassOct = params.octShift; bassVel = velocity;
        return;
    }

    if (params.playMode == 0)
    {
        // Poly: nota singola oppure accordo aperto
        if (chordOn)
        {
            keyNotes[(size_t) key] = chordFor (key);
            keyTag[(size_t) key] = 1 + key;
            for (int i = 0; i < keyNotes[(size_t) key].n; ++i)
                engine.noteOn (keyNotes[(size_t) key].v[(size_t) i], velocity, 3, 1 + key);
        }
        else
        {
            keyNotes[(size_t) key].clear();
            keyNotes[(size_t) key].add (key);
            keyTag[(size_t) key] = 0;
            engine.noteOn (key, velocity);
        }
        return;
    }

    // Tastiera divisa a "due pagine": senza Shift qualsiasi tasto e' il basso a mano (nota continua sul VCO1, fuori dall'arpeggio);
    // con Shift premuto insieme al tasto la nota va all'arpeggio
    keyBass[(size_t) key] = splitActive() && lastPressure == 0;
    if (keyBass[(size_t) key])
    {
        if (bassKey >= 0)
            engine.releaseTag (1 + bassKey); // il basso nuovo sostituisce il precedente
        engine.noteOn (juce::jlimit (0, 127, key + 12 * octBass), velocity, 1, 1 + key, true); // basso: nessun effetto
        bassKey = key; bassRaw = rawKeyNow >= 0 ? rawKeyNow : key; bassOct = params.octShift; bassVel = velocity;
        return;
    }

    // Arp / Latch
    if (params.playMode == 2 && heldKeys.n == 0
        && (double) (timeSamples - lastKeyDownTime) > 0.06 * sampleRate)
    {
        latchSet.clear();   // nuovo accordo: sostituisce il precedente
        releaseOrgan();
    }
    lastKeyDownTime = timeSamples;

    heldKeys.add (key);
    if (params.playMode == 2)
        latchSet.add (key);

    if (params.arpTarget == 1 && ! splitActive()) // accordo "organo" sul VCO1, l'arpeggio gira sul VCO2
    {
        organKeys.add (key);
        if (chordOn)
        {
            const auto chord = chordFor (key);
            for (int i = 0; i < chord.n; ++i)
                engine.noteOn (chord.v[(size_t) i], velocity, 1, 1 + key);
        }
        else
            engine.noteOn (key, velocity, 1, 1 + key);
    }

    refreshArpSource();
}

void CarboneProcessor::keyUp (int key)
{
    if (seq.active() && ! seqArpMode && seq.splitMode())
        return; // basso a mano del sequencer: resta suonato fino alla nota successiva
    if (keyBass[(size_t) key])
    {
        keyBass[(size_t) key] = false;
        return; // il basso resta suonato anche dopo aver lasciato il tasto, fino alla nota successiva
    }

    if (params.playMode == 0)
    {
        auto& notes = keyNotes[(size_t) key];
        for (int i = 0; i < notes.n; ++i)
            engine.noteOff (notes.v[(size_t) i], keyTag[(size_t) key]);
        notes.clear();
        return;
    }

    heldKeys.remove (key);
    if (params.playMode == 1)
    {
        engine.releaseTag (1 + key);
        organKeys.remove (key);
    }
    refreshArpSource();
}

//==============================================================================
void CarboneProcessor::logMidi (const juce::MidiMessage& msg)
{
    const auto* raw = msg.getRawData();
    const int size = msg.getRawDataSize();
    if (size < 1 || raw[0] == 0xF8 || raw[0] == 0xFE) // clock e active sensing: solo rumore
        return;
    midiLog.push (raw, size);
}

//==============================================================================
// Step sequencer (jack 4)

void CarboneProcessor::queueBeep (std::initializer_list<std::pair<float, int>> segs)
{
    beepN = 0; beepIdx = 0; beepLeft = 0;
    for (const auto& s : segs)
        if (beepN < 4)
            beepSegs[(size_t) beepN++] = { s.first, (int) (sampleRate * s.second / 1000.0) };
}

void CarboneProcessor::seqBeep (int type)
{
    switch (type)
    {
        case cp::Sequencer::BeepNext:      queueBeep ({ { 1000.0f, 80 } }); break;                          // step successivo
        case cp::Sequencer::BeepRest:      queueBeep ({ { 1000.0f, 70 }, { 0.0f, 60 }, { 1000.0f, 70 } }); break; // pausa
        case cp::Sequencer::BeepGo:        queueBeep ({ { 1600.0f, 260 } }); break;                         // sequenza chiusa e partita
        case cp::Sequencer::BeepStop:      queueBeep ({ { 500.0f, 260 } }); break;                          // stop
        case cp::Sequencer::BeepWrap:      queueBeep ({ { 2000.0f, 50 }, { 0.0f, 50 }, { 2000.0f, 50 } }); break; // giro completo in revisione
        case cp::Sequencer::BeepEmptyStep: queueBeep ({ { 700.0f, 90 } }); break;                           // step vuoto (pausa)
        default:                           queueBeep ({ { 300.0f, 220 } }); break;                          // errore
    }
}

void CarboneProcessor::applySeqEvent (const cp::SeqEvent& e)
{
    switch (e.type)
    {
        case cp::SeqEvent::NoteOn:  engine.noteOn (e.value, 0.8f, seq.splitMode() ? 2 : 3, kSeqTag); break;
        case cp::SeqEvent::NoteOff: engine.noteOff (e.value, kSeqTag); break;
        case cp::SeqEvent::Beep:    seqBeep (e.value); break;
    }
}

void CarboneProcessor::applySeqEvents()
{
    for (const auto& e : seq.events) applySeqEvent (e);
    seq.events.clear();
}

void CarboneProcessor::publishSeq()
{
    for (int sl = 0; sl < 8; ++sl)
    {
        const int n = seq.slotLen (sl);
        if (seqPubLen[(size_t) sl].load (std::memory_order_relaxed) != n) seqPubLen[(size_t) sl].store (n);
        for (int i = 0; i < 16; ++i)
        {
            const int v = seq.slotStep (sl, i);
            auto& a = seqPub[(size_t) (sl * 16 + i)];
            if (a.load (std::memory_order_relaxed) != v) a.store (v);
        }
    }
    const int m = (int) seq.mode();
    if (seqPubMode.load (std::memory_order_relaxed) != m) seqPubMode.store (m);
    if (seqPubSlot.load (std::memory_order_relaxed) != seq.shownSlot()) seqPubSlot.store (seq.shownSlot());
}

void CarboneProcessor::getSeqBank (std::array<int, 128>& steps, std::array<int, 8>& lens) const
{
    for (size_t i = 0; i < 128; ++i) steps[i] = seqPub[i].load();
    for (size_t i = 0; i < 8; ++i) lens[i] = seqPubLen[i].load();
}

void CarboneProcessor::setSeqBank (const std::array<int, 128>& steps, const std::array<int, 8>& lens)
{
    pendingSeq = steps;
    for (size_t i = 0; i < 8; ++i) pendingSeqLen[i] = std::clamp (lens[i], 0, 16);
    for (size_t i = 0; i < 128; ++i) seqPub[i].store (steps[i]);
    for (size_t i = 0; i < 8; ++i) seqPubLen[i].store (pendingSeqLen[i]);
    seqPending.store (true, std::memory_order_release);
}

void CarboneProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int numCh = buffer.getNumChannels();
    buffer.clear();
    midiBlockMs = juce::Time::getMillisecondCounterHiRes();
    midiOffs = 0;
    keyboardState.processNextMidiBuffer (midi, 0, numSamples, true); // note suonate con il mouse

    if (jackPending.exchange (false, std::memory_order_acquire))
        applyJackState (pendingJacks);
    if (const int req = beepReq.exchange (0); req != 0)
    {
        static const float f[5] = { 0.0f, 1000.0f, 1500.0f, 600.0f, 300.0f };
        static const int ms[5] = { 0, 150, 250, 80, 250 };
        queueBeep ({ { f[req], ms[req] } });
    }

    // step sequencer: nuova sequenza da un preset, cavo inserito o tolto
    if (seqPending.exchange (false, std::memory_order_acquire))
        seq.setBank (pendingSeq.data(), pendingSeqLen.data());
    {
        if (! cableOn[(size_t) 4]) seqArpMode = false;
        const bool seqNow = cableOn[(size_t) 4];   // in modo ARP il sequencer continua a girare
        if (seqNow != seq.active())
        {
            seq.setActive (seqNow);
            resetPerformance();     // arpeggio, accordi, latch e split restano fermi finche' il cavo e' inserito
            applySeqEvents();
        }
    }

    refreshChoices();
    if (bassKey >= 0 && ! splitActive() && ! seq.splitMode())
    {
        engine.releaseTag (1 + bassKey); // uscendo dalla tastiera divisa il basso si spegne
        bassKey = -1;
    }
    if (params.playMode != lastPlayMode)
    {
        lastPlayMode = params.playMode;
        resetPerformance();
    }

    // tempo dall'host
    bool hostPlaying = false, hasPpq = false;
    double hostPpq = 0.0, hostBpm = 0.0;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            hostPlaying = pos->getIsPlaying();
            if (auto b = pos->getBpm()) hostBpm = *b;
            if (auto q = pos->getPpqPosition()) { hostPpq = *q; hasPpq = true; }
        }

    const bool sync = params.arpSync == 1;
    const bool grid = sync && hostPlaying && hasPpq && hostBpm > 0.0;
    const double bpm = (sync && hostBpm > 0.0) ? hostBpm : cp::arpFreeBpm ((double) params.arpTempo);
    static const double kStepBeats[4] = { 0.5, 0.25, 1.0 / 6.0, 0.125 };
    const double stepBeats = kStepBeats[juce::jlimit (0, 3, params.arpDiv)];
    const double beatsPerSample = bpm / 60.0 / sampleRate;

    // MIDI clock + start/stop verso gli altri synth: gira solo mentre l'arpeggio o il sequencer suonano
    {
        const bool running = (params.playMode != 0 && arpSource.n > 0 && (! seq.active() || seqArpMode)) || seq.mode() == cp::Sequencer::Play;
        if (running && midiOut.wantsClock() && bpm <= 400.0)   // oltre i 400 BPM il clock non ha senso: niente clock verso gli altri synth
        {
            double beatStart = grid ? hostPpq : clkBeats;
            if (! clkRunning)
            {
                clkBeats = 0.0;
                beatStart = grid ? hostPpq : 0.0;
                midiOut.clockStart (midiBlockMs);
                clkRunning = true;
                clkGridPrev = grid;
                clkNextTick = (long long) std::ceil (beatStart * 24.0 - 1.0e-6);
            }
            else if (grid != clkGridPrev
                     || (grid && ((double) clkNextTick / 24.0 > beatStart + 1.0 || (double) clkNextTick / 24.0 < beatStart - 1.0)))
            {   // cambio fra tempo interno e host, oppure l'host e' saltato (loop): ricomincia dal battito attuale
                clkGridPrev = grid;
                clkNextTick = (long long) std::ceil (beatStart * 24.0 - 1.0e-6);
            }
            const double beatEnd = beatStart + beatsPerSample * (double) numSamples;
            while ((double) clkNextTick / 24.0 < beatEnd)
            {
                const double offSamples = ((double) clkNextTick / 24.0 - beatStart) / beatsPerSample;
                midiOut.clockTick (midiBlockMs + 1000.0 * std::max (0.0, offSamples) / sampleRate);
                ++clkNextTick;
            }
            if (! grid) clkBeats = beatEnd;
        }
        else if (clkRunning)
        {
            midiOut.clockStop (midiBlockMs);
            clkRunning = false;
        }
    }

    float tmp[32];
    auto renderRange = [&] (int start, int end)
    {
        while (start < end)
        {
            const int n = juce::jmin (32, end - start);
            updateEngineParams();
            std::fill (tmp, tmp + n, 0.0f);
            float bassTmp[32] = {};
            engine.render (tmp, n, bassTmp); // il basso della tastiera divisa esce a parte e salta phaser e riverbero

            // phaser stereo (mod wheel): due phaser con LFO opposti, prima del riverbero
            float tmpR[32];
            phaser.setAmount (params.phaser);
            phaserR.setAmount (params.phaser);
            flanger.setAmount (flangerAmt);
            flangerR.setAmount (flangerAmt);
            if (phaser.active() || flanger.active())
                for (int i = 0; i < n; ++i)
                {
                    const float d = tmp[i];
                    const float l = phaser.process (d), r = phaserR.process (d);
                    tmp[i] = flanger.process (l); tmpR[i] = flangerR.process (r);
                }
            else
                std::copy (tmp, tmp + n, tmpR);

            // riverbero: il secco resta intero, AMOUNT = quanto ne arriva
            reverb.setParams (params.reverbDecay, params.reverbDamp);
            const float send = params.reverbAmt * params.reverbAmt;
            for (int i = 0; i < n; ++i)
            {
                float wl = 0.0f, wr = 0.0f;
                reverb.process (0.5f * (tmp[i] + tmpR[i]), wl, wr);
                wl *= send; wr *= send;
                if (numCh >= 2)
                {
                    buffer.getWritePointer (0)[start + i] = tmp[i] + wl + bassTmp[i];
                    buffer.getWritePointer (1)[start + i] = tmpR[i] + wr + bassTmp[i];
                }
                else
                    buffer.getWritePointer (0)[start + i] = 0.5f * (tmp[i] + tmpR[i]) + 0.5f * (wl + wr) + bassTmp[i];
            }
            for (int ch = 2; ch < numCh; ++ch)
                for (int i = 0; i < n; ++i) buffer.getWritePointer (ch)[start + i] = tmp[i] + bassTmp[i];
            start += n;
        }
    };

    // tratto di blocco senza eventi MIDI: gira l'arpeggiatore e il suono
    auto runSegment = [&] (int start, int end)
    {
        if (end <= start)
            return;

        arpEvents.clear();
        const bool arpActive = params.playMode != 0 && arpSource.n > 0 && (! seq.active() || seqArpMode);
        auto ctx = makeArpContext (arpSource.v.data(), arpSource.n);
        arp.process (end - start, sampleRate, arpActive, ctx, params.arpOrder, params.arpOct + 1, stepBeats, grid,
                     hostPpq + (double) start * beatsPerSample, bpm, arpEvents,
                     cp::arpLenFromIndex (params.arpLen), params.arpSeq);

        int pos = start;
        for (const auto& e : arpEvents)
        {
            const int at = start + e.offset;
            renderRange (pos, at);
            pos = at;
            midiOffs = at;
            if (e.on)
            {
                const int off = octSplit ? 12 * octArp : 0;
                arpOff[(size_t) juce::jlimit (0, 127, e.pitch)] = off;
                engine.noteOn (juce::jlimit (0, 127, e.pitch + off), 0.79f, (params.arpTarget == 1 || splitActive()) ? 2 : 3, kArpTag);
            }
            else
                engine.noteOff (juce::jlimit (0, 127, e.pitch + arpOff[(size_t) juce::jlimit (0, 127, e.pitch)]), kArpTag);
        }

        if (seq.active())
        {
            cp::SeqClock sc;
            sc.grid = grid; sc.ppq = hostPpq + (double) start * beatsPerSample; sc.bpm = bpm; sc.stepBeats = stepBeats;
            seq.advance (end - start, sc, octSplit ? octArp : params.octShift);
            std::stable_sort (seq.events.begin(), seq.events.end(), [] (const cp::SeqEvent& a, const cp::SeqEvent& b) { return a.offset < b.offset; });
            for (const auto& e : seq.events)
            {
                const int at = std::max (pos, start + e.offset);
                renderRange (pos, at);
                pos = at;
                midiOffs = at;
                applySeqEvent (e);
            }
            seq.events.clear();
        }
        renderRange (pos, end);
    };

    int pos = 0;
    for (const auto meta : midi)
    {
        const auto msg = meta.getMessage();
        logMidi (msg);
        if (msg.isController() && (msg.getControllerNumber() == 1 || msg.getControllerNumber() == 64))   // mod wheel e sustain seguono LIVE
            midiOut.cc (cp::MidiOut::Live, msg.getControllerNumber(), msg.getControllerValue(),
                        midiBlockMs + 1000.0 * (double) meta.samplePosition / sampleRate);
        {
            if (msg.isController() && lastPressure > 0) seq.shiftCancel();   // manopola mossa con Shift premuto: non e' un gesto del sequencer
            if (msg.isController() && msg.getControllerNumber() == 90 && seq.active() && learnIndex.load() < 0)
            {   // con il sequencer attivo ESP 4 regola la durata delle note (gate)
                seq.setGate ((double) msg.getControllerValue() / 127.0);
                continue;
            }
            // tastiera macro (via Bome): CC 102/103 = GROWL su/giu', CC 104/105 = PHASER su/giu' (a scatti), Program Change n = n-esimo preset
            if (msg.isController() && learnIndex.load() < 0 && msg.getControllerNumber() >= 102 && msg.getControllerNumber() <= 105)
            {
                if (msg.getControllerValue() > 0)
                {
                    static const int iGrowl = cp::findParam ("vco1pw"), iPeak = cp::findParam ("phaser");
                    const int cc = msg.getControllerNumber();
                    auto* po = paramObjs[(size_t) (cc <= 103 ? iGrowl : iPeak)];
                    const float dir = (cc % 2 == 0) ? 1.0f : -1.0f;
                    po->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, po->getValue() + dir / 64.0f));
                    if (cc <= 103) { if (! layerArmed) layerPicked = false; layerArmed = true; }
                }
                continue;
            }
            if (msg.isProgramChange())
            {
                auto alive = aliveFlag;
                const int n = msg.getProgramChangeNumber();
                juce::MessageManager::callAsync ([this, alive, n]
                {
                    if (! alive->load()) return;
                    const auto names = presetNames();
                    if (n < names.size()) loadNamedPreset (names[n]);
                });
                continue;
            }
            if (msg.isController())
            {
                const int ccn = msg.getControllerNumber();
                if (ccn != 7 && ccn != 25 && ccn != 14 && ! (ccn >= 102 && ccn <= 105)) layerArmed = false; // un'altra manopola o un cavo: la manopola VALUE torna al jack attivo
            }
            // cavi patch: NRPN 99/98/6 non vanno ai CC normali
            if (msg.isController() && cp::CableDecoder::owns (msg.getControllerNumber()) && learnIndex.load() < 0)
            {
                cp::CableEvent ce;
                if (cableDec.feed (msg.getControllerNumber(), msg.getControllerValue(), ce)) cableEvent (ce);
                if (cableDec.complete (ce)) cableEvent (ce);   // evento completo: subito, senza aspettare il silenzio
                continue;
            }
            if (msg.isController() && msg.getControllerNumber() == 1)
            {
                wheelValue = (float) msg.getControllerValue() / 127.0f;
                if (learnIndex.load() < 0)
                {   // MOD WHEEL: centro neutro; verso il basso prima il phaser (poi si aggiunge il flanger), verso l'alto prima il flanger (poi il phaser)
                    const float x = ((float) msg.getControllerValue() - 64.0f) / 64.0f;
                    const float m = juce::jlimit (0.0f, 1.0f, (std::abs (x) - 0.06f) / 0.94f);   // zona morta al centro
                    const float first = std::min (1.0f, m * 2.0f), second = std::max (0.0f, m * 2.0f - 1.0f);
                    const float ph = x < 0.0f ? first : second;
                    flangerAmt = x < 0.0f ? second : first;
                    paramObjs[(size_t) cp::findParam ("phaser")]->setValueNotifyingHost (ph);
                }
            }
            if (msg.isController() && learnIndex.load() < 0)
            {
                // Shift + ATTACK/DECAY/SUSTAIN/RELEASE di EG2 e Shift + CUTOFF = valori del VCO1, in modo relativo (partono da dove sono, senza salti).
                // Le stesse manopole da sole regolano il VCO2.
                static const struct { int cc; const char* id; } shiftMap[] = { { 73, "eg2attack1" }, { 75, "eg2decay1" }, { 70, "eg2sustain1" }, { 72, "eg2release1" }, { 74, "lpfcut1" }, { 71, "lpfpeak1" } };
                const int ccn = msg.getControllerNumber();
                bool consumed = false;
                for (const auto& m : shiftMap)
                    if (ccn == m.cc)
                    {
                        const float vn = (float) msg.getControllerValue() / 127.0f;
                        if (lastPressure > 0)
                        {
                            const int pi = cp::findParam (m.id);
                            const float cur = paramObjs[(size_t) pi]->getValue();
                            paramObjs[(size_t) pi]->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, cur + (vn - lastKnobCc[(size_t) ccn])));
                            lastKnobCc[(size_t) ccn] = vn;
                            consumed = true;
                        }
                        if (! consumed)
                        {
                            lastKnobCc[(size_t) ccn] = vn;
                            if (cableOn[12])   // jack BOTH: la manopola da sola muove anche il VCO1
                                paramObjs[(size_t) cp::findParam (m.id)]->setValueNotifyingHost (vn);
                        }
                    }
                if (consumed) continue;
            }
            if (msg.isController() && msg.getControllerNumber() == 14 && learnIndex.load() < 0)
            {
                const float v14 = (float) msg.getControllerValue() / 127.0f;
                if (lastPressure > 0) { lastKnob14 = v14; continue; }   // Shift + GROWL: nessuna funzione (il phaser e' sulla mod wheel)
                lastKnob14 = v14; // PW da solo: segue la manopola come sempre (continua al handleCC)
                if (! layerArmed) layerPicked = false;
                layerArmed = true; // GROWL e' l'ultima manopola mossa: la manopola VALUE regola il volume dello sweep
            }
            if (msg.isController() && msg.getControllerNumber() == 7 && learnIndex.load() < 0)
            {
                // VOL/LVL = volume generale, assoluto, con o senza Shift
                paramObjs[(size_t) cp::findParam ("volume")]->setValueNotifyingHost ((float) msg.getControllerValue() / 127.0f);
                continue;
            }
            if (msg.isController() && msg.getControllerNumber() == 25 && learnIndex.load() < 0)
            {
                const float v25 = (float) msg.getControllerValue() / 127.0f;
                if (layerArmed)
                {   // GROWL e' l'ultima manopola mossa: questa manopola regola subito il livello del GROWL, in qualsiasi posizione sia il GROWL
                    paramObjs[(size_t) cp::findParam ("growllevel")]->setValueNotifyingHost (v25);
                }
                else // da sola = valore del jack attivo
                {
                    potValue = v25;
                    potMoved();
                }
                lastKnob7 = v25;
                continue;
            }
        }
        const int at = juce::jlimit (pos, numSamples, meta.samplePosition);
        runSegment (pos, at);
        pos = at;
        midiOffs = at;

        // preset da tastiera (Shift + tasto) disattivati: Shift + tasto suona normalmente
        if (msg.isNoteOn())
        {
            const int n0 = msg.getNoteNumber();
            if (seqArpMode) seq.shiftCancel();   // Shift + tasto = arpeggio: non e' un gesto del sequencer
            seqKeyDown[(size_t) n0] = seq.active() && ! seqArpMode && seq.key (n0, true, params.octShift);
            if (seqKeyDown[(size_t) n0])
                applySeqEvents();
            else
            {
                keyOct[(size_t) n0] = (signed char) params.octShift;
                rawKeyNow = n0;
                keyDown (juce::jlimit (0, 127, n0 + 12 * params.octShift), msg.getFloatVelocity(), sampleClock + at);
            }
        }
        else if (msg.isNoteOff())
        {
            const int n0 = msg.getNoteNumber();
            if (seqKeyDown[(size_t) n0])
            {
                seqKeyDown[(size_t) n0] = false;
                seq.key (n0, false, params.octShift);
                applySeqEvents();
            }
            else if (noteConsumed[(size_t) n0])
                noteConsumed[(size_t) n0] = false;
            else
            {
                rawKeyNow = n0;
                keyUp (juce::jlimit (0, 127, n0 + 12 * keyOct[(size_t) n0]));
            }
        }
        else if (msg.isAllNotesOff() || msg.isAllSoundOff())
        {
            resetPerformance();
            if (msg.isAllSoundOff())
                engine.allSoundOff();
        }
        else if (msg.isChannelPressure())
        {
            // interruttore del Korg (Shift)
            const int v = msg.getChannelPressureValue();
            if (v > 0 && lastPressure == 0) { volumePicked = false; attackPicked = false; morphPicked = false; shiftDownAt = sampleClock + at; shiftArmed = false; seq.shiftDown (sampleClock + at); }
            if (v == 0 && lastPressure > 0) { seq.shiftUp (sampleClock + at, params.octShift); applySeqEvents(); }
            lastPressure = v;
        }
        else if (msg.isController())
            handleCC (msg.getControllerNumber(), msg.getControllerValue());
    }
    runSegment (pos, numSamples);
    {
        cp::CableEvent ce;
        if (cableDec.tick (numSamples, (long) (sampleRate * 0.02), ce)) cableEvent (ce);
    }

    seq.poll (sampleClock + numSamples);   // bip alle soglie di Shift
    applySeqEvents();
    publishSeq();
    if (fxActive())
    {   // feedback (impulsi / lampi d'ottava): sovrascrive per un attimo la spia TRIG
        ledEverOn = true;
        const int base = seq.active() ? seqLedMask() : 16;
        ledOut.push (fxAllLeds ? (fxLevel() ? 31 : 0) : ((base & ~8) | (fxLevel() ? 8 : 0)));
        fxAdvance (numSamples);
    }
    else if (seq.active()) { ledEverOn = true; ledOut.push (seqLedMask()); }
    else ledOut.push (ledEverOn ? 16 : -1);

    sampleClock += numSamples;
    {
        for (int i = 0; i < numSamples; ++i)
        {
            if (beepLeft <= 0 && beepIdx < beepN)
            {
                beepFreq = beepSegs[(size_t) beepIdx].f;
                beepTotal = beepLeft = std::max (1, beepSegs[(size_t) beepIdx].len);
                ++beepIdx; beepPhase = 0.0f;
            }
            if (beepLeft <= 0) break;
            if (beepFreq > 0.0f)
            {
                const float env = std::min (1.0f, (float) beepLeft / (float) (beepTotal / 4 + 1));
                const float x = 0.2f * env * std::sin (beepPhase);
                beepPhase += 6.2831853f * beepFreq / (float) sampleRate;
                if (beepPhase > 6.2831853f) beepPhase -= 6.2831853f;
                for (int c2 = 0; c2 < numCh; ++c2) buffer.addSample (c2, i, x);
            }
            --beepLeft;
        }
    }

    // hard clipper di sicurezza a -0,1 dBFS: sotto questo livello non cambia nulla
    {
        constexpr float kCeil = 0.98855309f; // 10^(-0.1/20)
        for (int c = 0; c < numCh; ++c)
        {
            auto* d = buffer.getWritePointer (c);
            for (int i = 0; i < numSamples; ++i)
                d[i] = juce::jlimit (-kCeil, kCeil, d[i]);
        }
    }
    voicesActive.store (engine.activeVoices());
}

juce::AudioProcessorEditor* CarboneProcessor::createEditor()
{
    return new CarboneEditor (*this);
}

void CarboneProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();

    for (auto old = state.getChildWithName ("MIDIMAP"); old.isValid(); old = state.getChildWithName ("MIDIMAP"))
        state.removeChild (old, nullptr);

    for (auto old = state.getChildWithName ("SEQ"); old.isValid(); old = state.getChildWithName ("SEQ"))
        state.removeChild (old, nullptr);
    {
        std::array<int, 128> st {}; std::array<int, 8> lens {};
        getSeqBank (st, lens);
        juce::ValueTree sq ("SEQ");
        seqBankToTree (sq, st, lens);
        state.appendChild (sq, nullptr);
    }

    juce::ValueTree map ("MIDIMAP");
    for (int cc = 0; cc < 128; ++cc)
    {
        const int idx = ccToParam[(size_t) cc].load();
        if (idx >= 0)
        {
            juce::ValueTree e ("CC");
            e.setProperty ("cc", cc, nullptr);
            e.setProperty ("param", juce::String (paramId (idx)), nullptr);
            map.appendChild (e, nullptr);
        }
    }
    state.appendChild (map, nullptr);

    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void CarboneProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    // Standalone: parte sempre da INIT (niente stato dell'avvio precedente). Nei DAW il progetto ricorda il suo stato.
    if (juce::JUCEApplicationBase::isStandaloneApp())
        return;
    currentPresetName.clear();
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return;

    auto tree = juce::ValueTree::fromXml (*xml);

    for (auto& a : ccToParam)
        a.store (-1);
    learnIndex.store (-1);

    if (auto map = tree.getChildWithName ("MIDIMAP"); map.isValid())
    {
        for (auto e : map)
        {
            const int cc = (int) e.getProperty ("cc", -1);
            const int idx = findParam (e.getProperty ("param").toString());
            if (cc >= 0 && cc < 128 && idx >= 0)
                ccToParam[(size_t) cc].store (idx);
        }
        tree.removeChild (map, nullptr);
    }

    if (auto sq = tree.getChildWithName ("SEQ"); sq.isValid())
    {
        std::array<int, 128> st {}; std::array<int, 8> lens {};
        if (seqBankFromTree (sq, st, lens)) setSeqBank (st, lens);
        tree.removeChild (sq, nullptr);
    }

    apvts.replaceState (tree);
    syncOsc1IfMissing (tree);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new CarboneProcessor();
}
