// Test del motore CarbonScope (senza JUCE): g++ -std=c++17 -O2 -I../Source/Engine engine_test.cpp
#include "CarbonScopeEngine.h"
#include <cstdio>
#include <cstdlib>
using namespace carbonscope;
static int fails = 0;
#define CHECK(cond, ...) do { if (!(cond)) { ++fails; std::printf("FAIL: "); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

static std::vector<float> sine (double f, double ampLin, double fs, int n)
{ std::vector<float> v((size_t)n); for (int i=0;i<n;++i) v[(size_t)i]=(float)(ampLin*std::sin(2*3.14159265358979*f*i/fs)); return v; }

// guadagno in dB del passa-banda b alla frequenza f (misura con il biquad direttamente)
static double bandGainDb (int b, double f, double fs)
{
    Biquad bq; bq.setBandpass (bandCenterHz(b), fs, bandpassQ(bandCenterHz(b), fs));
    const int n = (int)(fs*3); double acc=0; int cnt=0;
    for (int i=0;i<n;++i){ double y=bq.process(std::sin(2*3.14159265358979*f*i/fs)); if(i>n/2){acc+=y*y;++cnt;} }
    return 10*std::log10(acc/cnt*2.0);
}

int main()
{
    for (double fs : { 44100.0, 48000.0, 96000.0 })
    {
        std::printf("== fs=%.0f\n", fs);
        // 1) filtri: centro 0 dB, incrocio -5 dB, +/-1 ottava ~ -20 dB
        const int b = 17; const double f0 = bandCenterHz(b);
        const double gc = bandGainDb(b,f0,fs), gx = bandGainDb(b,f0*std::pow(2,1/6.0),fs), go = bandGainDb(b,f0*2,fs), go2 = bandGainDb(b,f0/2,fs);
        std::printf("centro %.2f  crossover %.2f  +1oct %.2f  -1oct %.2f  Q=%.3f\n", gc, gx, go, go2, bandpassQ(f0,fs));
        for (int bb : {0, 8, 17, 24, 26, 28, 30}) { const double f=bandCenterHz(bb); if (f>=0.49*fs) continue;
            const double u=bandGainDb(bb,f*std::pow(2,1/6.0),fs), d=bandGainDb(bb,f*std::pow(2,-1/6.0),fs);
            std::printf("  banda %s: crossover +%.2f / %.2f dB\n", kColumnLabels[bb], u, d);
            if (bb <= 26) CHECK(std::abs(u+5)<0.3 && std::abs(d+5)<0.3, "crossover banda %s (%.2f/%.2f)", kColumnLabels[bb], u, d); }
        CHECK(std::abs(gc) < 0.05, "centro banda");
        CHECK(std::abs(gx + 5.0) < 0.1, "crossover -5 dB");
        CHECK(go < -19.0 && go > -20.5 && go2 < -19.0 && go2 > -20.5, "reiezione 20 dB a +/-1 ottava");
        CHECK(std::abs(bandCenterHz(0)-20)<0.2 && std::abs(bandCenterHz(30)-20000)<200, "estremi banda");

        // 1b) banco sovracampionato: risposta a livello di Engine coerente con quella a 96 kHz (nessuna asimmetria vicino a Nyquist)
        {
            auto lvl = [&] (double f, double afs, int band) {
                Engine e; e.prepare(afs); e.setSource(Source::LineL); e.setIntegration(Integration::FastPlus); e.setScaleSwitches(false,false);
                auto x = sine(f, std::pow(10,-18/20.0)*std::sqrt(2.0), afs, (int)(afs*2));
                for (size_t i=0;i<x.size();i+=512){ int m=(int)std::min<size_t>(512,x.size()-i); e.process(&x[i],&x[i],m); }
                return (double) e.getFrame().levelDb[(size_t) band]; };
            for (double f : {12500.0, 16000.0, 18000.0, 20000.0, 21000.0})
                for (int band : {28, 29, 30})
                {
                    const double a = lvl(f, fs, band), ref = lvl(f, 192000.0, band);
                    std::printf("  sin %.0f Hz -> banda %s: %.2f dB (rif 192k %.2f)\n", f, kColumnLabels[band], a, ref);
                    if (f <= 20000.0 && f < 0.49*fs && ref > -12.0) CHECK(std::abs(a-ref) < 0.6, "banda %s a %.0f Hz coerente con 192k (%.2f/%.2f)", kColumnLabels[band], f, a, ref);
                }
        }

        // 2) sinusoide a centro banda: RMS -18 dBFS => 0 dB display; Peak: ampiezza -18 dBFS => 0 dB
        for (int det = 0; det < 2; ++det)
        {
            Engine e; e.prepare(fs); e.setDetector(det? Detector::Peak: Detector::RMS);
            e.setSource(Source::LineL); e.setIntegration(Integration::FastPlus); e.setScaleSwitches(false,false);
            const double amp = det ? std::pow(10,-18/20.0) : std::pow(10,-18/20.0)*std::sqrt(2.0);
            auto x = sine(bandCenterHz(17), amp, fs, (int)(fs*3));
            for (size_t i=0;i<x.size();i+=512){ int m=(int)std::min<size_t>(512,x.size()-i); e.process(&x[i],&x[i],m); }
            const auto& fr = e.getFrame();
            std::printf("det=%d banda1k=%.2f dB  vicina(800)=%.1f  WB=%.2f\n", det, fr.levelDb[17], fr.levelDb[16], fr.levelDb[kWB]);
            CHECK(std::abs(fr.levelDb[17]) < 0.15, "livello 0 dB a riferimento (det=%d)", det);
            CHECK(std::abs(fr.levelDb[kWB]) < 0.15, "WB (det=%d)", det);
            CHECK(fr.levelDb[16] < -4.0, "bande adiacenti inferiori");
        }

        // 3) rumore rosa: bande piatte (autoanalisi [DOC]) entro +/-1 dB (20 Hz..16 kHz), WB = 0 dB
        {
            Engine e; e.prepare(fs); e.setDetector(Detector::RMS); e.setSource(Source::PinkNoise);
            e.setIntegration(Integration::Slow); e.setScaleSwitches(true,true);
            std::vector<float> z((size_t)512,0.f);
            double acc[kNumColumns]={0}; int cnt=0;
            const int blocks = (int)(fs*40/512);
            for (int k=0;k<blocks;++k){ e.process(z.data(),z.data(),512); if(k>blocks/2){ for(int c=0;c<kNumColumns;++c) acc[c]+=e.getFrame().levelDb[(size_t)c]; ++cnt; } }
            double mn=1e9,mx=-1e9, mean=0; int top = 29;   // 20 Hz..16 kHz; la banda 20k e' alimentata solo fino a 20 kHz dal generatore
            for(int c=0;c<=top;++c){ const double v=acc[c]/cnt; mn=std::min(mn,v); mx=std::max(mx,v); mean+=v; }
            std::printf("rosa: bande 0..%d min %.2f max %.2f (ripple %.2f dB) media %.2f | 20k %.2f  WB %.2f\n", top, mn, mx, mx-mn, mean/(top+1), acc[30]/cnt, acc[kWB]/cnt);
            CHECK(mx - mn < 0.5, "rosa piatto (ripple %.2f)", mx-mn);
            CHECK(std::abs(mean/(top+1)) < 0.3, "rosa: bande a 0 dB (media %.2f)", mean/(top+1));
        }

        // 4) integrazione: risposta al gradino, 63% della potenza a t = tau (RMS)
        for (auto [mode,tau] : { std::pair{Integration::FastPlus,0.25}, std::pair{Integration::Fast,1.0}, std::pair{Integration::Slow,4.0} })
        {
            Engine e; e.prepare(fs); e.setSource(Source::LineL); e.setIntegration(mode);
            const double amp = 0.5;
            auto x = sine(bandCenterHz(17)*1.0, amp, fs, (int)(fs*tau)+1);
            e.setIntegration(mode);
            // misuro con il WB (nessun filtro): potenza finale = amp^2/2
            std::vector<float> chunk(1); double tot = 0;
            for (size_t i=0;i<x.size()-1;++i) e.process(&x[i],&x[i],1);
            const double lvl = e.getFrame().levelDb[kWB] + (-18.0);   // dBFS
            const double target = 10*std::log10(0.632*amp*amp/2);
            std::printf("tau=%.2f  WB a t=tau: %.2f dBFS (atteso %.2f)\n", tau, lvl, target);
            CHECK(std::abs(lvl-target) < 0.4, "integrazione tau=%.2f", tau);
        }

        // 5) hold: congela, ed e' possibile cambiare scala; auto-scale sale con il livello
        {
            Engine e; e.prepare(fs); e.setSource(Source::LineL); e.setIntegration(Integration::FastPlus); e.setScaleSwitches(true,true);
            auto quiet = sine(1000, 0.1, fs, (int)fs), loud = sine(1000, 0.9, fs, (int)fs);
            e.process(quiet.data(),quiet.data(),(int)quiet.size());
            const float q = e.getFrame().levelDb[17]; const int s0 = e.getFrame().scaleIndex;
            e.setIntegration(Integration::Hold);
            e.process(loud.data(),loud.data(),(int)loud.size());
            std::printf("hold: prima %.2f dopo %.2f  scala auto %d\n", q, e.getFrame().levelDb[17], e.getFrame().scaleIndex);
            CHECK(std::abs(e.getFrame().levelDb[17]-q) < 1e-4, "hold congela");
            e.setIntegration(Integration::FastPlus);
            e.process(loud.data(),loud.data(),(int)loud.size());
            CHECK(e.getFrame().levelDb[17] > q + 10, "uscita da hold");
            CHECK(e.getFrame().scaleIndex == 2 || e.getFrame().scaleIndex == 1, "auto sale di scala");
            (void) s0;
        }

        // 6) sorgenti: L, R, L+R, L-R
        {
            Engine e; e.prepare(fs); e.setIntegration(Integration::FastPlus);
            auto s = sine(1000, 0.1, fs, (int)fs); std::vector<float> z(s.size(), 0.f);
            struct T{Source src; const float* l; const float* r; bool expectSignal;};
            T ts[] = { {Source::LineL,s.data(),z.data(),true},{Source::LineR,s.data(),z.data(),false},
                       {Source::LineSum,s.data(),s.data(),true},{Source::LineDiff,s.data(),s.data(),false},{Source::LineDiff,s.data(),z.data(),true}};
            for (auto& t : ts){ e.reset(); e.setSource(t.src); e.process(t.l,t.r,(int)s.size());
                const float v=e.getFrame().levelDb[17]; CHECK((v>-30)==t.expectSignal,"sorgente %d livello %.1f",(int)t.src,v); }
        }
    }

    // 7) LED e scale [DOC]
    CHECK(ledCount(-8.0,0)==1 && ledCount(3.0,0)==12 && ledCount(-8.01,0)==0 && ledCount(2.99,0)==11, "1 dB/LED");
    CHECK(ledCount(-16,1)==1 && ledCount(6,1)==12 && ledCount(5.9,1)==11, "2 dB/LED");
    CHECK(ledCount(-24,2)==1 && ledCount(9,2)==12 && ledCount(8.9,2)==11 && ledCount(-100,2)==0, "3 dB/LED");
    int sc; bool au;
    scaleFromSwitches(false,false,sc,au); CHECK(sc==0&&!au,"sw 00");
    scaleFromSwitches(false,true,sc,au);  CHECK(sc==1&&!au,"sw 01");
    scaleFromSwitches(true,false,sc,au);  CHECK(sc==2&&!au,"sw 10");
    scaleFromSwitches(true,true,sc,au);   CHECK(au,"sw 11");
    CHECK(integrationFromSwitches(false,false)==Integration::Hold && integrationFromSwitches(false,true)==Integration::Slow
       && integrationFromSwitches(true,false)==Integration::Fast && integrationFromSwitches(true,true)==Integration::FastPlus, "tabella integrazione");
    CHECK(knobToGainDb(0.5)==0.0 && knobToGainDb(0)<-100 && std::abs(knobToGainDb(1)-12)<1e-9, "legge manopole");
    std::printf(fails ? "\n%d TEST FALLITI\n" : "\nTUTTI I TEST OK\n", fails);
    return fails ? 1 : 0;
}
