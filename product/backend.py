# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Build a private namespace for the existing C++ reference mapping."""
from pathlib import Path
import sys

sys.dont_write_bytecode = True
from check_contract import ENGINE, check_contract, end_block, scan, tokens, unique

# Engine.hpp imports these two shared declarations before the private mapping.
SHARED = {'Annotations.hpp', 'TypeKind.hpp'}
MAPPING = {
    'CollectionTypes.hpp': set(),
    'DynamicData.hpp': set(),
    'DynamicType.hpp': SHARED,
    'MemberType.hpp': {'Annotations.hpp'},
    'PrimitiveTypes.hpp': set(),
    'StructType.hpp': set(),
    'TypeProvider.hpp': set(),
    'UnionCase.hpp': set(),
    'UnionType.hpp': set(),
}


def transform(header):
    text = header.read_text(encoding='utf-8')
    matches = list(scan(text))
    code = [m[0] for m in matches]
    start = unique(code, 'namespace dds::core::xtypes {', header)
    # Do not silently retain a qualified reference to the original mapping,
    # a second namespace, or declarations outside the translated block.
    if (unique(code, 'dds::core', header) != start + 1 or
            end_block(code, start) != len(code) or '#' in code[start:]):
        raise ValueError(f'{header}: unsupported mapping namespace')
    name = matches[code.index('xtypes', start)]
    edits = [(name.start(), name.end(), 'runtime')]

    # Only ordinary includes precede the mapping, apart from the existing
    # bridge forward declaration. No conditional or macro-generated includes.
    if code[:3] != ['#', 'pragma', 'once']:
        raise ValueError(f'{header}: expected #pragma once')
    pending = MAPPING[header.name].copy()
    i = 3
    while code[i:i + 2] == ['#', 'include']:
        first = i
        i += 2
        if code[i] == '<':
            close = code.index('>', i + 1)
            target = ''.join(code[i + 1:close])
            i = close + 1
        elif code[i].startswith('"'):
            target = code[i][1:-1]
            i += 1
        else:
            raise ValueError(f'{header}: unsupported include')
        if target.replace('\\', '/').split('/')[-1] in SHARED:
            if target not in pending or code[first + 2] != f'"{target}"':
                raise ValueError(f'{header}: unexpected include {target}')
            pending.remove(target)
            edits.append((matches[first].start(), matches[i - 1].end(), ''))
    if pending:
        raise ValueError(f'{header}: missing shared include {sorted(pending)}')
    bridge = 'namespace dds::xtypes::extensions { struct BindingInteropAccess; }'
    if code[i:start] != (tokens(bridge) if header.name == 'DynamicType.hpp' else []):
        raise ValueError(f'{header}: unsupported mapping preamble')
    for begin, end, replacement in sorted(edits, reverse=True):
        text = text[:begin] + replacement + text[end:]
    return text.encode('utf-8')


def generate(out):
    check_contract()
    source = ENGINE / 'core/xtypes'
    found = {header.name for header in source.glob('*.hpp')}
    unexpected = found ^ (SHARED | MAPPING.keys())
    if unexpected:
        raise ValueError(f'{source}: mapping header set changed: {sorted(unexpected)}')
    # Validate the complete input before touching any generated header.
    generated = {name: transform(source / name) for name in MAPPING}
    out.mkdir(parents=True, exist_ok=True)
    for name, data in generated.items():
        target = out / name
        if not target.exists() or target.read_bytes() != data:
            target.write_bytes(data)


if __name__ == '__main__':
    if len(sys.argv) != 2:
        raise SystemExit('usage: backend.py OUTPUT_DIRECTORY')
    try:
        generate(Path(sys.argv[1]))
    except (OSError, ValueError) as error:
        raise SystemExit(f'SDK backend: {error}')
