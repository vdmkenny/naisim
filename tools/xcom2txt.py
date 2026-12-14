#!/usr/bin/env python3
"""Writes the table of a saved NIST XCOM result page as text.

    python3 xcom2txt.py NaI.html > NaI.txt

Columns: edge, energy (MeV), coherent, incoherent, photoelectric, pair (nuclear field), pair
(electron field), total with coherent, total without coherent (cm2/g).
"""
import re
import sys

page = open(sys.argv[1]).read()
print('# edge MeV coherent incoherent photoelectric pair_nuclear pair_electron total total_no_coherent (cm2/g)')
rows = 0
for row in re.findall(r'<tr[^>]*>(.*?)</tr>', page, re.S | re.I):
    cells = [re.sub(r'<[^>]+>|&nbsp;|&#160;', '', c).strip() for c in re.findall(r'<td[^>]*>(.*?)</td>', row, re.S | re.I)]
    numbers = [c for c in cells if re.fullmatch(r'\d\.\d+E[+-]\d\d', c)]
    if len(numbers) != 8:
        continue
    edge = next((c.replace(' ', '') for c in cells if c and c not in numbers), '-')
    print(edge, *numbers)
    rows += 1
assert rows > 30, rows
