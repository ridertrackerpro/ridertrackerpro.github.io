# Genera la mascherina in mm (SVG + DXF) e lo schema piatto numerato.
# Uso: python genera.py MM_PER_PX D_POT D_JACK D_LED
#  MM_PER_PX = scala (mm reali per ogni pixel del disegno a 2000 px); si ricava da una distanza misurata sul pannello
#  D_POT = diametro foro potenziometro (albero + 0.3), D_JACK = diametro foro jack (ghiera + gioco), D_LED = foro led
import sys
exec(open('fori.py').read())
s=float(sys.argv[1]) if len(sys.argv)>1 else 0.2; dp=float(sys.argv[2]) if len(sys.argv)>2 else 6.3; dj=float(sys.argv[3]) if len(sys.argv)>3 else 10.0; dl=float(sys.argv[4]) if len(sys.argv)>4 else 3.0
X0,Y0,X1,Y1=18,44,1937,868          # cornice del pannello nel disegno (px)
W,H=(X1-X0)*s,(Y1-Y0)*s
def mm(x,y): return ((x-X0)*s,(y-Y0)*s)
dia={'P':dp,'J':dj,'L':dl,'S':0}
out=[f'<svg xmlns="http://www.w3.org/2000/svg" width="{W:.1f}mm" height="{H:.1f}mm" viewBox="0 0 {W:.2f} {H:.2f}" font-family="Arial">',f'<rect x="0" y="0" width="{W:.2f}" height="{H:.2f}" fill="none" stroke="black" stroke-width="0.3"/>']
for i,(t,n,x,y) in enumerate(F,1):
    cx,cy=mm(x,y)
    if t=='S': out.append(f'<rect x="{cx-8:.2f}" y="{cy-4:.2f}" width="16" height="8" fill="none" stroke="#f80" stroke-width="0.2"/>'); continue
    out.append(f'<circle cx="{cx:.2f}" cy="{cy:.2f}" r="{dia[t]/2:.2f}" fill="none" stroke="{"red" if t=="P" else "blue" if t=="J" else "green"}" stroke-width="0.2"/>')
    out.append(f'<text x="{cx:.2f}" y="{cy+dia[t]/2+3:.2f}" font-size="2.2" text-anchor="middle">{i}</text>')
out.append('</svg>'); open('mascherina_fori.svg','w',encoding='utf-8').write('\n'.join(out))
d=['0\nSECTION\n2\nENTITIES']
d.append(f'0\nLWPOLYLINE\n8\nBORDO\n90\n4\n70\n1\n10\n0\n20\n0\n10\n{W:.3f}\n20\n0\n10\n{W:.3f}\n20\n{-H:.3f}\n10\n0\n20\n{-H:.3f}')
for t,n,x,y in F:
    if t=='S': continue
    cx,cy=mm(x,y); d.append(f'0\nCIRCLE\n8\nFORI\n10\n{cx:.3f}\n20\n{-cy:.3f}\n40\n{dia[t]/2:.3f}')
d.append('0\nENDSEC\n0\nEOF'); open('mascherina_fori.dxf','w').write('\n'.join(d))
with open('elenco_fori.csv','w',encoding='utf-8') as f:
    f.write('n;tipo;nome;x_px;y_px;x_mm;y_mm;diametro_mm\n')
    for i,(t,n,x,y) in enumerate(F,1): cx,cy=mm(x,y); f.write(f'{i};{t};{n};{x};{y};{cx:.1f};{cy:.1f};{dia[t]}\n')
print(f'pannello {W:.1f} x {H:.1f} mm, {len(F)} elementi')
