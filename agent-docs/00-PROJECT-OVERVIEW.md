# 00 — Project Overview

## 1. Mission

Modernize the `d3m1n/robomongo` fork into a maintainable MongoDB desktop client while retaining the familiar Robo 3T interface and shell-centric workflow.

The release target is a Windows 10/11 x64 application with verified compatibility for MongoDB Server 4.2 and newer, up to the latest stable server version available when the release candidate is frozen.

## 2. Product principles

1. **Compatibility is demonstrated, not assumed.** Every supported server version must have recorded integration-test evidence.
2. **Preserve user workflows.** Existing connection profiles, shell workflows, document editing, browsing, and other working features should remain available.
3. **Modernize at seams.** Introduce clear interfaces around the database client, shell runtime, connection management, and UI.
4. **Avoid needless rewrites.** Reuse stable code where it is safe and maintainable; replace components that block modern compatibility or create unacceptable security/build risk.
5. **No hidden downgrade.** If a feature is unsupported by a server version, explain it in the UI and documentation.
6. **Reproducible releases.** Builds and tests must run from clean CI workers using pinned dependencies.
7. **Brand-neutral architecture.** Product name, application ID, installer display name, icons, URLs, and update metadata must be centralized and configurable. Keep Robo 3T as the current default identity.

## 3. Scope

### Required

- Windows 10 x64 and Windows 11 x64.
- MongoDB Server 4.2+ compatibility policy.
- Standalone, replica set, and sharded deployments.
- Direct TCP/TLS connections.
- Authentication methods supported by the selected official MongoDB drivers and tested in the application.
- Connection-string parsing and URI options.
- Database, collection, view, document, index, and aggregation workflows supported by the existing application.
- Modern JavaScript shell via `mongosh`, if the feasibility phase validates a supportable integration.
- Existing connection settings migration.
- Automated tests, Windows package, release notes, checksums, and GitHub Release.

### Explicitly investigate

- SSH tunneling and key formats.
- X.509 authentication.
- SCRAM-SHA-1 and SCRAM-SHA-256.
- TLS versions, certificate validation, client certificates, custom CA.
- IPv4 and IPv6.
- MongoDB Atlas and SRV connection strings.
- Query explain output, index operations, users/roles, replica set status.
- Import/export behavior and extended JSON/BSON types.

### Not required for first release

- macOS/Linux packaging.
- ARM64 Windows.
- Automatic update service unless already present and safely maintainable.
- Full parity with commercial MongoDB IDEs.
- Support for undocumented server APIs.

## 4. Compatibility terminology

Use these labels in docs and UI:

- **Supported:** feature passes automated tests for the stated server/deployment combination.
- **Best effort:** feature is expected to work but lacks full test coverage; must not be represented as fully supported.
- **Unsupported:** feature is known not to work or is intentionally unavailable.
- **Not applicable:** server/deployment does not expose the feature.

Do not use a single global “MongoDB supported” flag to imply that every feature is compatible.

## 5. Release policy

- Keep the current brand name for initial releases.
- Use semantic versioning for the fork, starting with a clearly distinct version line from upstream Robo 3T.
- Do not overwrite or impersonate upstream releases.
- Publish a Draft Release first.
- Publish only after all mandatory release gates pass and a maintainer approves the draft.
- Include supported server versions, known limitations, migration notes, dependency notices, SHA-256 checksums, and SBOM or dependency inventory.
