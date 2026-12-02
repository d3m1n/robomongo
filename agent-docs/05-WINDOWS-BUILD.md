# 05 — Windows Build and Packaging

## Supported platform

- Windows 10 x64.
- Windows 11 x64.
- No ARM64 or 32-bit deliverable in the initial scope.

The minimum Windows 10 build number must be selected after dependency/runtime compatibility is audited and then documented. Do not promise every historical Windows 10 release without testing.

## Toolchain policy

Select and pin a reproducible toolchain after the audit:
- Visual Studio/MSVC x64;
- CMake and any retained legacy build tools;
- Qt and required Qt modules;
- OpenSSL and SSH dependencies;
- MongoDB driver;
- Node.js/`mongosh` runtime;
- packaging tool.

Prefer supported, security-maintained versions. Avoid mixing incompatible compiler ABIs or arbitrary prebuilt libraries.

## Build stages

1. Restore pinned dependencies.
2. Configure x64 Release build.
3. Compile application and helper processes.
4. Run unit tests.
5. Stage runtime dependencies.
6. Run dependency and license inventory.
7. Package installer and portable ZIP if feasible.
8. Verify signatures if signing is configured.
9. Install and launch on clean Windows 10 and Windows 11 test machines.
10. Run smoke and integration tests against external MongoDB test services.

## Deliverables

At minimum:
- signed or unsigned installer, with signing status clearly stated;
- portable ZIP if the packaging design supports it;
- SHA-256 checksum file;
- release notes;
- dependency/license notices;
- SBOM or machine-readable dependency inventory;
- test report and compatibility matrix.

Do not label a build as signed unless Authenticode verification succeeds.

## Installer requirements

- Upgrade existing Robo 3T settings safely.
- Do not overwrite or delete user data.
- Provide a clear install path and uninstall behavior.
- Install required runtime components in a predictable location.
- Avoid requiring users to install Node.js, Qt, Visual Studio, or developer tools manually unless this is an explicit documented choice.
- Ensure Windows Defender/SmartScreen implications are documented.
- Use stable application identifiers and configurable product metadata.
- Support spaces and non-ASCII characters in install and user-data paths.
- Test standard user permissions; elevate only when required.

## Clean-machine verification

Use fresh Windows 10 and Windows 11 x64 VMs:
- no Visual Studio;
- no Qt SDK;
- no Node.js;
- no MongoDB tools;
- no inherited PATH dependencies.

Install, launch, connect, run shell query, browse collection, edit document, close/reopen, and uninstall. Confirm user data behavior.

## Reproducibility

Record source commit, dependency lock/manifest, toolchain versions, build workflow run, artifact hashes, and build logs. A release artifact must be traceable to a commit.
