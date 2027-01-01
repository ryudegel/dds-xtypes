# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Create the compatibility fixtures from IDL without a target executable."""
from pathlib import Path
import sys

here = Path(__file__).resolve().parent
sys.path.insert(0, str(here.parents[1] / "tools/codegen"))
from idl_model import Parser, sources
from support_emitter import Profile, GenerationPlan

model = Parser(sources([here/"StaticFixture.idl"], [])[0]).parse()
profile = Profile("XCDR2", "LITTLE", 64)
targets = [
    ("Classic", "Packet", False, None),
    ("Modern", "Packet", True, None),
    ("Choice", "Choice", True, None),
    ("Bound", "Packet", False, profile),
    ("BoundChoice", "Choice", True, profile),
    ("BoundArray", "Pair", True, profile),
    ("BoundOctets", "Octets", True, profile),
]
requests = [(stem,root,modern,policy,"fixture") for stem,root,modern,policy in targets]
GenerationPlan.compile(model,requests).emit(Path(sys.argv[1]))
