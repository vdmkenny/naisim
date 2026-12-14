#!/usr/bin/env python3
"""Checks the Monte Carlo model of the 3 x 3 inch NaI(Tl) detector.

    python3 tests/detector.py

1. The Klein-Nishina sampler against the formula, integrated numerically.
2. The part of the photons that interacts against the integral of 1 - exp(-mu L) over the cone of
   the crystal's face, with XCOM's coefficients read here from reference/data.
3. The peak-to-total ratio against Heath's measured values (Appendix III, read from the plot).
4. The iodine escape peak against Heath's Fig. 9 (read from the plot).
5. Escape peaks of pair production, and where the peaks of a broadened spectrum fall.
"""
import math
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE, '..')
WORK = os.path.join(ROOT, 'work', 'detector')
BINARY = os.path.join(WORK, 'detector')

RADIUS, LENGTH, DISTANCE = 3.81, 7.62, 10.0
DENSITY, ALUMINIUM_DENSITY, CAN, ABSORBER = 3.667, 2.699, 0.0127, 1.18

# Heath, Appendix III: peak-to-total ratio of a 3 x 3 inch detector, source at 10 cm (MeV, ratio), read to 0.01
PEAK_TO_TOTAL = [(0.32, 0.82), (0.478, 0.665), (0.514, 0.635), (0.662, 0.54), (0.765, 0.505), (0.835, 0.475), (1.115, 0.395),
                 (1.78, 0.30), (2.754, 0.225)]

# Heath, Fig. 9: part of the photoelectric response in the iodine escape peak (MeV, fraction), read from the points
ESCAPE = [(0.0379, 0.197), (0.0575, 0.135), (0.0672, 0.103), (0.127, 0.0385), (0.153, 0.0225)]

failures = 0


def check(what, ok):
    global failures
    print('%-4s %s' % ('ok' if ok else 'FAIL', what))
    if not ok:
        failures += 1


def run(*args):
    return subprocess.run([BINARY, *[str(a) for a in args]], check=True, capture_output=True, text=True).stdout


def xcom(name):
    rows = []
    for line in open(os.path.join(ROOT, 'reference', 'data', 'xcom', name + '.txt')):
        if not line.startswith('#'):
            rows.append([float(x) for x in line.split()[1:]])
    return rows


def at(rows, column, energy):
    hi = max(i for i, r in enumerate(rows) if r[0] <= energy)
    a, b = rows[hi], rows[hi + 1]
    if a[column] <= 0 or b[column] <= 0:
        return a[column] + (b[column] - a[column]) * (energy - a[0]) / (b[0] - a[0])
    return math.exp(math.log(a[column]) + math.log(energy / a[0]) / math.log(b[0] / a[0]) * math.log(b[column] / a[column]))


os.makedirs(WORK, exist_ok=True)
subprocess.run(['c++', '-std=c++17', '-O2', '-Wall', '-Werror', '-I', os.path.join(ROOT, 'src'), '-o', BINARY,
                os.path.join(HERE, 'detector.cpp')], check=True)

# 1. Klein-Nishina: d(sigma)/de is proportional to (1/e + e - sin2) for e from 1/(1+2k) to 1
for k in (0.1, 0.5, 1.2949, 2.6, 5.4):
    least = 1 / (1 + 2 * k)
    steps = 200000
    weight = first = second = 0.0
    for i in range(steps):
        e = least + (1 - least) * (i + 0.5) / steps
        t = (1 - e) / (k * e)
        f = 1 / e + e - t * (2 - t)
        weight += f
        first += f * e
        second += f * e * e
    mean, square = [float(x) for x in run('kn', k, 4000000).split()]
    check('Klein-Nishina, k = %.4f: mean %.5f (formula %.5f), mean square %.5f (%.5f)' %
          (k, mean, first / weight, square, second / weight),
          abs(mean - first / weight) < 5e-4 and abs(square - second / weight) < 5e-4)

# 2. interaction probability
nai, aluminium, beryllium = xcom('NaI'), xcom('Al'), xcom('Be')
least = DISTANCE / math.hypot(DISTANCE, RADIUS)
N = 4000000
for energy, absorber in ((0.0595, 0), (0.122, 0), (0.662, 0), (0.662, 1), (1.3325, 0), (2.754, 1)):
    mu = DENSITY * (at(nai, 2, energy) + at(nai, 3, energy) + at(nai, 4, energy) + at(nai, 5, energy))
    before = CAN * ALUMINIUM_DENSITY * at(aluminium, 6, energy) + (ABSORBER * at(beryllium, 6, energy) if absorber else 0)
    steps = 20000
    expect = 0.0
    for i in range(steps):
        c = 1 - (1 - least) * (i + 0.5) / steps
        s = math.sqrt(1 - c * c)
        path = min(LENGTH / c, (RADIUS - DISTANCE * s / c) / s)
        expect += math.exp(-before / c) * (1 - math.exp(-mu * path)) / steps
    some = int(run('mono', energy, N, absorber).split()[0])
    sigma = math.sqrt(expect * (1 - expect) / N)
    check('interacting, %.4f MeV%s: %.5f (integral %.5f)' % (energy, ', absorber' if absorber else '', some / N, expect),
          abs(some / N - expect) < 4 * sigma)

# 3. peak-to-total
for energy, heath in PEAK_TO_TOTAL:
    some, full = [int(x) for x in run('mono', energy, 2000000, 0).split()[:2]]
    check('peak-to-total, %.3f MeV: %.3f (Heath %.3f, difference %+.3f)' % (energy, full / some, heath, full / some - heath),
          abs(full / some - heath) < 0.04)

# 4. iodine escape
for energy, heath in ESCAPE:
    some, full, escape = [int(x) for x in run('mono', energy, 4000000, 0).split()[:3]]
    ratio = escape / (escape + full)
    check('iodine escape, %.4f MeV: %.4f (Heath %.4f, ratio %.2f)' % (energy, ratio, heath, ratio / heath), 0.6 < ratio / heath < 1.1)

# 5. pair production: nothing below the threshold, escape peaks above it
some, full, escape, single, twice = [int(x) for x in run('mono', 1.0, 2000000, 0).split()]
check('no pair production at 1.0 MeV: %d, %d' % (single, twice), single == 0 and twice == 0)
some, full, escape, single, twice = [int(x) for x in run('mono', 2.754, 2000000, 0).split()]
check('escape peaks at 2.754 MeV: single %.4f, double %.4f of the interactions' % (single / some, twice / some),
      single > twice > 0)

# spectra: the highest channel near each line must be at the line (1 keV channels)
for index, name, lines in ((0, 'Cs-137', (0.661657,)), (1, 'Co-60', (1.173228, 1.332492)), (2, 'Na-22', (0.511, 1.274537))):
    text = run('spectrum', index, 4000000, 0, 1)
    check('spectrum is of ' + name, text.startswith('# ' + name))
    counts = [int(x) for x in text.split('\n')[1:] if x]
    open(os.path.join(WORK, name + '.txt'), 'w').write(text)
    for line in lines:
        channel = int(line * 1000)
        window = range(channel - 40, channel + 40)
        smooth = {c: sum(counts[c - 5:c + 6]) for c in window}
        top = max(window, key=lambda c: smooth[c])
        check('%s: peak of %.1f keV at channel %d' % (name, line * 1000, top), abs(top - channel) <= 6)

print('failures', failures)
sys.exit(1 if failures else 0)
