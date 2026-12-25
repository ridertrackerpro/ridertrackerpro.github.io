// CarbonScope - motore di analisi (C++17 puro, nessuna dipendenza da JUCE).
//
// DISTINZIONE FRA DATI DOCUMENTATI E SCELTE PROGETTUALI
// -----------------------------------------------------
// [DOC] = documentato nella "Guida all'uso" Audioscope Mod. 2813-E, Rel. 1.0
// [DOC-DERIVATO] = ricavato in modo univoco da dati documentati
// [SCELTA] = scelta progettuale di CarbonScope, NON una caratteristica dell'hardware originale
//
// Il manuale NON documenta: tipo di rivelatore (RMS/Peak), riferimento digitale dello 0 dB,
// comportamento di ritorno della scala AUTO verso scale piu' fini, legge delle manopole di guadagno.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace carbonscope
{
// ---------------------------------------------------------------- struttura display [DOC]
constexpr int kNumBands   = 31;   // 31 terzi di ottava, 20 Hz .. 20 kHz
constexpr int kNumColumns = 32;   // 31 bande + W.B.
constexpr int kWB         = 31;   // indice della 32a colonna
constexpr int kNumRows    = 12;   // 12 LED per colonna

// Etichette di centro-banda come riportate dal manuale [DOC]
inline const char* const kColumnLabels[kNumColumns] = {
    "20", "25", "32", "40", "50", "63", "80", "100", "125", "160", "200", "250", "315", "400", "500", "635",
    "800", "1k", "1k25", "1k6", "2k", "2k5", "3k15", "4k", "5k", "6k35", "8k", "10k", "12k", "16k", "20k", "WB"
};

// Centro-banda esatto base 10 (IEC 61260): 1000 * 10^((i-17)/10). Il manuale dichiara
// "raccomandazioni ISO" con precisione +/-1% [DOC]; le etichette del manuale sono nominali.
inline double bandCenterHz (int i) { return 1000.0 * std::pow (10.0, (i - 17) / 10.0); }

// ---------------------------------------------------------------- scale [DOC]
struct ScaleDef { int dbPerLed; int lowestDb; int highestDb; };
inline constexpr ScaleDef kScales[3] = { { 1, -8, 3 }, { 2, -16, 6 }, { 3, -24, 9 } };   // 12/24/36 dB

// Numero di LED accesi (0..12) per un livello in dB relativo allo 0 dB del display.
// Il manuale: passaggio fra LED "molto brusco" [DOC] -> soglie nette, nessuna sfumatura.
// Il LED i (0 = in basso) si accende quando livello >= lowest + i*step.
inline int ledCount (double levelDb, int scaleIndex)
{
    const auto& s = kScales[std::clamp (scaleIndex, 0, 2)];
    if (! (levelDb >= (double) s.lowestDb)) return 0;
    const int n = (int) std::floor ((levelDb - s.lowestDb) / s.dbPerLed + 1e-9) + 1;
    return std::clamp (n, 0, kNumRows);
}

// ---------------------------------------------------------------- comandi
enum class Source      { Micro = 0, PinkNoise, LineL, LineR, LineSum, LineDiff };   // [DOC] 6 posizioni
enum class Integration { Hold, Slow, Fast, FastPlus };
enum class Detector    { RMS, Peak };                                               // [SCELTA]

// Tabella tasti scala [DOC]: (switch1, switch2) rilasciato=false/premuto=true.
// Nota [SCELTA]: "Switch 1" = tasto di sinistra, "Switch 2" = tasto di destra (il manuale non lo dice).
inline void scaleFromSwitches (bool sw1, bool sw2, int& scaleIndex, bool& autoMode)
{
    autoMode = (sw1 && sw2);
    if (autoMode)       scaleIndex = 0;       // AUTO parte da 1 dB/LED [DOC]
    else if (sw1)       scaleIndex = 2;       // premuto/rilasciato = 3 dB/LED
    else if (sw2)       scaleIndex = 1;       // rilasciato/premuto = 2 dB/LED
    else                scaleIndex = 0;       // rilasciato/rilasciato = 1 dB/LED
}

// Tabella tasti integrazione [DOC]
inline Integration integrationFromSwitches (bool sw1, bool sw2)
{
    if (! sw1 && ! sw2) return Integration::Hold;
    if (! sw1 &&   sw2) return Integration::Slow;
    if (  sw1 && ! sw2) return Integration::Fast;
    return Integration::FastPlus;
}

inline double integrationSeconds (Integration m)     // [DOC] 0,25 / 1,0 / 4,0 s
{
    switch (m) { case Integration::FastPlus: return 0.25; case Integration::Fast: return 1.0;
                 case Integration::Slow: return 4.0; default: return 1.0; }
}

// Legge manopole di guadagno [SCELTA]: il manuale dice solo "regolabile continuamente".
// p in [0,1]; 12 o'clock (0.5) = 0 dB; estremo sinistro = -inf; estremo destro = +12 dB (etichette del pannello).
inline double knobToGainDb (double p)
{
    p = std::clamp (p, 0.0, 1.0);
    if (p <= 0.0) return -1000.0;                         // -inf
    if (p <= 0.5) return std::max (-1000.0, 60.0 * (p / 0.5 - 1.0));   // 0..0.5: -60..0 dB
    return 12.0 * (p - 0.5) / 0.5;
}

// Attenuatore: 0, -10, -20, -30 dB [DOC, specifica Marco/manuale]
inline double attenuatorDb (int step) { return -10.0 * std::clamp (step, 0, 3); }

// ---------------------------------------------------------------- filtri [DOC-DERIVATO]
// Manuale: filtri attivi a 2 poli, reiezione 20 dB sulle ottave adiacenti, incrocio tipico -5 dB.
// Passa-banda del 2° ordine: |H| = 1/sqrt(1+Q^2 (x-1/x)^2). Il crossover a -5 dB fra bande adiacenti
// (x = 2^(1/6)) fissa Q; il valore risultante (~6,35) da' ~-19,7 dB a +/-1 ottava (documentato: 20 dB).
inline double bandpassQ()      // forma analogica ideale (alta risoluzione / riferimento)
{
    const double d = std::pow (2.0, 1.0 / 6.0) - std::pow (2.0, -1.0 / 6.0);
    return std::sqrt (std::pow (10.0, 0.5) - 1.0) / d;
}

// Versione digitale per banda: la trasformata bilineare (pre-distorta al centro banda) restringe la banda
// alle alte frequenze. Il Q viene ricalcolato alla frequenza di campionamento reale in modo che il livello
// di incrocio con le bande adiacenti (+/-1/3 d'ottava a meta' banda) resti -5 dB [DOC-DERIVATO].
inline double bandpassQ (double f0, double fs)
{
    const double pi = 3.14159265358979323846, r = std::pow (2.0, 1.0 / 6.0);
    const double t0 = std::tan (pi * f0 / fs);
    const double xu = std::tan (pi * f0 * r / fs) / t0, xd = std::tan (pi * f0 / r / fs) / t0;
    const double d = 0.5 * (std::abs (xu - 1.0 / xu) + std::abs (xd - 1.0 / xd));
    return std::sqrt (std::pow (10.0, 0.5) - 1.0) / d;
}

struct Biquad
{
    double b0 = 0, b2 = 0, a1 = 0, a2 = 0, s1 = 0, s2 = 0;
    void setBandpass (double f0, double fs, double q)
    {
        const double w0 = 2.0 * 3.14159265358979323846 * f0 / fs;
        const double alpha = std::sin (w0) / (2.0 * q);
        const double a0 = 1.0 + alpha;
        b0 = alpha / a0; b2 = -alpha / a0;
        a1 = -2.0 * std::cos (w0) / a0; a2 = (1.0 - alpha) / a0;
    }
    inline double process (double x)
    {
        const double y = b0 * x + s1;
        s1 = -a1 * y + s2;
        s2 = b2 * x - a2 * y;
        return y;
    }
    void reset() { s1 = s2 = 0; }
};

// ---------------------------------------------------------------- sovracampionamento 2x del banco di filtri
// [SCELTA] a 44,1/48 kHz le bande alte (16k, 20k) sono vicine a Nyquist e la trasformata bilineare ne rende la
// risposta asimmetrica (perdite dal lato basso). Il banco gira quindi a 2*fs, cosi' la forma resta simmetrica.
// Interpolatore FIR a fase lineare (161 tappe, Kaiser beta 8), implementato in forma polifase.
class Upsampler2x
{
public:
    static constexpr int kTaps = 161, kLen = (kTaps + 1) / 2;   // 81 tappe pari, 80 dispari
    Upsampler2x()
    {
        const double pi = 3.14159265358979323846, c = (kTaps - 1) / 2.0, beta = 8.0;
        auto bessel0 = [] (double x) { double sum = 1, term = 1; for (int k = 1; k < 50; ++k) { term *= (x / (2.0 * k)) * (x / (2.0 * k)); sum += term; } return sum; };
        const double i0b = bessel0 (beta);
        for (int m = 0; m < kTaps; ++m)
        {
            const double n = m - c;
            const double ideal = (n == 0.0) ? 1.0 : 2.0 * std::sin (pi * n / 2.0) / (pi * n);   // passa-basso a fs/2, guadagno 2
            const double r = n / c;
            const double w = bessel0 (beta * std::sqrt (std::max (0.0, 1.0 - r * r))) / i0b;
            const double h = ideal * w;
            if (m % 2 == 0) he[(size_t) (m / 2)] = h; else ho[(size_t) (m / 2)] = h;
        }
        reset();
    }
    void reset() { hist.fill (0.0); pos = 0; }
    inline void process (double x, double& y0, double& y1)
    {
        pos = (pos + 1) % kLen;
        hist[(size_t) pos] = hist[(size_t) (pos + kLen)] = x;
        const double* h = &hist[(size_t) (pos + kLen)];   // h[-k] = x[n-k]
        double a = 0, b = 0;
        for (int k = 0; k < kLen; ++k)     a += he[(size_t) k] * h[-k];
        for (int k = 0; k < kLen - 1; ++k) b += ho[(size_t) k] * h[-k];
        y0 = a; y1 = b;
    }
private:
    std::array<double, kLen> he {}, ho {};
    std::array<double, 2 * kLen> hist {};
    int pos = 0;
};

// ---------------------------------------------------------------- rumore rosa interno
// [DOC] il 2813-E ha un generatore di rumore rosa con risposta 10 Hz .. 20 kHz +/-0,5 dB.
// [SCELTA] implementazione: buffer ciclico (2^20 campioni) generato nel dominio della frequenza con
// densita' di potenza esattamente ~1/f fra 10 Hz e 20 kHz (fasi casuali), normalizzato a RMS unitario.
class PinkNoise
{
public:
    void prepare (double fs)
    {
        const size_t N = (size_t) 1 << 20;
        std::vector<double> re (N, 0.0), im (N, 0.0);
        uint32_t rng = 0x9E3779B9u;
        auto rnd = [&rng]() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return (double) rng / 4294967296.0; };
        const double fmax = std::min (20000.0, 0.49 * fs);
        for (size_t k = 1; k < N / 2; ++k)
        {
            const double f = (double) k * fs / (double) N;
            if (f < 10.0 || f > fmax) continue;
            const double amp = std::sqrt (1.0 / f);
            const double ph = 2.0 * 3.14159265358979323846 * rnd();
            re[k] = amp * std::cos (ph);  im[k] = amp * std::sin (ph);
            re[N - k] = re[k];            im[N - k] = -im[k];
        }
        fft (re, im);                               // la trasformata inversa di uno spettro hermitiano e' reale
        double e = 0; for (size_t i = 0; i < N; ++i) e += re[i] * re[i];
        const double norm = 1.0 / std::sqrt (e / (double) N);
        buf.resize (N);
        for (size_t i = 0; i < N; ++i) buf[i] = (float) (re[i] * norm);
        pos = 0;
    }
    double next() { const double v = buf[pos]; if (++pos >= buf.size()) pos = 0; return v; }   // RMS unitario
private:
    std::vector<float> buf; size_t pos = 0;
    static void fft (std::vector<double>& re, std::vector<double>& im)   // radix-2 in-place
    {
        const size_t n = re.size();
        for (size_t i = 1, j = 0; i < n; ++i)
        {
            size_t bit = n >> 1;
            for (; j & bit; bit >>= 1) j ^= bit;
            j ^= bit;
            if (i < j) { std::swap (re[i], re[j]); std::swap (im[i], im[j]); }
        }
        for (size_t len = 2; len <= n; len <<= 1)
        {
            const double ang = 2.0 * 3.14159265358979323846 / (double) len;
            const double wr = std::cos (ang), wi = std::sin (ang);
            for (size_t i = 0; i < n; i += len)
            {
                double cr = 1.0, ci = 0.0;
                for (size_t k = 0; k < len / 2; ++k)
                {
                    const size_t u = i + k, v = i + k + len / 2;
                    const double xr = re[v] * cr - im[v] * ci, xi = re[v] * ci + im[v] * cr;
                    re[v] = re[u] - xr; im[v] = im[u] - xi;
                    re[u] += xr;        im[u] += xi;
                    const double t = cr * wr - ci * wi; ci = cr * wi + ci * wr; cr = t;
                }
            }
        }
    }
};

// ---------------------------------------------------------------- frame di visualizzazione
struct Frame
{
    std::array<float, kNumColumns> levelDb {};   // livello relativo allo 0 dB del display
    int  scaleIndex = 0;                         // 0=1dB, 1=2dB, 2=3dB (scala effettiva)
    bool autoMode = false;
    bool held = false;
    Frame() { levelDb.fill (-200.0f); }
};

// ---------------------------------------------------------------- motore
class Engine
{
public:
    void prepare (double sampleRate)
    {
        fs = sampleRate;
        oversample = (fs < 60000.0);          // [SCELTA] banco di filtri a 2*fs sotto i 60 kHz
        fsBank = oversample ? 2.0 * fs : fs;
        for (int i = 0; i < kNumBands; ++i)
        {
            const double f0 = bandCenterHz (i);
            bandActive[(size_t) i] = f0 < 0.49 * fsBank;
            if (bandActive[(size_t) i]) filt[(size_t) i].setBandpass (f0, fsBank, bandpassQ (f0, fsBank));
        }
        pink.prepare (fs);
        gainSmooth = 1.0;
        reset();
        updateCoefficients();
    }

    void reset()
    {
        for (auto& f : filt) f.reset();
        up.reset();
        power.fill (0.0); peak.fill (0.0);
        frame = Frame();
        heldLevels.fill (-200.0f);
        wasHeld = false;
    }

    // -------- parametri (chiamare prima di process)
    void setSource (Source s)              { source = s; }
    void setLineGainDb (double db)         { lineGainDb = db; }
    void setMicGainDb  (double db)         { micGainDb = db; }
    void setAttenuatorDb (double db)       { attDb = db; }
    void setDetector (Detector d)          { detector = d; }                 // [SCELTA]
    void setReferenceDbfs (double dbfs)    { refDbfs = dbfs; }               // [SCELTA] calibrazione, separata dall'analisi
    void setScaleSwitches (bool s1, bool s2) { scaleFromSwitches (s1, s2, manualScale, autoMode); }
    void setIntegrationSwitches (bool s1, bool s2) { setIntegration (integrationFromSwitches (s1, s2)); }
    void setIntegration (Integration m)
    {
        if (m == Integration::Hold && integration != Integration::Hold)
        {
            heldLevels = frame.levelDb;     // [DOC] congela l'immagine al momento in cui e' azionato
            wasHeld = true;
        }
        integration = m;
        if (m != Integration::Hold) { lastTau = integrationSeconds (m); updateCoefficients(); wasHeld = false; }
    }

    // -------- elaborazione: l = canale sinistro, r = destro (r puo' coincidere con l)
    void process (const float* l, const float* r, int n)
    {
        const double lin = (source == Source::Micro)     ? dbToLin (micGainDb - attDb)
                         : (source == Source::PinkNoise) ? dbToLin (-attDb)
                                                         : dbToLin (lineGainDb - attDb);
        // [SCELTA] livello del rosa interno: ogni banda da 1/3 d'ottava legge 0 dB sul display (autoanalisi:
        // "uguale livello per tutte le bande" [DOC]); la colonna WB, che somma tutte le bande, legge di piu'.
        const double fmaxPink = std::min (20000.0, 0.49 * fs);
        const double bandFraction = (1.0 / 3.0) / std::log2 (fmaxPink / 10.0);
        const double pinkAmp = dbToLin (refDbfs - 10.0 * std::log10 (bandFraction));
        const double smoothCoef = 1.0 - std::exp (-1.0 / (0.02 * fs));

        for (int i = 0; i < n; ++i)
        {
            const double L = l[i], R = r[i];
            double x = 0;
            switch (source)
            {
                case Source::Micro:      x = 0.5 * (L + R); break;   // [SCELTA] ingresso host, somma mono
                case Source::PinkNoise:  x = pink.next() * pinkAmp; break;
                case Source::LineL:      x = L; break;
                case Source::LineR:      x = R; break;
                case Source::LineSum:    x = L + R; break;           // [DOC] "somma" fra linea L ed R
                case Source::LineDiff:   x = L - R; break;           // [DOC] "differenza"
            }
            gainSmooth += smoothCoef * (lin - gainSmooth);
            x *= gainSmooth;

            if (oversample)
            {
                double u[2];
                up.process (x, u[0], u[1]);
                for (int k = 0; k < 2; ++k)
                    for (int b = 0; b < kNumBands; ++b)
                        detect (b, bandActive[(size_t) b] ? filt[(size_t) b].process (u[k]) : 0.0, coefAvgBank, coefRelBank);
            }
            else
                for (int b = 0; b < kNumBands; ++b)
                    detect (b, bandActive[(size_t) b] ? filt[(size_t) b].process (x) : 0.0, coefAvgBank, coefRelBank);
            detect (kWB, x, coefAvg, coefRel);   // [DOC] 32a colonna: stessi tempi di attacco/rilascio delle bande
        }
        updateFrame();
    }

    const Frame& getFrame() const { return frame; }

private:
    static double dbToLin (double db) { return db <= -300.0 ? 0.0 : std::pow (10.0, db / 20.0); }

    void updateCoefficients()
    {
        coefAvg = 1.0 - std::exp (-1.0 / (lastTau * fs));
        coefRel = std::exp (-1.0 / (lastTau * fs));
        coefAvgBank = 1.0 - std::exp (-1.0 / (lastTau * fsBank));
        coefRelBank = std::exp (-1.0 / (lastTau * fsBank));
    }

    inline void detect (int c, double y, double cAvg, double cRel)
    {
        // [DOC] integrazione = pesatura esponenziale con costante di tempo 0,25/1/4 s
        if (detector == Detector::RMS)
            power[(size_t) c] += cAvg * (y * y - power[(size_t) c]);
        else
            peak[(size_t) c] = std::max (std::abs (y), peak[(size_t) c] * cRel);
    }

    float columnDb (int c) const
    {
        double db;
        if (detector == Detector::RMS) db = 10.0 * std::log10 (power[(size_t) c] + 1e-30);
        else                            db = 20.0 * std::log10 (peak[(size_t) c] + 1e-15);
        return (float) std::max (-200.0, db - refDbfs);
    }

    void updateFrame()
    {
        const bool hold = (integration == Integration::Hold);
        std::array<float, kNumColumns> cur;
        for (int c = 0; c < kNumColumns; ++c) cur[(size_t) c] = columnDb (c);

        frame.levelDb = hold ? heldLevels : cur;
        frame.held = hold;
        frame.autoMode = autoMode;

        if (! autoMode) frame.scaleIndex = manualScale;
        else
        {
            // [DOC] parte da 1 dB/LED e sale quando un terzo supera il massimo di scala, fino a 3 dB/LED.
            // [SCELTA] riletta a ogni aggiornamento (scala piu' fine che contiene il massimo delle 31 bande);
            // il manuale non descrive il ritorno verso scale piu' fini.
            float mx = -200.0f;
            for (int c = 0; c < kNumBands; ++c) mx = std::max (mx, frame.levelDb[(size_t) c]);
            int s = 0;
            while (s < 2 && mx > (float) kScales[s].highestDb) ++s;
            frame.scaleIndex = s;
        }
    }

    double fs = 48000.0, fsBank = 96000.0;
    bool oversample = true;
    Source source = Source::LineSum;
    Detector detector = Detector::RMS;               // [SCELTA] predefinito
    Integration integration = Integration::Fast;
    double lineGainDb = 0, micGainDb = 0, attDb = 0;
    double refDbfs = -18.0;                          // [SCELTA] riferimento iniziale
    double lastTau = 1.0, coefAvg = 0, coefRel = 0, coefAvgBank = 0, coefRelBank = 0;
    double gainSmooth = 1.0;
    int manualScale = 0; bool autoMode = true;
    bool wasHeld = false;

    Upsampler2x up;
    std::array<Biquad, kNumBands> filt;
    std::array<bool, kNumBands> bandActive {};
    std::array<double, kNumColumns> power {}, peak {};
    std::array<float, kNumColumns> heldLevels {};
    PinkNoise pink;
    Frame frame;
};

} // namespace carbonscope
