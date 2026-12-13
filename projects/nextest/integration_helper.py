"""
integration_helper.py — Cross-Module Function Reference Index
================================================================
Scans multiple module directories (e.g. v2x, esim, online_services, ble),
finds where each function is DEFINED, and every other place across ALL
modules where it's REFERENCED (called) — with file + line number.

Usage:
  python integration_helper.py --module v2x=..\\v2x\\src --module esim=..\\esim\\src --module ble=..\\ble\\src --module online_services=..\\online_services\\src

  (repeat --module NAME=PATH for as many modules as you have)

  Or, quick mode — point it at a parent folder containing one subfolder per module:
  python integration_helper.py --root ..\\modules

Output: reports/integration_report.json
"""
import argparse
import json
import os
import re
import sys

SRC_EXT = ('.c', '.cpp', '.cc', '.cxx', '.h', '.hpp', '.hh')

_SKIP = {
    'if', 'for', 'while', 'switch', 'catch', 'return', 'sizeof', 'else',
    'operator', 'SetUp', 'TearDown', 'TEST', 'UNIT_TEST',
    'INTEGRATION_TEST', 'COMPONENT_TEST', 'GTEST_TEST', 'TEST_F', 'TEST_P',
    'EXPECT_EQ', 'ASSERT_EQ', 'EXPECT_TRUE', 'ASSERT_TRUE', 'EXPECT_NE',
    'ASSERT_NE', 'EXPECT_FALSE', 'ASSERT_FALSE', 'printf', 'assert',
}

# Matches: <ret type> name(args) {   — a function definition with a body
_DEF_RE = re.compile(
    r'^[ \t]*(?:[A-Za-z_][\w:<>&\*, ]*[\s\*&])'
    r'([A-Za-z_]\w*(?:::[A-Za-z_]\w*)?)'
    r'\s*\(([^;{}()]*)\)\s*(?:const\s*)?(?:noexcept\s*)?\{',
    re.MULTILINE
)

# Matches a bare call: name(   — used for reference/usage scanning
_CALL_RE = re.compile(r'\b([A-Za-z_]\w*)\s*\(')


def strip_comments(src):
    src = re.sub(r'/\*.*?\*/', lambda m: '\n' * m.group(0).count('\n'), src, flags=re.DOTALL)
    src = re.sub(r'//[^\n]*', '', src)
    return src


def iter_source_files(module_path):
    for dirpath, _, filenames in os.walk(module_path):
        if '__pycache__' in dirpath or os.sep + 'generated' in dirpath:
            continue
        for fn in filenames:
            if fn.endswith(SRC_EXT):
                yield os.path.join(dirpath, fn)


def find_definitions(module_name, module_path):
    """Returns dict: func_name -> {module, file, line, signature}"""
    defs = {}
    for filepath in iter_source_files(module_path):
        try:
            with open(filepath, 'r', encoding='utf-8', errors='ignore') as f:
                raw = f.read()
        except Exception:
            continue
        clean = strip_comments(raw)
        for m in _DEF_RE.finditer(clean):
            name_full = m.group(1)
            bare_name = name_full.split('::')[-1]
            if bare_name in _SKIP or len(bare_name) < 2:
                continue
            line_no = clean.count('\n', 0, m.start()) + 1
            rel_file = os.path.relpath(filepath, module_path)
            key = bare_name
            if key not in defs:
                defs[key] = {
                    'name': bare_name,
                    'qualified_name': name_full,
                    'module': module_name,
                    'file': rel_file.replace('\\', '/'),
                    'abs_file': filepath.replace('\\', '/'),
                    'line': line_no,
                    'signature': m.group(0).strip().rstrip('{').strip(),
                }
    return defs


def find_references(func_names, modules):
    """
    For every function name, scan every file in every module for call-sites.
    Returns dict: func_name -> [ {module, file, line, snippet}, ... ]
    Skips the exact line the function is *defined* on (handled by caller).
    """
    refs = {name: [] for name in func_names}
    name_set = set(func_names)

    for module_name, module_path in modules.items():
        for filepath in iter_source_files(module_path):
            try:
                with open(filepath, 'r', encoding='utf-8', errors='ignore') as f:
                    lines = f.readlines()
            except Exception:
                continue
            rel_file = os.path.relpath(filepath, module_path).replace('\\', '/')
            for i, line in enumerate(lines, start=1):
                clean_line = re.sub(r'//.*', '', line)
                for m in _CALL_RE.finditer(clean_line):
                    fname = m.group(1)
                    if fname in name_set:
                        refs[fname].append({
                            'module': module_name,
                            'file': rel_file,
                            'line': i,
                            'snippet': line.strip()[:140],
                        })
    return refs


def build_report(modules):
    all_defs = {}   # func_name -> def info  (first definition wins if duplicate names across modules)
    dupes = {}      # func_name -> list of all def locations, if defined in >1 place

    per_module_defs = {}
    for module_name, module_path in modules.items():
        if not os.path.isdir(module_path):
            print(f' [WARN] module path not found, skipping: {module_name} -> {module_path}')
            continue
        d = find_definitions(module_name, module_path)
        per_module_defs[module_name] = d
        for name, info in d.items():
            dupes.setdefault(name, []).append(info)
            if name not in all_defs:
                all_defs[name] = info

    func_names = list(all_defs.keys())
    refs = find_references(func_names, {k: v for k, v in modules.items() if os.path.isdir(v)})

    functions = []
    for name, def_info in sorted(all_defs.items()):
        own_module = def_info['module']
        own_file = def_info['file']
        own_line = def_info['line']

        raw_refs = refs.get(name, [])
        # Drop the reference that IS the definition line itself
        cross_refs = [
            r for r in raw_refs
            if not (r['module'] == own_module and r['file'] == own_file and r['line'] == own_line)
        ]
        # Separate same-module usage from cross-module usage
        cross_module_refs = [r for r in cross_refs if r['module'] != own_module]
        same_module_refs = [r for r in cross_refs if r['module'] == own_module]

        other_defs = [d for d in dupes.get(name, []) if d is not def_info]

        functions.append({
            'name': name,
            'qualified_name': def_info['qualified_name'],
            'defined_in': {
                'module': own_module,
                'file': own_file,
                'line': own_line,
                'signature': def_info['signature'],
            },
            'also_defined_in': [
                {'module': d['module'], 'file': d['file'], 'line': d['line']}
                for d in other_defs
            ],
            'cross_module_references': cross_module_refs,
            'same_module_references': same_module_refs,
            'total_references': len(cross_module_refs) + len(same_module_refs),
            'is_integration_point': len(cross_module_refs) > 0,
        })

    functions.sort(key=lambda f: (-len(f['cross_module_references']), f['name']))

    summary = {
        'total_functions': len(functions),
        'total_modules': len(modules),
        'integration_points': sum(1 for f in functions if f['is_integration_point']),
        'modules': list(modules.keys()),
    }

    return {'summary': summary, 'functions': functions}


def main():
    ap = argparse.ArgumentParser(description='Build cross-module function reference index')
    ap.add_argument('--module', action='append', default=[],
                     help='NAME=PATH, repeatable, e.g. --module v2x=..\\v2x\\src')
    ap.add_argument('--root', default=None,
                     help='Parent folder; every immediate subfolder is treated as a module')
    ap.add_argument('--out', default=os.path.join('reports', 'integration_report.json'))
    args = ap.parse_args()

    modules = {}
    for spec in args.module:
        if '=' not in spec:
            print(f' [WARN] skipping malformed --module value: {spec}')
            continue
        name, path = spec.split('=', 1)
        modules[name.strip()] = path.strip()

    if args.root:
        if not os.path.isdir(args.root):
            print(f' [ERROR] --root path does not exist: {args.root}')
            sys.exit(1)
        for entry in sorted(os.listdir(args.root)):
            full = os.path.join(args.root, entry)
            if os.path.isdir(full):
                modules.setdefault(entry, full)

    if not modules:
        print(' [ERROR] No modules specified. Use --module NAME=PATH (repeatable) or --root PARENT_DIR')
        sys.exit(1)

    print('Scanning modules:')
    for name, path in modules.items():
        print(f'  {name:20s} -> {path}')

    report = build_report(modules)

    os.makedirs(os.path.dirname(args.out) or '.', exist_ok=True)
    with open(args.out, 'w', encoding='utf-8') as f:
        json.dump(report, f, indent=2)

    s = report['summary']
    print()
    print('Integration Helper — scan complete')
    print(f'  Modules scanned      : {s["total_modules"]}')
    print(f'  Functions indexed    : {s["total_functions"]}')
    print(f'  Cross-module points  : {s["integration_points"]}')
    print(f'  Report written to    : {args.out}')


if __name__ == '__main__':
    main()
