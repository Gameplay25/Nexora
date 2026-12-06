# NEXORA Edition Boundaries

Last updated: 2026-12-06

## Repositories

- NORMAL: `Gameplay25/Nexora`, public.
- PRO: `Gameplay25/Nexora-Pro`, private.

They are separate repositories. Do not use shared branches or remotes to move code between them, and do not push PRO working-tree contents wholesale into NORMAL.

## NORMAL: universal and public

NORMAL is the public, universal Android edition. Its architecture should favor portable implementations, broad device compatibility, reproducible tests, and public documentation.

The following areas belong in NORMAL when implemented generically and reviewed:

- Nintendo Switch container and content formats: XCI, NSP, HFS0, PFS0, NCA, and CNMT.
- NCA metadata, generic cryptographic routines, and key-management infrastructure. Never publish actual keys or user secrets.
- RomFS, IVFC, NSO parsing, segment validation, and generic memory-image construction.
- Portable memory management, module mapping, generic relocation/linking, CPU state, decoder, and interpreter.
- Generic runtime and operating-system service interfaces that do not expose private device-specific code.
- Cross-device Android integration and tests.

## PRO: private and Snapdragon 8 Gen 1 exclusive

The following must remain in the private PRO repository unless the project owner explicitly changes this policy:

- Snapdragon 8 Gen 1 / Adreno 730-specific tuning and diagnostics.
- PRO-specific GPU and Vulkan implementation or optimizations.
- PRO-only native compiler/NCE optimizations and device-specific execution paths.
- Private benchmarks, internal diagnostics, signing material, credentials, and private release artifacts.

A generic CPU interpreter or portable loader is not PRO-only merely because it was first developed or tested in the PRO workspace. Conversely, a portable-looking file must not be copied until it has been checked for PRO-only dependencies, macros, build flags, device assumptions, and diagnostics.

## Shared-development phase

Until a build can execute games functionally, portable emulator-core progress may be incorporated into both editions. Sharing means reviewing and porting the appropriate source changes, not copying the entire PRO repository.

The public NORMAL repository must never receive:
- PRO-only GPU/Vulkan or Adreno tuning.
- PRO-only compiler optimizations.
- Private APKs, signing keys, keystores, passwords, access tokens, or credentials.
- Nintendo prod.keys/title.keys, firmware, game dumps, or copyrighted game content.
- Private logs or personal device data.

## Release and verification rules

- NORMAL APKs are built from the NORMAL source tree only.
- Every weekly APK update must correspond to a documented source revision.
- Record build success separately from installation/runtime testing.
- Never claim a game boots or is playable without reproducible evidence.
- Publish APKs through GitHub Releases with version, ABI, Android requirements, file size, SHA-256, test status, and known limitations.
