# Changelog

All notable changes to NEXORA releases are documented here. Release notes should describe user-visible changes, fixes, limitations, and verification status. Entries must not claim a feature works in-game unless that behavior has been tested.

## Unreleased

- Clarified the public NORMAL and private PRO edition boundaries.
- Added a development status snapshot documenting the current implementation stage and outstanding validation work.
- The recent local development changes have not yet been synchronized into this public repository as source code.
- No new APK is published by this entry.

## 0.2.3-diagnostics-r1

> Historical build record. This APK has not been installed and runtime-tested on a device. Do not interpret build-time validation as proof of runtime functionality.

- Experimental Android diagnostics build.
- Includes native JNI integration for file inspection.
- Includes the current experimental CPU, memory, NCA, cryptographic, and RomFS foundations present at the corresponding source revision.
- Build artifact checks previously recorded: APK signature v2/v3, zip alignment, and native dependency inspection.
- Known limitation: this is not a complete Nintendo Switch emulator and game boot/playability is not established.
