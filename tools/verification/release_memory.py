# SMART DDS - Copyright (c) 2026-2027 ryudegel. All rights reserved.
# SPDX-License-Identifier: LicenseRef-SMART-DDS-Proprietary
# See LICENSE for personal study rights and restrictions on use and distribution.
"""Select release memory tests by name, independently of production timing."""
import os
from pathlib import Path
import subprocess
import tempfile
import xml.etree.ElementTree as ET

# The original seven tests are retained. All targets run in their own processes.
TESTS = """
native_fixed_scalar_test native_octet_stress_test native_loan_lease_test
native_staged_write_test native_optional_compound_test matched_receive_test
native_final_aggregate_codec_test
provider_lifetime type_provider_consumer factory_lifecycle_test
native_data_test native_data_link_test native_binding_data_reference_test
native_nested_collection_test native_nested_structure_test native_structure_text_test
native_structure_test native_scoped_block_test native_block_bytes_test
native_typed_block_extended_test native_typed_block_test native_text_test
native_text_codec_test native_dynamic_codec_test native_dynamic_codec_extended_test
primitive_collection_decode_test static_evolution_test psm_dynamic_codec_test
type_object_import_test minimal_type_object_test type_object_metadata_copy_test
type_object_scalar_sample_test xtypes_type_information_isolated minimal_xcdr2_test
complete_xcdr2_test complete_binding_consumer type_lookup_boundary_test
model_allocation_failure_test scoped_annotation_allocation_test
type_graph_draft_allocation_test loan_clone_allocation_test
xml_type_source_test binding_interop_consumer traditional_data_consumer
psm2012_data_consumer generated_static_consumer python_idl_traditional python_idl_modern
""".split()
FLAGS = "-O0 -g1 -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize-recover=all"


def detector_check():
    # A disposable negative control must be detected before trusting a clean run.
    source = """__attribute__((noinline)) void check_leak() {
        volatile char* p = new char[23]; p[0] = 1;
    }
    int main() { check_leak(); }
    """
    with tempfile.TemporaryDirectory() as tmp:
        exe = Path(tmp) / "lsan-control"
        subprocess.run([os.environ.get("CXX", "c++"), *FLAGS.split(), "-x", "c++", "-", "-o", exe],
                       check=True, text=True, input=source)
        result = subprocess.run([exe], capture_output=True, text=True)
    ok = (result.returncode != 0 and "LeakSanitizer: detected memory leaks" in result.stderr
          and "Direct leak of 23 byte" in result.stderr)
    Path("lsan-control.txt").write_text("Isolated expected leak, outside the product test results.\n"
                                        + result.stderr)
    if not ok:
        raise RuntimeError("LSan control failed, see lsan-control.txt")
    print("LeakSanitizer detected the isolated 23-byte control as expected.", flush=True)


def verify(junit):
    cases = ET.parse(junit).findall(".//testcase")
    if len(cases) != len(TESTS) or sorted(c.get("name") for c in cases) != sorted(TESTS):
        raise ValueError("Unexpected memory test inventory")
    for case in cases:
        if case.get("status") != "run" or any(case.find(k) is not None
                                               for k in ("skipped", "failure", "error")):
            raise ValueError("Incomplete memory test: " + case.get("name"))
    return len(cases)


def main():
    detector_check()
    build = Path("checked").resolve()
    subprocess.run(["cmake", "-G", "Ninja", "-S", "tools/verification/memory", "-B", build,
                    "-DCMAKE_BUILD_TYPE=Debug", "-DCMAKE_CXX_STANDARD=17",
                    "-DCMAKE_CXX_FLAGS_DEBUG=" + FLAGS, "-DXTYPES_BUILD_TESTS=ON",
                    "-DDDS_CDR_PORTABLE_ONLY=ON", "-DXTYPES_DDS_CDR_SOURCE_DIR=" + str(Path("_core").resolve()),
                    "-DXTYPES_TEST_IDLGEN=ON", "-DXTYPES_ENABLE_XML_FRONTEND=ON",
                    "-DXTYPES_ENABLE_TRADITIONAL_PREVIEW=ON", "-DXTYPES_ENABLE_PSM2012_PREVIEW=ON",
                    "-DXTYPES_BUILD_SINGLE_PRODUCT_ARCHIVE=ON"], check=True)
    subprocess.run(["cmake", "--build", build, "--parallel", "2", "--target", *TESTS], check=True)
    junit = build / "results-memory.xml"
    subprocess.run(["ctest", "--test-dir", build, "-C", "Debug", "--output-on-failure",
                    "--no-tests=error", "-R", "^(" + "|".join(TESTS) + ")$",
                    "--output-junit", junit], check=True)
    passed = verify(junit)
    with open(os.environ["GITHUB_STEP_SUMMARY"], "a", encoding="utf-8") as summary:
        print(f"### Linux · ASan / LSan / UBSan\n\n{passed}/{len(TESTS)} 통과. "
              "별도의 누수 검출 대조군은 집계에서 제외했습니다.", file=summary)


if __name__ == "__main__":
    main()
