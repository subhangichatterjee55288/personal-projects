from pathlib import Path
import re

p = Path("nextest_dashboard.html")
txt = p.read_text(encoding="utf-8")

txt = re.sub(
    r';\s*window\._dashData\s*=\s*data;\s*renderAll\(data\);',
    '',
    txt,
    flags=re.DOTALL
)

p.write_text(txt, encoding="utf-8")
print("removed orphan dashData block")
