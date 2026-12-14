#!/usr/bin/env python3
"""Writes the data tables of the detector model from the files in reference/data.

    python3 -I tools/mkdetdata.py > src/nai3x3_data.ipp

Sources are in docs/sources.md; tools/fetch-data.sh fetches them.
"""
import csv
import math
import os

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
DATA = os.path.join(ROOT, 'reference', 'data')

NUCLIDES = [
    ('137cs', 'Cs-137'), ('60co', 'Co-60'), ('22na', 'Na-22'), ('57co', 'Co-57'), ('133ba', 'Ba-133'), ('54mn', 'Mn-54'),
    ('241am', 'Am-241'), ('152eu', 'Eu-152'), ('40k', 'K-40'), ('65zn', 'Zn-65'), ('88y', 'Y-88'), ('109cd', 'Cd-109'),
    ('203hg', 'Hg-203')]

# the tables start at 1 keV
MIN_KEV = 1.0

# iodine K edge (XCOM)
K_EDGE = 3.317e-2

# weight fraction of iodine in sodium iodide (NIST ESTAR composition of sodium iodide)
IODINE_FRACTION = 0.846627


def xcom(name):
    rows = []
    for line in open(os.path.join(DATA, 'xcom', name + '.txt')):
        if not line.startswith('#'):
            f = line.split()
            rows.append((f[0], *[float(x) for x in f[1:]]))
    return rows


def loglog(rows, column, energy):
    """Value of a column at an energy; at an edge, the row above the edge."""
    hi = max(i for i, r in enumerate(rows) if r[1] <= energy)
    if hi == len(rows) - 1 or rows[hi][1] == energy:
        return rows[hi][column]
    a, b = rows[hi], rows[hi + 1]
    t = math.log(energy / a[1]) / math.log(b[1] / a[1])
    return math.exp(math.log(a[column]) + t * math.log(b[column] / a[column]))


def number(x):
    return '%.4e' % x


out = []
out.append('// license:BSD-3-Clause')
out.append('// copyright-holders:vdmkenny')
out.append('/***************************************************************************')
out.append('')
out.append('    Data of the simulated 3 x 3 inch NaI(Tl) detector')
out.append('')
out.append('    Made by a script from the published tables named with each array.')
out.append('    Energies are in MeV, cross sections in cm2/g.')
out.append('')
out.append('***************************************************************************/')
out.append('')

# cross sections of the crystal
nai = xcom('NaI')
iodine = xcom('I')
edge = [i for i, r in enumerate(iodine) if r[0] == '53K'][0]
jump = iodine[edge][4] / iodine[edge - 1][4]
out.append('// NIST XCOM, sodium iodide: incoherent scattering, photoelectric absorption and pair production (nuclear and')
out.append('// electron field). The last column is the part of the photoelectric absorptions that leaves a vacancy in the K shell')
out.append('// of iodine: the share of iodine (XCOM, iodine, weight fraction %.6f) times 1 - 1/r, r = %.3f being the jump of' %
           (IODINE_FRACTION, jump))
out.append('// iodine\'s photoelectric cross section at the K edge.')
out.append('static const nai3x3_monte_carlo::cross_section nai3x3_crystal[] = {')
for r in nai:
    kshell = 0.0
    if r[1] >= K_EDGE and not (r[1] == K_EDGE and r[0] != '53K'):
        kshell = IODINE_FRACTION * loglog(iodine, 4, r[1]) / r[4] * (1 - 1 / jump)
        assert 0.7 < kshell < 0.85, kshell
    out.append('\t{ %s, %s, %s, %s, %.4f },' % (number(r[1]), number(r[3]), number(r[4]), number(r[5] + r[6]), kshell))
out.append('};')
out.append('')

for name, array, what in (('Al', 'nai3x3_aluminium', 'aluminium'), ('Be', 'nai3x3_beryllium', 'beryllium')):
    out.append('// NIST XCOM, %s: total attenuation with coherent scattering' % what)
    out.append('static const nai3x3_monte_carlo::attenuation %s[] = {' % array)
    for r in xcom(name):
        out.append('\t{ %s, %s },' % (number(r[1]), number(r[7])))
    out.append('};')
    out.append('')

# iodine K X-rays
out.append('// K X-rays of iodine with their relative intensities: IAEA Live Chart of Nuclides, X-rays of the electron capture')
out.append('// decay of Xe-127 (K alpha 2, K alpha 1, K beta 1 and K beta 2)')
out.append('static const nai3x3_monte_carlo::line nai3x3_iodine_k[] = {')
rows = [r for r in csv.DictReader(open(os.path.join(DATA, 'decay', '127xe_x.csv')))
        if r['decay'].startswith('EC') and r['shell'] in ('KA2', 'KA1', 'KpB1', 'KpB2')]
assert len(rows) == 4, rows
for r in rows:
    assert float(r['energy']) / 1000 < K_EDGE
    out.append('\t{ %.6f, %.2f },' % (float(r['energy']) / 1000, float(r['intensity'])))
out.append('};')
out.append('')

# resolution
out.append('// Resolution (FWHM in percent) against energy of detector 3x3-2: R. L. Heath, Scintillation Spectrometry Gamma-Ray')
out.append('// Spectrum Catalogue, IDO-16880 (1964, reissue of 1997), Fig. 6, read from the plot')
out.append('static const nai3x3_monte_carlo::line nai3x3_resolution[] = {')
for line in open(os.path.join(ROOT, 'data', 'heath-fig6.txt')):
    if line.startswith('# detector 3x3-5'):
        break
    if line.strip() and not line.startswith('#'):
        out.append('\t{ %s, %s },' % tuple(line.split()))
out.append('};')
out.append('')

# nuclides
out.append('// Photons of each nuclide in its ground state, with their number in 100 decays: IAEA Live Chart of Nuclides (ENSDF).')
out.append('// Gamma rays, X-rays and annihilation radiation above 1 keV.')
names = []
for key, name in NUCLIDES:
    rows = list(csv.DictReader(open(os.path.join(DATA, 'decay', key + '_g.csv'))))
    lines = []
    for r in rows:
        if float(r['p_energy'] or 0) != 0 or not r['intensity'] or not r['energy']:
            continue
        energy, intensity = float(r['energy']), float(r['intensity'])
        if energy >= MIN_KEV and intensity > 0:
            lines.append((energy, intensity))
    lines.sort()
    cutoff = ', '.join(sorted(set(r['ensdf_publication_cut-off'] for r in rows if float(r['p_energy'] or 0) == 0)))
    ident = 'nai3x3_' + name.replace('-', '').lower()
    out.append('// %s (ENSDF cut-off %s)' % (name, cutoff))
    out.append('static const nai3x3_monte_carlo::line %s[] = {' % ident)
    for i in range(0, len(lines), 5):
        out.append('\t' + ' '.join('{ %.7g, %.6g },' % (e / 1000, n) for e, n in lines[i:i + 5]))
    out.append('};')
    out.append('')
    names.append((name, ident))

out.append('static const nai3x3_monte_carlo::nuclide nai3x3_nuclides[] = {')
for name, ident in names:
    out.append('\t{ "%s", { %s, unsigned(std::size(%s)) } },' % (name, ident, ident))
out.append('};')
out.append('')
for member, array in (('s_crystal', 'nai3x3_crystal'), ('s_aluminium', 'nai3x3_aluminium'), ('s_beryllium', 'nai3x3_beryllium'),
                      ('s_iodine_k', 'nai3x3_iodine_k'), ('s_resolution', 'nai3x3_resolution'), ('s_nuclides', 'nai3x3_nuclides')):
    out.append('const decltype(nai3x3_monte_carlo::%s) nai3x3_monte_carlo::%s =' % (member, member))
    out.append('\t\t{ %s, unsigned(std::size(%s)) };' % (array, array))
print('\n'.join(out))
