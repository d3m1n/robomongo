# 18 — CI Runner & Cache Strategy (decision required)

**Task:** unblocks D-13/D-14/D-1 (first CI run evidence).
**Status:** configuration prepared locally (ci.yml updated); **running CI
incurs runner-minute costs and needs a maintainer decision** (this document
lays out the options with estimates).

## The core problem

GitHub-hosted Windows runners (2 vCPU) must build the full dependency set
(~186 vcpkg ports: Qt 5.15, boost, OpenSSL 3, mongocxx, ...) from source on
a cold cache. Empirically comparable stacks take **3-6+ hours** — beyond the
6-hour job limit and far beyond the 120-minute `build-test` timeout. A
single "just run it" push cannot produce a green build.

## What is prepared in ci.yml (2026-12-05)

1. **vcpkg binary caching via x-gha** (`VCPKG_BINARY_SOURCES=clear;x-gha,read-write`)
   + a step exporting `ACTIONS_CACHE_URL`/`ACTIONS_RUNTIME_TOKEN` (required
   by the x-gha backend; not exposed to job env by default).
2. **Toolchain cache** (`actions/cache`) for the vcpkg clone/bootstrap.
3. **`workflow_dispatch`** trigger — manual runs without a branch push.
4. Cold-start honesty: the first run(s) will fail the build-test timeout
   **while persisting per-port binary cache entries** (x-gha writes as it
   goes). Each subsequent run resumes further. Expect roughly 2-5 warm-up
   runs before a green pipeline; each run bills up to 120 Windows minutes
   (billed at 2x => up to 240 minutes of the free private-repo quota per
   run).

## Options

### Option A — warm the GH-hosted cache with a series of dispatch runs
- **Cost:** ~240-1200 billed Windows minutes until green (free-tier private
  repos have 2000 Windows minutes/month; budget likely consumed within the
  first month).
- **Pros:** no machine changes; fully hosted; cache then serves all future
  runs (minutes drop to ~30-60 per full pipeline).
- **Cons:** multi-run warm-up; cache is limited to 10 GB (dependency set
  should fit, monitor after warm-up).

### Option B — self-hosted runner on the dev machine (recommended)
- The dev machine already has a **fully warm vcpkg install tree**
  (`D:\dev\robomongo-build\vcpkg_installed`, 186 ports, never reinstalled)
  and a proven toolchain; a self-hosted runner makes CI complete in
  **~10-20 minutes** per pipeline at **zero billed minutes**.
- **Setup (~10 min, reversible):** Settings → Actions → Runners →
  "New self-hosted runner"; install as a Windows service (auto-start) or run
  interactively; label it `self-hosted-dev`; change `runs-on` in ci.yml to
  `self-hosted-dev` (or add to a matrix with hosted runners for a cold-cache
  fallback).
- **Cons:** runner executes repo code on the dev machine (private repo —
  acceptable by default); machine must be online for CI; service install is
  a machine-level change requiring the maintainer's go-ahead.

### Option C — defer CI until after clean-VM validation
- Release gates (task 21 clean-VM pass, exploratory testing) do not depend
  on CI. CI evidence can be collected afterwards; the draft release stays
  private meanwhile.

## Recommendation

Option B for cost/latency reasons (warm local vcpkg is the single biggest
asset of this project), with the already-merged binary-caching
configuration retained so hosted-runner fallback remains viable. Await
maintainer decision before installing any runner service or burning the
minutes budget (AGENTS.md section 10: no material external costs without
authorization).

## Local verification performed

- ci.yml YAML structure reviewed (workflow_dispatch, permissions, cache
  steps, x-gha export step).
- `build-shell-smoke.ps1` CI-path (parameterized, no-MSVC-env) verified
  locally: ALL PASS exit 0 (2026-12-04/05).
- The workflow's first real run remains pending by design — recorded in
  D-13/D-14/D-1 and in the draft release notes.
