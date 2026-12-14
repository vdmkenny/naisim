# naisim

Simulates a 3 by 3 inch NaI(Tl) scintillation detector with a radioactive point source, and writes
the pulses its amplifier would give: one line per pulse, the time in seconds and the height in
volts (0 to 8 V).

It is a Monte Carlo model that follows each photon through the crystal. Every number in it is from
a published source: NIST XCOM cross sections, IAEA decay data, and the detector, geometry and
resolution of R. L. Heath's gamma-ray spectrum catalogue (IDO-16880), against which it is checked.
What it does, what it leaves out and how it compares: [docs/model.md](docs/model.md). Where the
data is from: [docs/sources.md](docs/sources.md).

## Build and run

```bash
make
```

```bash
./naisim --source Cs-137 --seconds 60 > cs137.txt
```

```text
# Cs-137, 37000 Bq at 10 cm, 3 x 3 inch NaI(Tl), 8 V at 2.048 MeV
0.000182451 2.62465
0.001791289 1.39806
```

| Option | Meaning | Default |
| --- | --- | --- |
| `--source NAME` | Nuclide; `--list` shows them | Cs-137 |
| `--activity BQ` | Activity in becquerel (1 µCi is 37000) | 37000 |
| `--seconds S` | Length of the measurement | 60 |
| `--full-scale MEV` | Energy that gives a pulse of 8 V | 2.048 |
| `--absorber` | 1.18 g/cm2 beryllium beta absorber in front | off |
| `--seed N` | Seed of the random numbers | 1 |
| `--realtime` | Write each pulse at its time | off |

## With the emulated ND4410 analyser

The pulse lines are the format of the signal input of the Nuclear Data ND560 ADC in the MAME driver
for the ND812 and ND4410.

From a file:

```bash
./nd812d nd4410 -sig cs137.txt
```

Live, at real speed (MAME connects, so the sender listens):

```bash
./naisim --source Co-60 --seconds 3600 --realtime | nc -l 5600
```

```bash
./nd812d nd4410 -sig socket.127.0.0.1:5600
```

## Checks

```bash
make check
```

```bash
python3 tests/nd4410.py ~/mame-nd812/nd812d
```

`make check` tests the model against the formulas, XCOM and Heath's curves. `tests/nd4410.py`
acquires three spectra in the emulated analyser.

## Data

`src/nai3x3_data.ipp` holds the tables. To make it again, fetch the data and run the generator:

```bash
sh tools/fetch-data.sh
```

```bash
make tables
```
