#!/usr/bin/env python3
"""Feeds simulated pulses to the Nuclear Data ND4410 analyser emulated in MAME and checks the spectrum
it acquires.

naisim writes 60 s of pulses to a file, which goes to the signal input of the emulated ND560 ADC
(-sig file). The analyser runs in DMA increment mode with 2048 channels of two words. With the ADC's
default settings (gain 4096, no discriminators) and 8 V at 2.048 MeV a channel is 0.5 keV; addresses
above 2047 fold back. Each channel must hold the pulses of the file that belong in it, less those
that came while the ADC was busy (6 + 0.02 N microseconds and the transfer).

    python3 tests/nd4410.py ~/mame-nd812/nd812d
"""
import math
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
NAISIM = os.path.join(HERE, '..', 'naisim')

TWLDK, TWIO = 0o510, 0o740
LOOP = [0o1400, 0o6101]
SECONDS = 60

bad = 0


def check(what, ok, shown):
    global bad
    if not ok:
        bad += 1
    print(('ok  ' if ok else 'BAD ') + what + ': ' + shown)


os.chdir(HERE)
mame = sys.argv[1]
mem = [0] * 16384
for i, w in enumerate([TWLDK, 0o300, TWIO, 0o2024] + LOOP):
    mem[0o200 + i] = w
mem[0o300] = 0o2040
with open('nd4410.bin', 'wb') as f:
    for w in mem:
        f.write(bytes([w >> 8, w & 0xff]))

for name, peaks in (('Cs-137', (661.657,)), ('Na-22', (511.0,)), ('Co-57', (122.06,))):
    pulses = name + '.txt'
    with open(pulses, 'w') as f:
        subprocess.run([NAISIM, '--source', name, '--seconds', str(SECONDS)], check=True, stdout=f)
    want = [0] * 2048
    for line in open(pulses):
        if not line.startswith('#'):
            want[math.floor(float(line.split()[1]) / 8 * 4096) & 2047] += 1

    env = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='dummy', RUNTIME=str(SECONDS + 1))
    subprocess.run([mame, 'nd4410', '-sig', pulses, '-autoboot_script', 'nd4410.lua', '-video', 'none', '-sound', 'none',
                    '-skip_gameinfo', '-nothrottle', '-seconds_to_run', '600'], env=env, stdout=subprocess.DEVNULL,
                   stderr=subprocess.DEVNULL)
    result = [int(l, 8) for l in open('nd4410.result')]
    got = [result[0o10000 + 2 * c] + 4096 * result[0o10001 + 2 * c] for c in range(2048)]

    over = [c for c in range(2048) if got[c] > want[c]]
    check(name + ': no channel has more than the file gives', not over, f'{len(over)} channels')
    check(name + ': counts', 0.93 * sum(want) < sum(got) <= sum(want), f'{sum(got)} of {sum(want)} pulses')
    for peak in peaks:
        channel = int(peak / 0.5)
        window = range(channel - 80, channel + 80)
        top = max(window, key=lambda c: sum(got[c - 10:c + 11]))
        check(f'{name}: peak of {peak} keV', abs(top - channel) <= 12, f'channel {top}, want {channel}')

print('failures', bad)
sys.exit(1 if bad else 0)
