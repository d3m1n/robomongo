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

## Decisions still requiring technical evidence

- MongoDB driver and exact version. **→ ADR-0001: mongocxx + bsoncxx (Apache-2.0)**
- Qt version and upgrade strategy. **→ Architecture Proposal: Qt 6.5+ LTS (Phase 1 PoC gate)**
- C++ standard/toolchain. **→ Architecture Proposal: C++20 (MSVC /std:c++20)**
- `mongosh` integration method and IPC protocol. **→ ADR-0001: Child process + JSON Lines IPC (Phase 1 PoC gate)**
- Installer technology and portable packaging. **→ Architecture Proposal: NSIS + Portable ZIP via CPack**
- Minimum supported Windows 10 build. **→ TBD after dependency compatibility audit (Phase 2)**
- Exact MongoDB patch versions and CI image strategy. **→ TBD (Phase 3 matrix: 4.2.24, 5.0.x, 6.0.x, 7.0.x, 8.0.latest)**
- Signing and code-signing certificate strategy. **→ Unsigned v1; maintainer signs post-approval (Phase 5)**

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
| 0 — Audit | **Complete** | `audit/` directory with 10 deliverables; ADR-0001; feasibility probes | Pending |
| 1 — Feasibility | Not started | | |
| 2 — Foundation | Not started | | |
| 3 — Database compatibility | Not started | | |
| 4 — Shell modernization | Not started | | |
| 5 — Windows productization | Not started | | |
| 6 — Release candidate | Not started | | |
| 7 — Public release | Not started | | |
