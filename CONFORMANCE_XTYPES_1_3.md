# Initial conformance trace (not certification)
Reference: https://www.omg.org/spec/DDS-XTypes/1.3/PDF (formal/2020-02-04).
Annex B machine-readable: https://www.omg.org/spec/DDS-XTypes/20190301/dds-xtypes_typeobject.idl
| Requirement | Status/evidence |
|---|---|
| 7.2.2.2 primitive type categories; Annex B kind codes | Partial: internal 15 primitive kind tags, all 256 octet values classified in model_test. No values/wire yet. |
| 7.2.2.3 string types | Partial: narrow/wide and bound metadata; alias character element, encoding and bounds semantics not implemented. |
| 7.2.2.4 constructed types | Partial: sequence/array element and dimension metadata; zero array dimension rejected. Map, alias, enum, bitmask, bitset, annotations, structure, union, recursive graph and collection element flags pending. |
| 7.2.3 extensibility, 7.2.4 compatibility | Not implemented. |
| 7.3.4 TypeObject; Annex B | Not implemented. |
| 7.4 wire encoding | Not integrated; use dds-cdr, no duplicate. |
| 7.5.2 / Annex C dynamic binding | Not implemented. |
| IDL/XML/JSON and DDS integration | Not implemented. |
OMG issue https://issues.omg.org/issues/DDSXTY14-52: published 1.3 PDF Annex B/C has TK_INT8=0x0C and TK_UINT8=0x0D, missing from standalone machine-readable file. Follow 1.3 PDF values and record discrepancy; no wholesale beta adoption. PDF text inspected; page screenshot service failed. Recheck before full normative audit.
Fast DDS public Dynamic Language Binding documentation (https://fast-dds.docs.eprosima.com/en/latest/fastdds/xtypes/language_binding.html) compared at documentation level; no pinned vendor source audit, imported code or vendor execution yet.
