# Proposta etichette: colore = pagina a cui appartiene la funzione. Genera ETICHETTE_1..3.png
from PIL import Image, ImageDraw, ImageFont
from fori import F
from rett import R

FB = "C:/Windows/Fonts/arialbd.ttf"
FR = "C:/Windows/Fonts/arial.ttf"
def font(sz, bold=False): return ImageFont.truetype(FB if bold else FR, sz)

# colori per pagina
C = {
 "HOME":  (224,168,0),    "ARP":  (28,106,196),  "SEQ":  (46,158,79),  "FREE": (142,79,198),
 "LOOP":  (198,44,44),    "BASSO":(240,127,29),  "DRUMS":(18,166,166), "SUB":  (139,90,43),
 "FX":    (196,44,140),   "MOD":  (88,102,120),  "SUONO":(60,60,60),   "LIBERO":(170,170,170),
}
BIANCO=(255,255,255); NERO=(20,20,20)
def lum(c):
    f=lambda v:(v/255/12.92) if v/255<=0.03928 else (((v/255)+0.055)/1.055)**2.4
    return 0.2126*f(c[0])+0.7152*f(c[1])+0.0722*f(c[2])
def contrasto(a,b):
    la,lb=sorted((lum(a),lum(b)),reverse=True); return (la+0.05)/(lb+0.05)
def txt_col(bg): return NERO if contrasto(bg,NERO)>=contrasto(bg,BIANCO) else BIANCO
# colori delle SEZIONI del pannello (pastello, per funzione del synth) - volutamente diversi dai colori pagina
SEZ={"VCO 1":(168,216,242),"VCO 2":(168,216,242),"PORTAMENTO":(130,196,232),"MASTER TUNE":(130,196,232),
     "VCO MIXER":(246,230,150),"HPF":(176,226,178),"LPF":(176,226,178),
     "FREQ MOD":(218,204,240),"HPF MOD":(218,204,240),"LPF MOD":(218,204,240),
     "VCA":(226,222,214),"MG":(246,200,218),"EG 1":(247,206,166),"EG 2":(247,206,166),
     "ZONA PATCH":(230,232,236),"EXTERNAL SIGNAL PROCESSOR":(196,226,222)}

def centered(d, xy, s, f, fill):
    w = d.textlength(s, font=f); d.text((xy[0]-w/2, xy[1]), s, font=f, fill=fill)

def tag(d, cx, y, s, col, f, outline=False):
    w = d.textlength(s, font=f) + 14; h = f.size + 8
    if outline:
        d.rounded_rectangle([cx-w/2, y, cx+w/2, y+h], 6, fill=BIANCO, outline=col, width=3)
        d.text((cx-w/2+7, y+3), s, font=f, fill=col)
    else:
        d.rounded_rectangle([cx-w/2, y, cx+w/2, y+h], 6, fill=col, outline=NERO, width=2)
        d.text((cx-w/2+7, y+3), s, font=f, fill=txt_col(col))
    return h

def wrap2(s, n=10):
    if len(s) <= n or " " not in s: return [s]
    parts = s.split(" "); best=None
    for i in range(1,len(parts)):
        a=" ".join(parts[:i]); b=" ".join(parts[i:])
        sc=max(len(a),len(b))
        if best is None or sc<best[0]: best=(sc,a,b)
    return [best[1],best[2]]

# ---------- FOGLIO 2: pannello ----------
HOME_MIX = {"PORTAMENTO TIME":("ARP","MIX ARP"),"MASTER TUNE":("SEQ","MIX SEQ"),"FM EG1/EXT":("FREE","MIX FREE"),
            "HPF EG2/EXT":("LOOP","MIX LOOP"),"LPF EG2/EXT":("BASSO","MIX BASSO"),"MG FREQUENCY":("SUB","MIX SUB"),
            "EG1 RELEASE":("DRUMS","MIX DRUMS")}

def pannello():
    s=1.5; ox,oy=60-18*s,170-44*s
    W,H=3030,2200
    im=Image.new("RGB",(W,H),BIANCO); d=ImageDraw.Draw(im)
    d.text((60,30),"PROPOSTA ETICHETTE - PANNELLO COLORATO (foglio 2 di 3)",font=font(52,True),fill=NERO)
    d.text((60,100),"Sfondo pastello = sezione del synth. Riquadri/cerchi saturi = pagina PolyCarbon (HOME, ARP, SEQ...). Cerchio bianco = controllo normale del suono.",font=font(26),fill=(80,80,80))
    P=lambda x,y:(x*s+ox,y*s+oy)
    # cornice e sezioni
    d.rounded_rectangle([*P(18,44),*P(1937,868)],14,fill=(28,28,30))
    for t,n,x1,y1,x2,y2 in R:
        a,b=P(x1,y1),P(x2,y2)
        if t=="SEZ":
            d.rounded_rectangle([a[0]+3,a[1]+3,b[0]-3,b[1]-3],12,fill=SEZ[n])
            tf=font(22,True); w=d.textlength(n,font=tf)
            d.text(((a[0]+b[0])/2-w/2,a[1]+10),n,font=tf,fill=NERO)
        else:
            d.rectangle([*a,*b],fill=(250,250,250),outline=(120,120,120),width=2)
    num=0
    for t,n,x,y in F:
        num+=1; cx,cy=P(x,y)
        if t=="P":
            r=24; col=C["SUONO"]; fill=BIANCO
            lines=wrap2(n); lab=None
            if n in HOME_MIX: pg,txt=HOME_MIX[n]; fill=C[pg]; col=C[pg]; lab=(txt,C[pg],False,"HOME: ")
            elif n=="LPF CUTOFF": fill=C["HOME"]; col=C["HOME"]; lab=("SCENA 1-10",C["HOME"],False,"HOME: ")
            elif n=="EG2 RELEASE": col=C["HOME"]; lab=("libera",C["HOME"],True,"HOME: ")
            elif n=="EG2 HOLD": fill=NERO; col=NERO; lab=("VALUE",NERO,False,"")
            elif n=="VOLUME": col=NERO; lab=("VOLUME",NERO,True,"")
            elif n=="ESP THRESHOLD": fill=C["HOME"]; col=C["HOME"]; lab=("TEMPO",C["HOME"],False,"SEMPRE: "); lines=["ESP 5"]
            elif n.startswith("ESP"):
                k={"ESP SIGNAL LEVEL":1,"ESP LOW CUT":2,"ESP HIGH CUT":3,"ESP CV ADJUST":4}[n]; lines=["ESP %d"%k]
                # anello a spicchi: una fetta per pagina
                cols=[C["ARP"],C["SEQ"],C["BASSO"],C["DRUMS"],C["HOME"]]
                for i,cc in enumerate(cols):
                    d.pieslice([cx-r-6,cy-r-6,cx+r+6,cy+r+6],-90+i*72,-90+(i+1)*72,fill=cc)
                lab=("vedi tabella",(90,90,90),True,"")
            d.ellipse([cx-r-2,cy-r-2,cx+r+2,cy+r+2],fill=NERO); d.ellipse([cx-r,cy-r,cx+r,cy+r],fill=fill,outline=(col if col!=C['SUONO'] else (60,60,60)),width=4)
            d.text((cx-d.textlength(str(num),font=font(15,True))/2,cy-8),str(num),font=font(15,True),fill=txt_col(fill))
            yy=cy+r+8
            if n.startswith("ESP") and n!="ESP THRESHOLD": yy+=6
            for ln in lines:
                centered(d,(cx,yy),ln,font(21,True),NERO); yy+=25
            if lab:
                pre,col2=lab[3],lab[1]
                tx=pre+lab[0]
                yy+=2; tag(d,cx,yy,tx,col2,font(18,True),outline=lab[2])
        elif t=="J":
            r=15
            d.ellipse([cx-r,cy-r,cx+r,cy+r],fill=(255,255,255),outline=NERO,width=3)
            centered(d,(cx,cy-9),str(num),font(16,True),NERO)
            centered(d,(cx,cy+r+3),n,font(14,True),(60,60,60))
        else:
            r=9; d.ellipse([cx-r,cy-r,cx+r,cy+r],fill=(255,210,70),outline=(120,90,0),width=2)
            centered(d,(cx,cy+r+3),n.replace("LED ",""),font(14),(120,120,120))
    # legenda piccola
    y0=int(oy+870*s)+30
    d.text((60,y0),"Numero dentro il cerchio = numero del foro nei FOGLI 1-3 delle misure. I jack sono solo numerati qui: i loro adesivi sono nel foglio 3.",font=font(24),fill=(80,80,80))
    # tabella ESP
    y0+=55
    d.text((60,y0),"ESP 1-4: cosa fa ogni manopola in ogni pagina (anello a spicchi sulla manopola = cambia con la pagina; ESP 5 = TEMPO sempre)",font=font(28,True),fill=NERO)
    y0+=50
    heads=["PAGINA","ESP 1","ESP 2","ESP 3","ESP 4"]
    rows=[("HOME","HOME","SIDECHAIN soglia","libera","libera","libera"),
          ("ARP","ARP","TIPO arpeggio","OTTAVE","ORDINE note","LUNGHEZZA"),
          ("SEQ","SEQ","VARIAZIONE (ultima = arp)","SLOT 1-8","VELOCITA' step","GATE (durata)"),
          ("BASSO","BASSO (RING) / SERUM (LPF MG)","NOTE (9 disegni)","RITMO (8)","DIV (cont,1/4,1/8,1/16)","GATE (durata)"),
          ("DRUMS","DRUMS","KIT (808,909,606,CR78,SAMPLER)","niente","niente","niente"),
          ("FREE","FREE / LIVE LOOP","come ARP (non verificato)","","","")]
    cw=[300,520,520,520,520]; x=60
    xs=[60];
    for w in cw: xs.append(xs[-1]+w)
    rh=58
    for i,h in enumerate(heads):
        d.rectangle([xs[i],y0,xs[i+1],y0+rh],fill=(50,50,50),outline=BIANCO,width=2)
        d.text((xs[i]+12,y0+14),h,font=font(28,True),fill=BIANCO)
    for ri,row in enumerate(rows):
        yy=y0+rh*(ri+1); colp=C[row[0]]
        for i,cell in enumerate(row[1:]):
            fillc=colp if i==0 else tuple(int(v*0.18+255*0.82) for v in colp)
            d.rectangle([xs[i],yy,xs[i+1],yy+rh],fill=fillc,outline=BIANCO,width=2)
            d.text((xs[i]+12,yy+15),cell,font=font(26,i==0),fill=txt_col(fillc) if i==0 else NERO)
    im=im.crop((0,0,W,y0+rh*7+40)); im.save("ETICHETTE_2_pannello.png")

# ---------- FOGLIO 3: adesivi jack ----------
def jack():
    W=3000
    GR=[("PAGINE  (scelgono dove stai suonando)",[("ARP","ARP","arpeggiatore"),("SEQ","SEQ","sequencer"),("ARP","SPLIT","basso a mano + ARP/SEQ"),
         ("LOOP","LIVE LOOP","looper a strati"),("FREE","FREE","note libere sul giro"),("BASSO","RING","pagina BASSO"),("BASSO","LPF MG","pagina SERUM (MIDI)"),("DRUMS","DRUMS","batteria, kit con ESP 1"),("HOME","HOME","torna alla regia")]),
        ("MODIFICATORI  (valgono per la pagina in cui li inserisci)",[("MOD","HOLD","tiene le note"),("MOD","OCT","trasposizione"),("SUB","SUB","sub basso"),
         ("MOD","UNISON","voci unite"),("MOD","DETUNE","voci scordate"),("MOD","KICK LFO","KICK LFO"),("MOD","WIDER","allarga stereo"),("MOD","BOTH","BOTH"),
         ("MOD","PING PONG","PING PONG"),("MOD","WHITE","rumore bianco"),("MOD","FOLLOW","tolto dal m199")]),
        ("EFFETTI  (regola la quantita' con VALUE; valgono per la pagina in cui li inserisci)",[("FX","REV","riverbero"),("FX","REV L","riverbero lungo"),("FX","REV DARK","riverbero scuro"),("FX","REV FREEZE","congela riverbero"),
         ("FX","DLY","delay"),("FX","DLY TIME","divisione delay"),("FX","DLY FB","feedback delay"),("FX","DLY DARK","delay scuro"),("FX","DLY FREEZE","congela delay"),
         ("FX","DRIVE","distorsione"),("FX","DRIVE TONE","tono distorsione"),("FX","DRIVE MIX","mix distorsione"),("FX","SAT","saturazione"),("FX","EFX D/W","dry/wet effetti")]),
        ("LIBERI  (non fanno niente, ma fanno uscire dal live loop)",[("LIBERO","HPF MG","libero")])]
    cw,ch,gap=440,150,22; cols=6
    y=170; items=[]
    for title,lst in GR:
        rows=(len(lst)+cols-1)//cols; items.append((y,title,lst)); y+=60+rows*(ch+gap)+30
    H=y+120
    im=Image.new("RGB",(W,H),BIANCO); d=ImageDraw.Draw(im)
    d.text((60,30),"PROPOSTA ADESIVI JACK (foglio 3 di 3)",font=font(52,True),fill=NERO)
    d.text((60,100),"Ogni adesivo = nome PolyCarbon (quello gia' scritto sul Korg) su sfondo del colore della sua famiglia/pagina.",font=font(26),fill=(80,80,80))
    for y0,title,lst in items:
        d.text((60,y0),title,font=font(34,True),fill=NERO); y1=y0+60
        for i,(k,nome,desc) in enumerate(lst):
            x=60+(i%cols)*(cw+gap); yy=y1+(i//cols)*(ch+gap); col=C[k]
            if k=="LIBERO":
                d.rounded_rectangle([x,yy,x+cw,yy+ch],14,fill=BIANCO,outline=col,width=4)
                fg=(110,110,110)
            else:
                d.rounded_rectangle([x,yy,x+cw,yy+ch],14,fill=col); fg=txt_col(col)
            if nome=="SPLIT":   # meta' ARP meta' SEQ
                d.rounded_rectangle([x,yy,x+cw,yy+ch],14,fill=C["ARP"]); d.rectangle([x+cw//2,yy,x+cw,yy+ch],fill=C["SEQ"])
                d.rounded_rectangle([x,yy,x+cw,yy+ch],14,outline=NERO,width=1); fg=BIANCO
            if nome=="FOLLOW": d.rounded_rectangle([x,yy,x+cw,yy+ch],14,fill=BIANCO,outline=col,width=4,); fg=(110,110,110)
            centered(d,(x+cw/2,yy+28),nome,font(46,True),fg)
            centered(d,(x+cw/2,yy+(86 if nome=='RING' else 98)),desc,font(26),fg)
            if nome=="RING": centered(d,(x+cw/2,yy+120),"(scritto anche BASSO)",font(20),fg)
    im.save("ETICHETTE_3_jack.png")

# ---------- FOGLIO 1: regole e legenda ----------
def regole():
    W,H=3000,2300
    im=Image.new("RGB",(W,H),BIANCO); d=ImageDraw.Draw(im)
    d.text((60,30),"PROPOSTA ETICHETTE - REGOLE E COLORI (foglio 1 di 3)",font=font(52,True),fill=NERO)
    d.text((60,105),"Una sola regola: il COLORE dice a quale pagina/funzione appartiene. Il NOME e' quello che gia' usiamo.",font=font(30),fill=(70,70,70))
    d.text((60,170),"1. COLORI",font=font(40,True),fill=NERO)
    leg=[("HOME","HOME = regia","mixer, scene, tempo, mute"),("ARP","ARP / SPLIT","arpeggio"),("SEQ","SEQ","sequencer"),("FREE","FREE","note libere"),
         ("LOOP","LIVE LOOP","looper"),("BASSO","BASSO (RING)","basso a tempo"),("SUB","SUB","sub basso"),("DRUMS","DRUMS (WHEEL)","batteria"),
         ("FX","EFFETTI","reverbero, delay, drive, sat"),("MOD","MODIFICATORI","unison, detune, hold..."),("SUONO","SUONO","controlli normali del synth (nome Korg)"),("LIBERO","LIBERO","non fa niente")]
    for i,(k,n,desc) in enumerate(leg):
        x=60+(i%4)*740; y=240+(i//4)*130
        col=C[k]
        if k=="LIBERO": d.rounded_rectangle([x,y,x+700,y+105],14,fill=BIANCO,outline=col,width=4); fg=(110,110,110)
        elif k=="SUONO": d.rounded_rectangle([x,y,x+700,y+105],14,fill=BIANCO,outline=col,width=6); fg=col
        else: d.rounded_rectangle([x,y,x+700,y+105],14,fill=col); fg=txt_col(col)
        d.text((x+20,y+10),n,font=font(38,True),fill=fg); d.text((x+20,y+60),desc,font=font(26),fill=fg)
    y=660
    d.text((60,y),"2. COME SI LEGGE UN'ETICHETTA",font=font(40,True),fill=NERO); y+=70
    for s in ["MANOPOLA DEL SUONO: nome Korg in nero, cerchio bianco con bordo grigio scuro. Vale in tutte le pagine (ogni pagina ha i suoi valori).",
              "FUNZIONE IN HOME: sotto il nome Korg un riquadro con scritto 'HOME: ...' del colore del canale (es. HOME: MIX ARP sulla manopola PORTAMENTO TIME, blu).",
              "ESP 1-4: anello a 5 spicchi (ARP blu, SEQ verde, BASSO arancio, DRUMS azzurro, HOME oro) + la tabellina del foglio 2 incollata sotto.",
              "VALUE = manopola EG2 HOLD, in nero: regola la quantita' dell'ultimo jack con valore inserito.",
              "ADESIVO JACK: nome PolyCarbon su sfondo del colore della famiglia. SPLIT e' mezzo blu mezzo verde (funziona solo in ARP e SEQ)."]:
        d.text((90,y),"- "+s,font=font(30),fill=NERO); y+=52
    y+=30
    d.text((60,y),"3. HOME: I TASTI (non suonano il synth, il pad MIDI e' un'altra cosa)",font=font(40,True),fill=NERO); y+=75
    # tastiera
    names=["C","C#","D","D#","E","F","F#","G","G#","A","A#","B"]
    white=[0,2,4,5,7,9,11]; kw,kh=96,300; x0=60
    def key_color(note):
        if 48<=note<=57: return C["HOME"],"S%d"%(note-47)
        if 60<=note<=66: return [C["ARP"],C["SEQ"],C["FREE"],C["LOOP"],C["BASSO"],C["SUB"],C["DRUMS"]][note-60],["ARP","SEQ","FREE","LOOP","BASSO","SUB","DRUMS"][note-60]
        return None,""
    for octv,base in ((3,48),(4,60)):
        for i,w in enumerate(white):
            note=base+w; x=x0+(octv-3)*7*kw+i*kw
            col,lab=key_color(note); d.rectangle([x,y,x+kw,y+kh],fill=col or (245,245,245),outline=NERO,width=2)
            if col: d.text((x+kw/2-d.textlength(lab,font=font(24,True))/2,y+kh-80),lab,font=font(24,True),fill=txt_col(col))
            d.text((x+8,y+kh-34),names[w]+str(octv),font=font(20),fill=(txt_col(col) if col else (120,120,120)))
        for i,b in enumerate([1,3,6,8,10]):
            note=base+b; pos={1:0.65,3:1.65,6:3.65,8:4.65,10:5.65}[b]; x=x0+(octv-3)*7*kw+pos*kw
            col,lab=key_color(note); d.rectangle([x,y,x+kw*0.62,y+kh*0.6],fill=col or (30,30,30),outline=NERO,width=2)
            if col: d.text((x+3,y+kh*0.6-60),lab,font=font(15,True),fill=txt_col(col))
    d.text((x0+14*kw+40,y+20),"C3-A3 (oro) = SCENA 1-10 (salto a fine giro, senza Shift)",font=font(30,True),fill=NERO)
    d.text((x0+14*kw+40,y+75),"C4-F#4 = MUTE/SMUTE dei 7 canali, nell'ordine del mixer:",font=font(30,True),fill=NERO)
    d.text((x0+14*kw+40,y+120),"ARP  SEQ  FREE  LOOP  BASSO  SUB  DRUMS",font=font(34,True),fill=NERO)
    d.text((x0+14*kw+40,y+180),"Gli altri tasti non fanno niente in HOME.",font=font(28),fill=(90,90,90))
    d.text((x0+14*kw+40,y+225),"Lo stesso colore dei tasti = lo stesso colore del mixer.",font=font(28),fill=(90,90,90))
    y+=kh+60
    d.text((60,y),"4. SHIFT",font=font(40,True),fill=NERO); y+=65
    for s in ["In HOME: Shift breve = conferma la scena scelta con LPF CUTOFF (oro).","Fuori da HOME: com'era (live loop, SEQ, FREE, preset con PORTAMENTO tenuto)."]:
        d.text((90,y),"- "+s,font=font(30),fill=NERO); y+=52
    im.crop((0,0,W,y+40)).save("ETICHETTE_1_regole.png")

if __name__=="__main__":
    regole(); pannello(); jack()


# ---------- FOGLIO 4: zona patch (jack con etichetta stampata sopra il foro) ----------
FAM = {}   # nome adesivo -> chiave colore
for _k,_l in (("ARP",["ARP"]),("SEQ",["SEQ"]),("ARP",["SPLIT"]),("LOOP",["LIVE LOOP"]),("FREE",["FREE"]),("BASSO",["RING","LPF MG"]),("DRUMS",["DRUMS"]),("HOME",["HOME"]),
              ("MOD",["HOLD","OCT","UNISON","DETUNE","KICK LFO","WIDER","BOTH","PING PONG","WHITE","FOLLOW"]),("SUB",["SUB"]),
              ("FX",["REV","REV L","REV DARK","REV FREEZE","DLY","DLY TIME","DLY FB","DLY DARK","DLY FREEZE","DRIVE","DRIVE TONE","DRIVE MIX","SAT","EFX D/W"]),
              ("LIBERO",["HPF MG"])):
    for _n in _l: FAM[_n]=_k

def patch(mapping=None):
    """mapping: {numero foro (37..71): nome adesivo}. Senza mappa mostra solo i numeri."""
    mapping = mapping or {}
    s=2.6; x1,y1,x2,y2=980,47,1937,720; W=int((x2-x1)*s)+120; ph=int((y2-y1)*s)
    im=Image.new("RGB",(W,ph+700),BIANCO); d=ImageDraw.Draw(im)
    d.text((60,20),"ZONA PATCH - jack con la scritta stampata sopra il foro (foglio 4)",font=font(46,True),fill=NERO)
    d.text((60,85),"Famiglie: PAGINE (colore pagina), MODIFICATORI grigio-blu, EFFETTI magenta, LIBERI bianco. I numeri sono quelli dei fori nei FOGLI 1-3.",font=font(26),fill=(80,80,80))
    oy=150; ox=60
    d.rounded_rectangle([ox-20,oy-20,ox+int((x2-x1)*s)+20,oy+ph+20],16,fill=(28,28,30))
    d.rounded_rectangle([ox,oy,ox+int((x2-x1)*s),oy+int((866-582)*s)*0+int((580-47)*s)],14,fill=(230,232,236))
    d.rounded_rectangle([ox,oy+int((582-47)*s),ox+int((x2-x1)*s),oy+ph],14,fill=(196,226,222))
    d.text((ox+int((x2-x1)*s/2)-90,oy+8),"ZONA PATCH",font=font(30,True),fill=NERO)
    d.text((ox+int((x2-x1)*s/2)-200,oy+int((582-47)*s)+8),"EXTERNAL SIGNAL PROCESSOR",font=font(30,True),fill=NERO)
    num=0
    for t,n,x,y in F:
        num+=1
        if t!="J" or not (x>=x1 and y>=y1): continue
        cx=ox+(x-x1)*s; cy=oy+(y-y1)*s; r=20
        d.ellipse([cx-r-3,cy-r-3,cx+r+3,cy+r+3],fill=NERO); d.ellipse([cx-r,cy-r,cx+r,cy+r],fill=BIANCO)
        centered(d,(cx,cy-12),str(num),font(24,True),NERO)
        nome=mapping.get(num)
        if nome:
            k=FAM[nome]; col=C[k]
            f=font(26,True); w=d.textlength(nome,font=f)+22
            if k=="LIBERO": d.rounded_rectangle([cx-w/2,cy-r-52,cx+w/2,cy-r-8],8,fill=BIANCO,outline=(90,90,90),width=3); tc=(90,90,90)
            else: d.rounded_rectangle([cx-w/2,cy-r-52,cx+w/2,cy-r-8],8,fill=col,outline=NERO,width=2); tc=txt_col(col)
            d.text((cx-w/2+11,cy-r-47),nome,font=f,fill=tc)
        else:
            f=font(22); w=d.textlength("?",font=f)+30
            d.rounded_rectangle([cx-w/2,cy-r-48,cx+w/2,cy-r-10],8,fill=(255,255,255),outline=(150,150,150),width=2)
            centered(d,(cx,cy-r-44),"?",f,(150,150,150))
    # elenco adesivi per famiglia (da abbinare ai numeri)
    y=oy+ph+60
    d.text((60,y),"I 35 ADESIVI, PER COLORE:",font=font(32,True),fill=NERO); y+=55
    fams=[("PAGINE",["ARP","SEQ","SPLIT","LIVE LOOP","FREE","RING","LPF MG","DRUMS","HOME"]),("MODIFICATORI",["HOLD","OCT","SUB","UNISON","DETUNE","KICK LFO","WIDER","BOTH","PING PONG","WHITE","FOLLOW"]),
          ("EFFETTI",["REV","REV L","REV DARK","REV FREEZE","DLY","DLY TIME","DLY FB","DLY DARK","DLY FREEZE","DRIVE","DRIVE TONE","DRIVE MIX","SAT","EFX D/W"]),("LIBERI",["HPF MG"])]
    for fam,lst in fams:
        d.text((60,y+6),fam,font=font(26,True),fill=NERO); x=330
        for nome in lst:
            k=FAM[nome]; col=C[k]; f=font(24,True); w=d.textlength(nome,font=f)+22
            if x+w>W-40: x=330; y+=52
            if k=="LIBERO": d.rounded_rectangle([x,y,x+w,y+42],8,fill=BIANCO,outline=(90,90,90),width=3); tc=(90,90,90)
            else: d.rounded_rectangle([x,y,x+w,y+42],8,fill=col,outline=NERO,width=2); tc=txt_col(col)
            d.text((x+11,y+7),nome,font=f,fill=tc); x+=w+12
        y+=70
    im.crop((0,0,W,y+20)).save("ETICHETTE_4_patch.png")
