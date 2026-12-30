# SPDX-License-Identifier: GPL-2.0-or-later
"""Recreate both disconnected guests twice and compare their build outputs."""
from pathlib import Path
import hashlib
import subprocess
import sys

root = Path(__file__).resolve().parents[1]
def run():
    subprocess.run([sys.executable, '-B', 'tests/vm.py'], check=True, cwd=root)
    return {name: hashlib.sha256((root / name).read_bytes()).hexdigest()
            for name in ('results/inputs.sha256', 'build/tcpser.apk', 'build/tcpser',
                         'build/probe', 'build/ownership', 'build/ttycheck')}

records = root / 'results/repeat.txt'
records.write_text('Verification pending\n', encoding='ascii', newline='\n')
a = run()
b = run()
if a != b:
    raise SystemExit(f'Build output mismatch {a} vs {b}')
records.write_text('Two independent VM builds and runtime suites passed. Identical SHA-256 values on both runs.\n'
                   + ''.join(f'{value}  {name}\n' for name, value in a.items()),
                   encoding='ascii', newline='\n')
print(records.read_text())
