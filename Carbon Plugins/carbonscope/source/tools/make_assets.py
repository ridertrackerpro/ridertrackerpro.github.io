#!/usr/bin/env python3
"""Genera Resources/panel_clean.png e gli sprite delle manopole dal PNG originale.
Uso: python3 -I make_assets.py <panel_originale.png> <cartella_Resources>
Il pannello pulito ha: area LED + etichette colonne + scala dB a sinistra cancellate
(ridisegnate dal plugin con 12 righe) e le 4 spie in alto (1/2/3/AUTO) cancellate."""
import sys, numpy as np
from PIL import Image
src, out = sys.argv[1], sys.argv[2]
im = Image.open(src).convert('RGB'); a = np.asarray(im).astype(np.float32)
H, W, _ = a.shape
assert (W, H) == (2048, 768)

def med(x0, x1, y0, y1):
    return np.median(a[y0:y1, x0:x1].reshape(-1, 3), axis=0)

# --- area display: gradiente bilineare tra i 4 angoli, campionati subito fuori dalle zone da cancellare
X0, X1, Y0, Y1 = 44, 1533, 152, 678
c00 = med(46, 56, 156, 164)
c10 = med(1522, 1531, 156, 164)
c01 = med(46, 56, 670, 676)
c11 = med(1522, 1531, 670, 676)
for y in range(Y0, Y1):
    ty = (y-Y0)/(Y1-Y0-1)
    left = c00*(1-ty)+c01*ty; right = c10*(1-ty)+c11*ty
    xs = np.linspace(0, 1, X1-X0)[:, None]
    a[y, X0:X1] = left*(1-xs)+right*xs

# --- spie in alto (1, 2, 3 dB, AUTO) e lampada power: dischi di colore pannello locale
for cx, cy in [(1686, 84), (1748, 84), (1811, 84), (1882, 84)]:
    ring = []
    for t in np.linspace(0, 2*np.pi, 48, endpoint=False):
        ring.append(a[int(round(cy+24*np.sin(t))), int(round(cx+24*np.cos(t)))])
    col = np.median(np.array(ring), axis=0)
    yy, xx = np.ogrid[:H, :W]
    m = (xx-cx)**2+(yy-cy)**2 <= 19**2
    a[m] = col

Image.fromarray(np.clip(a, 0, 255).astype(np.uint8)).save(f'{out}/panel_clean.png', optimize=True)

# --- sprite manopole: cerchio r=54 con bordo sfumato, RGBA 128x128
orig = np.asarray(im)
R = 54
centers = {'knob_line': (1670, 246), 'knob_mic': (1869, 246), 'knob_att': (1670, 464), 'knob_sel': (1869, 464)}
for name, (cx, cy) in centers.items():
    patch = orig[cy-64:cy+64, cx-64:cx+64]
    yy, xx = np.mgrid[0:128, 0:128]
    d = np.sqrt((xx-63.5)**2+(yy-63.5)**2)
    alpha = np.clip((R+0.5-d)/1.5, 0, 1)
    rgba = np.dstack([patch, (alpha*255).astype(np.uint8)])
    Image.fromarray(rgba.astype(np.uint8), 'RGBA').save(f'{out}/{name}.png', optimize=True)
print('ok')
