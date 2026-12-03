"""Write the UTF-8 resource pack without changing any translation source."""
from pathlib import Path
import sys

root = Path(__file__).resolve().parent.parent
destination = Path(sys.argv[1]) if len(sys.argv) > 1 else root / 'build-msvc' / 'languages.txt'
destination.parent.mkdir(parents=True, exist_ok=True)
text = ''.join(f'@file {path.stem}\n{path.read_text(encoding="utf-8-sig")}\n'
               for path in sorted((root / 'lang').glob('*.txt')))
destination.write_text(text, encoding='utf-8')
