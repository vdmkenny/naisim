# Model

A point source, a 3 by 3 inch NaI(Tl) scintillation detector and an amplifier. The physics is in
`src/nai3x3_mc.h`, the tables in `src/nai3x3_data.ipp` (written by `tools/mkdetdata.py` from
`reference/data`) and the program in `src/naisim.cpp`.

The detector and the geometry are those of Heath's catalogue (IDO-16880), so that his measurements
are the reference.

| Part | Value | Source |
| --- | --- | --- |
| Crystal | NaI, 3 inch diameter, 3 inch long, 3.667 g/cm3 | Heath; density from NIST ESTAR's composition data |
| Can | 0.005 inch aluminium, 2.699 g/cm3 | Heath; NIST X-ray mass attenuation tables |
| Source | Point, on the axis, 10 cm from the face | Heath's standard geometry |
| Beta absorber | 1.18 g/cm2 beryllium, a setting | Heath |
| Photon lines | Gamma rays, X-rays and annihilation radiation of the ground state, above 1 keV | IAEA Live Chart (ENSDF) |
| Interaction rates | Photoelectric, incoherent, pair production in NaI; total attenuation in Al and Be | NIST XCOM |
| Scattering angle | Klein-Nishina, free electron at rest | Sampling of Butcher and Messel, Nucl. Phys. 20 (1960) 15 |
| Iodine K X-ray | K shell part of the absorption from XCOM's edge jump (6.040), yield 0.8819, four lines | XCOM, xraylib, IAEA (Xe-127 decay) |
| Pair production | Energy less 1.022 MeV stays; two 511 keV photons back to back are followed | |
| Resolution | Normal distribution, FWHM of detector 3x3-2 | Heath Fig. 6 (`data/heath-fig6.txt`) |
| Arrival times | Poisson process at activity x photons per decay x solid angle of the face | Exact |

Each photon is followed until it is absorbed or leaves the crystal. The energy it left gives one
pulse: energy divided by the amplifier's full scale energy, times 8 V.

## Checks

`tests/detector.py` checks the model. `tests/nd4410.py` feeds its pulses to the Nuclear Data ND4410
analyser emulated in MAME.

- The Klein-Nishina sampler gives the mean and mean square of the formula to 0.0005.
- The part of the photons that interacts equals the integral of 1 - exp(-µL) over the cone of the
  face, within the statistics of 4 million photons, from 60 keV to 2.75 MeV.
- Peak-to-total ratio against Heath's measured curve (Appendix III, read from the plot to 0.01):

  | MeV | Model | Heath |
  | --- | --- | --- |
  | 0.320 | 0.837 | 0.82 |
  | 0.478 | 0.687 | 0.665 |
  | 0.662 | 0.568 | 0.54 |
  | 0.835 | 0.497 | 0.475 |
  | 1.115 | 0.425 | 0.395 |
  | 1.78 | 0.333 | 0.30 |
  | 2.754 | 0.261 | 0.225 |

  The model is 0.02 to 0.04 high, more at high energy. Electrons and bremsstrahlung that leave the
  crystal, and what scatters into the crystal from the surroundings, lower the measured ratio; the
  model has neither.
- Iodine escape peak as a part of the photoelectric response, against Heath's Fig. 9 (read from the
  plot): 0.201 against 0.197 at 38 keV, 0.116 against 0.135 at 58 keV, 0.088 against 0.103 at
  67 keV, 0.024 against 0.039 at 127 keV. Heath's points above 100 keV have error bars of a third.
- In the emulated analyser, 60 s of Cs-137, Na-22 and Co-57 give the peaks at their channels, no
  channel with more counts than the pulse file holds, and 2 to 6% fewer counts in all: the pulses
  that came while the ADC was busy.
- The pulse height analysis experiment of the ND4410 hardware manual (paragraph 3-19): Cs-137 with a
  conversion gain of 1024 and the amplifier at 8 V for 1.0 MeV. The manual puts the 0.032 MeV peak
  at channel 33 and the 0.662 MeV peak at channel 678; the emulated analyser has them at 33 and 677.

## Not modelled

- Electrons and positrons leave their energy where they are made. No electron or bremsstrahlung
  escape; this matters at a few MeV.
- Coherent scattering in the crystal, and the electron's binding in the scattering angle.
- Scattering in the can, the beta absorber, the source and the air: a photon that interacts there is
  removed. The reflector (0.005 inch of sprayed alumina, density not given) is left out.
- The surroundings: backscatter peak, X-rays of a shield, background.
- Beta rays, their bremsstrahlung, and annihilation in flight.
- Coincidences: the photons of one decay come one by one, so Co-60 has no sum peak at 2.5 MeV.
- The light output's dependence on electron energy (it is taken as proportional).
- The source's decay: the activity is constant.
- The amplifier's pulse shape. A pulse is a time and a height, so overlapping pulses do not add up
  (no random sum pulses). The amplifier manuals for this are in `reference/data/amplifier`.
- The resolution below 0.109 MeV and above 2.78 MeV continues the slope of Heath's nearest two
  points.

## Open

- Heath's spectra as numbers ([sources.md](sources.md)), and the primary paper behind xraylib's
  fluorescence yields. The comparison so far is with his
  peak-to-total and escape curves, not with a whole measured spectrum.
