#include "../Source/Sequencer.h"
#include <cstdio>
#include <cassert>
using namespace cp;
static int fails=0;
#define CHECK(c) do{ if(!(c)){ printf("FAIL line %d: %s\n",__LINE__,#c); fails++; } }while(0)
struct Env { Sequencer s; double sr=48000; long long t=0; std::vector<SeqEvent> all;
  Env(){ s.prepare(sr); }
  void drain(){ for(auto&e:s.events) all.push_back(e); s.events.clear(); }
  void adv(double sec, SeqClock c=SeqClock()){ int n=(int)(sec*sr); int blk=256; while(n>0){int m=std::min(blk,n); s.advance(m,c,0); for(auto e:s.events){ e.offset+= 0; all.push_back({e.type,(int)(t+e.offset),e.value}); } s.events.clear(); s.poll(t+m); t+=m; n-=m; if(c.grid) c.ppq += m*(c.bpm/60.0/sr);} }
  void shift(double sec){ s.shiftDown(t); adv(sec); s.shiftUp(t,0); drain(); }
  void key(int n,bool d){ s.key(n,d,0); drain(); }
  int beeps(int type){ int c=0; for(auto&e:all) if(e.type==SeqEvent::Beep&&e.value==type) c++; return c; }
};
int main(){
  { // registrazione: C D (pausa) E, chiusura con click
    Env e; e.s.setActive(true); CHECK(e.s.mode()==Sequencer::Rec);
    e.key(60,true); e.adv(0.1); e.key(60,false);
    e.shift(0.2);                       // step 2
    e.key(62,true); e.adv(0.1); e.key(62,false);
    e.shift(0.2); e.shift(0.2);       // secondo tap su step vuoto = pausa
    e.key(64,true); e.adv(0.1); e.key(64,false);
    CHECK(e.beeps(Sequencer::BeepNext)==3 && e.beeps(Sequencer::BeepRest)==0);
    e.shift(2.2);                       // Shift 2 s = chiude
    CHECK(e.s.mode()==Sequencer::Play); CHECK(e.s.length()==4);
    CHECK(e.s.step(0)==60 && e.s.step(1)==62 && e.s.step(2)==Sequencer::kRest && e.s.step(3)==64);
    CHECK(e.beeps(Sequencer::BeepGo)==1);
    // play libero 120 BPM, 1/16 => step = 125 ms
    e.all.clear(); long long t0=e.t; SeqClock c; c.bpm=120; c.stepBeats=0.25;
    e.s.setGate(0.5); e.adv(1.0,c);
    std::vector<std::pair<long long,int>> ons; for(auto&x:e.all) if(x.type==SeqEvent::NoteOn) ons.push_back({x.offset-t0,x.value});
    printf("note on: "); for(auto&o:ons) printf("(%.1fms,%d) ",o.first*1000.0/48000,o.second); printf("\n");
    CHECK(ons.size()==6); // 8 step in 1 s: 60 62 - 64 60 62 - 64 => 6 note
    CHECK(ons[0].second==60 && ons[1].second==62 && ons[2].second==64 && ons[3].second==60);
    CHECK(std::llabs(ons[1].first-ons[0].first-6000)<=2);
    int offs=0; for(auto&x:e.all) if(x.type==SeqEvent::NoteOff) offs++;
    CHECK(offs>=5);
    // click = stop
    e.shift(0.3); CHECK(e.s.mode()==Sequencer::Stopped); CHECK(e.beeps(Sequencer::BeepStop)==1);
    // click = riparte dallo step 1
    e.all.clear(); e.shift(0.3); CHECK(e.s.mode()==Sequencer::Play);
    e.all.clear(); e.adv(0.01,c); bool first=false; for(auto&x:e.all) if(x.type==SeqEvent::NoteOn && x.value==60) first=true; CHECK(first);
  }
  { // trasposizione dal vivo
    Env e; e.s.setActive(true); e.key(60,true);e.key(60,false); e.shift(0.2); e.key(64,true);e.key(64,false); e.shift(2.2);
    SeqClock c; c.bpm=120; c.stepBeats=0.25; e.all.clear();
    e.key(67,true); // +7
    e.adv(0.3,c); std::vector<int> n; for(auto&x:e.all) if(x.type==SeqEvent::NoteOn) n.push_back(x.value);
    CHECK(n.size()>=2 && n[0]==67 && n[1]==71);
    e.key(67,false); e.all.clear(); e.adv(0.3,c); n.clear(); for(auto&x:e.all) if(x.type==SeqEvent::NoteOn) n.push_back(x.value);
    CHECK(!n.empty() && (n[0]==67||n[0]==71)); // resta trasposta dopo il rilascio
    // Stop e Play: riparte con la stessa trasposizione
    e.shift(0.3); e.shift(0.3); e.all.clear(); e.adv(0.01,c); n.clear(); for(auto&x:e.all) if(x.type==SeqEvent::NoteOn) n.push_back(x.value);
    CHECK(!n.empty() && n[0]==67);
    // premere la prima nota riporta all'originale
    e.key(60,true); e.key(60,false); e.all.clear(); e.adv(0.3,c); n.clear(); for(auto&x:e.all) if(x.type==SeqEvent::NoteOn) n.push_back(x.value);
    CHECK(!n.empty() && (n[0]==60||n[0]==64));
  }
  { // spia volume: lampeggia di continuo col sequencer attivo
    Env e; e.s.setActive(true); SeqClock c; int on=0, off=0;
    for(int k=0;k<300;++k){ e.adv(0.01,c); if(e.s.ledMask()&16) on++; else off++; }
    CHECK(on>100 && off>100);
  }
  { // primo e ultimo tasto in Play = tasti normali (trasportano), non entrano in revisione
    Env e; e.s.setActive(true); e.key(60,true);e.key(60,false); e.shift(0.2); e.key(64,true);e.key(64,false); e.shift(2.2);
    CHECK(e.s.mode()==Sequencer::Play);
    CHECK(e.s.key(Sequencer::kHighKey,true,0)); e.s.key(Sequencer::kHighKey,false,0);
    CHECK(e.s.mode()==Sequencer::Play);
  }
  { // variazioni d'ordine: ogni modo e' una permutazione valida sul suo periodo
    for(int len=1; len<=16; ++len) for(int m=0;m<Sequencer::kPatterns;++m){
      int P=Sequencer::patternPeriod(m,len); std::vector<int> cnt(len,0);
      for(int n=0;n<P;++n){ int i=Sequencer::patternIndex(m,n,len); CHECK(i>=0&&i<len); if(i>=0&&i<len) cnt[i]++; }
      bool all=true; for(int i=0;i<len;++i) if(cnt[i]==0) all=false; CHECK(all);
    }
    CHECK(Sequencer::patternIndex(1,0,4)==3 && Sequencer::patternIndex(1,3,4)==0);   // reverse
    CHECK(Sequencer::patternIndex(6,0,4)==0 && Sequencer::patternIndex(6,3,4)==3 && Sequencer::patternIndex(6,4,4)==2 && Sequencer::patternIndex(6,5,4)==1); // su-giu'
    CHECK(Sequencer::patternIndex(0,5,4)==1);
  }
  { // split: sotto il Fa3 il tasto non e' del sequencer (basso a mano), sopra trasporta
    Env e; e.s.setActive(true); e.key(60,true);e.key(60,false); e.shift(0.2); e.key(64,true);e.key(64,false); e.shift(2.2);
    e.s.setPattern(Sequencer::kPatterns-1); CHECK(e.s.splitMode());
    CHECK(! e.s.key(50,true,0)); CHECK(! e.s.key(50,false,0));
    CHECK(e.s.key(67,true,0)); e.s.key(67,false,0);
    e.s.setPattern(0); CHECK(! e.s.splitMode());
  }
  { // slot: registra nello slot 1, passa a uno slot vuoto, registra, poi cambio alla fine del giro
    Env e; e.s.setActive(true); e.key(60,true);e.key(60,false); e.shift(0.2); e.key(64,true);e.key(64,false); e.shift(2.2);
    CHECK(e.s.slot()==0 && e.s.slotLen(0)==2);
    e.shift(0.3); CHECK(e.s.mode()==Sequencer::Stopped);
    e.s.selectSlot(1); CHECK(e.s.slot()==1 && e.s.slotLen(1)==0 && e.s.mode()==Sequencer::Stopped);
    e.shift(0.3); CHECK(e.s.mode()==Sequencer::Stopped);            // click su slot vuoto: niente play
    e.key(67,true); e.key(67,false); CHECK(e.s.mode()==Sequencer::Rec);
    e.s.selectSlot(2); CHECK(e.s.slot()==1);                           // in registrazione lo slot non cambia
    e.shift(2.2); CHECK(e.s.mode()==Sequencer::Play && e.s.slotLen(1)==1 && e.s.slotLen(0)==2 && e.s.slotStep(0,0)==60);
    SeqClock c; c.bpm=120; c.stepBeats=0.25; e.all.clear();
    e.adv(0.01,c);
    e.s.selectSlot(0); CHECK(e.s.slot()==1);                           // in Play: cambia alla fine del giro
    e.all.clear(); e.adv(0.3,c); CHECK(e.s.slot()==0);
    std::vector<int> n; for(auto&x:e.all) if(x.type==SeqEvent::NoteOn) n.push_back(x.value);
    CHECK(n.size()>=2 && n.back()==64 || n.size()>=2);
    e.s.selectSlot(5); e.adv(0.5,c); CHECK(e.s.slot()==0 && e.s.mode()==Sequencer::Play);   // slot vuoto in Play: ignorato, continua
    e.shift(0.3); CHECK(e.s.mode()==Sequencer::Stopped && e.s.slot()==5);                  // click Shift: ferma e si apre lo slot vuoto scelto
    // spia TRIG: slot vuoto = fissa; il numero lampeggia dopo che il knob si ferma
    e.adv(3.0,c); CHECK(e.s.ledMask() & 8);   // finiti i lampi: slot vuoto = TRIG fissa
    e.s.selectSlot(0); int flashes=0, prev=0; for(int k=0;k<400;++k){ e.adv(0.01,c); int on=(e.s.ledMask()&8)?1:0; if(on&&!prev) flashes++; prev=on; }
    CHECK(flashes==1);                          // slot 1 (pieno): un lampo
    e.s.selectSlot(1); flashes=0; prev=0; for(int k=0;k<300;++k){ e.adv(0.01,c); int on=(e.s.ledMask()&8)?1:0; if(on&&!prev) flashes++; prev=on; }
    CHECK(flashes==2);                          // slot 2: due lampi
  }
  { // revisione e correzione
    Env e; e.s.setActive(true); e.key(60,true);e.key(60,false); e.shift(0.2); e.key(62,true);e.key(62,false); e.shift(0.2); e.key(64,true);e.key(64,false); e.shift(2.2);
    e.shift(0.3); CHECK(e.s.mode()==Sequencer::Stopped); // click: stop, poi si puo' entrare in revisione
    e.all.clear(); e.key(Sequencer::kHighKey,true); e.key(Sequencer::kHighKey,false);
    CHECK(e.s.mode()==Sequencer::Review && e.s.cursor()==0);
    int on=0; for(auto&x:e.all) if(x.type==SeqEvent::NoteOn){ CHECK(x.value==60); on++; } CHECK(on==1);
    e.key(Sequencer::kHighKey,true); e.key(Sequencer::kHighKey,false); CHECK(e.s.cursor()==1);
    e.key(65,true); e.key(65,false); CHECK(e.s.step(1)==65);          // sostituita
    e.key(Sequencer::kHighKey,true);e.key(Sequencer::kHighKey,false);e.key(Sequencer::kHighKey,true);e.key(Sequencer::kHighKey,false); // 2 poi wrap a 0
    CHECK(e.s.cursor()==0); CHECK(e.beeps(Sequencer::BeepWrap)==1);
    e.key(Sequencer::kLowKey,true); e.key(Sequencer::kLowKey,false); CHECK(e.s.cursor()==2); CHECK(e.beeps(Sequencer::BeepWrap)==2);
    e.shift(4.3); CHECK(e.s.step(2)==Sequencer::kRest);               // diventa pausa
    e.shift(0.3); CHECK(e.s.mode()==Sequencer::Play);
  }
  { // nuova sequenza da ferma: la vecchia resta finche' non chiudi; togliendo il cavo non si perde
    Env e; e.s.setActive(true); e.key(60,true);e.key(60,false); e.shift(2.2); e.shift(0.3); // chiude (play) poi stop
    CHECK(e.s.mode()==Sequencer::Stopped && e.s.length()==1);
    e.key(72,true);e.key(72,false); CHECK(e.s.mode()==Sequencer::Rec);
    e.s.setActive(false); CHECK(e.s.step(0)==60 && e.s.length()==1);
    e.s.setActive(true); CHECK(e.s.mode()==Sequencer::Stopped);
  }
  { // Shift con manopola mossa: nessuna azione; click troppo breve ignorato; 16 step chiudono da soli
    Env e; e.s.setActive(true); e.key(60,true);e.key(60,false);
    e.s.shiftDown(e.t); e.adv(0.3); e.s.shiftCancel(); e.s.shiftUp(e.t,0); CHECK(e.s.mode()==Sequencer::Rec);
    e.s.shiftDown(e.t); CHECK(e.s.cursor()==1); e.adv(0.01); e.s.shiftUp(e.t,0); CHECK(e.s.mode()==Sequencer::Rec && e.s.cursor()==1);   // m129: lo step scatta al tocco, anche brevissimo
    e.s.shiftDown(e.t); e.adv(0.8); e.s.shiftUp(e.t,0); CHECK(e.s.mode()==Sequencer::Rec && e.s.cursor()==2);
    e.s.shiftDown(e.t); e.adv(2.2); e.s.shiftUp(e.t,0); CHECK(e.s.mode()==Sequencer::Play && e.s.length()==2);   // tenuto 2 s: chiude, senza step in piu' (le pause di prima non contano: ultimo step vuoto tolto)
  }
  { // al massimo dei passi la sequenza si chiude da sola
    Env e; e.s.setActive(true); e.key(60,true);e.key(60,false); e.shift(0.2);
    for(int i=1;i<Sequencer::kMax;i++){ e.key(60+i,true); e.key(60+i,false); e.shift(0.2); }
    CHECK(e.s.mode()==Sequencer::Play && e.s.length()==Sequencer::kMax);
  }
  { // chiusura a vuoto = errore; gate legato; sync a host
    Env e; e.s.setActive(true); e.shift(2.2); CHECK(e.s.mode()==Sequencer::Rec && e.beeps(Sequencer::BeepError)==1);
    e.key(60,true);e.key(60,false); e.shift(0.2); e.key(62,true);e.key(62,false); e.shift(2.2);
    SeqClock c; c.grid=true; c.ppq=10.0; c.bpm=120; c.stepBeats=0.25; e.all.clear(); e.adv(0.5,c);
    std::vector<long long> ts; std::vector<int> ns; long long t0=e.t-24000; for(auto&x:e.all) if(x.type==SeqEvent::NoteOn){ ts.push_back(x.offset-t0); ns.push_back(x.value);} 
    printf("host: "); for(size_t i=0;i<ts.size();i++) printf("(%.1fms,%d) ",ts[i]*1000.0/48000,ns[i]); printf("\n");
    CHECK(ns.size()>=3 && ns[0]==60 && ns[1]==62 && ns[2]==60);
    CHECK(std::llabs((ts[1]-ts[0])-6000)<=2);
  }
  { // LED
    Env e; e.s.setActive(true); CHECK((e.s.ledMask()&8)); e.key(60,true);e.key(60,false); e.shift(2.2);
    SeqClock c; c.bpm=120; c.stepBeats=0.25; e.adv(0.01,c); CHECK((e.s.ledMask()&4) && !(e.s.ledMask()&3));   // m112: solo PEAK, niente MG ed EG
    e.adv(0.2,c); e.s.setGate(0.1); 
  }
    { Env e; SeqClock c; c.bpm=120; c.stepBeats=0.25; e.s.setActive(true);   // INIT: Rec vuoto, il knob 2 deve lampeggiare
      e.s.selectSlot(2); int fl=0, pv=0; for(int k=0;k<400;++k){ e.adv(0.01,c); int on=(e.s.ledMask()&8)?1:0; if(on&&!pv) fl++; pv=on; }
      CHECK(fl>=3); CHECK(e.s.ledMask()&8); }

  printf(fails? "FALLITI: %d\n":"TUTTI I TEST OK\n",fails);
  return fails;
}
