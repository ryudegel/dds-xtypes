#!/usr/bin/env python3
# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Generate C++17 value types and optional static XTypes support from IDL."""
import argparse
import os
import json
from dataclasses import asdict
from pathlib import Path
import tempfile
import shutil

from idl_model import Parser, sources
from cpp_emitter import Cpp


def publish(outputs):
    """Stage the entire generation before publishing, with the main file last."""
    staged = []
    installed = []
    retained = set()
    try:
        for path, content in outputs:
            path.parent.mkdir(parents=True, exist_ok=True)
            directory = Path(tempfile.mkdtemp(dir=path.parent))
            staged.append((path, directory))
            with (directory / "new").open("w", encoding="utf-8", newline="\n") as stream:
                stream.write(content)
            if path.is_symlink():
                (directory / "old").symlink_to(os.readlink(path))
            elif path.exists():
                if not path.is_file():
                    raise ValueError(f"not an output file: {path}")
                shutil.copy2(path, directory / "old")
        for path, directory in staged:
            os.replace(directory / "new", path)
            installed.append((path, directory))
    except BaseException as failure:
        # Restore all earlier outputs even if one recovery operation fails.
        for path, directory in reversed(installed):
            old = directory / "old"
            try:
                if old.exists() or old.is_symlink():
                    os.replace(old, path)
                else:
                    path.unlink(missing_ok=True)
            except OSError:
                retained.add(directory)
        if retained:
            raise OSError("incomplete rollback, inspect " + ", ".join(map(str, retained))) from failure
        raise
    finally:
        for _, directory in staged:
            if directory not in retained:
                shutil.rmtree(directory, ignore_errors=True)


def replace(path, content):
    """Keep the single-output API for existing generator clients."""
    publish([(path, content)])


def schema_json(model):
    document = {"format": "dds-xtypes/idl-model-v1",
                "types": [asdict(d) for d in model.declarations.values()],
                "constants": model.constants,
                "annotations": {k: {n: [asdict(t), v] for n, (t,v) in params.items()}
                                for k,params in model.custom.items()}}
    return json.dumps(document, sort_keys=True, indent=2) + "\n"


def _escaped_names(model, profile):
    """RTI 출력에 복원할 이스케이프 식별자만 모델 전체에서 한 번 수집한다."""
    if profile != "rti":
        return set()
    from idl_model import TOKEN
    return {tok[1:] for tok in TOKEN.findall(model.source) if tok.startswith("_")}


def schema_xml(model, profile="omg", events=None):
    """Emit the type subset understood by XmlTypeSource."""
    return _schema_xml(model, profile, events, _escaped_names(model, profile))


def _schema_xml(model, profile, events, escaped_names):
    """전체 또는 분할 문서의 선언을 공통 식별자 표기로 직렬화한다."""
    import xml.etree.ElementTree as ET
    from idl_model import PRIMITIVES

    def spelling(name):
        return "_"+name if profile=="rti" and name in escaped_names else name

    def qualified(name):
        return ("" if profile=="rti" else "::")+"::".join(map(spelling,name.split("::")))

    primitive = {"octet":"byte", "char":"char8", "wchar":"char16",
                 "short":"int16", "unsigned short":"uint16", "long":"int32",
                 "unsigned long":"uint32", "long long":"int64", "unsigned long long":"uint64",
                 "float":"float32", "double":"float64"}

    def simple(t):
        if t.kind in PRIMITIVES:
            return {"type": primitive.get(t.kind, t.kind)}
        if t.kind in ("string","wstring"):
            return {"type":t.kind, **({"stringMaxLength":str(t.bound)} if t.bound else {})}
        if t.kind in model.declarations:
            return {"type":"nonBasic", "nonBasicTypeName":qualified(t.kind)}
        raise ValueError("XML collection nesting requires a named typedef")

    def attributes(t):
        result = {}
        if t.kind == "map":
            result["mapMaxLength"] = str(t.bound or -1)
            for name, value in simple(t.args[0]).items():
                result["mapKey"+name[0].upper()+name[1:]] = value
            t = t.args[1]
        if t.kind == "array":
            result["arrayDimensions"] = ",".join(map(str,t.args[1:]))
            t = t.args[0]
        if t.kind == "sequence":
            result["sequenceMaxLength"] = str(t.bound or -1)
            t = t.args[0]
        return result | simple(t)

    if profile=="rti":
        document = ET.Element("dds")
        root = ET.SubElement(document,"types")
    else:
        document = root = ET.Element("types", xmlns="http://www.omg.org/dds")
    # 모듈을 다시 열어 의존 타입과 사용 선언의 원래 순서를 유지한다.
    stack = [("", root)]

    def owner(full):
        *parts, name = full.split("::")
        common = 0
        while common < len(parts) and common+1 < len(stack) and stack[common+1][0] == parts[common]:
            common += 1
        del stack[common+1:]
        for part in parts[common:]:
            stack.append((part,ET.SubElement(stack[-1][1],"module",name=spelling(part))))
        return stack[-1][1], spelling(name)

    def case_token(t, label):
        if label is None:
            return "default"
        while t.kind in model.declarations:
            decl = model.declarations[t.kind]
            if decl.kind == "enum":
                scope = decl.name.rpartition("::")[0]
                for literal, value in decl.values.items():
                    if value == label:
                        token = qualified((scope+"::" if scope else "")+literal)
                        return "("+token+")" if profile=="rti" else token
                raise ValueError("unknown enum case in "+decl.name)
            if decl.kind != "typedef":
                raise ValueError("unsupported discriminator "+decl.name)
            t = decl.target
        if t.kind == "boolean":
            return str(bool(label)).upper()
        return str(label)

    if model.custom:
        raise ValueError("custom annotation definitions require JSON export")
    for _, event, full in model.xml_events if events is None else events:
        if event=="include":
            del stack[1:]
            ET.SubElement(root,"include" if profile=="rti" else "include2",file=full)
            continue
        parent, name = owner(full)
        if event=="forward":
            ET.SubElement(parent,"forward_dcl",name=name,kind=model.forward_names[full])
            continue
        if event=="const":
            typ, literal = model.const_decls[full]
            attrs = simple(typ)
            # Annex A의 constDecl에는 stringMaxLength가 없다.
            attrs.pop("stringMaxLength",None)
            ET.SubElement(parent,"const",attrs,name=name,value=literal)
            continue
        d = model.declarations[full]
        node = ET.SubElement(parent,d.kind,name=name)
        if d.kind == "typedef":
            node.attrib.update(attributes(d.target))
            continue
        if d.kind in ("enum","bitmask"):
            if "bit_bound" in d.annotations:
                node.set("bitBound",str(d.annotations["bit_bound"]))
            for literal, number in d.values.items():
                if d.kind == "enum":
                    ET.SubElement(node,"enumerator",name=spelling(literal),value=str(number))
                else:
                    ET.SubElement(node,"flag",name=spelling(literal),position=str(number))
            continue
        node.set("extensibility",d.ext)
        if d.base:
            node.set("baseType",qualified(d.base))
        if "autoid" in d.annotations:
            node.set("autoid", "hash" if d.annotations["autoid"] in ("hash",True) else "sequencial")
        if "nested" in d.annotations:
            node.set("nested",str(d.annotations["nested"]).lower())
        if d.kind == "union":
            ET.SubElement(node,"discriminator",simple(d.target))
        for m in d.members:
            container = node
            attrs = attributes(m.type)
            if "external" in m.annotations and m.type.kind in ("map","sequence","array"):
                raise ValueError("XML external collection requires a named typedef")
            if m.cases:
                if "id" in m.annotations or "must_understand" in m.annotations:
                    raise ValueError("XML union branch id or must_understand unsupported by XmlTypeSource")
                container = ET.SubElement(node,"case")
                for label in m.cases:
                    ET.SubElement(container,"caseDiscriminator",value=case_token(d.target,label))
            elif "id" in m.annotations:
                attrs["id"] = str(m.id)
            for flag in ("key","optional","external","must_understand"):
                if flag in m.annotations:
                    attrs["mustUnderstand" if flag=="must_understand" else flag] = str(m.annotations[flag]).lower()
            ET.SubElement(container,"member",attrs,name=spelling(m.name))
    ET.indent(document)
    return ET.tostring(document, encoding="unicode", xml_declaration=True) + "\n"


def split_xml(model, trace, deps, entry, output, profile):
    """Reconstruct the active include graph without re-parsing isolated files."""
    from bisect import bisect_right
    base = Path(os.path.commonpath([p.parent for p in deps]))
    destinations = {p:output.parent/p.relative_to(base).with_suffix(".xml") for p in deps}
    root = entry.resolve()
    destinations[root] = output
    # 로컬 로더는 '..'를 거부한다. 상위 경로가 필요한 그래프만 한 폴더에
    # 배치해, 여러 부모가 공유하는 파일은 항상 같은 경로로 한 번만 생성한다.
    if any(not destinations[child].is_relative_to(destinations[parent].parent)
           for _, parent, child in trace["edges"]):
        folder = output.parent / (output.name + ".includes")
        children = sorted((p for p in deps if p != root), key=lambda p: p.relative_to(base).as_posix())
        for index, path in enumerate(children, 1):
            destinations[path] = folder / f"{index:04d}.xml"
    if len(set(p.resolve() for p in destinations.values()))!=len(deps):
        raise ValueError("two IDL files map to one XML destination")
    events = {p:[] for p in deps}
    for line, source, target in trace["edges"]:
        location = destinations[target].relative_to(destinations[source].parent)
        events[source].append((line,"include",location.as_posix()))
    newlines = [i for i,c in enumerate(model.source) if c=="\n"]
    for offset, kind, name in model.xml_events:
        line = bisect_right(newlines,offset)
        source = trace["lines"][line]
        events[source].append((line,kind,name))
    # 분할 파일 수만큼 전체 IDL을 다시 토큰화하지 않는다.
    escaped_names = _escaped_names(model, profile)
    return {destinations[p]:_schema_xml(model,profile,sorted(items,key=lambda x:x[0]),escaped_names)
            for p,items in events.items()}


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    mapping = cli.add_mutually_exclusive_group(required=True)
    mapping.add_argument("--traditional", action="store_true")
    mapping.add_argument("--modern", action="store_true")
    mapping.add_argument("--xml", action="store_true", help="export DDS XML type definitions")
    mapping.add_argument("--json", action="store_true", help="export resolved IDL model JSON")
    layout = cli.add_mutually_exclusive_group()
    layout.add_argument("--flatten",action="store_true",help="expand IDL dependencies (default)")
    layout.add_argument("--preserve-includes",action="store_true",help="write the XML dependency tree below the output directory")
    cli.add_argument("--profile",choices=("omg","rti"),help="XML representation (default omg)")
    cli.add_argument("files", type=Path, nargs="+")
    cli.add_argument("-I", dest="includes", action="append", default=[], type=Path)
    cli.add_argument("-o", "--output", type=Path)
    cli.add_argument("--support", metavar="TYPE", help="emit a legacy static support header")
    cli.add_argument("--wire", action="store_true", help="emit static TypeSupport for each aggregate")
    cli.add_argument("--metadata", action="store_true", help="include the TypeObject publication adapter")
    cli.add_argument("-D", dest="defines", action="append", default=[])
    cli.add_argument("--manifest", type=Path, help="resolved IDL declarations and annotations (JSON)")
    cli.add_argument("--depfile", type=Path)
    args = cli.parse_args()
    if args.output is None:
        if (args.xml or args.json or len(args.files)!=2 or
                args.files[-1].suffix.lower() not in (".h",".hpp",".hxx")):
            cli.error("specify the output path with -o")
        args.output = args.files.pop()  # Previous single-file CLI syntax.
    try:
        if not args.xml and (args.profile or args.preserve_includes or args.flatten):
            raise ValueError("XML profile and layout options require --xml")
        if args.preserve_includes and len(args.files)!=1:
            raise ValueError("--preserve-includes requires one entry IDL")
        profile = args.profile or "omg"
        trace = {"lines":[], "edges":[]} if args.preserve_includes else None
        extra = {}
        source, deps = sources(args.files, args.includes, args.defines,trace=trace)
        model = Parser(source).parse()
        wire = args.wire or args.metadata
        if (args.xml or args.json) and wire:
            raise ValueError("--wire and --metadata require a C++ mapping")
        if args.support is not None:
            if wire or args.json or args.xml:
                raise ValueError("--support requires a standalone C++ mapping")
            from support_emitter import Support
            output = Support(model,args.modern).render(args.support)
        elif args.preserve_includes:
            extra = split_xml(model,trace,deps,args.files[0],args.output,profile)
            output = extra.pop(args.output)
        else:
            output = (schema_xml(model,profile) if args.xml else schema_json(model) if args.json
                      else Cpp(model, args.modern, wire, args.metadata).render())
        headers = []
        if wire:
            headers.append("xtypes_generated.hpp")
        if args.metadata:
            headers.append("xtypes_metadata.hpp")
        base = Path(__file__).resolve().parent
        deps.extend(base / name for name in headers + ["idl_model.py","cpp_emitter.py","xtypes_idlgen.py"])
        if args.support is not None:
            deps.append(base/"support_emitter.py")
        targets = [args.output,*extra] + [args.output.parent / h for h in headers]
        if args.depfile:
            targets.append(args.depfile)
        if args.manifest:
            targets.append(args.manifest)
            manifest = schema_json(model)
        resolved = {path.resolve() for path in targets}
        if len(resolved)!=len(targets) or resolved.intersection(deps):
            raise ValueError("conflicting input/output paths")
        for path, content in extra.items():
            if not path.resolve().is_relative_to(args.output.parent.resolve()):
                raise ValueError("XML output escapes destination")
        outputs = list(extra.items())
        for name in headers:
            outputs.append((args.output.parent/name, (base/name).read_text(encoding="utf-8")))
        if args.depfile:
            def escape(path):
                return path.as_posix().replace("$","$$").replace(" ","\\ ").replace("#","\\#")
            outputs.append((args.depfile, " ".join(escape(p) for p in [args.output,*extra])+": "+" ".join(map(escape,deps))+"\n"))
        if args.manifest:
            outputs.append((args.manifest, manifest))
        outputs.append((args.output, output))
        publish(outputs)
    except (ValueError, OSError, RecursionError) as error:
        cli.error(str(error))


if __name__ == "__main__":
    main()
