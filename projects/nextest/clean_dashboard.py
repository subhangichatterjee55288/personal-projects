from pathlib import Path
import re

p = Path("nextest_dashboard.html")
txt = p.read_text(encoding="utf-8")

m = re.search(r'// Init\s*;\s*STATE\.coverage\s*=', txt)
n = re.search(r'function loadReal\(\)\s*\{', txt)

if not m or not n:
    print("markers not found")
    raise SystemExit(1)

start = m.start()
end = n.start()

txt = txt[:start] + "// Init\n\n" + txt[end:]

p.write_text(txt, encoding="utf-8")
print("dashboard cleaned")
