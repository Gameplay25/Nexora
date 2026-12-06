# NEXORA Development Status

Date: 2026-12-06  
Edition: NORMAL public repository  
Overall state: foundational development; no verified game execution

## Repository synchronization status

This document records the latest confirmed work in the active development workspace. The public repository source is currently behind that workspace. The items below are a development report, not a claim that all listed code has already been committed to this repository.

The most recent public repository commit before this documentation update was `50bd0fb` (2026-11-30), which hardened ignore rules for build artifacts and sensitive files.

## Confirmed development progress in the active workspace

### Container and content inspection

- XCI/HFS0/PFS0 inspection pipeline exercised against a real XCI test file.
- The secure partition inspection reported 8 NCA files, all 8 valid and 0 invalid.
- CNMT parsing identifies the application content and its program content relationship.
- NCA, NSP/XCI, section and content inspection work is present in the development workspace.

### NSO and memory foundations

- NSO header, segment, compression/hash, MOD0, and dynamic metadata inspection.
- Construction of memory images for TEXT, RODATA, DATA, and BSS.
- Multi-module mapping for MAIN and SDK with a separate stack.
- Runtime session loading and memory-region inspection.

### Dynamic linking investigation

- Experimental AArch64 relocation handling for RELATIVE, GLOB_DAT, ABS64, and JUMP_SLOT.
- MAIN/SDK symbol-resolution investigation and weak-symbol reporting.
- A real-file test log reported 411,986 relocation operations across the inspected modules and a successful link/load status in that test run.
- Important unresolved issue: the dynamic-table audit found apparent overlap between DT_RELA and DT_JMPREL ranges, while the current linker source explicitly rejects overlapping ranges. The exact dynamic-tag values used by the linker still need to be reconciled. The successful test result must not be treated as proof that this discrepancy is resolved.

### CPU and execution state

- CPU remains stopped in the current real-file loader test.
- The entrypoint has not yet been established and validated for actual execution.
- The current NCE instruction coverage is incomplete.
- No game boot or gameplay is claimed.

## Test evidence and limitations

The real XCI test is an inspection and loader/linker test. It is not a game compatibility test. The result does not demonstrate that the program's runtime dependencies, operating-system services, GPU, audio, input, or full CPU instruction set are implemented.

Do not advertise the test title as booting or playable.

## Next engineering priorities

1. Reconcile DT_RELA / DT_JMPREL addresses and sizes against the exact MAIN and SDK dynamic metadata received by the linker.
2. Verify relocation-table boundaries and prevent duplicate or misinterpreted relocation processing.
3. Resolve required runtime imports and establish the expected contract for unresolved weak SDK symbols before adding providers or stubs.
4. Identify and validate the real program entrypoint and startup sequence.
5. Complete the generic CPU/runtime path before enabling execution.
6. Port reviewed, portable core improvements into NORMAL while keeping PRO-specific GPU/Vulkan, Adreno, and compiler optimizations private.
7. Run the NORMAL test suite and Android build from the NORMAL source tree before publishing an APK.

## Release status

No new NORMAL APK is represented by this report. A new APK must be built from the synchronized NORMAL source, installed and tested on the target device, and published with its checksum and explicit runtime-test status.
