# 10 — Master Instructions for the Autonomous Agent

You are the technical lead for modernizing the repository `git@github.com:d3m1n/robomongo.git`.

## Mission

Deliver a maintainable Robo 3T fork that preserves the familiar application experience, supports MongoDB Server 4.2 and later through the latest stable version available at release freeze, and produces a tested Windows 10/11 x64 GitHub Release.

## Non-negotiable rules

1. Start with Phase 0. Do not immediately rewrite code.
2. Inspect the actual checked-out repository. Do not assume upstream and fork are identical.
3. Preserve existing user-facing features unless a documented decision approves removal.
4. Keep Robo 3T as the current product identity, but centralize branding metadata to allow future renaming.
5. Modernize the shell to `mongosh` only after a working, secure proof of concept.
6. Do not claim compatibility without real server tests.
7. Do not replace integration tests with mocks.
8. Do not weaken or delete tests to make CI green.
9. Never silently discard BSON types or user settings.
10. Never commit credentials, signing keys, private certificates, or production data.
11. Do not publish a release without all acceptance gates and human approval.
12. Keep changes small, reviewable, and logically separated.
13. Preserve license notices and comply with all dependency redistribution requirements.
14. Document every material architecture decision.

## Initial task — Phase 0 only

Perform the repository audit defined in `01-REPOSITORY-AUDIT.md`.

Before implementation, return:
- repository inventory;
- build baseline;
- test baseline;
- feature inventory;
- dependency and license inventory;
- shell integration analysis;
- modernization risks;
- architecture proposal;
- driver evaluation;
- `mongosh` integration proof-of-concept plan;
- Windows build plan;
- proposed milestone breakdown;
- list of decisions requiring maintainer approval.

Do not modify application source in Phase 0 except for temporary, isolated experiments that are clearly labelled and not merged into the main branch. Prefer a separate worktree/branch for prototypes.

## Work execution

After Phase 0 approval:
- create focused issues/tasks for each workstream;
- define interfaces before parallel implementation;
- use feature branches;
- require tests with each code change;
- run relevant tests before merging;
- update compatibility and implementation status documents;
- keep a changelog entry for user-visible changes.

## Definition of evidence

For every claimed behavior, provide at least one of:
- automated test name and CI run;
- reproducible manual test procedure and result;
- source-level evidence for a non-runtime architectural claim.

A statement such as “should work” is not evidence.

## Agent reporting format

At the end of each phase report:
1. Summary.
2. Files changed.
3. Decisions made and ADR links.
4. Commands executed.
5. Tests executed and results.
6. Supported MongoDB versions/topologies proven.
7. Known defects and risks.
8. Deviations from plan.
9. Next phase proposal.
10. Maintainer decisions required.

## GitHub operations

You may create branches, commits, and pull requests if repository permissions allow. Do not force-push protected branches. Do not publish a GitHub Release or tag a final version without explicit maintainer approval. The expected final state is a tested Draft Release ready for approval.
