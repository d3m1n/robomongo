# 07 — CI/CD and GitHub Release

## Workflow design

Create separate workflows where useful:
- `ci.yml`: build, static checks, unit tests;
- `integration.yml`: MongoDB version/topology matrix;
- `windows-e2e.yml`: Windows 10/11 UI and clean-install tests;
- `release.yml`: build signed/unsigned release artifacts and create Draft Release.

Use GitHub-hosted Windows runners where they meet requirements. If a required Windows 10 environment is not available as a hosted runner, use a controlled self-hosted runner or a reproducible VM test stage. Do not claim Windows 10 validation based only on Windows 11.

## Trigger policy

- Pull requests: fast checks, build, unit tests, selected integration tests.
- Main branch: full CI and integration matrix.
- Release tag: full release pipeline.
- Draft Release: generated only after mandatory checks succeed.
- Publication: manual maintainer approval.

## Permissions and secrets

- Set minimal `permissions` per job.
- Pin third-party GitHub Actions to immutable commit SHAs.
- Do not use `pull_request_target` to execute untrusted PR code with secrets.
- Never expose signing credentials to fork PRs.
- Store signing credentials in GitHub Secrets or a dedicated signing service.
- Use OIDC where supported instead of long-lived cloud credentials.
- Protect release environments with required reviewers.

## Release pipeline

1. Validate tag and version.
2. Check clean source state and changelog.
3. Build Windows x64 Release.
4. Run unit/static checks.
5. Run MongoDB compatibility tests.
6. Run Windows 10/11 clean-machine tests.
7. Generate SBOM and license notices.
8. Generate SHA-256 checksums.
9. Optionally Authenticode-sign installer and verify signature.
10. Upload artifacts.
11. Generate release notes from changelog and test matrix.
12. Create Draft GitHub Release.
13. Require maintainer approval.
14. Publish release.
15. Verify public assets and checksums after publication.

## Release asset naming

Use stable, predictable names, for example:
- `Robo3T-<version>-Windows-x64-Setup.exe`
- `Robo3T-<version>-Windows-x64-Portable.zip`
- `SHA256SUMS.txt`
- `SBOM.spdx.json` or another selected standard
- `THIRD-PARTY-NOTICES.txt`

Actual installer extension depends on the chosen packaging technology.

## Release notes

Must include:
- highlights;
- breaking changes;
- MongoDB versions tested;
- supported topologies and authentication;
- Windows versions tested;
- shell runtime version;
- known limitations;
- migration notes;
- security fixes;
- dependency notices;
- checksums and signature status.

## Branch protection

Require:
- CI success;
- review/approval;
- no unresolved high/critical security finding;
- no direct pushes to protected release branch;
- signed tags if project policy enables them.

## Rollback

Keep previous release artifacts available. Document how to:
- withdraw a broken release;
- publish a corrective release;
- preserve user data;
- disable a problematic update path;
- communicate a security issue.
