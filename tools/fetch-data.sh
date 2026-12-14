#!/bin/sh
# Fetches the physics data for the simulated detector into reference/data (see docs/sources.md).
#   sh tools/fetch-data.sh
set -e
cd "$(dirname "$0")/.."
mkdir -p reference/data/decay reference/data/xcom reference/data/heath reference/data/xraylib reference/data/amplifier

# Gamma and X-ray lines per nuclide: IAEA Live Chart of Nuclides (ENSDF).
for n in 137cs 60co 22na 57co 133ba 54mn 241am 152eu 40k 65zn 88y 109cd 203hg; do
	for t in g x bp bm e; do
		curl -sS -A curl -o reference/data/decay/${n}_$t.csv \
			"https://nds.iaea.org/relnsd/v1/data?fields=decay_rads&nuclides=$n&rad_types=$t"
	done
done

# Iodine K X-rays, from the electron capture decay of Xe-127.
curl -sS -A curl -o reference/data/decay/127xe_x.csv "https://nds.iaea.org/relnsd/v1/data?fields=decay_rads&nuclides=127xe&rad_types=x"

# Fluorescence yields and line data: xraylib's data files.
for f in fluor_yield.dat fluor_lines.dat radrate.dat; do
	curl -sS -A curl -o reference/data/xraylib/$f "https://raw.githubusercontent.com/tschoonj/xraylib/master/data/$f"
done

# Photon cross sections from 1 keV to 10 MeV on the standard grid: NIST XCOM.
for f in NaI Na I Al Pb MgO Be; do
	curl -sS -A curl -o reference/data/xcom/$f.html --data-urlencode "Formula=$f" --data-urlencode "Name=$f" \
		--data-urlencode "Graph0=on" --data-urlencode "NumAdd=1" --data-urlencode "Energies=" --data-urlencode "Output=on" \
		--data-urlencode "WindowXmin=0.001" --data-urlencode "WindowXmax=10" --data-urlencode "ResizeFlag=on" \
		https://physics.nist.gov/cgi-bin/Xcom/xcom3_2
	python3 -I tools/xcom2txt.py reference/data/xcom/$f.html > reference/data/xcom/$f.txt
done

# Densities and the composition of sodium iodide: NIST.
mkdir -p reference/data/nist
curl -sS -A curl -o reference/data/nist/tab1.html https://physics.nist.gov/PhysRefData/XrayMassCoef/tab1.html
curl -sS -A curl -o reference/data/nist/estar-252-sodium-iodide.html "https://physics.nist.gov/cgi-bin/Star/compos.pl?matno=252"

# Measured 3 x 3 inch NaI(Tl) spectra, resolution and shield: Heath's catalogue.
curl -sS -A curl -L -o reference/data/heath/naicat.pdf "https://inl.gov/content/uploads/2023/07/naicat.pdf"
curl -sS -A curl -L -o reference/data/heath/ido16880-2_unt100238.pdf \
	"https://digital.library.unt.edu/ark:/67531/metadc100238/m2/1/high_res_d/metadc100238.pdf"
curl -sS -A curl -L -o reference/data/heath/ido16880-2_osti4033554.pdf \
	"https://digital.library.unt.edu/ark:/67531/metadc866336/m2/1/high_res_d/4033554.pdf"

# Amplifiers of the period.
curl -sS -A curl -L -o reference/data/amplifier/Ortec_440A_SelectableActiveFilterAmp_1968.pdf \
	"https://frank.yueksel.org/other/sos/Ortec_440A_SelectableActiveFilterAmp_1968.pdf"
curl -sS -A curl -L -o reference/data/amplifier/IM86-5021-00-ND509_preamplifier_amplifier_discriminator_Aug75.pdf \
	"https://mirrors.meulie.net/bitsavers.org/pdf/nd/ND600/IM86-5021-00-ND509_preamplifier_amplifier_discriminator_Aug75.pdf"
