# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Normalize the pinned legacy Shapes inputs in the build tree, never in-place."""
import hashlib
from pathlib import Path
import re
import sys
import xml.etree.ElementTree as ET
from zipfile import ZipFile
from io import BytesIO

BLOBS = {
    "ShapeType.idl": "18a6140e99dc9e350b15143a8a72f8e5a0f08b3d",
    "ShapeType.xml": "6c48472cba570e3fdbab582313423b6a86f97754",
    "compatibility_matrix.xlsx": "32ef64b5032abd7d029fe0834b2535bf4c703e07",
}
NAMES = [f"Shape{i}{ext}" for ext in
         ("Default", "Final", "Extensible", "Mutable", "MutableExplicitID")
         for i in range(1, 6)]


def read_blob(folder, name):
    data = (folder / name).read_bytes()
    digest = hashlib.sha1(f"blob {len(data)}\0".encode() + data).hexdigest()
    if digest != BLOBS[name]:
        raise ValueError(f"Unexpected upstream revision for {name}")
    return data


def normalized_idl(source):
    # The 2015 IDL uses vendor comment annotations following declarations.
    result = []
    start = None
    for line in source.splitlines():
        declaration, _, annotations = line.partition("//")
        if declaration.strip().startswith("struct "):
            start = len(result)
        ext = re.search(r"@Extensibility\(\s*(\w+)_EXTENSIBILITY", annotations)
        if ext:
            kind = {"FINAL": "final", "EXTENSIBLE": "appendable", "MUTABLE": "mutable"}[ext[1]]
            result[start] = f"@{kind} " + result[start]
        key = "@key " if "@Key" in annotations else ""
        member_id = re.search(r"@ID\(\s*(\d+)", annotations)
        explicit = f"@id({member_id[1]}) " if member_id else ""
        result.append(key + explicit + declaration.strip())
    return "\n".join(result) + "\n"


def baseline(data):
    # Sheet1 B13 is PUB\SUB. C14:AA38 stores fills, not boolean values.
    with ZipFile(BytesIO(data)) as book:
        styles = ET.fromstring(book.read("xl/styles.xml"))
        sheet = ET.fromstring(book.read("xl/worksheets/sheet1.xml"))
        theme = ET.fromstring(book.read("xl/theme/theme1.xml"))
    if theme.find(".//{*}accent3")[0].get("val") != "9BBB59":
        raise ValueError("Unexpected theme")
    fills = styles.find("{*}fills")
    formats = styles.find("{*}cellXfs")
    cells = {c.get("r"): c for c in sheet.iter() if c.tag.endswith("}c")}
    rows = []
    for writer in range(25):
        row = ""
        for reader in range(25):
            col = chr(67 + reader) if reader < 24 else "AA"
            cell = cells.get(f"{col}{writer + 14}")
            style = int(cell.get("s", "0")) if cell is not None else 0
            fill = fills[int(formats[style].get("fillId"))]
            color = fill.find(".//{*}fgColor")
            if color is None:
                row += "?"
            elif color.get("rgb") == "FFFF0000":
                row += "N"
            elif color.get("rgb") == "FF9BBB59" or color.get("theme") == "6":
                row += "Y"
            else:
                raise ValueError(f"Unexpected fill at {col}{writer + 14}")
        rows.append(row)
    if [sum(row.count(k) for row in rows) for k in "YN?"] != [54, 271, 300]:
        raise ValueError("Incomplete or changed compatibility matrix")
    return rows


def main(src, dst):
    if src.resolve() == dst.resolve():
        raise ValueError("Use a separate output directory")
    idl = normalized_idl(read_blob(src, "ShapeType.idl").decode())
    xml = ET.fromstring(read_blob(src, "ShapeType.xml"))
    for node in xml.findall("struct"):
        if node.get("extensibility") == "extensible":
            node.set("extensibility", "appendable")
    if sorted(n.get("name") for n in xml.findall("struct")) != sorted(NAMES):
        raise ValueError("Unexpected XML names")
    if sorted(re.findall(r"\bstruct\s+(\w+)", idl)) != sorted(NAMES):
        raise ValueError("Unexpected IDL names")
    rows = baseline(read_blob(src, "compatibility_matrix.xlsx"))
    dst.mkdir(parents=True, exist_ok=True)
    (dst / "shapes.idl").write_text(idl, encoding="utf-8")
    ET.ElementTree(xml).write(dst / "shapes.xml", encoding="utf-8")
    (dst / "baseline.txt").write_text("".join(f"{n} {r}\n" for n, r in zip(NAMES, rows)), encoding="utf-8")
    print("25 types, 625 directed pairs, 325 colored cells, 300 unmarked cells")


if __name__ == "__main__":
    main(Path(sys.argv[1]), Path(sys.argv[2]))
