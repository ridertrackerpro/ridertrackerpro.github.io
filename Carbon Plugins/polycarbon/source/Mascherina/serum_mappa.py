import re
from PIL import Image, ImageDraw, ImageFont
src = open('../Source/SerumMap.h', encoding='utf-8').read()
rows = [(int(a), int(b), c, d) for a, b, c, d in re.findall(r'\{\s*(\d+),\s*(\d+),\s*"([^"]*)",\s*"([^"]*)"\s*\}', src)]
F = lambda s, b=False: ImageFont.truetype('C:/Windows/Fonts/arialbd.ttf' if b else 'C:/Windows/Fonts/arial.ttf', s)
W, rh = 2000, 56
H = 230 + rh * len(rows) + 170
im = Image.new('RGB', (W, H), 'white'); d = ImageDraw.Draw(im)
d.text((40, 24), 'PAGINA SERUM (jack LPF MG): manopole del Korg -> Serum 2', font=F(44, True), fill='black')
d.text((40, 90), 'Ogni manopola manda un CC sul canale scelto in MIDI OUT > SERUM PAGE. In Ableton: tasto MIDI, muovi la manopola, clicca il parametro.', font=F(26), fill=(70, 70, 70))
cols = [40, 520, 760, 1060]
for x, t in zip(cols, ['MANOPOLA KORG', 'CC KORG', 'CC USCITA', 'PARAMETRO SERUM 2']):
    d.text((x, 160), t, font=F(28, True), fill='black')
y = 210
for i, (k, o, kn, sn) in enumerate(rows):
    if i % 2 == 0: d.rectangle([30, y - 4, W - 30, y + rh - 8], fill=(238, 242, 248))
    d.text((cols[0], y + 6), kn, font=F(28, True), fill='black')
    d.text((cols[1], y + 6), str(k), font=F(28), fill=(90, 90, 90))
    d.text((cols[2], y + 6), str(o), font=F(28, True), fill=(190, 80, 0))
    d.text((cols[3], y + 6), sn, font=F(28), fill='black')
    y += rh
y += 20
d.text((40, y), 'Le ESP 1-4 (note, ritmo, divisione, gate) restano della pagina e non mandano CC. EG1 = ENV 2 (modulazione), EG2 = ENV 1 (volume).', font=F(26), fill=(70, 70, 70))
d.text((40, y + 40), 'Con Shift premuto i CC sono gli stessi (le manopole doppie VCO1/VCO2 non si distinguono su Serum).', font=F(26), fill=(70, 70, 70))
im.crop((0, 0, W, y + 100)).save('SERUM_MAPPA_CC.png')
print(len(rows))
