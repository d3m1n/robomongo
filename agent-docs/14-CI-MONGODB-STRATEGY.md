# 14 — CI MongoDB Image Strategy (per version)

**Task:** 36 (Technical Debt, Medium)
**Status:** strategy implemented locally; end-to-end CI validation pending a
GitHub run (no GitHub runner access from this environment — recorded honestly).

## Purpose

Define exactly which MongoDB Server versions are tested WHERE, with which
image tags, so that "MongoDB 4.2 through latest stable is supported" is
backed by a repeatable, evidence-producing pipeline instead of ad-hoc runs.

## Version tiers

| Tier | Versions | Where tested | Why |
|------|----------|--------------|-----|
| **CI gate (every push/PR)** | 4.2 (oldest supported) + latest stable integration-tested (currently 9.0.8) | `mongodb-smoke` job in `.github/workflows/ci.yml`: real Linux `mongo:<tag>` container on the Windows runner, ShellAdapter smoke suite (`build-scripts/build-shell-smoke.ps1`) | Two ends of the range catch the most common breakage classes: legacy protocol/behavior differences (4.2) and newest feature behavior (9.0), at acceptable CI cost |
| **Release gate (before freeze, task 24)** | Full matrix: 4.2.24, 5.0.33, 6.0.28, 7.0.48, 8.0.38, 9.0.8 | Local pinned dev containers `rmg-smoke-42/50/60/70/80/90` (ports 27142–27190, currently up on this machine); full matrix via `build-shell-smoke.ps1` per container | Cost/latency: six Windows jobs per push would dominate CI time for marginal signal |
| **Manual exploratory (task 25)** | any of the above | App connected to any dev container through the UI | Human-driven |

## Pinned image tags (no floating `latest`)

| Server | Image tag | Notes |
|--------|-----------|-------|
| 4.2 | `mongo:4.2.24` | oldest supported; ships the legacy `mongo` shell (used for readiness probes) |
| 5.0 | `mongo:5.0.33` | local containers only |
| 6.0 | `mongo:6.0.28` | local containers only |
| 7.0 | `mongo:7.0.48` | local containers only |
| 8.0 | `mongo:8.0.38` | local containers only |
| 9.0 | `mongo:9.0.8` | newest integration-tested; ships `mongosh` |

Rule: when a new MongoDB stable becomes the "latest supported" target, bump
the CI matrix entry explicitly in the same change that updates the
compatibility matrix in `agent-docs/IMPLEMENTATION-STATUS.md`.

## CI job design (`mongodb-smoke`)

- Matrix: `4.2.24` (readiness probe via legacy `mongo` client inside the
  image) and `9.0.8` (probe via `mongosh`).
- GitHub service containers are documented for Linux runners only, so the
  job starts the Linux `mongo` image explicitly with
  `docker run -d -p 27017:27017 mongo:<tag>` and polls readiness with
  `docker exec`.
- The job builds the adapters library from the CI tree and runs the smoke
  suite through the parameterized `build-shell-smoke.ps1`
  (`-SourceDir/-BuildTreeDir/-VcpkgInstalledDir`; defaults keep the local
  dev layout working unchanged).
- The mongosh npm package location differs from the local layout on the
  runner; the smoke test honors `ROBO3T_MONGOSH_JS` for the entry-script
  path (no package shims required).

## Known constraints (honest)

- The `mongodb-smoke` job itself has not executed on GitHub yet (no runner
  access from here). First CI run must confirm: Linux mongo containers on the
  Windows runner and the npm-mongosh package location. The cl.exe/INCLUDE
  environment problem (MSVC toolchain discovery without a developer prompt)
  is already solved in `build-shell-smoke.ps1` (VCToolsInstallDir -> pinned
  path -> vswhere, plus vcvars64 environment import) and verified locally in
  the no-MSVC-env scenario.
- Local dev containers must be pinned to the same tags as CI (currently
  true: `rmg-smoke-42/50/60/70/80/90` run `mongo:4.2/5.0/6.0/7.0/8.0/9.0`
  images whose patch levels match the table above).

## Verification performed locally (2026-12-04)

- Parameterized `build-shell-smoke.ps1` with default arguments: build + run
  ALL PASS, exit 0 (behavior unchanged for local dev).
- `ROBO3T_MONGOSH_JS` override and default path: both ALL PASS, exit 0.
- Full matrix on final RC bits (same session): ALL PASS on
  4.2.24 / 5.0.33 / 6.0.28 / 7.0.48 / 8.0.38 / 9.0.8.
