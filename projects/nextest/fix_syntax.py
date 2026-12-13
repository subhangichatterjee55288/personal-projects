from pathlib import Path

p = Path("nextest_dashboard.html")
txt = p.read_text(encoding="utf-8")

txt = txt.replace(
'''  ],
  "features_preview": {}

function loadReal() {''',
'''  ],
  "features_preview": {}
};

function loadReal() {''',
1
)

p.write_text(txt, encoding="utf-8")
print("fixed missing object terminator")
