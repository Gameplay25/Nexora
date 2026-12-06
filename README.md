# NEXORA

**NEXORA is an experimental, independent Nintendo Switch emulator project for Android.** It is under active development. It is not a finished emulator, and compatibility, performance, stability, and game boot support are not guaranteed.

## Editions

NEXORA is organized into two separate repositories and development channels:

- **NEXORA NORMAL** ([this public repository](https://github.com/Gameplay25/Nexora)): the universal, public edition. Its long-term goal is broad Android device compatibility.
- **NEXORA PRO** ([private repository](https://github.com/Gameplay25/Nexora-Pro)): a private edition reserved for Snapdragon 8 Gen 1 / Adreno 730 devices and its device-specific optimizations.

Until NEXORA can execute games reliably, portable emulator-core improvements may be shared between the editions. Hardware-specific GPU/Vulkan work, Adreno tuning, private diagnostics, and PRO-only compiler optimizations must remain outside this public repository. See [Edition Boundaries](docs/EDITION_BOUNDARIES.md).

## Project status

NEXORA is in its foundational implementation stage. The public source currently contains work in areas including:

- CPU state, instruction decoding, an interpreter, and experimental Native Code Execution (NCE) components.
- Memory management, virtual memory, allocation, and page-table foundations.
- Nintendo Switch container and content parsing foundations, including PFS0, NSP, XCI, HFS0, and NCA.
- NCA section, key-area and cryptographic pipeline components.
- RomFS structures, metadata/tree/file readers, and IVFC integrity-related components.
- An early Android interface and native JNI integration for file inspection and diagnostics.

The active development workspace has progressed beyond the current public repository snapshot. Recent local work includes CNMT-driven program selection, NSO parsing and memory-image construction, multi-module memory mapping, and experimental dynamic relocation/linking. These changes are **not yet represented as merged source code in this public repository** and must be reviewed, classified, ported, and tested before being published here.

These components are not equivalent to a complete emulation pipeline. GPU emulation, operating-system services, audio, input, game compatibility, and many other systems remain incomplete or experimental. No game is currently claimed to boot or run correctly.

For the detailed snapshot and limitations, see [Development Status (2026-12-06)](docs/DEVELOPMENT_STATUS_2026-12-06.md).

## Downloads

Official Android APK builds will be published on the **[GitHub Releases page](https://github.com/Gameplay25/Nexora/releases)**.

Each release should include:
- The exact version and build channel (experimental, prerelease, or stable).
- A human-readable list of changes, fixes, and known issues.
- Supported Android version and ABI information when verified.
- APK file size and SHA-256 checksum.
- Clear test status. A build that has not been installed and run on a device will be labeled as not runtime-tested.

Do not treat an experimental APK as a stable release. Back up important data before installing development builds. Android may block installation if the APK signature differs from a previously installed build.

## How to follow development

- **Releases:** [Download APKs and read version notes](https://github.com/Gameplay25/Nexora/releases)
- **Changelog:** [CHANGELOG.md](CHANGELOG.md)
- **Edition boundaries:** [docs/EDITION_BOUNDARIES.md](docs/EDITION_BOUNDARIES.md)
- **Development status:** [docs/DEVELOPMENT_STATUS_2026-12-06.md](docs/DEVELOPMENT_STATUS_2026-12-06.md)
- **Issues:** Use GitHub Issues to report reproducible bugs or request project improvements.

When reporting a problem, include the NEXORA version, device model, Android version, SoC/GPU, steps to reproduce, and logs with personal data and encryption keys removed.

## Legal and user-provided files

NEXORA does not distribute Nintendo games, game images, game updates, firmware, title keys, prod.keys, or copyrighted game content. Users are responsible for ensuring that any files they use are obtained and used lawfully in their jurisdiction. Never upload keys, firmware, game dumps, personal data, signing keys, passwords, or other secrets to this repository or its issue tracker.

## Development disclaimer

This repository contains experimental software. Features may be incomplete, change behavior, or be removed. No compatibility list or performance claim should be considered verified unless accompanied by reproducible testing evidence.

---

NEXORA is an independent development project and is not affiliated with, endorsed by, or sponsored by Nintendo.
