"""Run with python3 -S before any C++ toolchain step."""
import subprocess
import sys
import tempfile
from pathlib import Path

root = Path(__file__).resolve().parents[2]
tool = root / "tools/codegen/xtypes_idlgen.py"
here = Path(__file__).resolve().parent


def invoke(*args, ok=True):
    result = subprocess.run([sys.executable, "-S", "-B", str(tool), *map(str, args)],
                            text=True, capture_output=True)
    if (result.returncode == 0) != ok:
        raise RuntimeError((args, result.stdout, result.stderr))
    if not ok and "Traceback" in result.stderr:
        raise RuntimeError(result.stderr)


with tempfile.TemporaryDirectory() as tmp:
    directory = Path(tmp)
    out = directory / "types.hpp"
    extra = directory / "Extra.idl"
    extra.write_text("module More { @final struct Envelope { ::Example::Device sample; }; };")
    for mode in ("--traditional","--modern"):
        dep = directory / "types.d"
        args = [mode, "-I", here/"shared", here/"Device.idl", extra, "-o", out, "--depfile", dep]
        invoke(*args)
        first = out.read_bytes()
        if b"Envelope" not in first or "Types.idl" not in dep.read_text():
            raise RuntimeError("missing transitive declaration or dependency")
        invoke(*args)
        if first != out.read_bytes():
            raise RuntimeError("unstable output")
        invoke(mode, root/"benchmarks/vendors/Telemetry.idl", "--metadata", "-o", out)
        if b"TypeSupport" not in out.read_bytes():
            raise RuntimeError("missing support")
    previous = out.read_bytes()
    for bad in ['#include "Extra.idl"', '#include "missing.idl"', 'struct Bad { long a; long a; };',
                'struct Bad { @id(1) long a; @id(1) long b; };',
                'struct Bad { sequence<long,0> values; };', 'struct Bad { Unknown type; };',
                'struct Bad { @key @optional long id; };', 'struct Bad { @unknown long x; };']:
        extra.write_text(bad)
        invoke("--modern",extra,"-o",out,ok=False)
        if out.read_bytes() != previous:
            raise RuntimeError("failed generation changed previous header")
print("Python-only IDL generation and negative checks passed")
