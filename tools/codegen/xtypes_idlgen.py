#!/usr/bin/env python3
"""Generate C++17 value types and optional static XTypes support from IDL."""
import argparse
import os
from pathlib import Path
import tempfile

from idl_model import Parser, sources
from cpp_emitter import Cpp


def replace(path, content):
    path.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.NamedTemporaryFile(dir=path.parent, delete=False, mode="w", encoding="utf-8", newline="\n") as f:
        temp = Path(f.name)
        try:
            f.write(content)
            f.close()
            os.replace(temp, path)
        finally:
            temp.unlink(missing_ok=True)


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    mapping = cli.add_mutually_exclusive_group(required=True)
    mapping.add_argument("--traditional", action="store_true")
    mapping.add_argument("--modern", action="store_true")
    cli.add_argument("files", type=Path, nargs="+")
    cli.add_argument("-I", dest="includes", action="append", default=[], type=Path)
    cli.add_argument("-o", "--output", type=Path, required=True)
    cli.add_argument("--wire", action="store_true", help="emit static TypeSupport for each aggregate")
    cli.add_argument("--metadata", action="store_true", help="include the TypeObject publication adapter")
    cli.add_argument("--depfile", type=Path)
    args = cli.parse_args()
    try:
        source, deps = sources(args.files, args.includes)
        model = Parser(source).parse()
        wire = args.wire or args.metadata
        output = Cpp(model, args.modern, wire, args.metadata).render()
        headers = []
        if wire:
            headers.append("xtypes_generated.hpp")
        if args.metadata:
            headers.append("xtypes_metadata.hpp")
        base = Path(__file__).resolve().parent
        deps.extend(base / name for name in headers + ["idl_model.py","cpp_emitter.py","xtypes_idlgen.py"])
        targets = [args.output] + [args.output.parent / h for h in headers]
        if args.depfile:
            targets.append(args.depfile)
        resolved = {path.resolve() for path in targets}
        if len(resolved)!=len(targets) or resolved.intersection(deps):
            raise ValueError("conflicting input/output paths")
        for name in headers:
            replace(args.output.parent/name, (base/name).read_text(encoding="utf-8"))
        if args.depfile:
            def escape(path):
                return path.as_posix().replace("$","$$").replace(" ","\\ ").replace("#","\\#")
            replace(args.depfile, escape(args.output)+": "+" ".join(map(escape,deps))+"\n")
        replace(args.output,output)
    except (ValueError, OSError, RecursionError) as error:
        cli.error(str(error))


if __name__ == "__main__":
    main()
