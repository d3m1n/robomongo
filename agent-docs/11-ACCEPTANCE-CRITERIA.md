# 11 — Acceptance Criteria and Release Checklist

## Product acceptance

- [ ] Application retains recognizable Robo 3T workflows and layout.
- [ ] Product branding values are centralized and future-renamable.
- [ ] Existing settings migrate without data loss.
- [ ] All retained features have been inventoried and tested.
- [ ] Any removed/deferred feature has a documented decision and release note.

## MongoDB acceptance

- [ ] MongoDB 4.2 passes the mandatory compatibility suite.
- [ ] Latest stable MongoDB Server at release freeze passes the mandatory suite.
- [ ] Intermediate supported versions have recorded test evidence.
- [ ] Standalone connection tested.
- [ ] Replica set tested.
- [ ] Sharded topology tested for applicable features.
- [ ] URI and SRV behavior tested where applicable.
- [ ] Authentication methods claimed as supported have end-to-end evidence.
- [ ] TLS validation and custom CA scenarios tested.
- [ ] IPv4/IPv6 tested.
- [ ] BSON round-trip tests pass without loss.
- [ ] Compatibility matrix and known limitations are published.

## Shell acceptance

- [ ] `mongosh` runtime version pinned and documented.
- [ ] Secure connection hand-off implemented.
- [ ] Multiple shell sessions work independently.
- [ ] Output, errors, cancellation, and timeouts work.
- [ ] Shell process crash is handled safely.
- [ ] Shell history and startup script behavior documented.
- [ ] Core shell E2E tests pass against minimum and latest server versions.

## Windows acceptance

- [ ] Release x64 build succeeds from clean checkout.
- [ ] Windows 10 x64 clean-machine install test passes.
- [ ] Windows 11 x64 clean-machine install test passes.
- [ ] No developer tools required on target machine.
- [ ] Installer upgrade and uninstall tested.
- [ ] Non-ASCII and long paths tested.
- [ ] No missing runtime DLLs.
- [ ] Application starts and exits cleanly.
- [ ] Portable build tested if published.

## Quality and security acceptance

- [ ] Unit tests pass.
- [ ] Mandatory integration tests pass.
- [ ] Critical E2E tests pass.
- [ ] Static analysis and dependency scans completed.
- [ ] No unresolved Critical/High security issue.
- [ ] Secrets redacted from logs and diagnostics.
- [ ] No known data-loss defect.
- [ ] License and redistribution review completed.
- [ ] SBOM/dependency inventory generated.

## Release acceptance

- [ ] Version and changelog finalized.
- [ ] Release notes list tested MongoDB and Windows versions.
- [ ] Installer and portable assets (if applicable) uploaded.
- [ ] SHA-256 checksums generated and verified.
- [ ] Signature status accurately stated.
- [ ] Third-party notices included.
- [ ] CI/test reports retained.
- [ ] Draft Release created from the intended commit.
- [ ] Maintainer explicitly approves publication.
- [ ] Published release assets verified after publication.

## Automatic release blockers

Any of the following blocks publication:
- data corruption or BSON precision/type loss;
- credential disclosure;
- invalid TLS accepted silently;
- failure to install or launch on Windows 10 or 11;
- mandatory compatibility test failure;
- crash in a critical workflow;
- unreviewed license/redistribution issue;
- untraceable or non-reproducible release artifact.
