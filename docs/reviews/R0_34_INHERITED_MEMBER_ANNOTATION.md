# R0.34 inherited member annotation application

## R0.34 inherited member annotation application (2026-12-09)
- Parent WIP a987bd0ca410d3a598c191cdd54ebf653a4880d2; stable unchanged 664f4510a8510328a01d97d00143ac30fa4c05ea. Original supplied XTypes1.3 SHA256 7100e4761d0420774e4cf94d335285a624658b8b3b7f18016ab5ada82bda1aae, printed pp196,200–201 text checked; p201/physical page217 rendered and visually inspected (§7.5.2.9.6/.7). No 1.4 rule used.
- Shared candidate apply_annotation_to_member and native custom-only entry now resolve inherited aggregate MemberId to actual declaring node via existing base-first graph lookup. A private temporary TypeBuilderCore shares the single graph and invokes the existing contextual/builtin/custom lowering on that declaring node, not an independent semantic model. Validate the original derived or alias root in an outer transaction and rollback on non-Ok or exception, including derived member ID collisions. Local/alias-local path preserved; original frozen bases/snapshots unchanged. Editing the declaring node within the draft also affects its shared references in that draft; this is a native model design, not an assertion that OMG specifies this storage strategy. Inherited path incurs one additional State backup and whole-root validation; performance not measured, invalid transitional derived roots still rejected. No public PSM change or unrelated scope change.
- Tested 3-level structure and union inheritance, alias root, custom and generic application, contextual default, unit, id and mixed order, intermediate owner, invalid/nil target, derived ID collision, reimport and snapshots. Ordinary allocation failure recovery per compiler: struct custom 142/builtin 189, union custom 192/builtin 240 (763 total); existing alias and order sweeps retained. First test-only compile failed due to deleted rvalue accessor use; fixed by owning temporaries, final exact source tests pass.
- Final actual GCC14.2 Release and Clang17 Debug ASan/UBSan/LSan full CMake/Ninja 84/84 each, no diagnostics; 2 focused + 44 remaining incremental tasks per compiler on final candidate, 130/130 exact active source/build closure, 126 valid OBJ and 74 valid link records each, final Ninja no work. Manifest docs/reviews/R0_34_INHERITED_MEMBER_ANNOTATION_SOURCE_GIT_BLOBS.txt (Git blob faa8cce7fabf59b5159304b4fb1ce932b304fb51); report docs/reviews/R0_34_INHERITED_MEMBER_ANNOTATION.md.
- NEXT generic first enum insertion (Table55 and non-nil self type requirement, do not fabricate a frozen incomplete enum), remaining normative equality/consistency including provenance, exact Traditional/Modern PSM. Stage 3 parser/module provenance and Stage 4–6 closure remain open. No main/stable/CDR/Actions/paid resources/external review/native Windows/vendor approval.

## Design scope
Clause 7.5.2.9.6 requires the annotation to become observable on the identified member; 7.5.2.9.7 requires earlier immutable builds to remain unchanged. Existing effective member lookup already includes inherited struct/union declarations; previously the common candidate facade returned Unsupported for those IDs. Implementation resolves only owner handles obtained within the same graph. Private target constructor and callback are confined to the candidate binding. The most-derived root is checked after the existing semantic lowering and retained annotation storage succeed; a duplicate ID introduced at an ancestor that conflicts with a derived declaration therefore rolls back the ancestor changes as well as retained occurrences, imported schemas and metadata. Existing direct local and alias-local behavior is kept. No second arena, independently published mutable base, or new PSM ABI. Performance of the inherited backup and root validation remains to be measured. Incomplete/invalid derived roots are not specially allowed to bypass validation. The specification's behavioral requirements and this internal ownership strategy are distinct.

## Actual verification
All four changed source/test blobs exactly match the local compiled bytes. First focused build caught use of deleted rvalue reference accessors in new test code, corrected by storing the temporary descriptor/type reference. Both final focused runs 1/1, full actual repository CTest 84/84 each. Focused 2 tasks + remaining 44 per compiler, exact 130 source/build paths; 126 valid object records and 74 valid link records, zero invalid dependencies, no-op final Ninja. GCC Release; Clang Debug ASan/UBSan/LSan no diagnostics. Inherited allocation recovery positions per compiler 142+189+192+240=763; prior alias 151 builtin/108 custom and native graph order 151 custom/151 builtin retained. No fresh clean build, benchmark, independent reviewer, native Windows or vendor run in this checkpoint.

SHA256 logs:
- GCC focused build fd649454aa80031286d9ba46855a6aeddd8456e49e4801328a37bda643ebe7f5; focused CTest 6ddc8474b330472288fd67287588e215145e9ad100e5a56768d4ae12193f1757.
- GCC full build 73ccad2fc79b1d9cae7dfafae3bbc5aa80ac88aeb9bde068949b8c8878e60cc9; full CTest 9c2622dc50da31c95b6ccf5036438fc8c3decfc9a0bbea5fbe8b4dd36627e71c.
- Clang focused build e4e525cd3efbebc5173c497778daa7fd1f412066ad0ad157d4ddaa22d898a4ad; focused CTest 1b1cc06dd28bda0c7def5822e42ac25ed59c289dee9f113eec2c8aff3531c569.
- Clang full build 7a739e92d6d5a37faad81fc8c8331f0173c9415567ee0cf3feab239de06339e7; full CTest 3a75407bf68c0c196174bcf82682d44a8b1d4e3506a5ac8d15e8d505cb407a9e.

Reproduce on exact checkout, using separate retained build directories:
```sh
cmake -S . -B build-gcc -G Ninja -DXTYPES_BUILD_TESTS=ON -DXTYPES_TEST_MODULES=all -DCMAKE_BUILD_TYPE=Release
cmake --build build-gcc -j2
ctest --test-dir build-gcc -V
ninja -C build-gcc -n
cmake -S . -B build-clang -G Ninja -DXTYPES_BUILD_TESTS=ON -DXTYPES_TEST_MODULES=all -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_COMPILER=clang++ '-DCMAKE_CXX_FLAGS=-g0 -fsanitize=address,undefined -fno-omit-frame-pointer'
cmake --build build-clang -j1
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 ctest --test-dir build-clang -V
ninja -C build-clang -n
```
