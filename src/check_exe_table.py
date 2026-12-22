"""Check every accepted_exes entry in skipintro.cpp against the real exe files (size + SHA-256).
Run before every build. Hand-typed hash bytes went wrong once (1.2.0/1.2.1 refused the Steam exe)."""
import re, hashlib, sys
from pathlib import Path
FILES = {'GOG': r'C:\Saboteur\The Saboteur\Saboteur.exe',
         'Steam': r'C:\Program Files (x86)\Steam\steamapps\common\The Saboteur\Saboteur.exe.steam-orig',
         'Steam+CPUfix': r'C:\Program Files (x86)\Steam\steamapps\common\The Saboteur\Saboteur.exe.cpufix'}
src = (Path(__file__).parent / 'skipintro.cpp').read_text()
bad = 0
for m in re.finditer(r'\{(\d+),"([^"]+)",\s*\{([^}]+)\}\}', src):
    size, name, sha = int(m[1]), m[2], bytes(int(x, 16) for x in m[3].split(','))
    data = Path(FILES[name]).read_bytes()
    ok = len(data) == size and hashlib.sha256(data).digest() == sha
    bad += not ok
    print(f'{name:13} {"OK" if ok else "MISMATCH"}  file {len(data)} {hashlib.sha256(data).hexdigest()}')
sys.exit(1 if bad else 0)
