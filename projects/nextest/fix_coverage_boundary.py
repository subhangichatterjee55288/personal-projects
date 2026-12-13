from pathlib import Path

p = Path("nextest_dashboard.html")
txt = p.read_text(encoding="utf-8")

txt = txt.replace(
'''  "features_preview": {}

  STATE.coverage = {''',
'''  "features_preview": {}
};

STATE.coverage = {''',
1
)

p.write_text(txt, encoding="utf-8")
print("fixed missing }; before STATE.coverage")
