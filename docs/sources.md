# Sources

The physics data of the model, in `reference/data/`.

Fetched on 2026-12-14 with `tools/fetch-data.sh`. Not in the repository.

| Directory | What | From |
| --- | --- | --- |
| `decay/` | Per nuclide: gamma (`_g.csv`), X-ray (`_x.csv`), beta plus and electron capture (`_bp.csv`), beta minus (`_bm.csv`) and electron (`_e.csv`) data for Cs-137, Co-60, Na-22, Co-57, Ba-133, Mn-54, Am-241, Eu-152, K-40, Zn-65, Y-88, Cd-109 and Hg-203. A file of 2 bytes means the nuclide has none. Each row names its ENSDF evaluation. `127xe_x.csv` gives the iodine K X-rays (28.318, 28.613, 32.395, 32.68 and 33.04 keV). | [IAEA Live Chart of Nuclides API](https://nds.iaea.org/relnsd/vcharthtml/api_v0_guide.html) |
| `xcom/` | Coherent, incoherent, photoelectric and pair cross sections from 1 keV to 10 MeV, with the absorption edges, for NaI, Na, I, Al, Pb, MgO and Be. The saved result page and the table as text (`tools/xcom2txt.py`). | [NIST XCOM](https://physics.nist.gov/PhysRefData/Xcom/html/xcom1.html) |
| `xraylib/` | `fluor_yield.dat`: fluorescence yields. It holds two tables. xraylib's own `fluor_yield_comparison.py` calls the first "Fitted Hubbell" and the second "Recommended Hubbell"; the second gives 0.8819 for the K shell of iodine and 0.9634 for lead. Also `fluor_lines.dat` and `radrate.dat`. | [xraylib](https://github.com/tschoonj/xraylib/tree/master/data) |
| `heath/naicat.pdf` | R. L. Heath, Scintillation Spectrometry Gamma-Ray Spectrum Catalogue, IDO-16880, 2nd edition, 1997 electronic reissue (539 pages). Measured spectra of a 3 by 3 inch NaI(Tl) detector as plots, the detector and shield, and the resolution against energy (Fig. 6). sha256 `329dd02802a27a9a...` | [INL](https://inl.gov/content/uploads/2023/07/naicat.pdf) |
| `heath/ido16880-2_*.pdf` | Two scans of the 1964 Volume 2: the spectra as full-page plots. sha256 `73930c7547dfa6cb...` (UNT) and `d1123fa3c42dc07d...` (OSTI). | UNT Digital Library: [metadc100238](https://digital.library.unt.edu/ark:/67531/metadc100238/), [metadc866336](https://digital.library.unt.edu/ark:/67531/metadc866336/) |
| `amplifier/IM86-5021-00-ND509_...pdf` | Nuclear Data ND509 preamplifier, amplifier and discriminator (1975), made for scintillation counting: positive output, single RC clip of 1.0 µs. sha256 `1bca53b8091e8f8e...` | Bitsavers `pdf/nd/ND600/` |
| `amplifier/Ortec_440A_...pdf` | Ortec 440A Selectable Active Filter Amplifier (1968): the transfer function of the shaping filter (section 1), shaping times of 0.25 to 4 µs. sha256 `2bd6ee9cd3365bb1...` | [frank.yueksel.org](https://frank.yueksel.org/other/sos/Ortec_440A_SelectableActiveFilterAmp_1968.pdf) |

| `nist/` | Densities: aluminium 2.699 g/cm3 (X-ray mass attenuation tables, table 1); sodium iodide 3.667 g/cm3 with weight fractions 0.153373 Na and 0.846627 I (ESTAR composition data, material 252). | [NIST table 1](https://physics.nist.gov/PhysRefData/XrayMassCoef/tab1.html), [NIST ESTAR](https://physics.nist.gov/cgi-bin/Star/compos.pl?matno=252) |

Read from Heath's catalogue for the checks in `tests/detector.py`: the peak-to-total ratio of a 3 by
3 inch detector (Appendix III, PDF page 52) and the iodine escape probability (Fig. 9, PDF page 19).
The detector's can (0.005 inch aluminium), reflector (0.005 inch sprayed alumina), the 10 cm source
distance and the beryllium beta absorber (1.18 g/cm2) are in his sections on the detector and the
beta absorber.

`data/heath-fig6.txt` (in the repository) holds the resolution curve read from Fig. 6 of the
catalogue. The points land on known calibration lines (0.662, 0.835, 1.28, 1.78 MeV) within 1%.

Still missing:

- Heath's spectra as numbers. The 1964 preface says the numerical data are included, but neither
  the reissue nor the two scans of Volume 2 have the tables, and I found no copy of the 1964
  Volume 1 online. Until then a check against Heath means reading values off the plots.
- The primary paper behind xraylib's "Recommended Hubbell" yields has not been opened.
