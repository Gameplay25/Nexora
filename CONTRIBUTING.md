# Contributing to NEXORA

NEXORA is experimental software. Contributions should be focused, reproducible, and honest about what has and has not been tested.

## Before opening an issue or pull request

- Search existing issues and discussions.
- Describe the problem, expected behavior, and observed behavior.
- Include the exact commit or release version.
- Include device, Android version, SoC/GPU, and relevant logs when applicable.
- Remove personal information, credentials, encryption keys, firmware, and copyrighted game data.

## Code changes

- Keep changes scoped and explain the design rationale.
- Add or update tests for behavior changes.
- Do not claim runtime compatibility based only on successful compilation.
- Preserve bounded memory use and avoid loading large game files entirely into RAM when streaming is possible.
- Do not add proprietary game content, firmware, or encryption keys.

## Pull requests

A pull request should explain:
1. What changed and why.
2. Which tests were run and their results.
3. Which device/runtime tests were performed, if any.
4. Known limitations or follow-up work.
