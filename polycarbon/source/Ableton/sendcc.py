import sys, time, mido
cc = int(sys.argv[1])
name = [n for n in mido.get_output_names() if 'loopMIDI' in n][0]
with mido.open_output(name) as o:
    for v in (40, 80, 40):
        o.send(mido.Message('control_change', channel=0, control=cc, value=v))
        time.sleep(0.15)
print('ok', name, cc)
