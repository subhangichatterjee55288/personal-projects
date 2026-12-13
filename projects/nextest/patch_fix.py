from pathlib import Path

p = Path("fix_dashboard.py")
txt = p.read_text(encoding="utf-8")

old = """# Remove previous injected loadReal + load handler
html = re.sub(
    r'function loadReal\\(\\).*?window\\.addEventListener\\(\\'load\\'.*?\\}\\);',
    '',
    html,
    flags=re.DOTALL
)
"""

new = """# Remove ALL previous loadReal definitions
html = re.sub(
    r'function loadReal\\(\\)\\s*\\{.*?\\n\\}',
    '',
    html,
    flags=re.DOTALL
)

# Remove old load handlers
html = re.sub(
    r\"window\\.addEventListener\\('load'.*?\\}\\);\",
    '',
    html,
    flags=re.DOTALL
)
"""

txt = txt.replace(old, new)
p.write_text(txt, encoding="utf-8")
print("patched fix_dashboard.py")
