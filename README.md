# NEXORA

**NEXORA is an experimental Nintendo Switch emulator project for Android.** It is under active development. It is not a finished emulator, and compatibility, performance, stability, and game boot support are not guaranteed.

The project is being developed with a narrow hardware target in mind: Android devices using Qualcomm Snapdragon platforms, with early optimization work focused on Snapdragon 8 Gen 1 / Adreno 730. This is a development target, not a promise that the current builds run commercial games.

## Project status

NEXORA is currently in its foundational implementation stage. Work in the repository includes:

- CPU state, instruction decoding, an interpreter, and experimental Native Code Execution (NCE) components.
- Memory management, virtual memory, allocation, and page-table foundations.
- Nintendo Switch container and content parsing foundations, including PFS0, NSP, XCI, HFS0, and NCA.
- NCA section, key-area and cryptographic pipeline components.
- RomFS structures, metadata/tree/file readers, and IVFC integrity-related components.
- An early Android interface and native JNI integration for file inspection and diagnostics.

These components are not equivalent to a complete emulation pipeline. GPU emulation, operating-system services, audio, input, game compatibility, and many other systems remain incomplete or experimental.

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
- **Roadmap and design:** These documents will be added as the project documentation is synchronized from the development workspace.
- **Issues:** Use GitHub Issues to report reproducible bugs or request project improvements.

When reporting a problem, include the NEXORA version, device model, Android version, SoC/GPU, steps to reproduce, and logs with personal data and encryption keys removed.

## Legal and user-provided files

NEXORA does not distribute Nintendo games, game images, firmware, title keys, prod.keys, or copyrighted game content. Users are responsible for ensuring that any files they use are obtained and used lawfully in their jurisdiction. Never upload keys, firmware, game dumps, personal data, signing keys, passwords, or other secrets to this repository or its issue tracker.

## Development disclaimer

This repository contains experimental software. Features may be incomplete, change behavior, or be removed. No compatibility list or performance claim should be considered verified unless accompanied by reproducible testing evidence.

---

NEXORA is an independent development project and is not affiliated with, endorsed by, or sponsored by Nintendo.
