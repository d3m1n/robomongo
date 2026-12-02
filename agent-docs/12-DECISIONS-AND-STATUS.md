# 12 — Decisions, ADRs, and Implementation Status

## Confirmed product decisions

| ID | Decision | Status |
|---|---|---|
| P-01 | Preserve recognizable Robo 3T UI | Confirmed |
| P-02 | Refactor internals where required | Confirmed |
| P-03 | MongoDB Server 4.2 minimum | Confirmed |
| P-04 | Support latest stable server at release freeze | Confirmed |
| P-05 | Modern shell target is `mongosh` | Confirmed; feasibility gate required |
| P-06 | Windows 10/11 x64 only | Confirmed |
| P-07 | Preserve existing application functionality | Confirmed |
| P-08 | Multi-agent staged execution | Confirmed |
| P-09 | GitHub Actions CI/CD | Confirmed |
| P-10 | Draft Release then human approval | Confirmed |
| P-11 | Keep Robo 3T name initially; make branding configurable | Confirmed |

## Decisions resolved with evidence

| ID | Decision | Evidence |
|---|---|---|
| D-01 | MongoDB driver: **mongocxx 4.4.0 + bsoncxx** (Apache-2.0) | ADR-0001; vcpkg `mongo-cxx-driver` 4.4.0 (partially compatible with 4.2) |
| D-02 | Qt version: **Qt 5.15.14 LTS** | Phase 2: Qt 6 not available in vcpkg snapshot; 5.15.14 LTS available |
| D-03 | C++ standard: **C++17** (not C++20) | mongocxx 4.4.0 requires C++17; C++20 optional |
| D-04 | `mongosh` integration: **child process + NDJSON IPC** | Phase 1 PoC: 60/60 checks on 4.2.24, 5.0.33, 6.0.28, 7.0.48, 8.0.38, 9.0.8 |
| D-05 | Installer: **NSIS + Portable ZIP via CPack** | Architecture Proposal; Phase 5 |
| D-06 | Min Windows 10 build | TBD (Phase 2) |
| D-07 | MongoDB matrix: **4.2.24, 5.0.33, 6.0.28, 7.0.48, 8.0.38, 9.0.8** | Phase 1 matrix run |
| D-08 | Signing: **Unsigned v1; maintainer signs post-approval** | Phase 5 |

## Decisions still requiring technical evidence

- Minimum supported Windows 10 build (Phase 2 dependency audit)
- Exact CI image strategy for each MongoDB version (Phase 3)
- Code-signing certificate procurement (Phase 5)

## ADR template

Create one file per decision under `agent-docs/adr/`.

```markdown
# ADR-NNNN: Title

- Status: Proposed | Accepted | Superseded
- Date:
- Owners:

## Context

## Options considered

## Decision

## Consequences

## Validation evidence

## Follow-up actions
```

## Implementation status

Update this table at every phase boundary.

| Phase | Status | Evidence | Reviewer |
|---|---|---|---|
| 0 — Audit | **Complete** | `audit/` directory with 10 deliverables; ADR-0001; feasibility probes | ✓ |
| 1 — Feasibility | **Complete** | `poc/mongosh-ipc` 60/60 checks on 4.2-9.0; `poc/cxx-driver` builds via vcpkg toolchain, connects to 4.2.24/8.0.38/9.0.8 | ✓ |
| 2 — Foundation | **Paused** | Adapter interfaces defined; vcpkg manifest + Qt5.15/mongocxx deps installing; BrandConfig; modern CMake; DpapiCredentialStore; MongoAdapter | |
| 3 — Database compatibility | Not started | | |
| 4 — Shell modernization | Not started | | |
| 5 — Windows productization | Not started | | |
| 6 — Release candidate | Not started | | |
| 7 — Public release | Not started | | |
