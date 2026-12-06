# Pinned external reference sources (R0.2)
No vendor source imported or linked. Review scope limited to listed files; not independent interoperability tests.
| Project | immutable reference | license observed |
|---|---|---|
| Fast DDS v3.6.3 | 16c31a885b99c966431cf66c6acba14e955141aa | Apache-2.0 |
| Cyclone DDS 0.10.5 | 2cdd114cbd18340c606573b4cc8dc20cc161ec5a | EPL-2.0 or EDL-1.0 |
| OpenDDS v3.34.0 | 1a9f3ccca65c8933f2698a7cd45a1cef54c64780 | OpenDDS copyright/license terms; retain notices for reuse |
| RTI 7.7 | public manuals only | proprietary |
Fast DDS: src/cpp/fastdds/xtypes/dynamic_types/DynamicTypeBuilderFactoryImpl.cpp blob 78d3e40b77f667992159ff5bcab53bc55705e612. Reviewed CompleteTypeObject dispatch for alias/map/enum/bitmask; supports separate conversion functions per kind. No adoption of vendor validation policy.
Cyclone DDS: src/core/ddsi/src/ddsi_xt_typeinfo.c blob 1a3783a24fb28ebbd81508b2e55b99b00933f84f acquired; detailed model/assignability implementation review pending.
OpenDDS: dds/DCPS/XTypes/DynamicTypeImpl.cpp blob 7e96fe621d06ace66307c63faff46c630b961002, lines 1–100 reviewed. Descriptor reference ownership and separate member name/ID lookup illustrate binding/model separation; no copied source or CORBA dependency.
RTI public 7.7 API: https://community.rti.com/static/documentation/connext-dds/7.7.0/doc/api/connext_dds/api_cpp2/index.html . Detailed API mapping and runtime tests pending; RTI runtime deferred by owner.
Fast DDS-Gen, Cyclone IDLC and newer Cyclone comparison pin/review pending. These pins are reference versions, not claims of latest releases. OMG normative semantics prevail. No vendor SDK or third-party source in build.
