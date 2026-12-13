"""
diagnose.py — run this to see why extract_functions() returns 0
"""
import re
from nextest_analyzer import extract_functions
 
src_file = '../src/doip_client.cpp'
src = open(src_file, errors='replace').read()
 
print("=== First 60 lines of doip_client.cpp ===")
for i, line in enumerate(src.splitlines()[:60], 1):
    print(f"{i:3}: {line}")
 
print()
print("=== extract_functions() result ===")
fns = extract_functions(src)
print(f"Found: {len(fns)} functions")
for f in fns[:10]:
    print(f"  {f['ret_type']} {f['name']}()")
 
print()
print("=== Broad regex scan for function signatures ===")
broad = re.compile(r'(\w[\w\s:<>*&,]+?)\s+(\w+)\s*\([^;{]*\)\s*\{', re.MULTILINE)
matches = broad.findall(src)
print(f"Broad scan found {len(matches)} candidate signatures:")
for ret, name in matches[:20]:
    print(f"  [{ret.strip()}]  {name}()")
 