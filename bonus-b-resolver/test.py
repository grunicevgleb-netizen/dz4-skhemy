import subprocess
import sys
from pathlib import Path

exe = sys.argv[1] if len(sys.argv) > 1 else './resolver'
base = Path(__file__).parent

def run(name):
    result = subprocess.run([exe, str(base / 'examples' / name)], text=True, capture_output=True, check=True)
    return result.stdout

smelter = run('smelter.txt')
assert 'minimum solutions: 2' in smelter
assert 'smelter-1 belt-1 inserter-1 power-2' in smelter
assert 'smelter-1 belt-2 inserter-2 power-1' in smelter
station = run('station.txt')
assert 'no solution' in station
assert station.strip().endswith('belt2 station')
ban = run('ban.txt')
assert 'minimum solutions: 1' in ban
assert 'smelter-1 belt-2 inserter-2 power-1' in ban
print('All resolver tests passed')
