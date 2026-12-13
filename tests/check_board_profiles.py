"""Compile the A/B hardware contracts with any C++17 compiler."""
from pathlib import Path
import argparse
import json
import subprocess

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser()
parser.add_argument('--compiler', default='c++')
args = parser.parse_args()

header = (root / 'include/FingersonicBoard.h').read_bytes()
for name in ('main2', 'main3', 'hardware_diagnostics'):
    assert (root / 'examples' / name / 'FingersonicBoard.h').read_bytes() == header, name
data = json.loads((root / 'hardware/boards.json').read_text(encoding='utf-8'))
assert data['models']['A']['i2s_mclk_gpio'] is None
assert data['models']['B']['i2s_mclk_gpio'] == 4
assert data['models']['B']['soft_power_gpio'] is None
assert data['touch']['upright_left_pitch_down'] == 2
assert data['touch']['upright_right_strum_meter'] == 8
for model in (1, 2):
    command = [args.compiler, '-std=c++17', '-fsyntax-only', '-ffreestanding',
               f'-DFINGERSONIC_HW_MODEL={model}', str(root / 'tests/BoardProfiles.cpp')]
    subprocess.run(command, check=True)
print('PASS: A/B pin ownership, power transitions, invalid samples, timer wrap, header copies and board manifest.')
