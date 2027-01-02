# Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-ryudegel-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Package exact B56 SDK archives on Linux, without relinking the product."""
import argparse
import hashlib
import io
from pathlib import Path
import subprocess
import tempfile
import zipfile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
DOCS = ROOT / "docs/manual"
VERSION = "v2.4.0-rc.1"
PIN = {
    "linux": "81a9057717e0b6411517b4b59ddc53a5cf8505454e103a017e0daf95caea4927",
    "windows": "bc6ec67987e93ec6bd49f140776e980a1181c54391202e5e3c59f33a45bb6730",
}
PROGRAMS = ("traditional_idl", "modern_xml")
EXAMPLES = ("CMakeLists.txt", "Reading.idl", "Reading.xml", "README.ko.md",
            "traditional_idl.cpp", "modern_xml.cpp")
MANUALS = ("XTypes-User-R2.4.ko.html", "XTypes-Developer-R2.4.ko.html", "API.ko.html")


def sha(data):
    return hashlib.sha256(data).hexdigest()


def sdk(platform, path):
    original = path.read_bytes()
    if sha(original) != PIN[platform]:
        raise ValueError(f"Unexpected B56 {platform} SDK SHA-256")
    headers = (ROOT / "product/public-headers.txt").read_text(encoding="utf-8").splitlines()
    expected = {"include/" + name for name in headers}
    if len(expected) != 21:
        raise ValueError("Unexpected header count")
    expected.update(f"share/licenses/{part}/{item}" for part in ("dds_xtypes", "dds_cdr")
                    for item in ("LICENSE", "LICENSE.ko.md", "NOTICE", "THIRD_PARTY_NOTICES.md"))
    if platform == "linux":
        expected.update(("lib/libdds_xtypes.so", "lib/libdds_xtypes.so.2"))
    else:
        expected.update(("bin/dds_xtypes.dll", "lib/dds_xtypes.lib"))
    with zipfile.ZipFile(io.BytesIO(original)) as archive:
        if sorted(archive.namelist()) != sorted(expected):
            raise ValueError("Unexpected SDK layout")
        files = {name: archive.read(name) for name in expected}
    return files


def landing(platform):
    text = (HERE / "index.html.in").read_text(encoding="utf-8")
    if platform == "linux":
        values = dict(PLATFORM="Linux x86-64", RUNTIME="Ubuntu 24.04 x86-64와 호환되는 환경에서 사용합니다.",
                      SHELL="터미널", VERIFY="sha256sum -c SHA256SUMS",
                      RUNHELP="동봉된 예제를 실행합니다. 소스에서 다시 빌드하려면 마지막에 <code>--build</code>를 붙이세요.",
                      RUN="sh examples/run-linux.sh",
                      BINARY="<code>lib/libdds_xtypes.so</code>로 링크하고 실행 시 <code>libdds_xtypes.so.2</code>를 사용합니다.")
    else:
        values = dict(PLATFORM="Windows x64", RUNTIME="Visual Studio 2022 x64 C++ 빌드 도구와 Windows SDK가 필요합니다.",
                      SHELL="PowerShell", VERIFY=r".\verify.ps1",
                      RUNHELP="MSVC로 두 예제를 빌드한 뒤 자동으로 실행합니다. 결과 파일은 <code>build-msvc</code>에 생성됩니다.",
                      RUN=r".\examples\run-windows.cmd",
                      BINARY="<code>lib/dds_xtypes.lib</code>로 링크하고 <code>bin/dds_xtypes.dll</code>을 실행 파일 옆에 둡니다.")
    for name, value in values.items():
        text = text.replace("@" + name + "@", value)
    return text.encode("utf-8")


def linux_examples(files):
    # Only the two examples are compiled. Smoke-test an extracted, relocated SDK.
    with tempfile.TemporaryDirectory(prefix="DDS XTypes ") as temp:
        root = Path(temp)
        for name, data in files.items():
            if name.startswith(("include/", "lib/", "examples/")):
                p = root / name
                p.parent.mkdir(parents=True, exist_ok=True)
                p.write_bytes(data)
        subprocess.run(["sh", "examples/run-linux.sh", "--build"], cwd=root, check=True)
        for program in PROGRAMS:
            files["bin/" + program] = (root / "build-gcc" / program).read_bytes()


def checksums(files):
    return "".join(f"{sha(files[n])}  {n}\n" for n in sorted(files)).encode("ascii")


def make(platform, files):
    for name in MANUALS:
        files["docs/" + name] = (DOCS / name).read_bytes()
    for name in EXAMPLES:
        files["examples/" + name] = (HERE / "examples" / name).read_bytes()
    files["RELEASE-NOTES.ko.md"] = (HERE / "RELEASE-NOTES.ko.md").read_bytes()
    files["index.html"] = landing(platform)
    if platform == "linux":
        files["examples/run-linux.sh"] = (HERE / "examples/run-linux.sh").read_text(encoding="utf-8").encode()
        linux_examples(files)
    else:
        for name in ("examples/run-windows.cmd", "verify.ps1"):
            files[name] = (HERE / name).read_text(encoding="ascii").replace("\n", "\r\n").encode("ascii")
    files["SHA256SUMS"] = checksums(files)
    folder = f"DDS-XTypes-{VERSION}-{platform}-x64"
    buf = io.BytesIO()
    with zipfile.ZipFile(buf, "w") as archive:
        for name in sorted(files):
            info = zipfile.ZipInfo(f"{folder}/{name}", (2027, 1, 2, 0, 0, 0))
            info.create_system = 3
            execute = platform == "linux" and name.startswith(("bin/", "lib/", "examples/run-"))
            info.external_attr = (0o100755 if execute else 0o100644) << 16
            archive.writestr(info, files[name], zipfile.ZIP_DEFLATED, compresslevel=9)
    with zipfile.ZipFile(buf) as archive:
        if any(archive.read(folder + "/" + n) != b for n, b in files.items()):
            raise ValueError("ZIP content mismatch")
    return folder + ".zip", buf.getvalue()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--linux", required=True, type=Path, help="Inner B56 Linux sdk.zip")
    parser.add_argument("--windows", required=True, type=Path, help="Inner B56 Windows sdk.zip")
    parser.add_argument("--out", type=Path, required=True)
    args = parser.parse_args()
    inputs = {os: sdk(os, getattr(args, os)) for os in PIN}
    for path, data in inputs["linux"].items():
        if path.startswith(("include/", "share/")):
            if data.replace(b"\r\n", b"\n") != inputs["windows"][path].replace(b"\r\n", b"\n"):
                raise ValueError("Platform mismatch in " + path)
    results = dict(make(os, files) for os, files in inputs.items())
    results["SHA256SUMS.txt"] = checksums(results)
    args.out.mkdir(parents=True, exist_ok=True)
    for name, data in results.items():
        (args.out / name).write_bytes(data)
        print(sha(data), name)


if __name__ == "__main__":
    main()
