# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""OMG 1.3 배포 자료만 사용한다. 출처와 원본 해시를 검증 결과에 남긴다."""
import hashlib
import io
from pathlib import Path
import re
import subprocess
import zipfile
from lxml import etree as ET

ROOT = "https://www.omg.org/spec/DDS-XTypes/"
MAIN = "dds-xtypes_type_definition.xsd"
BODY = "dds-xtypes_type_definition_nonamespace.xsd"
XS = "{http://www.w3.org/2001/XMLSchema}"
DDS = "http://www.omg.org/dds"
base = Path("_xsd")
base.mkdir(exist_ok=True)
log = Path("_report/schema-source.txt")


def record(message):
    print(message, flush=True)
    with log.open("a") as out:
        print(message, file=out)


def fetch(url):
    record("GET "+url)
    result = subprocess.run(["curl","-fsSL","--proto","=https","--proto-redir","=https",
                             "--max-time","60","--retry","2","--max-filesize","33554432",url],
                            stdout=subprocess.PIPE)
    if result.returncode:
        record(f"curl exit {result.returncode} for {url}")
        return b""
    record("sha256 "+hashlib.sha256(result.stdout).hexdigest())
    return result.stdout


def read_xsd(data):
    if not data:
        return
    try:
        doc = ET.fromstring(data,ET.XMLParser(no_network=True,resolve_entities=False,load_dtd=False))
    except ET.XMLSyntaxError:
        record("Not XML")
        return
    if doc.tag!=XS+"schema" or doc.getroottree().docinfo.doctype:
        record("Not an XSD document")
        return
    if doc.get("targetNamespace")==DDS and doc.find(XS+"element[@name='types']") is not None:
        name=MAIN
    elif doc.get("targetNamespace") is None and doc.find(XS+"complexType[@name='typeLibrary']") is not None:
        name=BODY
    else:
        record("Unexpected schema namespace or root")
        return
    record("Accepted "+name)
    (base/name).write_bytes(data)


def needs_body():
    if not (base/MAIN).exists():
        return True
    doc=ET.parse(str(base/MAIN),ET.XMLParser(no_network=True,resolve_entities=False))
    return bool(doc.findall(XS+"include"))


for url in (ROOT+"20190301/"+MAIN,"https://www.omg.org/cgi-bin/doc?ptc/19-03-25"):
    data=fetch(url)
    if zipfile.is_zipfile(io.BytesIO(data)):
        with zipfile.ZipFile(io.BytesIO(data)) as archive:
            for item in archive.infolist():
                if Path(item.filename).name in (MAIN,BODY) and item.file_size<2_000_000:
                    read_xsd(archive.read(item))
    else:
        read_xsd(data)
    if (base/MAIN).exists() or (base/BODY).exists():
        break

if needs_body() and not (base/BODY).exists():
    read_xsd(fetch(ROOT+"20190301/"+BODY))

if needs_body() and not (base/BODY).exists():
    # 배포 링크가 끊긴 경우 같은 버전의 규범 부속서에서만 본문을 추출한다.
    record("Using DDS-XTypes 1.3 PDF Annex A for the schema body")
    pdf=fetch(ROOT+"1.3/PDF")
    if not pdf.startswith(b"%PDF"):
        raise RuntimeError("OMG 1.3 schema unavailable")
    text=subprocess.run(["pdftotext","-layout","-f","258","-l","276","-","-"],
                        input=pdf,stdout=subprocess.PIPE,check=True).stdout.decode()
    lines=[line.strip() for line in text.splitlines()
           if line.strip() and not re.fullmatch(r"(?:\d+\s+)?DDS-XTypes,\s+version\s+1\.3(?:\s+\d+)?",line.strip())]
    blocks=re.findall(r"<xs:schema\b.*?</xs:schema>","\n".join(lines),re.S)
    bodies=[b for b in blocks if 'name="typeLibrary"' in b and "targetNamespace=" not in b]
    if len(bodies)!=1:
        raise RuntimeError("Missing or ambiguous Annex A schema")
    read_xsd(bodies[0].encode())
    if not (base/BODY).exists():
        raise RuntimeError("Invalid Annex A schema")

if not (base/MAIN).exists():
    # 단독 비네임스페이스 본문이면 Annex A의 types 진입점만 구성한다.
    record("Using Annex A namespace wrapper around the 1.3 typeLibrary")
    entry=ET.Element(XS+"schema",nsmap={"xs":XS[1:-1],None:DDS},targetNamespace=DDS,
                     elementFormDefault="qualified",attributeFormDefault="unqualified")
    ET.SubElement(entry,XS+"include",schemaLocation=BODY)
    ET.SubElement(entry,XS+"element",name="types",type="typeLibrary")
    (base/MAIN).write_bytes(ET.tostring(entry))
