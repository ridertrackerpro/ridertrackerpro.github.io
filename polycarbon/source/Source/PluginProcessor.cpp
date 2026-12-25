#include <cstring>
#include <algorithm>
#include "PluginProcessor.h"

// m196: gli EFFETTI sono di tutto il suono: un jack di effetto vale in ogni pagina finche' resta inserito (si ferma solo allo stacco)
static bool isFxFn (int f) { return f==3||f==30||f==1||f==6||f==7||f==19||f==29||f==20||f==28||f==33||f==8||f==10||f==22||f==15||f==34||f==31; }
static int soundPage (int pg) { return pg == 4 ? 0 : pg; }   // m193: il LIVE LOOP e' sempre collegato a HOME: stesso identico suono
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
                             return juce::String (juce::roundToInt (b)) + " BPM";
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
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true).withOutput ("Kick", juce::AudioChannelSet::stereo(), false)),   // m226: uscita 2 (KICK) = solo la cassa, per il sidechain di Ableton sulle tracce Serum
      apvts (*this, nullptr, "STATE", createLayout())
{
    presetDir = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("PolyCarbon").getChildFile ("presets");
    currentPresetName = "INIT";   // ogni nuova istanza parte pulita
    midiOut.setFile (presetDir.getSiblingFile ("midiout.xml"));
    midiOut.load();
    engine.noteTap = [this] (bool on, int note, float vel, int tag, bool bass)
    {
        const int src = (tag >= kSerumLoopTag && tag < kSerumLoopTag + 7) ? cp::MidiOut::Serum + (tag - kSerumLoopTag) : (serumRoute.load() && tag == kBassTag) ? cp::MidiOut::Serum + serumDest : (bass || tag == kBassLoopTag) ? cp::MidiOut::Bass : tag == kArpTag ? cp::MidiOut::Arp : (tag == kSeqTag || tag == kFreeTag || tag == kLoopTag) ? cp::MidiOut::Seq : cp::MidiOut::Live;
        midiOut.note (src, on, note, vel, midiNowMs());
        if (src >= cp::MidiOut::Serum && on) ++serumNotes;
        if (tapLogOn && tapN < (int) tapLog.size()) tapLog[(size_t) tapN++] = { sampleClock + midiOffs, tag, on, note };
    };
    for (auto& a : ccToParam)
        a.store (-1);
    armTakeover();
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

    iArpTempo = cp::findParam ("arptempo"); iArpSync = cp::findParam ("arpsync");
    initPageParams();
    paramIdxOfJuce.assign (paramObjs.size() + 64, -1);
    for (size_t i = 0; i < paramObjs.size(); ++i)
        if (paramObjs[i] != nullptr)
        {
            const int ji = paramObjs[i]->getParameterIndex();
            if (ji >= 0 && (size_t) ji < paramIdxOfJuce.size()) paramIdxOfJuce[(size_t) ji] = (int) i;
            paramObjs[i]->addListener (this);
        }
    freeSnapBuf.assign (paramObjs.size(), 0.0f);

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
    if (layouts.outputBuses.size() > 1 && ! layouts.outputBuses[1].isDisabled() && layouts.outputBuses[1] != juce::AudioChannelSet::stereo()) return false;
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

// ---------------------------------------------------------------- DRUMS: campioni
bool CarboneProcessor::drumLoadFile (int kit, int slot, const juce::File& f)
{
    if (kit < 0 || kit > 4 || slot < 0 || slot > 36 || ! f.existsAsFile()) return false;
    juce::AudioFormatManager fm; fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> rd (fm.createReaderFor (f));
    if (rd == nullptr || rd->lengthInSamples <= 0 || rd->lengthInSamples > (juce::int64) (rd->sampleRate * 120.0)) return false;
    juce::AudioBuffer<float> b ((int) rd->numChannels, (int) rd->lengthInSamples);
    rd->read (&b, 0, (int) rd->lengthInSamples, 0, true, true);
    std::vector<float> mono ((size_t) b.getNumSamples(), 0.0f);
    for (int c = 0; c < b.getNumChannels(); ++c)
        for (int j = 0; j < b.getNumSamples(); ++j) mono[(size_t) j] += b.getSample (c, j) / (float) b.getNumChannels();
    drums.setSample (kit, slot, mono, rd->sampleRate);   // nessuna intonazione: suona esattamente come l'hai caricato
    drums.setKickSource (kit, slot, f.getFileNameWithoutExtension().containsIgnoreCase ("kick"));   // sidechain di HOME: sorgente = campioni col nome "kick"
    drumPath[kit][slot] = f.getFullPathName();
    return true;
}

void CarboneProcessor::drumClear (int kit, int slot)
{
    if (kit < 0 || kit > 4 || slot < 0 || slot > 36) return;
    drums.setSample (kit, slot, {}, 0.0);
    drums.setKickSource (kit, slot, false);
    drumPath[kit][slot] = juce::String();
}

void CarboneProcessor::drumReloadAll()
{
    for (int k = 0; k < 5; ++k)
        for (int i = 0; i < 37; ++i)
            if (drumPath[k][i].isNotEmpty() && ! drumLoadFile (k, i, juce::File (drumPath[k][i]))) drumPath[k][i] = juce::String();
}

juce::String CarboneProcessor::drumsToXml() const
{
    juce::XmlElement root ("DRUMKIT");
    for (int k = 0; k < 5; ++k)
        for (int i = 0; i < 37; ++i)
            if (drumPath[k][i].isNotEmpty())
            {
                auto* e = root.createNewChildElement ("S");
                e->setAttribute ("kit", k); e->setAttribute ("slot", i); e->setAttribute ("path", drumPath[k][i]);
            }
    return root.toString();
}

void CarboneProcessor::drumsFromXml (const juce::String& xml)
{
    const auto root = juce::XmlDocument::parse (xml);
    if (root == nullptr || ! root->hasTagName ("DRUMKIT")) return;
    for (int k = 0; k < 5; ++k) for (int i = 0; i < 37; ++i) drumClear (k, i);
    for (auto* e : root->getChildIterator())
    {
        const int k = e->getIntAttribute ("kit", -1), i = e->getIntAttribute ("slot", -1);
        if (k < 0 || k > 4 || i < 0 || i > 36) continue;
        drumLoadFile (k, i, juce::File (e->getStringAttribute ("path")));
    }
}

juce::StringArray CarboneProcessor::drumPresetNames() const
{
    juce::StringArray names;
    for (const auto& f : drumDir().findChildFiles (juce::File::findFiles, false, "*.xml"))
        if (f.getFileNameWithoutExtension() != "_default") names.add (f.getFileNameWithoutExtension());
    names.sort (true);
    return names;
}

bool CarboneProcessor::saveDrumPreset (const juce::String& name)
{
    const auto clean = juce::File::createLegalFileName (name.trim());
    if (clean.isEmpty() || clean == "_default") return false;
    drumDir().createDirectory();
    const bool ok = drumDir().getChildFile (clean + ".xml").replaceWithText (drumsToXml());
    if (ok) drumPresetName = clean;
    return ok;
}

bool CarboneProcessor::loadDrumPreset (const juce::String& name)
{
    const auto f = drumDir().getChildFile (name + ".xml");
    if (! f.existsAsFile()) return false;
    drumsFromXml (f.loadFileAsString());
    drumPresetName = name;
    return true;
}

bool CarboneProcessor::deleteDrumPreset (const juce::String& name)
{
    const bool ok = drumDir().getChildFile (name + ".xml").deleteFile();
    if (ok && drumPresetName == name) drumPresetName = juce::String();
    return ok;
}

bool CarboneProcessor::saveDrumDefault()
{
    drumDir().createDirectory();
    return drumDir().getChildFile ("_default.xml").replaceWithText (drumsToXml());
}

void CarboneProcessor::prepareToPlay (double sr, int blockSize)
{
    refreshPresetCache();
    sampleRate = sr;
    seq.prepare (sr);
    freeSeq.prepare (sr);
    liveLoop.prepare (sr);
    drums.prepare (sr);
    drumsWas = false;
    if (! drumsInit)
    {   // DRUMS: la prima volta carica il preset di default (se c'e'), altrimenti i file messi a mano in Documenti\PolyCarbon\Drums\606 (808, 909), in ordine di nome sui 37 tasti
        drumsInit = true;
        const auto def = drumDir().getChildFile ("_default.xml");
        if (def.existsAsFile()) drumsFromXml (def.loadFileAsString());
        else
        {
            const auto root = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("PolyCarbon").getChildFile ("Drums");
            static const char* kitDir[3] = { "606", "808", "909" };
            for (int k = 0; k < 3; ++k)
            {
                juce::Array<juce::File> files;
                root.getChildFile (kitDir[k]).findChildFiles (files, juce::File::findFiles, false);
                std::vector<juce::File> list;
                for (const auto& f : files)
                {
                    const auto e = f.getFileExtension().toLowerCase();
                    if (e == ".wav" || e == ".aif" || e == ".aiff" || e == ".flac") list.push_back (f);
                }
                std::sort (list.begin(), list.end(), [] (const juce::File& x, const juce::File& y) { return x.getFileName().compareNatural (y.getFileName()) < 0; });
                for (size_t i = 0; i < list.size() && i < 37; ++i) drumLoadFile (k, (int) i, list[i]);
            }
        }
    }
    else drumReloadAll();   // drums.prepare() ha svuotato i campioni: li rimette dai percorsi ricordati
    {   // spie del Korg: ritardo = un blocco audio + eventuale correzione in AppData\PolyCarbon\led_delay_ms.txt
        int extra = 0;
        const auto f = presetDir.getSiblingFile ("led_delay_ms.txt");
        if (f.existsAsFile()) extra = f.loadFileAsString().trim().getIntValue();
        ledOut.setDelayMs ((int) (1000.0 * (double) blockSize / sr) + extra);
        midiOut.setDelayMs ((int) (1000.0 * (double) blockSize / sr) + extra);   // i synth esterni restano allineati al suono
    }
    engine.prepare (sr);
    for (auto& g : pgx)
    {
        g.reverb.prepare (sr);
        for (auto& f : g.rvFrz) { f.rev.prepare (sr); f.active = false; f.held = false; f.fading = false; f.lev = 0.0f; f.fade = 0.0f; }
        g.rvFrzCur = -1; g.rvFrzInsSeen = g.rvFrzIns; g.rvAbsent = 0.0f;
        g.wider.prepare (sr);
        g.phaser.prepare (sr, 0.0f);
        g.phaserR.prepare (sr, 0.5f);
        g.flanger.prepare (sr, 0.0f);
        g.flangerR.prepare (sr, 0.5f);
    }
    engineD.prepare (sr);
    satDrumL.prepare (sr); satDrumR.prepare (sr); distDrumL.prepare (sr); distDrumR.prepare (sr);
    reverbD.prepare (sr); widerD.prepare (sr); phaserD.prepare (sr, 0.0f); phaserDR.prepare (sr, 0.5f); flangerD.prepare (sr, 0.0f); flangerDR.prepare (sr, 0.5f);
    drumFxNow = DrumFx(); drumTail = 0.0f;
    smoothK = 1.0f - std::exp (-32.0f / ((float) sr * 0.01f)); // ~10 ms, per blocchi da 32 campioni
    fxK = 1.0f - std::exp (-32.0f / ((float) sr * 0.35f));     // master effetti: ~0,35 s
    fxSlowP.fill (-1.0f);
    fxWetSP.fill (1.0f);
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
// Presa in consegna delle manopole doppie: la manopola sposta il parametro passo per passo
// (1:1, mai un salto) partendo da dov'era; arrivata a fondo corsa i due si allineano.
float relTake (float k, float k0, float v0) { return std::clamp (v0 + (k - k0), 0.0f, 1.0f); }

bool jackIsContinuous (int id)
{
    static const bool c[cp::kNumJacks] = { 1,1,0,1,0,0,1,1,1,0,1,0,0,0,1,1,1,0,1,1,1,1,0,1,1,0,0,0,1,1,1,1,0,1,1 };   // m131: 18 = KICK LFO (velocita')
    return id >= 0 && id < cp::kNumJacks && c[id];
}
}

int CarboneProcessor::activeJack() const
{
    if (valueIdle) return -1;   // staccato il jack che comandava, VALUE non comanda piu' niente finche' non si inserisce un jack
    int best = -1;
    const int pg = activePageNow();   // m192: VALUE comanda l'ultimo jack con valore inserito NELLA PAGINA che comanda
    for (int i = 0; i < cp::kNumJacks; ++i)
        if (cableOn[(size_t) i] && ! held[(size_t) i] && jackIsContinuous (i) && (isFxFn (i) || fxOwner[(size_t) i] == pg) && (best < 0 || insertStamp[(size_t) i] > insertStamp[(size_t) best]))
            best = i;
    return best;
}

void CarboneProcessor::potMoved()
{
    const int a = activeJack();
    if (a < 0) return;
    const auto i = (size_t) a;
    if (fxDead[i]) return;   // effetto spento dalla chiusura della registrazione: per riaverlo si toglie e si rimette il jack
    drumOvMask |= ovGroup (a);   // m197
    engaged[i] = true;   // m195: appena la manopola VALUE si muove il jack risponde, senza soglia di aggancio
    // m195: niente aggancio per gli effetti: la manopola comanda subito, anche se salta il valore
    if (engaged[i])
        jackValue[i] = potValue; // ogni jack ricorda il suo valore anche quando ne inserisci un altro
}

cp::JackState CarboneProcessor::jackSnapshot() const
{
    cp::JackState s;
    s.on = cableOn; s.engaged = engaged; s.value = jackValue; s.stamp = insertStamp; s.owner = fxOwner;
    for (size_t i = 0; i < s.owner.size(); ++i) if (fxDrums[i]) s.owner[i] += 10;   // m210: +10 = inserito in DRUMS (i preset vecchi hanno 0-5)
    return s;
}

void CarboneProcessor::applyJackState (const cp::JackState& s)
{
    cableOn = s.on; held.fill (false); graceLeft.fill (0); engaged = s.engaged; jackValue = s.value; insertStamp = s.stamp; fxOwner = s.owner;
    for (size_t i = 0; i < fxOwner.size(); ++i) { fxDrums[i] = fxOwner[i] >= 10; fxOwner[i] = juce::jlimit (0, cp::SynthEngine::kPages - 1, fxOwner[i] % 10); }
    for (int f = 0; f < cp::kNumJacks; ++f)
        if (! cp::funcHasJack (f)) { cableOn[(size_t) f] = false; engaged[(size_t) f] = false; }   // EMPTY: niente da preset vecchi
    for (auto v : s.stamp) stampCounter = std::max (stampCounter, v);
    for (size_t i = 0; i < (size_t) cp::kNumJacks; ++i) { potAtInsert[i] = potValue; needPickup[i] = false; }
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
void seqBankToTree (juce::ValueTree& sq, const CarboneProcessor::SeqBankArr& st, const std::array<int, 8>& lens)
{
    for (int sl = 0; sl < 8; ++sl)
        sq.setProperty (sl == 0 ? juce::String ("steps") : "steps" + juce::String (sl), seqToString (st.data() + sl * cp::Sequencer::kMax, lens[(size_t) sl]), nullptr);
}
bool seqBankFromTree (const juce::ValueTree& t, CarboneProcessor::SeqBankArr& st, std::array<int, 8>& lens)
{
    if (! t.isValid()) return false;
    st.fill (-1);
    lens.fill (0);
    for (int sl = 0; sl < 8; ++sl)
    {
        juce::StringArray a;
        a.addTokens (t.getProperty (sl == 0 ? juce::String ("steps") : "steps" + juce::String (sl)).toString(), ",", "");
        a.removeEmptyStrings();
        lens[(size_t) sl] = std::min (cp::Sequencer::kMax, a.size());
        for (int i = 0; i < lens[(size_t) sl]; ++i) st[(size_t) (sl * cp::Sequencer::kMax + i)] = juce::jlimit (-1, 127, a[i].getIntValue());
    }
    return true;
}
}

CarboneProcessor::Perf CarboneProcessor::capturePerf() const
{
    Perf p;
    if (liveLoop.hasLoop()) liveLoop.exportState (p.loop);
    for (int pg = 0; pg < cp::SynthEngine::kPages; ++pg)
    {
        auto& rv = pg == 0 ? p.rv : p.rvx;
        rv.push_back ((float) pgx[(size_t) pg].rvFrzCur);
        for (const auto& f : pgx[(size_t) pg].rvFrz)
        {
            rv.push_back (f.active ? 1.0f : 0.0f); rv.push_back (f.held ? 1.0f : 0.0f); rv.push_back (f.fading ? 1.0f : 0.0f);
            rv.push_back (f.lev); rv.push_back (f.fade);
            if (f.active) f.rev.exportState (rv);
        }
        engine.exportFreeze (pg == 0 ? p.df : p.dfx, pg);
    }
    return p;
}

void CarboneProcessor::applyPerf (const Perf& p)
{
    bool any = false;
    if (! p.loop.empty()) { size_t i = 0; if (liveLoop.importState (p.loop, i)) any = true; }
    for (int pg = 0; pg < cp::SynthEngine::kPages; ++pg)
    {
        const auto& rv = pg == 0 ? p.rv : p.rvx;
        auto& g = pgx[(size_t) pg];
        // le pagine 1..4 stanno una dopo l'altra: si salta fino alla pagina giusta leggendo la lunghezza dei blocchi
        size_t i = 0;
        for (int k = 1; k < pg && i < rv.size(); ++k)
        {
            ++i;
            for (int s = 0; s < 4; ++s)
            {
                if (i + 5 > rv.size()) { i = rv.size(); break; }
                const bool act = rv[i] > 0.5f; i += 5;
                if (act) { cp::Reverb tmpRev; if (! tmpRev.importState (rv, i)) { i = rv.size(); break; } }
            }
        }
        const size_t base = pg == 0 ? 0 : i;
        if (rv.size() > base)
        {
            size_t j = base + 1; bool ok = true;
            std::array<RvFrz, 4> tmp = g.rvFrz;
            for (auto& f : tmp)
            {
                if (j + 5 > rv.size()) { ok = false; break; }
                f.active = rv[j] > 0.5f; f.held = rv[j + 1] > 0.5f; f.fading = rv[j + 2] > 0.5f; f.lev = rv[j + 3]; f.fade = rv[j + 4]; j += 5;
                if (f.active && ! f.rev.importState (rv, j)) { ok = false; break; }
            }
            if (ok) { g.rvFrz = tmp; g.rvFrzCur = (int) rv[base]; g.rvFrzInsSeen = g.rvFrzIns; g.rvAbsent = 0.0f; for (auto& f : g.rvFrz) any = any || f.active; }
        }
    }
    {
        size_t i = 0;
        if (! p.df.empty()) engine.importFreeze (p.df, i, dlyFrzInsP[0], 0);
        i = 0;
        for (int pg = 1; pg < cp::SynthEngine::kPages && i < p.dfx.size(); ++pg)
            if (! engine.importFreeze (p.dfx, i, dlyFrzInsP[(size_t) pg], pg)) break;
    }
    if (any) { resumeHold = true; resumeShiftArmed = false; engine.dfMute = true; }
}

void CarboneProcessor::resumePerf()
{
    resumeHold = false; resumeShiftArmed = false; engine.dfMute = false;
    liveLoop.restart();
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
        e.setProperty ("page", js.owner[(size_t) i], nullptr);
        jacks.appendChild (e, nullptr);
    }
    tree.appendChild (jacks, nullptr);
    {   // m193: i controlli di ogni pagina
        juce::ValueTree pg ("PAGES");
        for (int k = 0; k < cp::SynthEngine::kPages; ++k)
        {
            juce::ValueTree e ("P");
            e.setProperty ("n", k, nullptr);
            const int sk = soundPage (k);
            const bool live = sk == soundPage (curPage) || ! pageInit[(size_t) sk];
            juce::StringArray sa;
            for (size_t j = 0; j < pageParamIdx.size(); ++j) sa.add (juce::String (live ? paramObjs[(size_t) pageParamIdx[j]]->getValue() : pageVals[(size_t) sk][j], 5));
            e.setProperty ("v", sa.joinIntoString (","), nullptr);
            e.setProperty ("init", pageInit[(size_t) sk] || sk == soundPage (curPage), nullptr);
            pg.appendChild (e, nullptr);
        }
        tree.appendChild (pg, nullptr);
    }
    {   // m209: la scena salva anche il mixer di HOME e le impostazioni del basso
        juce::ValueTree mx ("MIX");
        for (size_t c = 0; c < mixVal.size(); ++c) mx.setProperty ("m" + juce::String ((int) c), (double) mixVal[c], nullptr);
        mx.setProperty ("bn", bassNote, nullptr); mx.setProperty ("br", bassRhy, nullptr); mx.setProperty ("bd", bassDiv, nullptr); mx.setProperty ("bg", (double) bassGate, nullptr);
        { int mu = 0; for (size_t c = 0; c < mixMute.size(); ++c) if (mixMute[c]) mu |= 1 << c; mx.setProperty ("mu", mu, nullptr); }
        tree.appendChild (mx, nullptr);
    }
    {
        SeqBankArr st {}; std::array<int, 8> lens {};
        getSeqBank (st, lens);
        juce::ValueTree sq ("SEQ");
        seqBankToTree (sq, st, lens);
        tree.appendChild (sq, nullptr);
    }
    if (const auto ft = getFreeText(); ft.isNotEmpty())
    {
        juce::ValueTree fr ("FREE");
        fr.setProperty ("take", ft, nullptr);
        tree.appendChild (fr, nullptr);
    }
    {
        Perf pf;
        if (juce::Thread::getCurrentThreadId() == audioThreadId) pf = capturePerf();
        else
        {
            perfReady.store (false); perfReq.store (true);
            for (int k = 0; k < 150 && ! perfReady.load(); ++k) juce::Thread::sleep (2);
            if (perfReady.load()) pf = perfSnap; else { perfReq.store (false); pf = capturePerf(); }
        }
        juce::ValueTree pt ("PERF");
        auto enc = [&] (const char* name, const void* d, size_t bytes) { if (bytes) pt.setProperty (name, juce::Base64::toBase64 (d, bytes), nullptr); };
        enc ("loop", pf.loop.data(), pf.loop.size() * sizeof (double));
        enc ("rv", pf.rv.data(), pf.rv.size() * sizeof (float));
        enc ("df", pf.df.data(), pf.df.size() * sizeof (float));
        enc ("rvx", pf.rvx.data(), pf.rvx.size() * sizeof (float));
        enc ("dfx", pf.dfx.data(), pf.dfx.size() * sizeof (float));
        pt.setProperty ("drums", drumsToXml(), nullptr);
        tree.appendChild (pt, nullptr);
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
    armTakeover();   // preset caricato: le manopole doppie riprendono dal valore attuale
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
            js.owner[(size_t) i] = (int) e.getProperty ("page", 0);
        }
        tree.removeChild (jacks, nullptr);
    }
    if (auto pg = tree.getChildWithName ("PAGES"); pg.isValid())
    {
        for (auto e : pg)
        {
            const int k = (int) e.getProperty ("n", -1);
            if (k < 0 || k >= cp::SynthEngine::kPages) continue;
            juce::StringArray sa; sa.addTokens (e.getProperty ("v").toString(), ",", "");
            pendingPageVals[(size_t) k].assign (pageParamIdx.size(), 0.0f);
            for (int j = 0; j < (int) pageParamIdx.size() && j < sa.size(); ++j) pendingPageVals[(size_t) k][(size_t) j] = sa[j].getFloatValue();
            pendingPageInit[(size_t) k] = (bool) e.getProperty ("init", false) && sa.size() == (int) pageParamIdx.size();
        }
        pagesPending.store (true);
        tree.removeChild (pg, nullptr);
    }
    else { pendingPageInit.fill (false); pagesPending.store (true); }   // preset vecchio: ogni pagina parte dai valori del preset
    pendingExtra = SceneExtra();
    if (auto mx = tree.getChildWithName ("MIX"); mx.isValid())
    {
        pendingExtra.has = true;
        for (size_t c = 0; c < pendingExtra.mix.size(); ++c) pendingExtra.mix[c] = juce::jlimit (0.0f, 1.0f, (float) (double) mx.getProperty ("m" + juce::String ((int) c), 1.0));
        pendingExtra.bassNote = (int) mx.getProperty ("bn", 0); pendingExtra.bassRhy = (int) mx.getProperty ("br", 0); pendingExtra.bassDiv = (int) mx.getProperty ("bd", 0);
        pendingExtra.bassGate = (float) (double) mx.getProperty ("bg", 0.6);
        pendingExtra.mute = (int) mx.getProperty ("mu", 0);
        tree.removeChild (mx, nullptr);
    }
    if (auto sq = tree.getChildWithName ("SEQ"); sq.isValid())
    {
        SeqBankArr st {}; std::array<int, 8> lens {};
        if (seqBankFromTree (sq, st, lens)) setSeqBank (st, lens);
        tree.removeChild (sq, nullptr);
    }
    {
        auto fr = tree.getChildWithName ("FREE");
        setFreeText (fr.isValid() ? fr.getProperty ("take").toString() : juce::String());
        if (fr.isValid()) tree.removeChild (fr, nullptr);
    }
    Perf pf; bool hasPerf = false;
    if (auto pt = tree.getChildWithName ("PERF"); pt.isValid())
    {
        auto dec = [&] (const char* name, auto& vec)
        {
            using T = typename std::remove_reference_t<decltype (vec)>::value_type;
            juce::MemoryBlock mb; juce::MemoryOutputStream mo (mb, false);
            if (juce::Base64::convertFromBase64 (mo, pt.getProperty (name).toString()) && (mo.flush(), mb.getSize() >= sizeof (T)))
            { vec.resize (mb.getSize() / sizeof (T)); std::memcpy (vec.data(), mb.getData(), vec.size() * sizeof (T)); }
        };
        dec ("loop", pf.loop); dec ("rv", pf.rv); dec ("df", pf.df); dec ("rvx", pf.rvx); dec ("dfx", pf.dfx);
        if (const auto dx = pt.getProperty ("drums").toString(); dx.contains ("<S ") && dx != drumsToXml()) drumsFromXml (dx);
        hasPerf = true;
        tree.removeChild (pt, nullptr);
    }
    apvts.replaceState (tree);
    syncOsc1IfMissing (tree);
    pendingJacks = js;
    if (hasPerf) { pendingPerf = pf; perfPending.store (true, std::memory_order_release); }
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
    SeqBankArr st {}; std::array<int, 8> lens {};
    st.fill (-1);
    setSeqBank (st, lens);
    pendingJacks = cp::JackState {};
    jackPending.store (true, std::memory_order_release);
    currentPresetName = "INIT"; curIdx.store (-1);
}

bool CarboneProcessor::saveNamedPreset (const juce::String& name)
{
    const auto clean = juce::File::createLegalFileName (name.trim());
    if (clean.isEmpty() || clean.equalsIgnoreCase ("INIT")) return false;   // INIT e' riservato
    const bool ok = writePresetFile (presetDir.getChildFile (clean + ".xml"), jackSnapshot());
    if (ok) { currentPresetName = clean; refreshPresetCache(); }
    return ok;
}

bool CarboneProcessor::loadNamedPreset (const juce::String& name)
{
    const bool ok = readPresetFile (presetDir.getChildFile (name + ".xml"));
    if (ok) { currentPresetName = name; recallMs.store (juce::Time::getMillisecondCounter()); refreshPresetCache(); }
    return ok;
}

void CarboneProcessor::refreshPresetCache()
{
    const auto names = presetNames();
    const juce::SpinLock::ScopedLockType l (presetCacheLock);
    presetCache = names;
    curIdx.store (names.indexOf (currentPresetName));
}

bool CarboneProcessor::presetJacksOn (const juce::String& name, std::array<bool, cp::kNumJacks>& on) const
{
    on.fill (false);
    auto xml = juce::XmlDocument::parse (presetDir.getChildFile (name + ".xml"));
    if (xml == nullptr) return false;
    auto tree = juce::ValueTree::fromXml (*xml);
    auto jacks = tree.getChildWithName ("JACKS");
    if (! jacks.isValid()) return false;
    for (auto e : jacks)
    {
        const int i = (int) e.getProperty ("id", -1);
        if (i >= 0 && i < cp::kNumJacks) on[(size_t) i] = (bool) e.getProperty ("on", false);
    }
    return true;
}

bool CarboneProcessor::deleteNamedPreset (const juce::String& name)
{
    const bool ok = presetDir.getChildFile (name + ".xml").deleteFile();
    if (ok && currentPresetName == name) currentPresetName.clear();
    if (ok) refreshPresetCache();
    return ok;
}

// funzioni dei jack che sono effetti (appartengono a una pagina): REV FREEZE, DRIVE, DLY FREEZE, SAT, DLY FB, DLY TIME, DLY DARK, WIDER, REV L, PING PONG, REV DARK, REV, DRIVE TONE, DRIVE MIX, DLY, EFX D/W
static bool kEffectFn (int fn)
{
    switch (fn) { case 1: case 3: case 6: case 7: case 8: case 10: case 15: case 19: case 20: case 22: case 28: case 29: case 30: case 31: case 33: case 34: return true; default: return false; }
}

int CarboneProcessor::activePageNow() const
{
    const int m = pageOwners();
    int best = 0;
    auto bs = homeStamp > 0 ? homeStamp : decltype (homeStamp) (0);
    auto cons = [&] (int bit, int page, decltype (homeStamp) st) { if ((m & bit) != 0 && st > bs) { bs = st; best = page; } };
    cons (1, 1, std::max (cableOn[2] ? (decltype (homeStamp)) insertStamp[2] : (decltype (homeStamp)) 0, cableOn[26] ? (decltype (homeStamp)) insertStamp[26] : (decltype (homeStamp)) 0));
    cons (2, 2, cableOn[4] ? (decltype (homeStamp)) insertStamp[4] : (decltype (homeStamp)) 0);
    cons (4, 3, cableOn[11] ? (decltype (homeStamp)) insertStamp[11] : (decltype (homeStamp)) 0);
    cons (8, 4, (decltype (homeStamp)) loopStampNow());   // m195: la pagina del loop e' LIVE LOOP oppure una delle batterie (TR606/808/909) da sole
    cons (16, 5, cableOn[9] ? (decltype (homeStamp)) insertStamp[9] : (decltype (homeStamp)) 0);   // m200: pagina BASSO (jack RING)
    return best;
}

// m196: 12 tasti del pad MIDI = jack virtuali: premi = inserisci (mai stacco). Ordine dei tasti:
// riga 1: HOME, ARP, SEQ, FREE   riga 2: LIVE LOOP, SPLIT, HOLD, FOLLOW   riga 3: TR606, TR808, TR909, SAMPLER
void CarboneProcessor::padPress (int n)
{
    // 12 tasti = "infilare il cavo" in quella presa: SOLO inserimento, mai stacco (lo stacco resta ai jack veri del Korg, con la sua attesa)
    static const int phys[12] = { 9, 0, 1, 13, 6, 2, 3, 7, 12, 12, 12, 12 };   // presa fisica di ogni tasto; m208: i quattro tasti batteria (606, 808, 909, SAMPLER) passano tutti dal jack DRUMS (WHEEL) e scelgono il kit
    if (n < 0 || n > 11 || ! padJacksOn) return;   // spento: ogni funzione la decidono solo i jack veri del Korg (stacco oltre l'attesa = fine della funzione)
    const int p = phys[n], fn = cp::kPhysToFunc[p];
    cp::CableEvent ev; ev.id = p; ev.insert = true;
    const bool wasOn = fn >= 0 && cableOn[(size_t) fn] && ! held[(size_t) fn];   // gia' acceso e non in attesa di spegnersi
    const int insBefore = loopIns;
    cableEvent (ev);
    if (wasOn) loopIns = insBefore;   // tornare con il tasto a LIVE LOOP gia' acceso non apre un nuovo strato (come un cavo che c'e' gia')
    if (n >= 8) padKit = n - 8;      // tasti batteria: quel kit comanda; i colpi gia' registrati restano col loro kit
}

void CarboneProcessor::cableEvent (const cp::CableEvent& e)
{
    if (e.id < 0 || e.id >= cp::kNumJacks) return;
    const int fn = cp::kPhysToFunc[e.id];   // pannello riordinato (m112): presa fisica -> funzione; -1 = EMPTY
    // Jack degli effetti (SAT, REV, REV L, REV DARK, DLY, DLY TIME, DLY FB, DLY DARK, PING PONG, EFX D/W, WIDER): dentro il live loop NON sono un'uscita, servono per dare gli effetti ai colpi
    const bool fxJack = fn == 7 || fn == 29 || fn == 20 || fn == 28 || fn == 33 || fn == 10 || fn == 34 || fn == 15 || fn == 8 || fn == 22 || fn == 19;
    // m206: workflow. La prima funzione attivata da zero decide: SEQ per primo = si prosegue con tutto il resto; qualsiasi altra per prima = il SEQ e' bloccato (5 lampeggi) finche' non stacchi tutto
    if (e.insert && (fn == 2 || fn == 4 || fn == 26 || fn == 11 || fn == 25 || fn == 9))
    {
        if (! anyStarterOn()) startedWithSeq = (fn == 4);
        else if (fn == 4 && ! cableOn[4] && ! startedWithSeq) { ledBlocked(); return; }   // bloccato: nessun effetto, la spia avvisa
    }
    if (e.insert && e.id == 9) homeStamp = ++stampCounter;   // HOME (il jack che era EMPTY): tasti, Shift, VALUE e manopole tornano ad ARP/SPLIT, il resto continua a suonare in sottofondo
    if (e.insert && fn == 27) { keysSynth = false; padKit = -1; }   // riattacco del jack DRUMS (WHEEL): i tasti tornano ai colpi (il tasto batteria del pad sceglie il kit dopo)
    if (e.insert && fxJack) valueToFx = true;   // VALUE regola l'effetto appena inserito finche' non suoni un altro colpo
    if (e.insert && fn != 25 && fn != 27 && fn != 12 && ! fxJack) { ++loopLeave;   // m218: BOTH (12) e' un modificatore, non una pagina: non fa uscire dal LIVE LOOP
        if (fn == 2 || fn == 26 || fn == 4 || fn == 11 || fn == 9) loopLeaveFn = fn; }   // qualsiasi altro jack (anche EMPTY) = gesto 'sono uscito dal live loop'
    if (e.insert)
    {   // pagina FREE: inserire un altro jack = si esce (il giro continua a suonare ma non risponde piu'); rimettere il jack FREE = si rientra
        if (fn == 11) freeOut = false;
        else if (! fxJack && fn != 2 && fn != 5 && fn != 32 && fn != 12) { freeOut = true; if (fn == 4 || fn == 25 || fn == 26 || fn == 9) freeOutFn = fn; }
    }
    if (fn == 9 && (e.id == 8 || e.id == 10))
    {   // m218: BASS (presa 8) e SERUM (presa 10) sono due jack distinti della stessa pagina: ognuno ricorda il suo stato
        long& left = e.id == 10 ? serumJackLeft : bassJackLeft;
        bool& in = e.id == 10 ? serumJackIn : bassJackIn;
        in = e.insert; left = e.insert ? 0 : (long) (sampleRate * 5.0);
        if (! e.insert && (e.id == 10 ? bassJackIn : serumJackIn))
        {   // l'altro jack resta inserito: la pagina continua con quello, ferma le note a mano in corso
            const bool toSerum = (e.id == 8);
            if (serumRoute.load() != toSerum) { bassStopAll(); serumRoute.store (toSerum); engine.extMute = toSerum; }
            return;
        }
    }
    if (fn < 0) return;
    const auto i = (size_t) fn;
    if (e.insert)
    {
        valueIdle = false;
        fxDead[i] = false;
        drumOvMask |= ovGroup (fn);   // m197: inserendo un effetto con un tasto di batteria selezionato, l'effetto va a quel suono
        if (fn == 25) ++loopIns;
        if (fn == 27) { ++loopEnter; loopLeaveFn = -1; }   // m195: batteria autonoma: inserita, comanda lei anche se LIVE LOOP era coperto da ARP/SPLIT
        fxDrums[i] = drumsWas && liveLoop.jackOn() && ! liveLoop.isOutside() && ! keysSynth;   // m210: inserito dentro DRUMS: l'effetto resta alla batteria
        if (! (fn == 32 && cableOn[i] && params.playMode == 2 && arpActiveNow)) fxOwner[i] = activePageNow();   // m218: HOLD che sta tenendo l'arpeggio: riattaccarlo da un'altra pagina non gli cambia padrone (l'arpeggio si fermerebbe)
        // ogni jack (effetti, OCT, HOLD, SPLIT, valori...) appartiene alla pagina in cui lo inserisci (m192)   // m191: l'effetto appartiene alla pagina in cui lo inserisci
        if (fn == 1) for (auto& q : pgx) ++q.rvFrzIns;      // m134: ogni inserimento dei freeze crea uno strato nuovo
        if (fn == 6) for (auto& q : dlyFrzInsP) ++q;
        if (fn == 9)
        {   // m214: quale presa ha aperto la pagina (RING = basso di PolyCarbon, LPF-MG = SERUM): cambiare presa ferma le note in corso
            const bool toSerum = (e.id == 10);
            if (serumRoute.load() != toSerum) { bassStopAll(); serumRoute.store (toSerum); engine.extMute = toSerum; }
        }
        if (fn == 9 && ! cableOn[i])
        {   // m200: RING = pagina basso. Inserito da zero parte continuo (divisione 0), nota fissa, ritmo pieno; riattaccato entro i 5 s non cambia niente
            bassNote = 0; bassRhy = 0; bassDiv = 0; bassGate = 0.6f;
        }
        const bool keep = engaged[i];   // il jack ricorda il suo valore (anche se tolto): VALUE lo riprende passandoci sopra
        cableOn[i] = true; held[i] = false; graceLeft[i] = 0;   // rientro entro i 5 s: la funzione non si e' mai spenta
        if (! keep) engaged[i] = false;
        needPickup[i] = false;
        insertStamp[i] = ++stampCounter;
        potAtInsert[i] = potValue;
    }
    else
    {
        fxDead[i] = false;
        if (activeJack() == fn) valueIdle = true;
        needPickup[i] = false;
        // contatto staccato: la funzione resta attiva col suo valore per 5 secondi (held = senza cavo, non modificabile);
        // se il cavo rientra prima non cambia nulla, altrimenti si spegne e il valore si perde
        if (fn == 1 || fn == 6) { cableOn[i] = false; held[i] = false; graceLeft[i] = 0; engaged[i] = false; }   // i freeze sfumano subito (15 s), senza i 5 s di attesa
        else if (cableOn[i]) { held[i] = true; graceLeft[i] = (long) (sampleRate * 5.0); }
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
        p.octShift = (fxOwner[0] == activePageNow()) ? jackOct : 0;   // m192: la trasposizione vale solo nella pagina in cui e' stata inserita
    }
    // funzione 1 = REV FREEZE e funzione 6 = DLY FREEZE (m127, ex MG TRI / MG SQR): vedi sotto
    if (on (2) && p.playMode == 0) p.playMode = 1;
    // m191: DRIVE, DRIVE TONE, REV FREEZE, DLY FREEZE, SAT, WIDER, REV, DLY ecc. sono effetti di pagina: vedi applyFxFor
    // funzione 5 = FOLLOW (m122): niente parametro, lavora sulla tonalita' di sequenza + arpeggio + basso
    p.ringAmt = 1.0f;   // m200: il jack RING non e' piu' un ring modulator: e' la pagina del basso
    // jack 12 = BOTH: nessun effetto qui, vedi la gestione dei CC (le manopole EG2 e CUTOFF muovono tutti e due i VCO)
    // m144: il jack HPF MG e' ora DRUMS (funzione 13): non comanda piu' il filtro
    p.unison = 1; p.unisonDetune = 12.0f;
    if (on (14) && eng (14)) p.unison = 1 + std::min (7, (int) (jackValue[14] * 8.0f));   // UNISON: voci per oscillatore (1 = spento)
    if (on (16) && eng (16)) p.unisonDetune = 50.0f * std::pow (jackValue[16], 1.5f);   // DETUNE: apertura delle voci, fino a +-50 cent
    // m144: il jack LPF MG e' ora DRUMS 808 (funzione 17): non comanda piu' il filtro
    // m131 KICK LFO (funzione 18, presa ex EG1 LOOP): VALUE = velocita' (parte da 0 = 1 tac ogni 3 s), Shift + VALUE = kickpunch
    p.eg1Loop = 0;
    p.kickOn = on (18) ? 1 : 0;
    p.kickRate = 0.0f;
    if (on (18)) pot (18, p.kickRate, 0.0f, 1.0f);
    p.noiseAdd = 0.0f;
    if (on (21)) { pot (21, p.lpfModEg2, 0.0f, 1.0f); }
    if (on (23)) { pot (23, p.noiseAdd, 0.0f, 0.6f); }
    p.subLevel = 0.0f;
    if (on (24)) { p.subLevel = 0.5f; pot (24, p.subLevel, 0.0f, 1.0f); } // SUB (era VCO2 +8): su tutte le voci col VCO1, livello con VOL/LVL
    // funzione 25 = LIVE LOOP (ex OCT UP): gestita dal processore, nessun parametro del motore
    splitJack = on (26);   // il cavo 26 non fa piu' accordi: attiva lo split (basso a mano + arpeggio)
    if (seqArpMode && on (4)) { p.playMode = 2; splitJack = true; }   // dal sequencer all'arpeggio con lo split a Shift, senza toccare i cavi; m112: l'arpeggio resta in hold da solo (come il LATCH), si ferma togliendo il cavo SEQ
    // pagina LIVE LOOP inserita dopo ARP/SPLIT: si entra nel loop, i tasti suonano un suono normale (ARP e SPLIT restano inseriti ma non comandano piu' i tasti, finche' non li riattacchi)
    arpOut = false;
    // m195: la pagina ARP e' l'ultimo inserimento fra ARP e SPLIT (riattaccare solo ARP, con SPLIT piu' vecchio del loop, riprende i tasti)
    const long arpStampNow = std::max (cableOn[2] ? (long) insertStamp[2] : 0L, cableOn[26] ? (long) insertStamp[26] : 0L);
    if ((loopStampNow() > 0 && arpStampNow > 0 && (long) loopStampNow() > std::max (arpStampNow, (long) homeStamp))
        || (homeStamp > 0 && arpStampNow > 0 && (long) homeStamp > arpStampNow)   // HOME = pagina libera: ARP/SPLIT in sottofondo
        || (cableOn[9] && arpStampNow > 0 && (long) insertStamp[9] > std::max (arpStampNow, (long) homeStamp)))   // m200: RING (pagina basso) inserito dopo: l'arpeggio in HOLD continua, i tasti sono del basso
    { arpOut = true; splitJack = false; }   // m184: l'arpeggio (in HOLD) non si ferma, sono i tasti a tornare al suono normale
    // ottave dello split: VALUE (jack 0) da solo = basso, Shift + VALUE = arpeggio; restano finche' lo split non finisce, anche togliendo il jack 0
    octSplit = (splitJack || (arpOut && cableOn[26])) && p.playMode != 0;   // m195: con LIVE LOOP/HOME inserito dopo, lo SPLIT continua in sottofondo e tiene le sue ottave
    if (octSplit)
    {
        p.octShift = 0;
        if (! arpOut && on (0) && jackOct != lastJackOct)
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
    // m144: il jack WHEEL e' ora DRUMS 909 (funzione 27): la rotella resta sul phaser/flanger
    holdOnly = false;
    if (on (32))
    {   // m192: HOLD appartiene alla pagina in cui e' stato inserito: tiene l'arpeggio (ARP) o il sequencer (SEQ) solo di quella pagina
        const int ho = fxOwner[32];
        if ((ho == 1 && p.playMode != 0) || (ho == 2 && on (4))) p.playMode = 2;
        else if (p.playMode == 0 && ! on (4) && soundPage (activePageNow()) == soundPage (ho)) holdOnly = true;   // m195: l'HOLD agisce solo nella sua pagina: in un'altra (FREE...) le note nuove non sostituiscono l'accordo tenuto
        else if (ho != 1 && ho != 2 && activePageNow() == ho) holdOnly = true;   // HOLD di HOME/FREE/LIVE LOOP: tiene solo le note di quella pagina
    }
    if (arpOut && p.playMode != 2) { p.playMode = 0; arpOut = false; }   // senza HOLD l'arpeggio suona solo coi tasti: uscendo dalla pagina non c'e' nulla da tenere   // HOLD: da solo tiene le note senza arpeggio; con ARP o SEQ resta l'arpeggio in hold
}

// m191: gli EFFETTI sono di pagina. Un jack di effetto vale solo per la pagina in cui e' stato inserito (fxOwner); le altre pagine non lo sentono.
void CarboneProcessor::applyFxFor (cp::EngineParams& p, int page, bool ownOnly)
{
    auto on = [&] (int id) { return cableOn[(size_t) id] && (! ownOnly || fxOwner[(size_t) id] == 4) && (ownOnly || ! fxDrums[(size_t) id]) && ((fxOwner[(size_t) id] == 5) == (page == 5)); };   // m207: il BASSO (pagina 5) ha solo gli effetti inseriti nel BASSO e quelli del BASSO non vanno alle altre pagine; le DRUMS (ownOnly) solo quelli inseriti in DRUMS   // m196: gli effetti valgono in tutte le pagine; m207: per le DRUMS (ownOnly) solo i jack inseriti in DRUMS
    auto eng = [&] (int id) { return engaged[(size_t) id]; };
    auto pot = [&] (int id, float& v, float lo, float hi) -> bool
    {
        if (! eng (id)) return false;
        v = lo + (hi - lo) * jackValue[(size_t) id];
        return true;
    };
    auto& g = pgx[(size_t) page];
    // DRIVE (m127): il jack principale accende l'effetto. Appena inserito tutto e' a 0 = e' come se non esistesse; da li' si alza con VALUE.
    // DRIVE TONE e DRIVE MIX non fanno nulla se DRIVE non e' inserito; inseriti partono da 0 e si alzano con VALUE.
    if (on (3))
    {
        p.distOn = 0;
        p.distDrive = 0.0f;
        p.distTone = 0.5f;                               // senza il jack DRIVE TONE il tono e' centrale
        if (pot (3, p.distDrive, 0.0f, 1.0f) && p.distDrive > 0.004f) p.distOn = 1;
        if (on (30)) { p.distTone = 0.0f; pot (30, p.distTone, 0.0f, 1.0f); }   // DRIVE TONE
    }
    if (! ownOnly) g.rvFrzOn = on (1);
    if (! ownOnly && on (1)) { g.rvFrzLevel = 0.0f; pot (1, g.rvFrzLevel, 0.0f, 1.0f); }     // REV FREEZE: volume del riverbero congelato (parte da 0; allo stacco resta quello che era mentre sfuma)
    p.dlyFrzOn = on (6) ? 1 : 0;
    p.dlyFrzSeq = dlyFrzInsP[(size_t) page];
    if (on (6)) { p.dlyFrzLevel = 0.0f; pot (6, p.dlyFrzLevel, 0.0f, 1.0f); }  // DLY FREEZE: idem
    p.satAmt = 0.0f;
    if (on (7))  { pot (7, p.satAmt, 0.0f, 1.0f); } // SATURATORE di armoniche (era ARP FAST): suono totale, prima degli effetti, livello con VOL/LVL
    p.wide = -1.0f;
    if (on (19) && eng (19)) p.wide = jackValue[19];   // WIDER: apertura stereo del suono (0 = mono)
    // REV (m127): il jack principale accende il riverbero; appena inserito tutto a 0. REV L e REV DARK non fanno nulla senza REV.
    if (on (29))
    {
        p.reverbAmt = 0.0f; pot (29, p.reverbAmt, 0.0f, 1.0f);
        p.reverbDecay = 0.0f; if (on (20)) pot (20, p.reverbDecay, 0.0f, 1.0f);   // REV L: a fine corsa = freeze
        p.reverbDamp = 0.0f;  if (on (28)) pot (28, p.reverbDamp, 0.0f, 1.0f);    // REV DARK
    }
    // DLY (m127): il jack principale accende il delay; appena inserito tutto a 0. DLY FB, DLY TIME e DLY DARK non fanno nulla senza DLY.
    if (on (33))
    {
        p.delayAmt = 0.0f; pot (33, p.delayAmt, 0.0f, 1.0f);
        p.delayFb = 0.0f;   if (on (8))  pot (8, p.delayFb, 0.0f, 1.0f);
        p.delayTime = cp::kBpmCenterNorm; if (on (10)) pot (10, p.delayTime, 0.0f, 1.0f);
        p.delayPP = on (22) ? 1 : 0;
        p.delayTone = 0.0f; if (on (15)) pot (15, p.delayTone, 0.0f, 1.0f);
    }
    if (on (34)) { pot (34, p.espFx, 0.0f, 1.0f); }
}


// ===== m193: pagine = synth autonomi =====
// m193: il LIVE LOOP e' sempre collegato a HOME: stesso identico suono (le altre pagine hanno il loro)

void CarboneProcessor::initPageParams()
{
    static const char* ids[] = { "vco1pw", "porta", "vco2pitch", "tune", "mixvco1", "mixvco2", "hpfcut", "hpfpeak", "lpfcut", "lpfcut1", "lpfpeak1", "lpfpeak",
                                 "fmmg", "fmeg1", "hpfmodmg", "hpfmodeg2", "lpfmodmg", "lpfmodeg2", "mgwave", "mgfreq", "eg1delay", "eg1attack", "eg1release",
                                 "eg2attack", "eg2decay", "eg2sustain", "eg2release", "eg2attack1", "eg2decay1", "eg2sustain1", "eg2release1", "volume",
                                 "vco2attack", "phaser", "growllevel", "kickpunch", "vco1wave", "vco1scale", "vco2wave", "vco2scale" };
    pageParamIdx.clear();
    isPageParam.assign (paramObjs.size(), false);
    for (auto* id : ids)
    {
        const int i = cp::findParam (id);
        if (i >= 0 && (size_t) i < paramObjs.size()) { pageParamIdx.push_back (i); isPageParam[(size_t) i] = true; }
    }
    for (auto& v : pageVals) v.assign (pageParamIdx.size(), 0.0f);
    pageInit.fill (false);
    curPage = 0;
    pickArm.fill (false);
}

// parametri "suono" della pagina pg dentro ep: per la pagina attiva i valori vivi delle manopole, per le altre quelli congelati
void CarboneProcessor::fillSound (cp::EngineParams& ep, int pg) const
{
    const int sp = pageInit[(size_t) soundPage (pg)] ? soundPage (pg) : 0;   // m196: una pagina mai usata ha il suono di HOME (non quello della pagina da cui arrivi)
    const bool live = sp == soundPage (curPage);
    const int nf = (int) cp::floatDefs().size();
    for (size_t k = 0; k < pageParamIdx.size(); ++k)
    {
        const int i = pageParamIdx[k];
        if (i < nf)
            ep.*(cp::floatDefs()[(size_t) i].member) = live ? smoothed[(size_t) i] : paramObjs[(size_t) i]->convertFrom0to1 (pageVals[(size_t) sp][k]);
        else
            ep.*(cp::choiceDefs()[(size_t) (i - nf)].member) = live ? (int) std::lround (rawChoice[(size_t) (i - nf)]->load())
                                                                       : (int) std::lround (paramObjs[(size_t) i]->convertFrom0to1 (pageVals[(size_t) sp][k]));
    }
}

// entra in un'altra pagina: salva i controlli di quella che lascia e carica quelli della nuova; le manopole fisiche si riagganciano passando sui valori
void CarboneProcessor::switchPage (int np)
{
    if (np == curPage || np < 0 || np >= cp::SynthEngine::kPages) return;
    if (soundPage (np) == soundPage (curPage)) { curPage = np; pickArm.fill (false); return; }   // HOME <-> LIVE LOOP: stesso suono, niente da salvare o caricare
    std::vector<float> cur (pageParamIdx.size());
    for (size_t k = 0; k < pageParamIdx.size(); ++k) cur[k] = paramObjs[(size_t) pageParamIdx[k]]->getValue();
    pageVals[(size_t) soundPage (curPage)] = cur; pageInit[(size_t) soundPage (curPage)] = true;
    curPage = np;
    const int sn = soundPage (np);
    if (! pageInit[(size_t) sn])
    {   // m213: la prima volta una pagina parte con un suono INIT (valori di base), non con quello della pagina da cui arrivi
        for (size_t k = 0; k < pageParamIdx.size(); ++k) pageVals[(size_t) sn][k] = paramObjs[(size_t) pageParamIdx[k]]->getDefaultValue();
    }
    pageInit[(size_t) sn] = true;
    {
        const bool was = applyingFree; applyingFree = true;   // non e' un movimento di manopola: niente registrazione in FREE
        const int nf = (int) cp::floatDefs().size();
        for (size_t k = 0; k < pageParamIdx.size(); ++k)
        {
            const int i = pageParamIdx[k];
            paramObjs[(size_t) i]->setValueNotifyingHost (pageVals[(size_t) sn][k]);
            if (i < nf) smoothed[(size_t) i] = paramObjs[(size_t) i]->convertFrom0to1 (pageVals[(size_t) sn][k]);
        }
        applyingFree = was;
    }
    // m193: nessun blocco delle manopole: dopo il cambio pagina comandano subito (il suono della pagina segue la manopola)
    pickArm.fill (false);
}

// jack che cambiano il suono (RING, UNISON, DETUNE, KICK LFO, LPF MOD, WHITE, SUB): valgono solo per la pagina in cui sono stati inseriti
void CarboneProcessor::applyJackSynthFor (cp::EngineParams& p, int pg)
{
    auto on = [&] (int id) { return cableOn[(size_t) id] && soundPage (fxOwner[(size_t) id]) == soundPage (pg); };
    auto eng = [&] (int id) { return engaged[(size_t) id]; };
    auto pot = [&] (int id, float& v, float lo, float hi) { if (eng (id)) v = lo + (hi - lo) * jackValue[(size_t) id]; };
    p.ringAmt = 1.0f;   // m200: il jack RING non e' piu' un ring modulator: e' la pagina del basso
    p.unison = 1; p.unisonDetune = 12.0f;
    if (on (14) && eng (14)) p.unison = 1 + std::min (7, (int) (jackValue[14] * 8.0f));
    if (on (16) && eng (16)) p.unisonDetune = 50.0f * std::pow (jackValue[16], 1.5f);
    p.eg1Loop = 0;
    p.kickOn = on (18) ? 1 : 0;
    p.kickRate = 0.0f;
    if (on (18)) pot (18, p.kickRate, 0.0f, 1.0f);
    p.noiseAdd = 0.0f;
    if (on (21)) pot (21, p.lpfModEg2, 0.0f, 1.0f);
    if (on (23)) pot (23, p.noiseAdd, 0.0f, 0.6f);
    p.subLevel = 0.0f;
    if (on (24)) { p.subLevel = 0.5f; pot (24, p.subLevel, 0.0f, 1.0f); }
}
void CarboneProcessor::updateEngineParams()
{
    if (const int ap = activePageNow(); ap != curPage) switchPage (ap);   // m193: cambio pagina = cambio synth
    const auto& fd = floatDefs();
    for (size_t i = 0; i < fd.size(); ++i)
    {
        smoothed[i] += (rawFloat[i]->load() - smoothed[i]) * smoothK;
        params.*(fd[i].member) = smoothed[i];
    }
    refreshChoices();
    lastValueJackSeen = activeJack();   // m195: nessun aggancio sugli effetti
    const bool inSplit = splitActive() || octSplit || (seq.active() && seq.splitMode());
    splitGainS += ((inSplit ? 1.4f : 1.0f) - splitGainS) * 0.002f; // split: +3 dB, con passaggio morbido
    params.splitGain = splitGainS;
    params.tempoBpm = (float) ((params.arpSync == 1 && hostBpmSeen > 0.0) ? hostBpmSeen : cp::arpFreeBpm ((double) params.arpTempo));   // m193: il delay segue il tempo generale
    // m191: gli effetti sono di pagina: per ogni pagina i parametri si calcolano con i soli jack di effetto inseriti in quella pagina
    const cp::EngineParams baseP = params;
    const int actPage = activePageNow();
    for (int pg = 0; pg < cp::SynthEngine::kPages; ++pg)
    {
        auto ep = baseP;
        fillSound (ep, pg);              // m193: il suono di questa pagina
        applyJackSynthFor (ep, pg);
        applyFxFor (ep, pg);
        auto& slow = fxSlowP[(size_t) pg];
        if (slow < 0.0f) slow = ep.espFx;
        slow += (ep.espFx - slow) * fxK; // gli effetti entrano e escono piano piano
        ep.espFx = slow;
        // m112: cavo EFX D/W con VALUE = master dry/wet di tutti gli effetti applicati (delay e riverbero): 0 = solo secco, 1 = come impostati
        const bool fxJack = cableOn[34] && engaged[34];
        if (fxJack) ep.espFx = 0.0f;   // con il cavo il master non apre effetti da solo: scala quelli gia' impostati
        cp::applyMacros (ep);
        auto& wet = fxWetSP[(size_t) pg];
        wet += ((fxJack ? jackValue[34] : 1.0f) - wet) * fxK;
        ep.fxWet = wet;
        if (cableOn[3] && cableOn[31])   // DRIVE MIX (solo con DRIVE inserito): parte da 0, poi segue VALUE (i macro rimettono distAmt a 1)
            ep.distAmt = engaged[31] ? jackValue[31] : 0.0f;
        pageFxParams[(size_t) pg] = ep;
    }
    {   // m207: le DRUMS partono secche: gli effetti inseriti in altre pagine non le toccano, quelli inseriti dentro DRUMS si
        auto ed = baseP;
        fillSound (ed, 4);
        applyJackSynthFor (ed, 4);
        applyFxFor (ed, 4, true);
        ed.espFx = 0.0f;
        cp::applyMacros (ed);
        ed.fxWet = 1.0f;
        if (cableOn[3] && cableOn[31] && fxOwner[3] == 4 && fxOwner[31] == 4) ed.distAmt = engaged[31] ? jackValue[31] : 0.0f;
        drumFxP = ed;
    }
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
    for (int pg = 0; pg < cp::SynthEngine::kPages; ++pg) engine.setFxParams (pg, pageFxParams[(size_t) pg]);
    engine.setLivePage (actPage);   // i tasti suonati dal vivo prendono gli effetti della pagina che comanda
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

void CarboneProcessor::applyTempoCc (int value)
{
    const int si = cp::findParam ("arpsync"), ti = cp::findParam ("arptempo");
    if (si >= 0 && ti >= 0)
    {
        paramObjs[(size_t) si]->setValueNotifyingHost (value == 0 ? 1.0f : 0.0f);
        if (value > 0)
            paramObjs[(size_t) ti]->setValueNotifyingHost ((float) (value - 1) / 127.0f);   // 1 BPM per passo: valore 1 = 57, 64 = 120 (centro), 127 = 183
    }
}

// m209: manopola del mixer di HOME (ch 0-6 = volumi: ARP, SEQ, FREE, LOOP, BASSO, SUB, DRUMS). Agisce solo dopo l'aggancio: il valore resta finche' la manopola non passa sul valore attuale
void CarboneProcessor::mixKnob (int ch, int value)
{
    const float target = mixVal[(size_t) ch];
    const float v = (float) value / 127.0f;
    const int last = mixLast[(size_t) ch];
    bool hook = mixHook[(size_t) ch];
    if (! hook) hook = std::fabs (v - target) < 0.02f || (last >= 0 && ((float) last / 127.0f - target) * (v - target) <= 0.0f);
    mixLast[(size_t) ch] = value;
    if (! hook) return;
    if (! mixHook[(size_t) ch]) { mixHook[(size_t) ch] = true; ledPulse(); }   // un lampo: la manopola e' agganciata
    mixVal[(size_t) ch] = v;
    applyMix();
}

void CarboneProcessor::applyMix()
{
    const auto g = [this] (int ch) { return mixMute[(size_t) ch] ? 0.0f : mixVal[(size_t) ch] * mixVal[(size_t) ch]; };
    engine.mixGain = { 1.0f, g (0), g (1), g (2), g (3), g (4) };   // pagine 1 ARP, 2 SEQ, 3 FREE, 4 LIVE LOOP, 5 BASSO (pagina e basso dello SPLIT)
    mixSub = g (5); engine.mixSub = mixSub;
    mixDrums = g (6);
}

void CarboneProcessor::handleCC (int cc, int value)
{
    // m209: in HOME le manopole della fila in basso del Korg sono il MIXER (una per canale); le ESP 1-4 non fanno niente (riservate), ESP 5 resta il tempo
    if (learnIndex.load() < 0 && activePageNow() == 0)
    {
        const int ch = cc == 5 ? 0 : cc == 18 ? 1 : cc == 93 ? 2 : cc == 31 ? 3 : cc == 79 ? 4 : cc == 27 ? 5 : cc == 26 ? 6 : -1;
        if (ch >= 0) { mixKnob (ch, value); return; }
        if (cc == 11) { scThr = (float) value / 127.0f; return; }   // m210: ESP 1 (SIGNAL LEVEL) in HOME = soglia del sidechain (tutta a destra = spento)
        if (cc == 88 || cc == 89 || cc == 90) return;
    }
    // ESP 5 (CC 91) = tempo dell'arpeggio: a zero segue Ableton (Host), da 1 in su tempo libero 57-183 BPM (1 BPM per passo, 120 al centro)
    if (cc == 91 && learnIndex.load() < 0)
    {
        applyTempoCc (value);
        return;
    }
    // ESP del Korg: CC 11, 88, 89, 90 = manopole 1-4 della pagina attiva
    {
        static const int espCc[4] = { 11, 88, 89, 90 };
        for (int k = 0; k < 4; ++k)
            if (cc == espCc[k] && learnIndex.load() < 0)
            {
                if (k == 0 && drumsWas && liveLoop.jackOn() && ! liveLoop.isOutside() && ! keysSynth)
                {   // m208: pagina DRUMS: ESP 1 sfoglia i kit nell'ordine 808, 909, 606, CR78, SAMPLER (5 zone); ESP 2-4 non fanno niente
                    static const int kitOrder[5] = { 1, 2, 0, 4, 3 };
                    const int kz = std::min (4, value * 5 / 128);
                    if (kitOrder[kz] != drumKit || padKit >= 0) { drumKit = kitOrder[kz]; padKit = -1; ledPulse(); }
                    return;
                }
                if (bassEdit())
                {   // m200: pagina basso (jack RING): ESP 1 = disegno di note, 2 = disegno ritmico, 3 = divisione (continuo, 1/4, 1/8, 1/16), 4 = lunghezza della nota
                    const auto zone = [&] (int n) { return std::min (n - 1, value * n / 128); };
                    if (k == 0) { /* m216: posizione 0 = LIBERO; verso LIBERO tace, da LIBERO al disegno le note libere finiscono e il disegno parte dal tasto tenuto */ const int z = zone (cp::kBassNotePatterns + 1); if (z != bassNote) { if ((z == 0) != (bassNote == 0)) { FadeScope fs (engine, true); if (z == 0) bassStopAll(); else { bassNoteOff(); bassPatFresh = true; } } bassNote = z; if (bassDiv == 0) bassDiv = 2; ledPulse(); } }   // m207: una variazione fa entrare il basso in ottavi (da continuo)
                    else if (k == 1) { const int z = zone (cp::kBassRhythms); if (z != bassRhy) { bassRhy = z; if (bassDiv == 0) bassDiv = 2; const uint16_t rh = cp::bassRhythms()[z], mk = bassDiv == 1 ? 0x1111 : bassDiv == 2 ? 0x5555 : 0xFFFF; if ((rh & mk) == 0) bassDiv = 3; ledPulse(); } }   // m207: un ritmo che a questa divisione tacerebbe (OFFBEAT 16 a 1/8...) porta la divisione a 1/16
                    else if (k == 2) { const int z = zone (4); if (z != bassDiv) { bassDiv = z; ledCount (z); } }
                    else bassGate = 0.08f + 0.92f * (float) value / 127.0f;
                    return;
                }
                if (cableOn[4] && k == 0)
                {   // con il sequencer attivo ESP 1 = variazione d'ordine (0 = registrato, 19 = split); oltre lo split: arpeggio (basso + Shift)
                    const int zone = std::min (cp::Sequencer::kPatterns, value * (cp::Sequencer::kPatterns + 1) / 128);
                    const bool arpNow = zone >= cp::Sequencer::kPatterns;
                    if (arpNow != seqArpMode) { seqArpMode = arpNow; if (! arpNow) ledPulse(); }
                    if (! arpNow) seq.setPattern (zone);
                    return;
                }
                if (seq.active() && ! seqOut && k == 1)
                {   // con il sequencer attivo ESP 2 = slot (8 zone)
                    const int target = std::min (cp::Sequencer::kSlots - 1, value * cp::Sequencer::kSlots / 128);
                    const int shown = seq.shownSlot();
                    // isteresi: per cambiare zona bisogna entrare di 3 valori nella nuova, cosi' vicino ai confini non rimbalza
                    const int zone = 128 / cp::Sequencer::kSlots;
                    const bool ok = target == shown || (target > shown && value >= target * zone + 3) || (target < shown && value <= target * zone + zone - 1 - 3);
                    if (ok) seq.selectSlot (target);
                    return;
                }
                const char* id = (seq.active() && ! seqOut && k == 2) ? "arpdiv" : cp::espTarget (0, k);   // ESP 3 = velocita' degli step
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

    if ((cc == 20 || cc == 21) && value <= 3) value = 0;   // m211: VCO1/VCO2 LEVEL: in fondo corsa il potenziometro del Korg non arriva a 0 (resta 1-3): sotto 4 = zero, silenzio vero
    const int idx = ccToParam[(size_t) cc].load();
    if (idx >= 0)
    {
        const float vn = (float) value / 127.0f;
        if (cc >= 0 && cc < 128)
        {   // m195: in fondo corsa il potenziometro del Korg oscilla di 1-2 unita' da solo: si ignora (solo agli estremi, il resto della corsa resta preciso)
            const int last = ccLastSeen[(size_t) cc], d = value - last;
            const bool nearEnd = (value >= 124 && last >= 124) || (value <= 3 && last >= 0 && last <= 3);
            if (last >= 0 && nearEnd && std::abs (d) <= 2) return;
            // tremolio del potenziometro (es. 89 <-> 91): un'inversione di 1-2 unita' rispetto all'ultimo movimento si ignora; un giro vero, anche lento, continua nella stessa direzione
            if (last >= 0 && d != 0 && std::abs (d) <= 2 && ccLastDir[(size_t) cc] != 0 && (d > 0 ? 1 : -1) != ccLastDir[(size_t) cc]) return;
            if (d != 0) ccLastDir[(size_t) cc] = d > 0 ? 1 : -1;
            ccLastSeen[(size_t) cc] = value;
        }
        paramObjs[(size_t) idx]->setValueNotifyingHost (vn);
        if (cc >= 0 && cc < 128)   // appena assegnata, manopola e parametro sono allineati: da qui comanda 1:1
        {
            lastKnobCc[(size_t) cc] = vn; knobSeen[(size_t) cc] = true;
            knobPicked[(size_t) cc] = true; takeK0[(size_t) cc] = vn; takeV0[(size_t) cc] = vn;
        }
    }
}

//==============================================================================
// Gioco: poly, accordi, arpeggio, latch

void CarboneProcessor::resetPerformance (bool fade)
{
    FadeScope fs (engine, fade);
    engine.allNotesOff (kLoopTag, freeSeq.active() ? kFreeTag : -1, kBassTag, kBassLoopTag, kSerumLoopTag);   // il giro del LIVE LOOP non si ferma, ne' il suono di FREE quando entra o esce l'ARP
    arp.reset();
    heldKeys.clear();
    latchSet.clear();
    organKeys.clear();
    keyBass.fill (false);
    bassKey = -1;
    arpSource.clear();
    for (auto& k : keyNotes) k.clear();
    keyTag.fill (0);
    holdSounding.fill (false); physDown.fill (false);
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
    if (activePageNow() == 5) { bassKeyDown (key, velocity); return; }   // m200: pagina basso (RING): i tasti suonano il basso

    const bool chordOn = params.chordMode == 1;

    if (freeSeq.active() && ! freeOut && ! arpOverFree && ! followNow && activePageNow() == 3)
    {   // m195: pagina FREE: i tasti suonano da soli; HOLD, SPLIT e ARP delle altre pagine non li toccano (non sostituiscono basso o accordo tenuti)
        keyPoly[(size_t) key] = true;
        auto& fn = keyNotes[(size_t) key];
        fn.clear(); fn.add (key);
        keyTag[(size_t) key] = 0;
        engine.noteOn (key, velocity);
        return;
    }

    if (seq.active() && ! seqArpMode && ! arpOverSeqLoop && seq.splitMode())
    {   // sequencer in SPLIT: i tasti che il sequencer non prende (sotto il Fa3) sono il basso a mano sul VCO1
        if (bassKey >= 0)
            engine.releaseTag (1 + bassKey);
        engine.noteOn (key, velocity, 1, 1 + key, true);
        bassKey = key; bassRaw = rawKeyNow >= 0 ? rawKeyNow : key; bassOct = params.octShift; bassVel = velocity;
        return;
    }

    keyPoly[(size_t) key] = (arpOut || arpUnderSeq) && params.playMode != 0;
    if (params.playMode == 0 || keyPoly[(size_t) key])
    {
        // Poly: nota singola oppure accordo aperto
        if (holdOnly)
        {
            bool anyDown = false;
            for (int k = 0; k < 128; ++k) if (physDown[(size_t) k]) { anyDown = true; break; }
            if (! anyDown && (double) (timeSamples - lastKeyDownTime) > 0.06 * sampleRate)
                releaseHold();   // nuovo accordo: sostituisce quello tenuto
            else if (holdSounding[(size_t) key])
            {   // stesso tasto ripremuto: riparte la sua nota
                auto& old = keyNotes[(size_t) key];
                for (int i = 0; i < old.n; ++i) engine.noteOff (old.v[(size_t) i], keyTag[(size_t) key]);
                old.clear();
            }
            lastKeyDownTime = timeSamples;
            physDown[(size_t) key] = true;
            holdSounding[(size_t) key] = true;
        }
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
    if (keyIsBass[(size_t) key]) { bassKeyUp (key); return; }   // m200

    if (seq.active() && ! seqArpMode && ! arpOverSeqLoop && seq.splitMode())
        return; // basso a mano del sequencer: resta suonato fino alla nota successiva
    if (keyBass[(size_t) key])
    {
        keyBass[(size_t) key] = false;
        return; // il basso resta suonato anche dopo aver lasciato il tasto, fino alla nota successiva
    }

    if (params.playMode == 0 || keyPoly[(size_t) key])
    {
        keyPoly[(size_t) key] = false;
        physDown[(size_t) key] = false;
        if (holdOnly && holdSounding[(size_t) key]) return;   // HOLD: la nota resta suonata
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
// m200: PAGINA BASSO (jack RING). Un secondo arpeggiatore che suona da basso: i tasti, HOLD e il tempo sono dell'arpeggio, il suono e' suo (pagina 5, due oscillatori)
// m213: ogni nota del basso (tasto, disegno delle ESP) va anche nel LIVE LOOP se sta registrando: al giro dopo suona col suono del basso
void CarboneProcessor::bassNoteOn (int note, float vel)
{
    bassNoteOff();
    engine.noteOn (note, vel, 3, kBassTag);
    if (liveLoop.active()) { liveLoop.key (note, true, vel, bassFx()); bassRecNote = note; }
}
void CarboneProcessor::bassNoteOff()
{
    engine.releaseTag (kBassTag);
    for (int n = 0; n < 128; ++n) if (bassFreeOn[(size_t) n]) { bassFreeOn[(size_t) n] = false; if (liveLoop.active()) liveLoop.key (n, false, 0.0f, bassFx()); }   // m216: note libere
    if (bassRecNote >= 0) { if (liveLoop.active()) liveLoop.key (bassRecNote, false, 0.0f, bassFx()); bassRecNote = -1; }
}

// m218: la registrazione del basso parte (loop armato, primo tasto): le note tenute prima (la "nota di prova") si fermano e non tornano piu',
// ne' al rilascio di un altro tasto ne' sotto il giro registrato
void CarboneProcessor::bassCutHeld()
{
    for (int i = 0; i < bassKeys.n; ++i) bassIgnoreUp[(size_t) bassKeys.v[(size_t) i]] = true;
    bassKeys.clear(); bassRoot = -1; bassLatched = false;
    bassPulse.reset(); bassPulsingWas = false;
    bassNoteOff();
}

void CarboneProcessor::bassKeyDown (int key, float velocity)
{
    if (! mainOn()) return;
    if (liveLoop.active() && liveLoop.isArmed()) bassCutHeld();
    bassIgnoreUp[(size_t) key] = false;   // m217: il basso da solo non fa niente: serve una main (LIVE LOOP, SEQ o FREE)
    keyIsBass[(size_t) key] = true;
    if (bassFree())
    {   // m216: modo LIBERO: ogni tasto e' una nota sua, polifonica, che dura quanto lo tieni (o fino al tasto dopo con HOLD); niente note continue e niente disegno
        if (bassLatched) { bassLatched = false; bassNoteOff(); }   // con HOLD: le note tenute finiscono al tasto dopo
        bassKeys.add (key); bassRoot = key; bassVel2 = velocity;
        const int k = juce::jlimit (0, 127, key);
        engine.noteOn (k, velocity, 3, kBassTag);
        bassFreeOn[(size_t) k] = true;
        if (liveLoop.active()) liveLoop.key (k, true, velocity, bassFx());
        return;
    }
    bassKeys.add (key);
    bassRoot = key; bassVel2 = velocity; bassLatched = false;
    bassPatFresh = true;   // m207: il disegno (MORODER...) riparte dalla prima nota
    bassNoteOff();
    bassNoteOn (juce::jlimit (0, 127, key), velocity);
    if (bassDiv > 0 && bassStepSamp > 0.0) bassPulse.armOff ((int) (bassGate * bassStepSamp));   // staccato: la prima nota non resta continua fino al primo step
}

void CarboneProcessor::bassKeyUp (int key)
{
    keyIsBass[(size_t) key] = false;
    if (bassIgnoreUp[(size_t) key]) { bassIgnoreUp[(size_t) key] = false; return; }   // m218: tasto tenuto prima della registrazione
    bassKeys.remove (key);
    if (bassFree())
    {   // m216: modo libero
        if (cableOn[(size_t) 32]) { if (bassKeys.n == 0) bassLatched = true; return; }   // HOLD: le note restano fino al tasto dopo (e la radice resta per il disegno)
        if (bassKeys.n == 0) bassRoot = -1;
        const int k = juce::jlimit (0, 127, key);
        engine.noteOff (k, kBassTag);
        if (bassFreeOn[(size_t) k]) { bassFreeOn[(size_t) k] = false; if (liveLoop.active()) liveLoop.key (k, false, 0.0f, bassFx()); }
        return;
    }
    if (bassKeys.n > 0)
    {   // restano tasti premuti: il basso torna all'ultimo
        if (bassRoot == key)
        {
            bassRoot = bassKeys.v[(size_t) (bassKeys.n - 1)];
            if (bassDiv == 0) { bassNoteOff(); bassNoteOn (juce::jlimit (0, 127, bassRoot), bassVel2); }
        }
        return;
    }
    if (cableOn[(size_t) 32]) { bassLatched = true; return; }   // HOLD inserito: il basso resta fino al tasto dopo
    bassRoot = -1;
    bassNoteOff();
}

void CarboneProcessor::bassStopAll()
{
    bassKeys.clear(); bassRoot = -1; bassLatched = false; keyIsBass.fill (false); bassIgnoreUp.fill (false);
    bassPulse.reset(); bassPulsingWas = false;
    bassNoteOff();
}

//==============================================================================
// Manopole doppie (EG2 ATK/DEC/SUS/REL, LPF CUT/PEAK): Shift = VCO1, da sole = VCO2, con aggancio assoluto e 3 lampi su TRIG (m133).
// Ritorna true se l'evento e' gia' gestito. Durante l'antirimbalzo di Shift l'ultimo valore viene tenuto e riapplicato a stato deciso.
bool CarboneProcessor::dualKnobEvent (int ccn, int value)
{
    static const struct { int cc; const char* id; } shiftMap[] = { { 73, "eg2attack1" }, { 75, "eg2decay1" }, { 70, "eg2sustain1" }, { 72, "eg2release1" }, { 74, "lpfcut1" }, { 71, "lpfpeak1" } };
    if (ccn == 28 && knobShift == 0 && ! knobShiftPend && drumsWas && liveLoop.jackOn() && ! liveLoop.isOutside() && ! keysSynth && learnIndex.load() < 0)
    {   // m197: HPF dentro le drums: filtra solo la batteria (come il CUTOFF), il synth non si tocca
        if (drumSelSet && lastDrum >= 0 && lastDrum < 40) drums.setSlotControl (lastDrum, 5, (float) value / 127.0f);   // m210: il filtro vale solo per l'ultimo tasto suonato
        else { drumKn[5] = (float) value / 127.0f; drumKnSet[5] = true; }   // nessun tasto ancora suonato: come prima, per tutta la batteria
        return true;
    }
    if (ccn == 71 && knobShift == 0 && ! knobShiftPend && drumsWas && liveLoop.jackOn() && ! liveLoop.isOutside() && ! keysSynth && learnIndex.load() < 0)
    {   // m226: dentro le drums la manopola LPF PEAK (RESONANCE) = SIDECHAIN del suono dell'ultimo tasto suonato (0 = niente, a fondo = si abbassa tutto sotto la cassa); vale quando lo suoni, lo registri e lo richiami nel giro
        if (drumSelSet && lastDrum >= 0 && lastDrum < 40) drums.setSlotSidechain (lastDrum, (float) value / 127.0f);
        return true;
    }
    for (const auto& m : shiftMap)
        if (ccn == m.cc)
        {
            if (knobShiftPend) { pendKnob[(size_t) ccn] = value; return true; }   // cambio di Shift in attesa: la manopola aspetta lo stato deciso
            if (knobShift == 0 && drumsWas && liveLoop.jackOn() && ! liveLoop.isOutside() && ! keysSynth && learnIndex.load() < 0 && ccn != 71)
            {   // DRUMS dentro il live loop: ATTACK / DECAY / SUSTAIN / RELEASE e CUTOFF regolano solo la batteria, il suono del synth non si tocca
                const int k = ccn == 73 ? 0 : ccn == 75 ? 1 : ccn == 70 ? 2 : ccn == 72 ? 3 : 4;
                const float vn = (float) value / 127.0f;
                if (drumSelSet && lastDrum >= 0 && lastDrum < 40)
                {   // m210: ATTACK / DECAY / SUSTAIN / RELEASE / CUTOFF valgono solo per il suono dell'ultimo tasto suonato (anche per i suoi colpi gia' nel giro)
                    const float sv = k == 0 ? cp::knobTime (vn, 0.001f, 10.0f) : k == 1 ? cp::knobTime (vn, 0.005f, 10.0f) : k == 3 ? cp::knobTime (vn, 0.002f, 10.0f) : vn;
                    drums.setSlotControl (lastDrum, k, sv);
                }
                else { drumKn[(size_t) k] = vn; drumKnSet[(size_t) k] = true; }   // nessun tasto ancora suonato: come prima, per tutta la batteria
                return true;
            }
            const float vn = (float) value / 127.0f;
            const bool sh = knobShift > 0;
            const float phys = knobSeen[(size_t) ccn] ? lastKnobCc[(size_t) ccn] : vn;
            lastKnobCc[(size_t) ccn] = vn; knobSeen[(size_t) ccn] = true;
            const int pi = sh ? cp::findParam (m.id) : ccToParam[(size_t) ccn].load();
            if (pi < 0) return false;
            auto* po = paramObjs[(size_t) pi];
            // m133: aggancio assoluto. Dopo ogni cambio (Shift, preset) il parametro resta fermo finche' la manopola non passa sul suo valore
            // (anche se salta un passo: basta che lo attraversi); li' si aggancia, la spia TRIG fa 3 lampi in mezzo secondo e da li' in poi comanda 1:1.
            (void) phys;   // m195: aggancio tolto: la manopola comanda subito
            const float out = vn;
            po->setValueNotifyingHost (out);
            if (! sh && cableOn[12])   // jack BOTH: la manopola da sola muove anche il VCO1
                paramObjs[(size_t) cp::findParam (m.id)]->setValueNotifyingHost (out);
            return true;
        }
    return false;
}

void CarboneProcessor::replayKnobs()
{
    static const int ccs[] = { 73, 75, 70, 72, 74, 71 };
    for (int cc : ccs)
        if (pendKnob[(size_t) cc] >= 0)
        {
            const int v = pendKnob[(size_t) cc];
            pendKnob[(size_t) cc] = -1;
            if (! dualKnobEvent (cc, v)) handleCC (cc, v);
        }
}

void CarboneProcessor::knobShiftEvent (bool on, juce::int64 when)
{
    if (on == (knobShift > 0))
    {
        if (knobShiftPend) { knobShiftPend = false; replayKnobs(); }   // il cambio in attesa era un rimbalzo: resta lo stato di prima
    }
    else { knobShiftPend = true; knobShiftPendOn = on; knobShiftPendAt = when; }
}

// Antirimbalzo delle manopole doppie: il cambio di Shift vale solo dopo 50 ms stabili
void CarboneProcessor::knobShiftSettle (juce::int64 now)
{
    if (! knobShiftPend) return;
    if (now - knobShiftPendAt < (juce::int64) (0.050 * sampleRate)) return;
    knobShiftPend = false;
    knobShift = knobShiftPendOn ? 1 : 0;
    armTakeover();   // cambio confermato: le manopole doppie ripartono ferme: si agganciano passando sul valore attuale
    replayKnobs();
}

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
    if (followNow && e.type == cp::SeqEvent::NoteOn && ! followGate()) return;   // FOLLOW senza HOLD: senza tasto non suona nulla
    switch (e.type)
    {
        case cp::SeqEvent::NoteOn:  engine.noteOn (e.value, 0.8f, seq.splitMode() ? 2 : 3, kSeqTag); break;
        case cp::SeqEvent::NoteOff: engine.noteOff (e.value, kSeqTag); break;
        case cp::SeqEvent::Beep:    seqBeep (e.value); break;
    }
}

// La rotella: di solito phaser/flanger; mentre il sequencer registra (a passi o FREE) diventa la rotella d'ottava come sulle tastiere:
// verso di se' -1 ottava, in avanti +1 ottava, al centro 0 (con un po' di isteresi).
bool CarboneProcessor::wheelOctActive() const
{
    return (freeSeq.active() && ! freeOut && (freeSeq.mode() == cp::FreeSeq::Count || freeSeq.mode() == cp::FreeSeq::Rec))
        || (seq.active() && ! seqOut && ! seqArpMode && (seq.mode() == cp::Sequencer::Rec || seq.mode() == cp::Sequencer::Stopped));
}

void CarboneProcessor::applyWheel()
{
    const bool act = wheelOctActive();
    const float x = ((float) wheelCC - 64.0f) / 64.0f;
    if (act)
    {
        if (x < -0.5f) wheelOct = -1;
        else if (x > 0.5f) wheelOct = 1;
        else if ((wheelOct == -1 && x > -0.35f) || (wheelOct == 1 && x < 0.35f)) wheelOct = 0;
        if (! wheelWasActive)
        {   // entrando in registrazione phaser e flanger si spengono (tornano alla posizione della rotella a fine registrazione)
            flangerAmt = 0.0f;
            paramObjs[(size_t) cp::findParam ("phaser")]->setValueNotifyingHost (0.0f);
        }
    }
    else
    {   // MOD WHEEL: centro neutro; verso il basso prima il phaser (poi si aggiunge il flanger), verso l'alto prima il flanger (poi il phaser)
        wheelOct = 0;
        const float m = juce::jlimit (0.0f, 1.0f, (std::abs (x) - 0.06f) / 0.94f);   // zona morta al centro
        const float first = std::min (1.0f, m * 2.0f), second = std::max (0.0f, m * 2.0f - 1.0f);
        const float ph = x < 0.0f ? first : second;
        flangerAmt = x < 0.0f ? second : first;
        paramObjs[(size_t) cp::findParam ("phaser")]->setValueNotifyingHost (ph);
    }
    wheelWasActive = act;
}

void CarboneProcessor::applyFreeEvent (const cp::FreeEvent& e, int at)
{
    switch (e.type)
    {
        case cp::FreeEvent::NoteOn:  if (! followPlaying()) engine.noteOn (e.a, std::max (0.25f, e.b), 3, kFreeTag); break;   // FOLLOW: le note del giro le suona l'arpeggio
        case cp::FreeEvent::NoteOff: engine.noteOff (e.a, kFreeTag); break;
        case cp::FreeEvent::Click:
            if (clickN < (int) clickOff.size()) { clickOff[(size_t) clickN] = juce::jlimit (0, 1 << 20, at); clickAcc[(size_t) clickN] = e.a; ++clickN; }
            break;
        case cp::FreeEvent::Beep:
            switch (e.a)
            {
                case cp::FreeSeq::BeepClose:  queueBeep ({ { 1600.0f, 200 } }); publishFreeTake(); break;                      // registrazione chiusa
                case cp::FreeSeq::BeepFull:   queueBeep ({ { 2000.0f, 60 }, { 0.0f, 50 }, { 2000.0f, 60 } }); publishFreeTake(); break;   // 16 battute: chiusa da sola
                case cp::FreeSeq::BeepNew:    queueBeep ({ { 1000.0f, 70 }, { 0.0f, 60 }, { 1000.0f, 70 } }); break;       // soglia del tocco lungo
                default:                      queueBeep ({ { 500.0f, 200 } }); break;                                          // annullato / stop
            }
            break;
        case cp::FreeEvent::Param:
            if (e.a >= 0 && (size_t) e.a < paramObjs.size() && paramObjs[(size_t) e.a] != nullptr)
            {
                applyingFree = true;
                paramObjs[(size_t) e.a]->setValueNotifyingHost (e.b);
                applyingFree = false;
            }
            break;
    }
}

int CarboneProcessor::drumFxId (const DrumFx& f)
{
    const auto& l = drumFxTab.back();
    if (std::memcmp (&l, &f, sizeof (DrumFx)) == 0) return (int) drumFxTab.size() - 1;
    if (drumFxTab.size() < 4096) drumFxTab.push_back (f);   // pieno: si riusa l'ultima
    return (int) drumFxTab.size() - 1;
}

CarboneProcessor::DrumFx CarboneProcessor::liveDrumFx() const
{
    DrumFx f;
    const auto& a = drumFxP;   // m207: effetti dei colpi = solo i jack inseriti in DRUMS (le altre pagine non contano)
    f.phaser = pgx[4].phAmt; f.flanger = pgx[4].flAmt; f.send = a.reverbAmt * a.reverbAmt;   // le DRUMS non seguono EFX D/W
    f.wide = a.wide; f.decay = a.reverbDecay; f.damp = a.reverbDamp;
    f.sat = 0.0f; f.dTime = a.delayTime; f.dFb = a.delayFb; f.dWow = a.delayWow; f.dTone = a.delayTone; f.dAmt = a.delayAmt;
    f.dPP = a.delayPP; f.fxWet = 1.0f;
    f.kit = drums.getKit();   // il colpo ricorda il suo kit: cambiare batteria non cambia quelli gia' registrati
    return f;
}

void CarboneProcessor::applyDrumOv()
{
    const int m = drumOvMask; drumOvMask = 0;
    if (m == 0 || ! drumSelSet || lastDrum < 0 || lastDrum >= 40) return;
    if (! (drumsWas && liveLoop.jackOn() && ! liveLoop.isOutside() && ! keysSynth)) return;
    const DrumFx f = liveDrumFx();
    auto& o = drumOv[(size_t) lastDrum];
    drumAnyOv |= m;
    if (m & 1) { o.rev = true; o.fx.send = f.send; o.fx.decay = f.decay; o.fx.damp = f.damp; }
    if (m & 2) { o.dly = true; o.fx.dAmt = f.dAmt; o.fx.dTime = f.dTime; o.fx.dFb = f.dFb; o.fx.dWow = f.dWow; o.fx.dTone = f.dTone; o.fx.dPP = f.dPP; }
    if (m & 4) { o.wide = true; o.fx.wide = std::max (0.0f, f.wide); }
}

void CarboneProcessor::drumHit (int id, float level, const DrumFx& fIn)
{
    DrumFx f = fIn;
    if (id >= 0 && id < 40)
    {   // m197: gli effetti regolati su questo suono valgono per tutti i suoi colpi, anche quelli gia' registrati
        const auto& o = drumOv[(size_t) id];
        if (o.rev) { f.send = o.fx.send; f.decay = o.fx.decay; f.damp = o.fx.damp; }
        if (o.dly) { f.dAmt = o.fx.dAmt; f.dTime = o.fx.dTime; f.dFb = o.fx.dFb; f.dWow = o.fx.dWow; f.dTone = o.fx.dTone; f.dPP = o.fx.dPP; }
        if (o.wide) f.wide = o.fx.wide;
    }   // ogni colpo porta con se' le sue mandate agli effetti; i parametri degli effetti cambiano solo con i colpi che li usano, un colpo secco non li spegne agli altri
    if (f.send > 0.001f) { drumRevDecay = f.decay; drumRevDamp = f.damp; }
    if (f.sat > 0.001f) drumSatAmt = f.sat;
    if (f.phaser > 0.001f) drumPhAmt = f.phaser;
    if (f.flanger > 0.001f) drumFlAmt = f.flanger;
    if (f.wide > 0.001f) drumWideAmt = f.wide;
    if (f.dAmt > 0.001f) { drumDlyFx = f; drumFxDirty = true; }
    const float w[6] = { f.send, f.dAmt, f.sat > 0.001f ? 1.0f : 0.0f, f.phaser > 0.001f ? 1.0f : 0.0f, f.flanger > 0.001f ? 1.0f : 0.0f, f.wide > 0.001f ? 1.0f : 0.0f };
    drums.trigger (id, level, f.kit, w);
}

void CarboneProcessor::pushLed (int m) { lastLed = m; ledOut.push (m); }

void CarboneProcessor::applyLoopEvents (int at)
{
    for (const auto& e : liveLoop.events)
        switch (e.type)
        {
            case cp::LoopEvent::NoteOn:
                if (e.a >= cp::LiveLoop::kDrumBase) { if (! liveLoop.drumMuted() && ! drumPadMute[juce::jlimit (0, 36, e.a - cp::LiveLoop::kDrumBase)]) { drumHit (e.a - cp::LiveLoop::kDrumBase, std::max (0.4f, e.b), drumFxTab[(size_t) juce::jlimit (0, (int) drumFxTab.size() - 1, e.fx)]); } }
                else if (e.fx >= 2 && e.fx <= 8) { engine.releaseTag (kSerumLoopTag + e.fx - 2); engine.noteOn (e.a, std::max (0.25f, e.b), 3, kSerumLoopTag + e.fx - 2); }   // m218/m219: SERUM registrato: solo MIDI, sul canale del suo strumento
                else if (e.fx == 1) { engine.releaseTag (kBassLoopTag); engine.noteOn (e.a, std::max (0.25f, e.b), 3, kBassLoopTag); }   // m213: basso registrato, col suono del basso
                else engine.noteOn (e.a, std::max (0.25f, e.b), 3, kLoopTag);
                break;
            case cp::LoopEvent::NoteOff: if (e.a >= cp::LiveLoop::kDrumBase) drums.releaseGate (e.a - cp::LiveLoop::kDrumBase); else if (e.fx >= 2 && e.fx <= 8) engine.noteOff (e.a, kSerumLoopTag + e.fx - 2); else if (e.fx == 1) engine.noteOff (e.a, kBassLoopTag); else engine.noteOff (e.a, kLoopTag); break;   // m196: rilascio del colpo SAMPLER registrato
            case cp::LoopEvent::Beep:    break;   // LIVE LOOP: nessun bip, si suona davanti alla gente
        }
    liveLoop.events.clear();
    juce::ignoreUnused (at);
}

void CarboneProcessor::applyFreeEvents (int at)
{
    for (const auto& e : freeSeq.events) applyFreeEvent (e, at);
    freeSeq.events.clear();
}

void CarboneProcessor::parameterValueChanged (int index, float newValue)
{
    if (applyingFree || freeSeq.mode() != cp::FreeSeq::Rec || juce::Thread::getCurrentThreadId() != audioThreadId) return;   // si registra solo il movimento delle manopole del Korg
    if (index < 0 || (size_t) index >= paramIdxOfJuce.size()) return;
    const int i = paramIdxOfJuce[(size_t) index];
    if (i < 0 || i == iArpTempo || i == iArpSync) return;
    freeSeq.paramChanged (i, newValue);
}

juce::String CarboneProcessor::freeTakeToText (const cp::FreeTake& t) const
{
    if (t.empty()) return {};
    juce::String s;
    s << "S" << t.steps << "|N";
    for (const auto& n : t.notes) s << n.start << "," << n.len << "," << n.note << "," << n.vel << ":";
    s << "|I";
    for (const auto& i : t.init) s << juce::String (paramId (i.idx)) << "," << juce::String (i.v, 5) << ":";
    s << "|P";
    for (const auto& p : t.par) s << juce::String (p.t, 4) << "," << juce::String (paramId (p.idx)) << "," << juce::String (p.v, 5) << ":";
    return s;
}

cp::FreeTake CarboneProcessor::freeTakeFromText (const juce::String& txt) const
{
    cp::FreeTake t;
    if (txt.isEmpty()) return t;
    const auto parts = juce::StringArray::fromTokens (txt, "|", "");
    for (const auto& part : parts)
    {
        if (part.isEmpty()) continue;
        const auto body = part.substring (1);
        const auto items = juce::StringArray::fromTokens (body, ":", "");
        switch (part[0])
        {
            case 'B': t.steps = 16 * juce::jlimit (0, cp::FreeSeq::kMaxBars, body.getIntValue()); break;   // vecchio formato (battute)
            case 'S': t.steps = juce::jlimit (0, cp::FreeSeq::kMaxBars * 16, body.getIntValue()); break;
            case 'N':
                for (const auto& it : items)
                {
                    const auto f = juce::StringArray::fromTokens (it, ",", "");
                    if (f.size() == 4) t.notes.push_back ({ f[0].getIntValue(), juce::jmax (1, f[1].getIntValue()), juce::jlimit (0, 127, f[2].getIntValue()), juce::jlimit (1, 127, f[3].getIntValue()) });
                }
                break;
            case 'I':
                for (const auto& it : items)
                {
                    const auto f = juce::StringArray::fromTokens (it, ",", "");
                    const int idx = f.size() == 2 ? cp::findParam (f[0]) : -1;
                    if (idx >= 0) t.init.push_back ({ idx, f[1].getFloatValue() });
                }
                break;
            case 'P':
                for (const auto& it : items)
                {
                    const auto f = juce::StringArray::fromTokens (it, ",", "");
                    const int idx = f.size() == 3 ? cp::findParam (f[1]) : -1;
                    if (idx >= 0) t.par.push_back ({ f[0].getFloatValue(), idx, f[2].getFloatValue() });
                }
                break;
            default: break;
        }
    }
    if (t.steps <= 0) t.notes.clear();
    return t;
}

void CarboneProcessor::publishFreeTake()
{
    const auto txt = freeTakeToText (freeSeq.take());
    const juce::SpinLock::ScopedTryLockType l (freeLock);
    if (l.isLocked()) freeTextPub = txt;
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
        for (int i = 0; i < cp::Sequencer::kMax; ++i)
        {
            const int v = seq.slotStep (sl, i);
            auto& a = seqPub[(size_t) (sl * cp::Sequencer::kMax + i)];
            if (a.load (std::memory_order_relaxed) != v) a.store (v);
        }
    }
    const int m = (int) seq.mode();
    if (seqPubMode.load (std::memory_order_relaxed) != m) seqPubMode.store (m);
    if (seqPubSlot.load (std::memory_order_relaxed) != seq.shownSlot()) seqPubSlot.store (seq.shownSlot());
}

void CarboneProcessor::getSeqBank (SeqBankArr& steps, std::array<int, 8>& lens) const
{
    for (size_t i = 0; i < steps.size(); ++i) steps[i] = seqPub[i].load();
    for (size_t i = 0; i < 8; ++i) lens[i] = seqPubLen[i].load();
}

void CarboneProcessor::setSeqBank (const SeqBankArr& steps, const std::array<int, 8>& lens)
{
    pendingSeq = steps;
    for (size_t i = 0; i < 8; ++i) pendingSeqLen[i] = std::clamp (lens[i], 0, cp::Sequencer::kMax);
    for (size_t i = 0; i < steps.size(); ++i) seqPub[i].store (steps[i]);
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

    if (perfReq.exchange (false)) { perfSnap = capturePerf(); perfReady.store (true); }
    if (jackPending.exchange (false, std::memory_order_acquire))
    {
        applyJackState (pendingJacks);
        if (pendingExtra.has)
        {   // m209: mixer e basso della scena; le manopole del mixer si riagganciano ai nuovi valori
            mixVal = pendingExtra.mix;
            for (size_t c = 0; c < mixMute.size(); ++c) mixMute[c] = (pendingExtra.mute >> c) & 1;
            applyMix(); mixHook.fill (false); mixLast.fill (-1);
            bassNote = juce::jlimit (0, cp::kBassNotePatterns, pendingExtra.bassNote); bassRhy = juce::jlimit (0, cp::kBassRhythms - 1, pendingExtra.bassRhy);
            bassDiv = juce::jlimit (0, 3, pendingExtra.bassDiv); bassGate = juce::jlimit (0.08f, 1.0f, pendingExtra.bassGate);
            pendingExtra.has = false;
        }
        if (pagesPending.exchange (false))
        {   // m193: controlli di ogni pagina dal preset; la pagina che comanda adesso mette i suoi valori sulle manopole
            pageVals = pendingPageVals; pageInit = pendingPageInit;
            curPage = activePageNow();
            if (pageInit[(size_t) soundPage (curPage)])
            {
                const bool was = applyingFree; applyingFree = true;
                const int nf = (int) cp::floatDefs().size();
                for (size_t k = 0; k < pageParamIdx.size(); ++k)
                {
                    const int i = pageParamIdx[k];
                    paramObjs[(size_t) i]->setValueNotifyingHost (pageVals[(size_t) soundPage (curPage)][k]);
                    if (i < nf) smoothed[(size_t) i] = paramObjs[(size_t) i]->convertFrom0to1 (pageVals[(size_t) soundPage (curPage)][k]);
                }
                applyingFree = was;
            }
            else pageInit[(size_t) soundPage (curPage)] = true;
            pickArm.fill (false);
        }
        if (perfPending.exchange (false, std::memory_order_acquire)) applyPerf (pendingPerf);
        if (sceneAutoStart) { sceneAutoStart = false; if (resumeHold) resumePerf(); }
        if (curIdx.load() >= 0) ledPresetNumber (curIdx.load() + 1);
    }
    audioThreadId = juce::Thread::getCurrentThreadId();
    if (freePending.exchange (false, std::memory_order_acquire))
    {
        juce::String t;
        { const juce::SpinLock::ScopedLockType l (freeLock); t = freeTextPending; }
        freeSeq.setTake (freeTakeFromText (t));
        applyFreeEvents (0);
    }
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
        const bool freeNow = cableOn[(size_t) 11];   // jack FREE: il sequencer a mano libera prende il posto di quello a passi
        if (freeNow != freeSeq.active())
        {
            FadeScope fs (engine, ! freeNow);   // m204: FREE finito (oltre i 5 s): le note che suonano sfumano in 10 s
            freeSeq.setActive (freeNow);
            applyFreeEvents (0);   // inserendo o togliendo FREE non si ferma l'arpeggio ne' i tasti tenuti: tutto va avanti finche' non stacchi i loro jack
        }
        if ((loopStampNow() > 0) != liveLoop.jackOn())   // LIVE LOOP o batterie: inserendo o togliendo il jack non si ferma niente d'altro
        {
            FadeScope fs (engine, loopStampNow() == 0);   // m204: LIVE LOOP finito: le note del giro sfumano in 10 s
            liveLoop.setActive (loopStampNow() > 0);
            applyLoopEvents (0);
        }
        {   // DRUMS: solo con LIVE LOOP inserito; tolto il jack (oltre i 5 s) i colpi escono dal giro e la batteria si ferma
            const bool dNow = cableOn[(size_t) 27] && liveLoop.jackOn();   // m208: un solo jack DRUMS (WHEEL)   // m195: le batterie sono autonome: bastano da sole (accendono il loop)
            if (! dNow && drumsWas) { liveLoop.dropDrums(); drums.stopAll(); }
            if (! dNow) { drumSelSet = false; drumAnyOv = 0; for (auto& q : drumOv) q = DrumOv(); }
            if (dNow && ! drumsWas) keysSynth = false;   // DRUMS appena inserito: i tasti suonano i colpi
            if (! dNow) { keysSynth = false; drumKnSet.fill (false); }   // senza DRUMS le manopole tornano al synth
            drumsWas = dNow;
            liveLoop.setDrumsOn (dNow);
            if (dNow) drums.setKit (padKit >= 0 ? padKit : drumKit);   // m208: tasto batteria del pad, altrimenti il kit scelto con ESP 1 (all'ingresso 909)
        }
        if (loopLeave != loopLeaveSeen) { loopLeaveSeen = loopLeave; liveLoop.leave(); }
        if (loopEnter != loopEnterSeen) { loopEnterSeen = loopEnter; liveLoop.enter(); }
        if (loopLeaveFn >= 0 && ! cableOn[(size_t) loopLeaveFn]) { loopLeaveFn = -1; liveLoop.enter(); }   // la pagina che copriva il loop e' stata staccata (oltre i 3 s): il loop torna a comandare
        if (freeOutFn >= 0 && ! cableOn[(size_t) freeOutFn]) { freeOutFn = -1; freeOut = false; }          // idem per FREE
        if (loopIns != loopInsSeen)   // riattacco del jack entro i 5 s con il giro che suona: nuovo strato
        {
            loopInsSeen = loopIns;
            if (drumsWas && liveLoop.mode() == cp::LiveLoop::Play) keysSynth = true;   // stacco e riattacco LIVE LOOP: i tasti suonano il synth, la batteria registrata continua; per tornare ai colpi si riattacca un jack DRUMS
            liveLoop.newLayer();
            applyLoopEvents (0);
        }
        liveLoop.setDrumPage (drumsWas && ! keysSynth);   // m190: Shift lungo/medio cancella solo la pagina in cui sei (DRUMS oppure synth)
        followNow = cableOn[(size_t) 5] && cableOn[(size_t) 2] && (freeNow || cableOn[(size_t) 4]);   // FOLLOW: serve ARP + (SEQ oppure FREE)
        if (followWas && ! followNow) { followFreeWas = false; refreshArpSource(); }   // m199: tolto FOLLOW, l'arpeggio torna alle note dei tasti / dell'HOLD (non resta sulle note della sequenza)
        followWas = followNow;
        arpOverFree = freeNow && cableOn[(size_t) 2] && ! followNow && insertStamp[2] > insertStamp[11] && freeSeq.mode() != cp::FreeSeq::Count && freeSeq.mode() != cp::FreeSeq::Rec;   // ARP inserito dopo FREE (senza toglierlo): i tasti vanno all'arpeggio, il giro di FREE continua
        seq.setFollow (followNow && ! freeNow);
        if (! cableOn[(size_t) 4] || freeNow || followNow) seqArpMode = false;
        seqUnderLoop = loopStampNow() > 0 && cableOn[(size_t) 4] && loopStampNow() > std::max (insertStamp[4], homeStamp);   // LIVE LOOP inserito dopo SEQ: la pagina attiva e' il loop, SEQ gira in sottofondo
        {   // m193: ARP (o SPLIT) inserito DOPO SEQ, e dopo ogni altra pagina: comanda i tasti e arpeggia, SEQ gira in sottofondo (calcolo dai soli momenti d inserimento: niente anelli)
            const auto arpSt = std::max (cableOn[(size_t) 2] ? insertStamp[2] : 0L, cableOn[(size_t) 26] ? insertStamp[26] : 0L);
            arpOverSeqLoop = cableOn[(size_t) 4] && arpSt > 0 && arpSt > insertStamp[4] && arpSt > homeStamp
                             && (loopStampNow() == 0 || arpSt > loopStampNow()) && (! cableOn[(size_t) 11] || arpSt > insertStamp[11]) && ! followNow;
        }
        seqOut = (freeNow && ! freeOut) || (cableOn[(size_t) 4] && homeStamp > insertStamp[4]) || seqUnderLoop || (cableOn[(size_t) 4] && cableOn[(size_t) 9] && insertStamp[9] > insertStamp[4]);   // m200: RING inserito dopo SEQ: SEQ gira in sottofondo
        if (arpOverSeqLoop) seqOut = true;   // FREE e' la pagina attiva
        const bool seqNow = cableOn[(size_t) 4];   // m184: SEQ e FREE possono girare insieme, ciascuno nel suo sottofondo
        const bool arpHeldNow = (cableOn[(size_t) 2] || cableOn[(size_t) 26]) && params.playMode == 2 && ! followNow;
        arpUnderSeq = seqNow && arpHeldNow && ! seqOut && insertStamp[4] > std::min (cableOn[(size_t) 2] ? insertStamp[2] : insertStamp[26], cableOn[(size_t) 26] ? insertStamp[26] : insertStamp[2]);   // SEQ inserito dopo ARP/SPLIT in HOLD: l'arpeggio resta in sottofondo
        if (seqNow != seq.active())
        {
            FadeScope fs (engine, ! seqNow);   // m204: SEQ finito: le note della sequenza sfumano in 10 s
            seq.setActive (seqNow);
            if (! arpHeldNow && ! ((cableOn[(size_t) 2] || cableOn[(size_t) 26]) && params.playMode == 2)) resetPerformance();   // m198: con ARP/SPLIT in HOLD il suono non si azzera mai (nemmeno con FOLLOW ancora nei 3 s)     // arpeggio, accordi, latch e split restano fermi finche' il cavo e' inserito (m184: non se ARP/SPLIT in HOLD stanno gia' suonando)
            applySeqEvents();
        }
    }

    if (wheelOctActive() != wheelWasActive && learnIndex.load() < 0) applyWheel();   // entrata/uscita dalla registrazione: la rotella cambia funzione
    refreshChoices();
    {   // m205: entrando o uscendo da HOME le manopole del mixer si riagganciano
        const bool hn = activePageNow() == 0;
        if (hn != mixHomeWas) { mixHomeWas = hn; mixHook.fill (false); mixLast.fill (-1); homeZone = 0; if (! hn) selActive.store (false); }
    }
    if (bassKey >= 0 && ! splitActive() && ! arpOut && ! arpUnderSeq && ! seq.splitMode() && ! followPlaying())   // m184: con l'arpeggio in sottofondo anche il basso a mano resta
    {
        engine.releaseTag (1 + bassKey); // uscendo dalla tastiera divisa il basso si spegne
        bassKey = -1;
    }
    if (params.playMode != lastPlayMode)
    {
        const bool arpToHold = lastPlayMode == 1 && params.playMode == 2 && heldKeys.n > 0;
        const bool modeEnded = params.playMode < lastPlayMode;   // m204: ARP o HOLD tolto
        lastPlayMode = params.playMode;
        if (arpToHold) latchSet = heldKeys;   // m195: HOLD inserito mentre l'arpeggio suona coi tasti premuti: l'arpeggio non si ferma, i tasti diventano il hold
        else resetPerformance (modeEnded);   // m204: ARP/HOLD finito (oltre i 5 s): le note dell'arpeggio sfumano in 10 s
    }
    if (lastHoldOnly && ! holdOnly && ! cableOn[(size_t) 32]) releaseHold();   // tolto il jack HOLD: le note tenute si spengono (m195: inserire un'altra pagina, FREE compreso, non sgancia niente)
    lastHoldOnly = holdOnly;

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

    hostBpmSeen = hostBpm;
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
            applyDrumOv();
            std::fill (tmp, tmp + n, 0.0f);
            float bassTmp[32] = {};
            float pgOut[cp::SynthEngine::kPages][32] = {}, pgSide[cp::SynthEngine::kPages][32] = {};
            float* poP[cp::SynthEngine::kPages]; float* psP[cp::SynthEngine::kPages];
            for (int q = 0; q < cp::SynthEngine::kPages; ++q) { poP[q] = pgOut[q]; psP[q] = pgSide[q]; }
            engine.renderPages (poP, psP, n, bassTmp);   // m191: una uscita per pagina, ognuna con i suoi effetti
            float dL[32] = {}, dR[32] = {}, kickSc[32] = {};   // kickSc: solo i campioni "kick" (sorgente del sidechain)
            if (drums.sounding()) drumTail = 10.0f;
            if (drumTail > 0.0f)
            {   // batteria: catena di effetti propria, con gli effetti con cui ogni colpo e' stato suonato
                float dm[32] = {}, bus[6][32] = {};   // bus: 0 riverbero, 1 delay, 2 saturazione, 3 phaser, 4 flanger, 5 wider
                if (drums.sounding())
                {   // ATTACK / DECAY / SUSTAIN / RELEASE e CUTOFF delle manopole, pitch dalla manopola PITCH del VCO2 dentro il live loop
                    auto dk = [&] (int k, float synthVal) { return drumKnSet[(size_t) k] ? drumKn[(size_t) k] : synthVal; };   // manopole mosse dentro le drums: valori solo della batteria
                    drums.setControls (cp::knobTime (dk (0, pageFxParams[4].eg2Attack), 0.001f, 10.0f), cp::knobTime (dk (1, pageFxParams[4].eg2Decay), 0.005f, 10.0f), dk (2, pageFxParams[4].eg2Sustain),
                                       cp::knobTime (dk (3, pageFxParams[4].eg2Release), 0.002f, 10.0f), dk (4, pageFxParams[4].lpfCut), drumPitch, dk (5, pageFxParams[4].hpfCut));
                    drums.process (dm, n, 0.9f * drumMaster * mixDrums, bus, kickSc, drumDuck);   // m226: drumDuck = abbassamento dovuto alla cassa (all'inizio del blocco), applicato solo ai suoni con SIDECHAIN > 0
                }
                drumTail -= (float) n / (float) sampleRate;
                phaserD.setAmount (drumPhAmt); phaserDR.setAmount (drumPhAmt);
                flangerD.setAmount (drumFlAmt); flangerDR.setAmount (drumFlAmt);
                reverbD.setParams (drumRevDecay, drumRevDamp);   // decadimento e smorzamento cambiano solo con un colpo che ha il riverbero
                if (drumFxDirty)
                {   // delay della batteria: tempo, feedback e tono dell'ultimo colpo che lo usa; la quantita' entra colpo per colpo (mandata)
                    auto ep = params;
                    ep.delayTime = drumDlyFx.dTime; ep.delayFb = drumDlyFx.dFb; ep.delayWow = drumDlyFx.dWow; ep.delayTone = drumDlyFx.dTone;
                    ep.delayAmt = 1.0f; ep.delayPP = drumDlyFx.dPP; ep.fxWet = drumDlyFx.fxWet;
                    engineD.setParams (ep);
                    drumFxDirty = false;
                }
                const bool modOn = phaserD.active() || flangerD.active();
                for (int i = 0; i < n; ++i)
                {   // ogni effetto agisce solo sulla parte di segnale dei colpi suonati con quell'effetto
                    float x = dm[i];
                    x += engineD.satProcess (bus[2][i], drumSatAmt) - bus[2][i];   // saturatore
                    float side = 0.0f;
                    x = engineD.delayProcess (x, bus[1][i], side);                  // delay
                    float l = x, r = x;
                    if (modOn)
                    {
                        const float p = bus[3][i], f = bus[4][i];
                        if (phaserD.active()) { l += phaserD.process (p) - p; r += phaserDR.process (p) - p; }
                        if (flangerD.active()) { l += flangerD.process (f) - f; r += flangerDR.process (f) - f; }
                    }
                    l += side; r -= side;   // PING PONG
                    float wl = 0.0f, wr = 0.0f;
                    reverbD.process (bus[0][i], wl, wr);
                    float oL = l + wl, oR = r + wr;
                    const float tot = std::fabs (dm[i]) + 1.0e-9f;
                    wideRatio += (std::min (1.0f, std::fabs (bus[5][i]) / tot) - wideRatio) * 0.002f;   // quanta parte del suono ha il wider
                    float wL = oL, wR = oR;
                    widerD.process (wL, wR, drumWideAmt);
                    oL += (wL - oL) * wideRatio; oR += (wR - oR) * wideRatio;
                    {   // DRIVE e SAT della pagina LIVE LOOP: globali su tutta la batteria
                        const auto& gx = drumFxP;   // m207
                        oL = satDrumL.process (oL, gx.satAmt); oR = satDrumR.process (oR, gx.satAmt);
                        oL = distDrumL.process (oL, gx.distOn != 0, gx.distDrive, gx.distTone, gx.distLevel, gx.distAmt);
                        oR = distDrumR.process (oR, gx.distOn != 0, gx.distDrive, gx.distTone, gx.distLevel, gx.distAmt);
                    }
                    dL[i] = oL * kDrumBoost; dR[i] = oR * kDrumBoost;   // m193: batteria +6 dB
                }
            }   // il basso della tastiera divisa esce a parte e salta phaser e riverbero

            // m191: ogni pagina ha la sua catena (phaser/flanger, riverbero con freeze, wider) con i suoi parametri; le uscite si sommano
            float mixL[32] = {}, mixR[32] = {};
            const int actP = activePageNow();
            for (int pgi = 0; pgi < cp::SynthEngine::kPages; ++pgi)
            {
                auto& g = pgx[(size_t) pgi];
                const auto& fxp = pageFxParams[(size_t) pgi];
                float* tp = pgOut[pgi];
                float tR[32];
                if (pgi == actP) { g.phAmt = fxp.phaser; g.flAmt = flangerAmt; }   // phaser e flanger (mod wheel) si regolano nella pagina che comanda; le altre tengono i loro
                // phaser stereo (mod wheel): due phaser con LFO opposti, prima del riverbero
                g.phaser.setAmount (g.phAmt);
                g.phaserR.setAmount (g.phAmt);
                g.flanger.setAmount (g.flAmt);
                g.flangerR.setAmount (g.flAmt);
                if (g.phaser.active() || g.flanger.active())
                    for (int i = 0; i < n; ++i)
                    {
                        const float d = tp[i];
                        const float l = g.phaser.process (d), r = g.phaserR.process (d);
                        tp[i] = g.flanger.process (l); tR[i] = g.flangerR.process (r);
                    }
                else
                    std::copy (tp, tp + n, tR);
                for (int i = 0; i < n; ++i) { tp[i] += pgSide[pgi][i]; tR[i] -= pgSide[pgi][i]; }   // PING PONG: eco alternati sinistra/destra

                // riverbero: il secco resta intero, AMOUNT = quanto ne arriva
                g.reverb.setParams (fxp.reverbDecay, fxp.reverbDamp);
                // REV FREEZE (m134): ogni inserimento del jack = un nuovo strato (istantanea del riverbero); staccando lo strato resta e sfuma
                auto rvRelease = [&g] { if (g.rvFrzCur >= 0) { g.rvFrz[(size_t) g.rvFrzCur].held = false; g.rvFrzCur = -1; } };
                auto rvCreate = [&g]
                {
                    int slot = -1;
                    for (int k = 0; k < (int) g.rvFrz.size() && slot < 0; ++k) if (! g.rvFrz[(size_t) k].active) slot = k;
                    if (slot < 0) { float best = 2.0f; for (int k = 0; k < (int) g.rvFrz.size(); ++k) if (! g.rvFrz[(size_t) k].held && g.rvFrz[(size_t) k].fade < best) { best = g.rvFrz[(size_t) k].fade; slot = k; } }
                    if (slot < 0) slot = 0;
                    auto& f = g.rvFrz[(size_t) slot];
                    f.rev = g.reverb; f.rev.holdForever();
                    f.active = true; f.held = true; f.fading = false; f.fade = 1.0f; f.lev = 0.0f;
                    g.rvFrzCur = slot;
                };
                if (g.rvFrzIns != g.rvFrzInsSeen) { g.rvFrzInsSeen = g.rvFrzIns; g.rvAbsent = 0.0f; rvRelease(); if (g.rvFrzOn) rvCreate(); }
                else if (g.rvFrzOn && g.rvFrzCur < 0) rvCreate();   // preset caricato con il jack inserito
                if (! g.rvFrzOn) rvRelease();
                // staccato entro 3 s e riattaccato: gli strati restano congelati e si accavallano; staccato oltre 3 s: tutti sfumano in 15 s
                if (g.rvFrzOn) g.rvAbsent = 0.0f; else g.rvAbsent += (float) n / (float) sampleRate;
                if (g.rvAbsent > 5.0f) for (auto& f : g.rvFrz) if (f.active && ! f.held) f.fading = true;
                const float send = fxp.reverbAmt * fxp.reverbAmt * fxp.fxWet;
                bool anyFrz = false;
                for (const auto& f : g.rvFrz) anyFrz = anyFrz || f.active;
                const bool doRev = send > 0.0f || g.rvFrzOn || anyFrz;   // una pagina senza riverbero ne' freeze non costa niente
                for (int i = 0; i < n; ++i)
                {
                    float wl = 0.0f, wr = 0.0f;
                    if (doRev)
                    {
                        g.reverb.process (0.5f * (tp[i] + tR[i]), wl, wr);
                        wl *= send; wr *= send;
                        for (auto& f : g.rvFrz)
                        {
                            if (! f.active || resumeHold) continue;
                            if (f.held) f.lev += (g.rvFrzLevel - f.lev) * 0.002f;
                            else if (f.fading) { f.fade -= 1.0f / (15.0f * (float) sampleRate); if (f.fade <= 0.0f) { f.fade = 0.0f; f.active = false; continue; } }
                            float fl = 0.0f, fr = 0.0f;
                            f.rev.process (0.0f, fl, fr);
                            wl += fl * f.lev * f.fade; wr += fr * f.lev * f.fade;   // indipendente da REV, da EFX D/W e dal riverbero principale
                        }
                    }
                    float oL = tp[i] + wl, oR = tR[i] + wr;
                    g.wider.process (oL, oR, fxp.wide);   // WIDER: il basso della tastiera divisa e il sub si sommano dopo e restano centrali
                    mixL[i] += oL; mixR[i] += oR;
                }
            }
            {   // m210: SIDECHAIN. Il synth (pagine, basso, sub) si abbassa quando un campione "kick" supera la soglia; la batteria non si tocca.
                // Compressore a rapporto 10:1, attacco 0 ms (scende subito), rilascio 100 ms. Il segnale kick e' prima del fader DRUMS.
                const float thr = std::pow (10.0f, (-60.0f * (1.0f - scThr)) / 20.0f);
                const float detRel = 1.0f - std::exp (-1.0f / (0.010f * (float) sampleRate));   // inseguitore di picco: scende in ~10 ms
                const float gRel = 1.0f - std::exp (-1.0f / (0.100f * (float) sampleRate));    // rilascio del guadagno: 100 ms
                for (int i = 0; i < n; ++i)
                {
                    const float x = std::fabs (kickSc[i]);
                    scEnv = x > scEnv ? x : scEnv + (x - scEnv) * detRel;
                    float target = 1.0f;
                    const bool scHit = scThr < 0.999f && scEnv > thr;
                    if (scHit) target = std::pow (thr / scEnv, 0.9f);   // 1 - 1/10
                    if (scHit && ! scWas && activePageNow() == 0) ledPulse();   // m226: in HOME la spia fa un lampo a ogni colpo di cassa che fa scattare il sidechain
                    scWas = scHit;
                    {   // m226: sidechain delle DRUMS: soglia fissa -24 dB sul segnale della cassa; ogni suono decide con la sua manopola quanto abbassarsi
                        const float tD = scEnv > 0.063f ? std::pow (0.063f / scEnv, 0.9f) : 1.0f;
                        if (tD < drumDuck) drumDuck = tD; else drumDuck += (tD - drumDuck) * gRel;
                    }
                    if (target < scGain) scGain = target; else scGain += (target - scGain) * gRel;
                    mixL[i] *= scGain; mixR[i] *= scGain; bassTmp[i] *= scGain;   // il synth (tutte le pagine, basso, sub); la batteria che non e' cassa e' abbassata dentro Drums::process
                }
            }
            {   // m211: volume master (manopola VOLUME in HOME), con passaggio morbido
                const float mt = masterVal * masterVal;
                for (int i = 0; i < n; ++i)
                {
                    masterG += (mt - masterG) * 0.002f;
                    mixL[i] *= masterG; mixR[i] *= masterG; bassTmp[i] *= masterG; dL[i] *= masterG; dR[i] *= masterG;
                }
            }
            for (int i = 0; i < n; ++i)
            {
                if (numCh >= 2)
                {
                    buffer.getWritePointer (0)[start + i] = mixL[i] + bassTmp[i] + dL[i];
                    buffer.getWritePointer (1)[start + i] = mixR[i] + bassTmp[i] + dR[i];
                }
                else
                    buffer.getWritePointer (0)[start + i] = 0.5f * (mixL[i] + mixR[i]) + bassTmp[i] + 0.5f * (dL[i] + dR[i]);
            }
            for (int ch = 2; ch < numCh; ++ch)
                for (int i = 0; i < n; ++i) buffer.getWritePointer (ch)[start + i] = 0.9f * kickSc[i];   // m226: uscita KICK (canali 3-4): solo la cassa, prima di fader ed effetti; in Ableton e' l'ingresso sidechain dei compressori sulle tracce Serum
            start += n;
        }
    };

    // tratto di blocco senza eventi MIDI: gira l'arpeggiatore e il suono
    auto runSegment = [&] (int start, int end)
    {
        if (end <= start)
            return;

        arpEvents.clear();
        if (followNow && freeSeq.active())
        {   // FOLLOW con FREE: durante il play l'arpeggio suona le note del giro, trasposte dal tasto; negli altri modi tutto resta normale
            if (freeSeq.mode() == cp::FreeSeq::Play)
            {
                arpSource.clear();
                if (followGate())
                {
                    cp::NoteList<16> tmpN;
                    freeSeq.collectTransposed (tmpN, params.octShift);
                    const int sh = 12 * (params.arpShift - 3);
                    for (int i = 0; i < tmpN.n; ++i) arpSource.add (juce::jlimit (0, 115, tmpN.v[(size_t) i] + sh));
                }
                followFreeWas = true;
            }
            else if (followFreeWas) { arpSource.clear(); followFreeWas = false; }
        }
        else if (followFreeWas) { arpSource.clear(); followFreeWas = false; }
        if (followNow && ! freeSeq.active())
        {   // FOLLOW: l'arpeggio suona le note della sequenza, trasposte dal tasto
            arpSource.clear();
            if (seq.mode() == cp::Sequencer::Play && followGate())
            {
                cp::NoteList<16> tmpN;
                seq.collectTransposed (tmpN, params.octShift);
                const int sh = 12 * (params.arpShift - 3);
                for (int i = 0; i < tmpN.n; ++i) arpSource.add (juce::jlimit (0, 115, tmpN.v[(size_t) i] + sh));
            }
        }
        arpActiveNow = false;
        const bool arpHeldNow2 = seq.active() && (cableOn[(size_t) 2] || cableOn[(size_t) 26]) && params.playMode == 2;
        const bool arpActive = ! resumeHold && params.playMode != 0 && arpSource.n > 0 && (! seq.active() || seqArpMode || followNow || arpUnderSeq || arpOverSeqLoop || (arpHeldNow2 && arpOut));   // HOME con SEQ in sottofondo: l'arpeggio in HOLD suona insieme
        arpActiveNow = arpActive;
        auto ctx = makeArpContext (arpSource.v.data(), arpSource.n);
        // live loop che gira: l'arpeggio va al suo tempo e sulla sua fase (come FREE), cosi' sta a tempo con le drums
        const bool onLoop = ! grid && ! liveLoop.pausedByHost() && liveLoop.lockedBpmNow() > 0.0 && liveLoop.beatPosNow() >= 0.0;
        // m193: sequencer che gira nel suo tempo libero: l arpeggio parte e va sulla stessa griglia degli step (stesso tempo, stessa fase)
        const bool onSeq = ! grid && ! onLoop && seq.active() && ! seqArpMode && seq.freePlaying();
        arp.process (end - start, sampleRate, arpActive, ctx, params.arpOrder, params.arpOct + 1, stepBeats, grid || onLoop || onSeq,
                     onLoop ? liveLoop.beatPosNow() : onSeq ? seq.beatPosNow() : hostPpq + (double) start * beatsPerSample, onLoop ? liveLoop.lockedBpmNow() : bpm, arpEvents,
                     cp::arpLenFromIndex (params.arpLen), params.arpSeq, onSeq || onLoop);

        int pos = start;
        for (const auto& e : arpEvents)
        {
            const int at = start + e.offset;
            renderRange (pos, at);
            pos = at;
            midiOffs = at;
            if (e.on)
            {
                if (onSeq && arpOnSeqPhase.size() < 512) arpOnSeqPhase.push_back (seq.beatPosNow() + (double) e.offset * bpm / 60.0 / sampleRate);
                if (onLoop && arpOnPhase.size() < 512) arpOnPhase.push_back (liveLoop.beatPosNow() + (double) e.offset * liveLoop.lockedBpmNow() / 60.0 / sampleRate);   // solo per i test
                const int off = octSplit ? 12 * octArp : 0;
                arpOff[(size_t) juce::jlimit (0, 127, e.pitch)] = off;
                engine.noteOn (juce::jlimit (0, 127, e.pitch + off), 0.79f, (params.arpTarget == 1 || splitActive() || octSplit) ? 2 : 3, kArpTag);   // m195: con LIVE LOOP inserito dopo, l'arpeggio dello SPLIT resta solo sul VCO2
            }
            else
                engine.noteOff (juce::jlimit (0, 127, e.pitch + arpOff[(size_t) juce::jlimit (0, 127, e.pitch)]), kArpTag);
        }

        {   // m200: PAGINA BASSO (jack RING): il basso suona sulla stessa griglia dell'arpeggio (tempo, giro, sequencer), anche in sottofondo
            const double bpsB = (onLoop ? liveLoop.lockedBpmNow() : bpm) / 60.0 / sampleRate;
            const int nB = end - start;
            const double stepB = bassDiv > 0 ? cp::bassStepBeats()[juce::jlimit (1, 3, bassDiv) - 1] : 0.5;
            double ppqB;
            if (grid || onLoop || onSeq) ppqB = onLoop ? liveLoop.beatPosNow() : onSeq ? seq.beatPosNow() : hostPpq + (double) start * beatsPerSample;
            else if (arp.runningFree()) ppqB = arp.freeBeatPos (stepBeats, bpm, sampleRate) - (double) nB * bpsB;   // l'arpeggio gira libero: il basso va sul suo stesso passo
            else ppqB = bassFreeBeat;
            bassFreeBeat = ppqB + (double) nB * bpsB;
            bassStepSamp = bpsB > 0.0 ? stepB / bpsB : 0.0;
            liveLoop.setPulseGate (bassDiv > 0 && cableOn[(size_t) 9] && ! bassFree() && bassStepSamp > 0.0 ? (std::int64_t) (bassGate * bassStepSamp) : 0);   // m225
            if (bassLatched && ! cableOn[(size_t) 32]) { bassLatched = false; bassRoot = -1; FadeScope fs (engine, true); bassNoteOff(); }   // tolto HOLD: il basso tenuto si spegne
            if (! cableOn[(size_t) 9] && (liveLoop.hasBass (1) || liveLoop.hasSerum())) { FadeScope fs (engine, true); liveLoop.dropBass (1); liveLoop.dropSerum(); engine.releaseTag (kBassLoopTag); for (int d = 0; d < 7; ++d) engine.releaseTag (kSerumLoopTag + d); }   // m213: jack staccato (oltre l'attesa): il basso registrato esce dal loop
            if (! mainOn() && (bassRoot >= 0 || bassKeys.n > 0 || bassPulsingWas || bassLatched)) { FadeScope fs (engine, true); bassStopAll(); }   // m217: persa la main (oltre l'attesa di 5 s) il basso finisce
            if (! cableOn[(size_t) 9] && (bassRoot >= 0 || bassKeys.n > 0 || bassPulsingWas)) { FadeScope fs (engine, true); bassStopAll(); }               // RING staccato (oltre l'attesa): finisce il basso
            if (! cableOn[(size_t) 9]) serumRoute.store (false);   // m214: SERUM staccato (oltre l'attesa): le note erano gia' state spente sul MIDI
            if (engine.extMute && ! serumRoute.load() && engine.countTag (kBassTag) == 0) engine.extMute = false;   // il muto cade solo quando le voci silenziose sono finite
            const bool pulse = cableOn[(size_t) 9] && bassDiv > 0 && bassRoot >= 0 && ! bassFree();
            if (pulse)
            {
                bassEvents.clear();
                const int stepsBar = std::max (1, (int) std::lround (4.0 / stepB));
                const uint16_t rh = cp::bassRhythms()[juce::jlimit (0, cp::kBassRhythms - 1, bassRhy)];
                const auto& np = cp::bassNotePatterns()[juce::jlimit (0, cp::kBassNotePatterns - 1, bassNote - 1)];
                bassPulse.process (nB, ppqB, bpsB, stepB, (double) bassGate,
                                   [&] (int64_t idx) { return ((rh >> (cp::bassFloorMod (idx, stepsBar) * (16 / stepsBar))) & 1) != 0; }, bassEvents);
                for (const auto& e : bassEvents)
                {
                    const int at = std::max (pos, start + e.offset);
                    renderRange (pos, at);
                    pos = at;
                    midiOffs = at;
                    if (bassRoot < 0) continue;
                    bassNoteOff();
                    if (e.on)
                    {
                        if (bassPatFresh) { bassPatBase = e.idx - 1; bassPatFresh = false; }   // il tasto suonato a mano e' gia' la prima nota del disegno: il primo step e' la seconda
                        bassNoteOn (juce::jlimit (0, 127, bassRoot + np.n[cp::bassFloorMod (e.idx - bassPatBase, np.len)]), bassVel2);
                    }
                }
                bassPulsingWas = true;
            }
            else if (bassPulsingWas)
            {   // divisione su continuo (o niente piu' tasti): il basso torna una nota continua senza interrompersi
                bassPulsingWas = false;
                bassPulse.reset();
                if (bassRoot >= 0)
                {
                    bassNoteOff();
                    bassNoteOn (juce::jlimit (0, 127, bassRoot), bassVel2);
                }
            }
        }

        if (seq.active() && ! resumeHold)
        {
            cp::SeqClock sc;
            const bool seqOnLoop = ! grid && ! liveLoop.pausedByHost() && liveLoop.lockedBpmNow() > 0.0 && liveLoop.beatPosNow() >= 0.0;   // giro che suona: SEQ va sul suo tempo e sulla sua fase
            sc.grid = grid || seqOnLoop; sc.loopLock = seqOnLoop; sc.ppq = seqOnLoop ? liveLoop.beatPosNow() : hostPpq + (double) start * beatsPerSample; sc.bpm = seqOnLoop ? liveLoop.lockedBpmNow() : bpm; sc.stepBeats = stepBeats;
            const bool seqHostHold = sync && hasPpq && hostBpm > 0.0 && ! hostPlaying && seq.mode() == cp::Sequencer::Play && ! seqArpMode;   // Stop di Ableton = il sequencer tace, con Play riparte in fase
            if (seqHostHold) { if (! seqHeldByHost) { seq.silence(); seqHeldByHost = true; } }
            else { seqHeldByHost = false; seq.advance (end - start, sc, octSplit ? octArp : params.octShift); }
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

        if (freeSeq.active())
        {
            double bpmF = bpm;
            if (liveLoop.lockedBpmNow() > 0.0 && liveLoop.beatPosNow() >= 0.0)
            {   // live loop che gira: FREE va al suo tempo, con i click sulla sua fase e il giro registrato agganciato al suo giro
                bpmF = liveLoop.lockedBpmNow();
                freeSeq.setLoopLock (liveLoop.beatPosNow(), liveLoop.loopQuarters());
                freeSeq.alignBeat (liveLoop.beatPosNow());
            }
            else freeSeq.setLoopLock (-1.0, 0.0);
            if (! resumeHold) freeSeq.advance (end - start, bpmF, params.octShift);
            std::stable_sort (freeSeq.events.begin(), freeSeq.events.end(), [] (const cp::FreeEvent& a, const cp::FreeEvent& b) { return a.offset < b.offset; });
            for (const auto& e : freeSeq.events)
            {
                const int at = std::max (pos, start + e.offset);
                renderRange (pos, at);
                pos = at;
                midiOffs = at;
                applyFreeEvent (e, at);
            }
            freeSeq.events.clear();
        }
        if (selActive.load())
        {   // mentre scegli: dopo mezzo secondo fermo sul numero, la spia lo mostra (decine lunghe, unita' corte)
            const double nowS = (double) (sampleClock + start);
            if (selIdx.load() != selLast) { selLast = selIdx.load(); selChangeAt = nowS; selPendingLed = true; }
            else if (selPendingLed && nowS - selChangeAt > 0.45 * sampleRate) { selPendingLed = false; if (selLast >= 0) ledPresetNumber (selLast + 1); }
        }
        else selLast = -1;
        {   // SCENE: il preset scelto parte alla fine del giro (o alla battuta di Ableton, o subito se non c'e' niente che gira)
            const double q = (liveLoop.hasLoop() && ! resumeHold) ? liveLoop.beatPosNow() : -1.0;
            const bool wrapped = lastLoopQ >= 0.0 && q >= 0.0 && q < lastLoopQ - 0.001;
            lastLoopQ = q;
            const bool onHost = sync && hasPpq && hostBpm > 0.0 && hostPlaying;
            const long bar = onHost ? (long) std::floor ((hostPpq + (double) start * beatsPerSample) / 4.0) : -1;
            const bool barNow = onHost && lastBar >= 0 && bar != lastBar;
            lastBar = bar;
            if (selActive.load() && sceneMoveAt >= 0 && sampleClock + start - sceneMoveAt > (juce::int64) sampleRate)
            {   // m211: manopola scene ferma per 1 s = scena confermata (senza bisogno di Shift)
                sceneMoveAt = -1; selActive.store (false);
                sceneIdx.store (selIdx.load() != curIdx.load() ? selIdx.load() : -1);
            }
            if (sceneIdx.load() >= 0 && ! resumeHold)
            {
                const bool fire = liveLoop.hasLoop() ? wrapped : (onHost ? barNow : true);
                if (fire)
                {
                    const auto nm = presetNameAt (sceneIdx.exchange (-1));
                    if (nm.isNotEmpty())
                    {
                        sceneAutoStart = true;
                        auto alive = aliveFlag;
                        if (juce::MessageManager::getInstance()->isThisTheMessageThread()) loadNamedPreset (nm);
                        else juce::MessageManager::callAsync ([this, alive, nm] { if (alive->load()) loadNamedPreset (nm); });
                    }
                }
            }
        }
        liveLoop.setHost (hostPpq + (double) start * beatsPerSample, hostPlaying, sync && hasPpq && hostBpm > 0.0);
        if (liveLoop.active() && ! resumeHold)
        {
            liveLoop.advance (end - start, bpm);
            std::stable_sort (liveLoop.events.begin(), liveLoop.events.end(), [] (const cp::LoopEvent& a, const cp::LoopEvent& b) { return a.offset < b.offset; });
            for (const auto& e : liveLoop.events)
            {
                const int at = std::max (pos, start + e.offset);
                renderRange (pos, at);
                pos = at;
                midiOffs = at;
                std::vector<cp::LoopEvent> one { e };
                liveLoop.events.swap (one);
                applyLoopEvents (at);
                liveLoop.events.swap (one);
            }
            liveLoop.events.clear();
        }
        renderRange (pos, end);
    };

    int pos = 0;
    for (const auto meta : midi)
    {
        const auto msg = meta.getMessage();
        logMidi (msg);
        {   // m196: pad MIDI. Note 36..47 = 12 tasti (jack virtuali, non suonano); CC111 (click encoder 1) = filtro DJ sul master; CC110 = rotazione encoder 1 (i CC 20-23 del pad sono anche del Korg: il pad va impostato su CC110/CC111)
            if (msg.isNoteOn() && msg.getNoteNumber() >= 36 && msg.getNoteNumber() <= 47) { padPress (msg.getNoteNumber() - 36); continue; }
            if (msg.isNoteOff() && msg.getNoteNumber() >= 36 && msg.getNoteNumber() <= 47) continue;
            if (msg.isController() && msg.getControllerNumber() == 111) { if (msg.getControllerValue() > 0) { djMode = ! djMode; djPos = 0.0f; djLastCc = -1; } continue; }

            if (djMode && msg.isController() && msg.getControllerNumber() == 110)
            {   // il pad manda valori assoluti a passi di 4: li uso come spostamenti, il filtro parte sempre dal centro
                const int v = msg.getControllerValue();
                if (djLastCc >= 0) djPos = juce::jlimit (-1.0f, 1.0f, djPos + (float) (v - djLastCc) / 40.0f);
                djLastCc = v;
                continue;
            }
        }
        if (! (drumsWas && liveLoop.jackOn() && ! liveLoop.isOutside() && ! keysSynth)) padMuteMode = 0;   // fuori dal live loop con batteria il portamento torna normale
        if (liveLoop.closeCount() != loopCloseSeen)
        {   // chiusa una registrazione (giro o strato): gli effetti dei jack si staccano e si azzerano, per riaverli si toglie e si rimette il jack
            loopCloseSeen = liveLoop.closeCount();
            if (liveLoop.jackOn())
                for (int f : { 29, 20, 28, 33, 10, 34, 15, 8, 22, 19 }) { fxDead[(size_t) f] = cableOn[(size_t) f]; engaged[(size_t) f] = false; jackValue[(size_t) f] = 0.0f; }
        }
        if (valueToFx)
        {   // VALUE resta sull'effetto finche' c'e' un jack effetto inserito (anche suonando i colpi); senza jack effetto torna al volume del suono
            bool anyFx = false;
            for (int f : { 7, 29, 20, 28, 33, 10, 34, 15, 8, 22, 19 }) anyFx = anyFx || cableOn[(size_t) f];
            if (! anyFx) valueToFx = false;
        }
        if (! liveLoop.active()) for (auto& b : drumPadMute) b = false;                                  // giro cancellato: tutti i suoni tornano attivi
        knobShiftSettle (sampleClock + juce::jlimit (0, numSamples, meta.samplePosition));
        if (msg.isController() && (msg.getControllerNumber() == 1 || msg.getControllerNumber() == 64))   // mod wheel e sustain seguono LIVE
            midiOut.cc (cp::MidiOut::Live, msg.getControllerNumber(), msg.getControllerValue(),
                        midiBlockMs + 1000.0 * (double) meta.samplePosition / sampleRate);
        {
            if (msg.isController() && lastPressure > 0) { seq.shiftCancel(); freeSeq.shiftCancel(); liveLoop.shiftCancel(); }   // manopola mossa con Shift premuto: non e' un gesto del sequencer
            if (msg.isController() && msg.getControllerNumber() == 90 && seq.active() && ! seqOut && learnIndex.load() < 0)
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
            if (msg.isController() && learnIndex.load() < 0 && serumRoute.load() && activePageNow() == 5)
            {   // m214: pagina SERUM: le manopole del Korg vanno a Serum come CC (mappa in SerumMap.h)
                if (msg.getControllerNumber() == 18)
                {   // m223: la manopola MASTER TUNE del Korg, nella pagina SERUM, sceglie lo strumento (7 zone = SERUM 1..7, un canale MIDI ciascuno); non va a Serum e non accorda niente. ESP 1 resta come nel basso (LIBERO e disegni)
                    const int z = std::min (6, msg.getControllerValue() * 7 / 128);
                    if (z != serumDest) { bassStopAll(); serumDest = z; ledDest (z + 1); }
                    continue;
                }
                const int oc = cp::serumOutCC (msg.getControllerNumber());
                if (oc >= 0) midiOut.cc (cp::MidiOut::Serum + serumDest, oc, msg.getControllerValue(), midiBlockMs + 1000.0 * (double) meta.samplePosition / sampleRate);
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
                wheelCC = msg.getControllerValue();
                if (learnIndex.load() < 0) applyWheel();
            }
            if (msg.isController() && msg.getControllerNumber() == 74 && learnIndex.load() < 0 && activePageNow() == 0)
            {   // m209: in HOME LPF CUTOFF sceglie la scena 1-10 (i numeri stampati sulla manopola); lo Shift breve la conferma, a fine giro
                int n; { const juce::SpinLock::ScopedLockType l (presetCacheLock); n = presetCache.size(); }
                const float x = (float) msg.getControllerValue() * 10.0f / 127.0f;
                int z = homeZone;
                if (z < 1 || std::fabs (x - (float) z) > 0.58f) z = juce::jlimit (1, 10, (int) std::lround (x));   // piccola tolleranza ai confini
                if (z != homeZone)
                {
                    homeZone = z;
                    if (z <= n) { selIdx.store (z - 1); selActive.store (true); } else selActive.store (false);
                }
                sceneMoveAt = sampleClock + juce::jlimit (0, numSamples, meta.samplePosition);
                continue;
            }
            if (msg.isController() && homeKeysOn && activePageNow() == 0 && learnIndex.load() < 0)
            {   // m224: in HOME la fila di sei manopole sopra il mixer (FM MG/T.EXT, HPF MG/T.EXT, LPF MG/T.EXT, MG WAVE FORM, EG1 ATTACK TIME, EG2 SUSTAIN LEVEL) = volume (CC 7) di SERUM 1..6, sul canale di ciascuno
                static const int kVolCc[6] = { 12, 30, 85, 76, 23, 70 };
                const int c = msg.getControllerNumber();
                for (int d = 0; d < 6; ++d)
                    if (c == kVolCc[d])
                    {
                        midiOut.cc (cp::MidiOut::Serum + d, 7, msg.getControllerValue(), midiBlockMs + 1000.0 * (double) meta.samplePosition / sampleRate);
                        break;
                    }
            }
            if (msg.isController() && homeKeysOn && activePageNow() == 0 && learnIndex.load() < 0)
            {   // m211: in HOME (regia) le manopole del suono non fanno niente: VCO, filtri, modulazioni, inviluppi. Restano mixer, scena, VOLUME master, VALUE, ESP 1 (sidechain) e ESP 5 (tempo).
                static const int kSoundCc[] = { 77, 14, 15, 82, 19, 22, 12, 20, 21, 28, 29, 30, 71, 85, 76, 24, 23, 73, 75, 70, 72 };
                const int c = msg.getControllerNumber();
                if (std::find (std::begin (kSoundCc), std::end (kSoundCc), c) != std::end (kSoundCc)) continue;
            }
            if (msg.isController() && learnIndex.load() < 0)
            {
                // Shift + ATTACK/DECAY/SUSTAIN/RELEASE di EG2 e Shift + CUTOFF = VCO1; le stesse manopole da sole = VCO2. Entrambi aspettano l'aggancio del valore.
                if (dualKnobEvent (msg.getControllerNumber(), msg.getControllerValue())) continue;
            }
            if (msg.isController() && msg.getControllerNumber() == 14 && learnIndex.load() < 0)
            {
                const float v14 = (float) msg.getControllerValue() / 127.0f;
                if (lastPressure > 0) { lastKnob14 = v14; continue; }   // Shift + GROWL: nessuna funzione (il phaser e' sulla mod wheel)
                lastKnob14 = v14; // PW da solo: segue la manopola come sempre (continua al handleCC)
                if (! layerArmed) layerPicked = false;
                layerArmed = true; // GROWL e' l'ultima manopola mossa: la manopola VALUE regola il volume dello sweep
            }
            if (msg.isController() && msg.getControllerNumber() == 5 && lastPressure > 0 && learnIndex.load() < 0)
            {   // Shift + PORTAMENTO = sceglie il preset; rilasciando Shift scatta a fine giro
                int n; { const juce::SpinLock::ScopedLockType l (presetCacheLock); n = presetCache.size(); }
                if (n > 0) { selIdx.store (juce::jmin (n - 1, msg.getControllerValue() * n / 128)); selActive.store (true); }
                seq.shiftCancel(); freeSeq.shiftCancel(); liveLoop.shiftCancel();
                continue;
            }
            if (msg.isController() && msg.getControllerNumber() == 5 && drumsWas && liveLoop.jackOn() && ! liveLoop.isOutside() && ! keysSynth && learnIndex.load() < 0)
            {   // DRUMS dentro il live loop: PORTAMENTO tutto a sinistra = i tasti mutano il suono, tutto a destra = lo riattivano, in mezzo suona normale
                const int v5 = msg.getControllerValue();
                padMuteMode = v5 <= 4 ? -1 : (v5 >= 123 ? 1 : 0);
                continue;
            }
            if (msg.isController() && msg.getControllerNumber() == 7 && drumsWas && liveLoop.jackOn() && ! liveLoop.isOutside() && ! keysSynth && learnIndex.load() < 0)
            {   // DRUMS dentro il live loop: VOL/LVL regola il volume generale della batteria (a meta' corsa = livello di base); fuori torna al volume del synth
                drums.setVolume (lastDrum, (float) msg.getControllerValue() / 127.0f * 1.5f);   // solo l'ultimo suono suonato; gli altri restano come sono
                volPickup = false; lastVolCC = (float) msg.getControllerValue() / 127.0f;   // m195: niente aggancio
                continue;
            }
            if (msg.isController() && msg.getControllerNumber() == 7 && homeKeysOn && activePageNow() == 0 && learnIndex.load() < 0)
            {   // m211: in HOME VOLUME = master di tutto il synth (pagine, basso, sub, batteria); non tocca il volume delle singole pagine
                masterVal = (float) msg.getControllerValue() / 127.0f;
                continue;
            }
            if (msg.isController() && msg.getControllerNumber() == 7 && learnIndex.load() < 0)
            {
                // VOL/LVL = volume generale, assoluto, con o senza Shift
                auto* vp = paramObjs[(size_t) cp::findParam ("volume")];
                const float vn = (float) msg.getControllerValue() / 127.0f, cur = vp->getValue();
                (void) cur; volPickup = false; lastVolCC = vn;   // m195: niente aggancio sul volume: la manopola comanda subito
                vp->setValueNotifyingHost (vn);
                continue;
            }
            if (msg.isController() && msg.getControllerNumber() == 19 && lastPressure == 0 && drumsWas && liveLoop.jackOn() && ! liveLoop.isOutside() && ! keysSynth && learnIndex.load() < 0)
            {   // DRUMS dentro il live loop: la manopola PITCH del VCO2 regola solo il tono dei suoni di batteria (+-12 semitoni); fuori dal live loop torna a fare il suo lavoro
                drumPitch = ((float) msg.getControllerValue() / 127.0f - 0.5f) * 24.0f;
                continue;
            }
            if (msg.isController() && msg.getControllerNumber() == 25 && learnIndex.load() < 0)
            {
                const float v25 = (float) msg.getControllerValue() / 127.0f;
                if (lastPressure > 0 && activeJack() == 18)
                {   // m131: Shift + VALUE col jack KICK LFO = quanto crolla l'intonazione del tac (scrive subito, nessun aggancio)
                    paramObjs[(size_t) cp::findParam ("kickpunch")]->setValueNotifyingHost (v25);
                }
                else if (layerArmed)
                {   // GROWL e' l'ultima manopola mossa: questa manopola regola subito il livello del GROWL, in qualsiasi posizione sia il GROWL
                    auto* gl = paramObjs[(size_t) cp::findParam ("growllevel")];
                    gl->setValueNotifyingHost (v25);   // nessun aggancio: scrive subito il suo valore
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
            if (homeKeysOn && activePageNow() == 0 && ((n0 >= 48 && n0 <= 57) || (n0 >= 60 && n0 <= 66)))
            {   // m209: tasti di HOME (non suonano). C3..A3 (48-57) = salto alla scena 1-10 a fine giro; C4..F#4 (60-66) = mute/smute dei 7 canali del mixer
                if (n0 <= 57)
                {
                    int n; { const juce::SpinLock::ScopedLockType l (presetCacheLock); n = presetCache.size(); }
                    const int z = n0 - 48;
                    if (z < n && z != curIdx.load()) sceneIdx.store (z);
                }
                else { const size_t c = (size_t) (n0 - 60); mixMute[c] = ! mixMute[c]; applyMix(); }
                noteConsumed[(size_t) n0] = true;
                continue;
            }
            if (seqArpMode) seq.shiftCancel();   // Shift + tasto = arpeggio: non e' un gesto del sequencer
            freeSeq.shiftCancel();               // Shift + tasto: non e' un gesto del sequencer a mano libera
            liveLoop.shiftCancel();
            if (drumsWas && liveLoop.jackOn() && ! liveLoop.isOutside() && ! keysSynth)   // fuori dal live loop (altro jack inserito) la tastiera torna al synth
            {   // DRUMS: i tasti suonano la batteria al posto del synth (e finiscono nel giro)
                static const int kKeyDrum[12] = { 0, 2, 1, 3, 7, 4, 5, 6, 0, 2, 1, 7 };   // senza campioni (sintesi): BD LT SD HT CP CH OH CY ...
                const int kitNow = drums.getKit();
                const int id = drums.kitHasSamples (kitNow) ? juce::jlimit (0, 36, n0 - 48) : kKeyDrum[n0 % 12];   // con campioni: un suono per tasto (C3..C6 = note 48..84, 37 tasti)
                const float vel = msg.getFloatVelocity();
                if (padMuteMode != 0)
                {   // modo mute: il tasto spegne / riaccende quel suono di batteria nel giro, non suona e non registra
                    drumPadMute[id] = padMuteMode < 0;
                    noteConsumed[(size_t) n0] = true;
                    continue;
                }
                lastDrum = id; drumSelSet = true;
                DrumFx lf = liveDrumFx();
                {   // m197: un suono senza effetti suoi non eredita quelli del suono scelto prima (il jack inserito vale solo per il tasto selezionato)
                    const auto& o = drumOv[(size_t) id];
                    if (drumAnyOv & 1 && ! o.rev) lf.send = 0.0f;
                    if (drumAnyOv & 2 && ! o.dly) lf.dAmt = 0.0f;
                    if (drumAnyOv & 4 && ! o.wide) lf.wide = 0.0f;
                }
                const int fxId = drumFxId (lf);
                if (! liveLoop.drumMuted()) drumHit (id, vel > 0.85f ? 1.2f : 0.4f + 0.7f * vel, drumFxTab[(size_t) fxId]);
                liveLoop.key (cp::LiveLoop::kDrumBase + id, true, vel, fxId);
                applyLoopEvents (at);
                noteConsumed[(size_t) n0] = true;
                continue;
            }
            const int wo = wheelOctActive() ? wheelOct : 0;   // rotella d'ottava in registrazione
            freeKeyNote[(size_t) n0] = juce::jlimit (0, 127, n0 + 12 * wo);
            freeKeyDown[(size_t) n0] = freeSeq.active() && ! freeOut && ! arpOverFree && freeSeq.key (freeKeyNote[(size_t) n0], true, msg.getVelocity());
            if (freeSeq.snapshotRequested())
            {
                for (size_t k = 0; k < paramObjs.size(); ++k) freeSnapBuf[k] = paramObjs[k] != nullptr ? paramObjs[k]->getValue() : 0.0f;
                freeSeq.setSnapshot (freeSnapBuf);
            }
            seq.setRecOct (wo);
            seqKeyDown[(size_t) n0] = ! freeKeyDown[(size_t) n0] && seq.active() && ! seqOut && ! seqArpMode && seq.key (n0, true, params.octShift);
            if (freeKeyDown[(size_t) n0])
            {
                applyFreeEvents (at);
                if (followPlaying())
                {   // FOLLOW con FREE: il tasto e' anche il basso (VCO1, fuori da phaser e riverbero), fino al tasto dopo
                    const int bk = juce::jlimit (0, 127, freeKeyNote[(size_t) n0] + 12 * params.octShift);
                    if (bassKey >= 0) engine.releaseTag (1 + bassKey);
                    engine.noteOn (bk, msg.getFloatVelocity(), 1, 1 + bk, true);
                    bassKey = bk; followBassRaw = n0;
                }
            }
            else if (seqKeyDown[(size_t) n0])
            {
                applySeqEvents();
                if (followPlaying())
                {   // FOLLOW: il tasto e' anche il basso (VCO1, fuori da phaser e riverbero), fino al tasto dopo
                    const int bk = juce::jlimit (0, 127, n0 + 12 * params.octShift);
                    if (bassKey >= 0) engine.releaseTag (1 + bassKey);
                    engine.noteOn (bk, msg.getFloatVelocity(), 1, 1 + bk, true);
                    bassKey = bk; followBassRaw = n0;
                }
            }
            else
            {
                keyOct[(size_t) n0] = (signed char) (params.octShift + wo);
                loopKeyNote[(size_t) n0] = juce::jlimit (0, 127, n0 + 12 * (params.octShift + wo));
                if (liveLoop.active() && activePageNow() != 5) liveLoop.key (loopKeyNote[(size_t) n0], true, msg.getFloatVelocity());   // m213: nella pagina basso si registra il basso (bassNoteOn), non il tasto
                rawKeyNow = n0;
                keyDown (juce::jlimit (0, 127, n0 + 12 * (params.octShift + wo)), msg.getFloatVelocity(), sampleClock + at);
            }
        }
        else if (msg.isNoteOff())
        {
            const int n0 = msg.getNoteNumber();
            const bool freeCons = freeKeyDown[(size_t) n0];
            freeKeyDown[(size_t) n0] = false;
            if (freeSeq.active()) freeSeq.key (freeKeyNote[(size_t) n0], false, 0);
            if (freeCons)
            {
                if (followNow && freeSeq.active() && ! cableOn[(size_t) 32] && bassKey >= 0 && followBassRaw == n0)
                {   // senza HOLD il basso dura quanto il tasto
                    engine.releaseTag (1 + bassKey);
                    bassKey = -1; followBassRaw = -1;
                }
            }
            else if (seqKeyDown[(size_t) n0])
            {
                seqKeyDown[(size_t) n0] = false;
                seq.key (n0, false, params.octShift);
                applySeqEvents();
                if (followNow && ! cableOn[(size_t) 32] && bassKey >= 0 && followBassRaw == n0)
                {   // senza HOLD il basso dura quanto il tasto
                    engine.releaseTag (1 + bassKey);
                    bassKey = -1; followBassRaw = -1;
                }
            }
            else if (noteConsumed[(size_t) n0])
            {
                noteConsumed[(size_t) n0] = false;
                if (drumsWas && drums.getKit() == 3)
                {   // SAMPLER: lasci il tasto = il campione si ferma, e il rilascio entra nel giro (il campione dura quanto l'hai tenuto)
                    const int did = juce::jlimit (0, 36, n0 - 48);
                    drums.releaseGate (did);
                    liveLoop.key (cp::LiveLoop::kDrumBase + did, false, 0.0f);
                }
            }
            else
            {
                if (liveLoop.active()) liveLoop.key (loopKeyNote[(size_t) n0], false, 0.0f);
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
            if (resumeHold) { if (v > 0 && lastPressure == 0) { resumeShiftArmed = true; resumeShiftAt = sampleClock + at; } else if (v == 0 && resumeShiftArmed) { resumeShiftArmed = false; if (sampleClock + at - resumeShiftAt < (juce::int64) (0.5 * sampleRate)) resumePerf(); } lastPressure = v; }
            else {
            if (v == 0 && lastPressure > 0 && selActive.load()) { selActive.store (false); sceneIdx.store (selIdx.load() != curIdx.load() ? selIdx.load() : -1); }
            if (v > 0 && lastPressure == 0) { volumePicked = false; attackPicked = false; morphPicked = false; shiftDownAt = sampleClock + at; shiftArmed = false; liveLoop.setBassPage (activePageNow() == 5); const bool loopOwnsShift = liveLoop.jackOn() && activePageNow() == 4;   shiftHome = activePageNow() == 0;   // m195: LIVE LOOP e' l'ultima pagina inserita: Shift e' suo
            if (! shiftHome && ! seqOut && ! loopOwnsShift) seq.shiftDown (sampleClock + at); if (! shiftHome && ! freeOut && ! loopOwnsShift) freeSeq.shiftDown (sampleClock + at); if (! shiftHome && liveLoop.jackOn()) { liveLoop.shiftDown(); applyLoopEvents (at); } }
            if (v == 0 && lastPressure > 0 && ! shiftHome) { liveLoop.setBassPage (activePageNow() == 5); if (! seqOut) seq.shiftUp (sampleClock + at, params.octShift); applySeqEvents(); freeSeq.shiftUp (sampleClock + at); applyFreeEvents (at); { const bool b1 = seq.takeBlocked(), b2 = freeSeq.takeBlocked(); if (b1 || b2) ledBlocked(); }   // m216: gesto che fermerebbe la sequenza che gira = 5 lampi
                if (liveLoop.jackOn()) { if (activePageNow() != 4 && ((freeSeq.active() && ! freeOut) || (seq.active() && ! seqUnderLoop) || splitActive())) liveLoop.shiftCancel();   // con FREE o SEQ inserito lo Shift e' del loro sequencer: niente mute della batteria
                liveLoop.shiftUp(); if (liveLoop.takeBlocked()) ledBlocked(); applyLoopEvents (at); if (liveLoop.drumMuted()) drums.stopAll(); } }
            lastPressure = v;
            knobShiftEvent (v > 0, sampleClock + at);   // le manopole doppie passano dall'antirimbalzo
            }
        }
        else if (msg.isController())
            handleCC (msg.getControllerNumber(), msg.getControllerValue());
    }
    runSegment (pos, numSamples);
    if (bassJackLeft > 0 && (bassJackLeft -= (long) numSamples) <= 0)
    {   // m218: solo il jack BASS e' rimasto staccato oltre l'attesa (SERUM resta): escono solo le note BASS
        bassJackLeft = 0;
        if (! bassJackIn && cableOn[9]) { FadeScope fs (engine, true); liveLoop.dropBass (1); engine.releaseTag (kBassLoopTag); }
    }
    if (serumJackLeft > 0 && (serumJackLeft -= (long) numSamples) <= 0)
    {   // m218: solo il jack SERUM e' rimasto staccato oltre l'attesa (BASS resta): escono solo le note SERUM
        serumJackLeft = 0;
        if (! serumJackIn && cableOn[9]) { FadeScope fs (engine, true); liveLoop.dropSerum(); for (int d = 0; d < 7; ++d) engine.releaseTag (kSerumLoopTag + d); }
    }
    for (size_t i = 0; i < graceLeft.size(); ++i)
        if (graceLeft[i] > 0 && (graceLeft[i] -= numSamples) <= 0)
        {
            graceLeft[i] = 0; held[i] = false; cableOn[i] = false; engaged[i] = false;
        }
    {
        cp::CableEvent ce;
        if (cableDec.tick (numSamples, (long) (sampleRate * 0.02), ce)) cableEvent (ce);
    }

    {   // feedback LED dei BPM (tempo libero dell'arp e tempo del delay): un impulso per ogni BPM, lampo di 1 s su tutte le spie a 120
        const int ab = cp::bpmIntFromNorm ((double) params.arpTempo), db = -1;   // m193: il delay e' a tempo, non ha piu' i suoi BPM
        int changed = -1;
        if (lastArpBpm >= 0 && ab != lastArpBpm) changed = ab;
        if (lastDlyBpm >= 0 && db != lastDlyBpm) changed = db;
        lastArpBpm = ab; lastDlyBpm = db;
        if (changed == 120) ledStrobe(); else if (changed > 0) ledPulse();
    }
    knobShiftSettle (sampleClock + numSamples);
    seq.poll (sampleClock + numSamples);   // bip alle soglie di Shift
    freeSeq.poll (sampleClock + numSamples);
    applyFreeEvents (numSamples - 1);
    applySeqEvents();
    publishSeq();
    if (fxActive())
    {   // feedback (impulsi / lampi d'ottava): sovrascrive per un attimo la spia TRIG
        ledEverOn = true;
        const int base = (freeSeq.active() && ! freeOut) ? freeSeq.ledMask() : seq.active() ? (seqUnderLoop ? liveLoop.ledMask() : seqLedMask()) : 16;
        pushLed (fxAllLeds ? (fxLevel() ? 31 : 0) : ((base & ~8) | (fxLevel() ? 8 : 0)));
        fxAdvance (numSamples);
    }
    else if (freeSeq.active() && ! freeOut && ! (freeSeq.mode() == cp::FreeSeq::Idle && freeSeq.take().empty() && liveLoop.mode() == cp::LiveLoop::Play)) { ledEverOn = true; pushLed (freeSeq.ledMask()); }   // FREE ancora senza click: si vedono le spie del giro (EG = primo quarto)
    else if (seq.active() && ! seqUnderLoop) { ledEverOn = true; pushLed (seqLedMask()); }   // LIVE LOOP inserito dopo SEQ: le spie sono del loop
    else if (liveLoop.active()) { ledEverOn = true; pushLed (liveLoop.ledMask()); }   // LIVE LOOP: spie senza nessun suono
    else pushLed (ledEverOn ? 16 : -1);

    sampleClock += numSamples;
    if (clickN > 0 || clickLeft > 0)   // metronomo del sequencer a mano libera: preciso al campione
    {
        for (int i = 0; i < numSamples; ++i)
        {
            for (int k = 0; k < clickN; ++k)
                if (clickOff[(size_t) k] == i)
                {
                    const bool acc = clickAcc[(size_t) k] != 0;
                    clickFreq = acc ? 1800.0f : 1100.0f;
                    clickTotal = clickLeft = (int) (sampleRate * (acc ? 0.030 : 0.022));
                    clickPhase = 0.0f;
                }
            if (clickLeft > 0)
            {
                const float env = (float) clickLeft / (float) clickTotal;
                const float x = 0.70f * env * env * std::sin (clickPhase);
                clickPhase += 6.2831853f * clickFreq / (float) sampleRate;
                if (clickPhase > 6.2831853f) clickPhase -= 6.2831853f;
                for (int c2 = 0; c2 < numCh; ++c2) buffer.addSample (c2, i, x);
                --clickLeft;
            }
        }
        clickN = 0;
    }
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

    // m196: filtro DJ sul master (encoder 1 del pad dopo il suo click): a sinistra chiude il low pass, a destra apre l'high pass, al centro e' spento
    if (std::fabs (djPos) > 0.002f)
    {
        const bool lowPass = djPos < 0.0f;
        const float a = std::fabs (djPos);
        const float fc = lowPass ? 20000.0f * std::pow (0.01f, a) : 20.0f * std::pow (100.0f, a);   // low pass 20 kHz -> 200 Hz, high pass 20 Hz -> 2 kHz
        const float g = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * fc / (float) sampleRate);
        for (int c = 0; c < std::min (numCh, 2); ++c)
        {
            auto* d = buffer.getWritePointer (c);
            for (int i = 0; i < numSamples; ++i)
            {
                float x = d[i];
                for (int s = 0; s < 2; ++s)
                {
                    if (lowPass) { djLp[c][s] += g * (x - djLp[c][s]); x = djLp[c][s]; }
                    else { djHp[c][s] += g * (x - djHp[c][s]); x = x - djHp[c][s]; }
                }
                d[i] = x;
            }
        }
    }
    else
        for (int c = 0; c < 2; ++c) for (int s = 0; s < 2; ++s) djLp[c][s] = djHp[c][s] = 0.0f;   // filtro spento: stati azzerati, niente code quando lo riattivi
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
        SeqBankArr st {}; std::array<int, 8> lens {};
        getSeqBank (st, lens);
        juce::ValueTree sq ("SEQ");
        seqBankToTree (sq, st, lens);
        state.appendChild (sq, nullptr);
    }
    for (auto old = state.getChildWithName ("FREE"); old.isValid(); old = state.getChildWithName ("FREE"))
        state.removeChild (old, nullptr);
    if (const auto ft = getFreeText(); ft.isNotEmpty())
    {
        juce::ValueTree fr ("FREE");
        fr.setProperty ("take", ft, nullptr);
        state.appendChild (fr, nullptr);
    }

    {
        juce::ValueTree dk ("DRUMKIT");
        dk.setProperty ("xml", drumsToXml(), nullptr);
        state.appendChild (dk, nullptr);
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

    if (auto dk = tree.getChildWithName ("DRUMKIT"); dk.isValid())
    {
        const auto x = dk.getProperty ("xml").toString();
        if (x.contains ("<S ")) { drumsInit = true; drumsFromXml (x); }
        tree.removeChild (dk, nullptr);
    }
    if (auto sq = tree.getChildWithName ("SEQ"); sq.isValid())
    {
        SeqBankArr st {}; std::array<int, 8> lens {};
        if (seqBankFromTree (sq, st, lens)) setSeqBank (st, lens);
        tree.removeChild (sq, nullptr);
    }
    {
        auto fr = tree.getChildWithName ("FREE");
        setFreeText (fr.isValid() ? fr.getProperty ("take").toString() : juce::String());
        if (fr.isValid()) tree.removeChild (fr, nullptr);
    }

    apvts.replaceState (tree);
    syncOsc1IfMissing (tree);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new CarboneProcessor();
}
