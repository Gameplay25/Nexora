# NEXORA Android build variants

NEXORA will maintain two Android application variants from one shared codebase.

## PRO development build

The private development application is the complete engineering build. It is the reference build used to develop, inspect, diagnose, and validate the emulator.

It must retain and expose:
- Import and in-memory validation of the user's own `prod.keys` file. Never commit, upload, log, or export key material.
- XCI, NSP/PFS0, and NCA inspection and loader diagnostics.
- Native/JNI status and detailed subsystem diagnostics.
- A diagnostic event log with bounded rotation, redaction, history, copy, and TXT export.
- Experimental controls and engineering-only views as they are implemented.
- New development features before they are considered for the public build.

## Normal public build

The normal build is the compact distribution variant. It shares the emulator core and user-facing game functionality, but excludes engineering-only diagnostics, internal data analysis, verbose event history, and developer controls.

It must not be a crippled or stale fork. Public fixes and validated core improvements should flow from the shared source. Only the development tooling and diagnostic UI are excluded.

## Technical separation

- Keep one shared native/core implementation.
- Use explicit build-time variant configuration for app identity, labels, feature flags, and UI entry points.
- Give the two installed apps different Android application IDs so they can coexist without replacing one another. Proposed IDs: `com.nexora.pro` and `com.nexora`.
- Never use runtime-only hiding as the security boundary for diagnostic features. Exclude PRO-only screens and diagnostic collection from the normal build at compile time where practical.
- Keep signing credentials, keystores, passwords, `prod.keys`, and user data outside Git.
- Do not call a feature implemented or validated until its source integration, tests, APK build, and device behavior have been checked.

## Development branch and release policy

The `pro-development` branch is the working line for the PRO build. The public `main` branch remains the normal distribution line. Promote shared core changes deliberately after tests; do not replace the public build with a PRO diagnostic build.

## Current baseline and known gap

The Android source currently visible on `main` is a minimal activity with a generic file picker, basic file-format inspection, and basic device memory/runtime information. It does not yet expose the complete key-import workflow or a full diagnostic center in the Android UI. Historical development notes indicate that key-manager and diagnostic-logger work exists in the local Termux workspace, but those unpushed files must be reconciled into this branch before implementation is considered restored.

The current repository snapshot does not contain a complete Gradle Android project. The build system and variant mechanism must be established from the actual Termux workspace rather than guessed from this documentation.
