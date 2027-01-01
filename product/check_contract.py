# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Check shared C++ definitions before configuring the SDK. No compiler required."""
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
ENGINE = ROOT / 'include/dds'
SDK = ROOT / 'product/include/dds'

# The mirrors have ordinary C++ literals, no raw strings or macro expansions.
# Keep token boundaries and spaces inside strings. Ignore comments and layout.
TOKEN = re.compile(r'''//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'|\w+|::|&&|\|\||!=|==|<=|>=|\S''', re.S)


def scan(text):
    for match in TOKEN.finditer(text):
        if not match[0].startswith(('//', '/*')):
            yield match


def tokens(text):
    return [m[0] for m in scan(text)]


def unique(code, pattern, source):
    needle = tokens(pattern)
    matches = [i for i, value in enumerate(code)
               if value == needle[0] and code[i:i + len(needle)] == needle]
    if len(matches) != 1:
        raise ValueError(f'{source}: expected one {pattern!r}, found {len(matches)}')
    return matches[0]


def end_block(code, start):
    depth = 0
    for i in range(code.index('{', start), len(code)):
        depth += (code[i] == '{') - (code[i] == '}')
        if not depth:
            return i + 1
    raise ValueError(f'unclosed block at {" ".join(code[start:start+5])}')


def compare(actual, expected, location):
    if actual != expected:
        i = next((i for i, pair in enumerate(zip(actual, expected)) if pair[0] != pair[1]),
                 min(len(actual), len(expected)))
        context = ' '.join(expected[max(0, i - 8):i])
        raise ValueError(f'{location}: definition drift after {context!r}, '
                         f'SDK {actual[i:i+4]}, engine {expected[i:i+4]}')


def namespace(path, name):
    code = tokens(path.read_text(encoding='utf-8'))
    start = unique(code, f'namespace {name} {{', path)
    if end_block(code, start) != len(code):
        raise ValueError(f'{path}: unexpected declarations after {name}')
    return code[start:]


# Public values in declaration order. Reconstruct the complete guarded region
# from engine definitions so omission on either side cannot silently pass.
VALUES = (
    ('OperationBudget', 'enum class [[nodiscard]] Status'),
    ('TypeArena', 'enum class AggregateExt'),
    ('TypeParser', 'enum class TypeSyntax', 'enum class ParserMemoryPolicy',
     'enum class IdlInputForm', 'struct ParserSourceText', 'struct TypeParseLimits',
     'struct TypeParseOptions', 'struct ParseFailure'),
    ('MemberId', 'inline constexpr std::uint32_t max_application_member_id'),
    ('TypeMetadata', 'enum class Kind'),
    ('OperationBudget', 'struct Limits'),
    ('NativeData', 'struct DataAccessLimits'),
    ('BindingDataReference', 'struct DataBindingOptions'),
    ('ScalarValue', 'struct Binary128', 'using ScalarValue'),
    ('NativeData', 'struct MapKey', 'struct ValueInput'),
    ('AnnotationValue', 'using AnnotationValue'),
    ('MemberId', 'using NameHash'),
    ('TypeMetadata', 'enum class Extensibility'),
)


def check_values():
    path = SDK / 'xtypes/Values.hpp'
    code = tokens(path.read_text(encoding='utf-8'))
    guard = '#ifndef DDS_XTYPES_BUILD'
    cursor = unique(code, guard, path) + len(tokens(guard))
    opening = tokens('namespace dds::xtypes::detail {')
    compare(code[cursor:cursor + len(opening)], opening, path)
    cursor += len(opening)
    detail = ENGINE / 'xtypes/detail'
    sources = {}
    for header, *declarations in VALUES:
        if header not in sources:
            sources[header] = namespace(detail / (header + '.hpp'), 'dds::xtypes::detail')
        engine = sources[header]
        for declaration in declarations:
            start = unique(engine, declaration, header)
            if engine[:start].count('{') - engine[:start].count('}') != 1:
                raise ValueError(f'{header}: nested definition of {declaration}')
            if declaration.startswith(('using ', 'inline ')):
                end = engine.index(';', start)
            else:
                end = end_block(engine, start)
            if engine[end:end + 1] != [';']:
                raise ValueError(f'{header}: expected semicolon after {declaration}')
            expected = engine[start:end + 1]
            compare(code[cursor:cursor + len(expected)], expected,
                    f'{path.name} / {header}.hpp ({declaration})')
            cursor += len(expected)

    # Include every Complete and Minimal record, nested type, and alias. Only
    # the engine's hash helper is private, never exempt the surrounding DTOs.
    dto = namespace(detail / 'TypeObjectDto.hpp', 'dds::xtypes::type_object_preview')
    helper = unique(dto, 'inline EquivalenceHash equivalence_hash_bytes (', 'TypeObjectDto.hpp')
    del dto[helper:end_block(dto, helper)]
    compare(code[cursor:], ['}'] + dto + tokens('#endif'), 'Values.hpp / TypeObjectDto.hpp')


def check_contract():
    check_values()
    for header in ('Annotations.hpp', 'TypeKind.hpp'):
        path = Path('core/xtypes') / header
        public = namespace(SDK / path, 'dds::core::xtypes')
        engine = namespace(ENGINE / path, 'dds::core::xtypes')
        if header == 'Annotations.hpp':
            # Keep the shared forward declaration, classes and factory functions.
            private = unique(engine, 'namespace preview_detail { namespace model =', path)
            del engine[private:end_block(engine, private)]
        compare(public, engine, path)


if __name__ == '__main__':
    try:
        check_contract()
    except (OSError, ValueError) as error:
        raise SystemExit(f'SDK contract: {error}')
