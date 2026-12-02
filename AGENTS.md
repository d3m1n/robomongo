# Agent Instructions

Read `agent-docs/10-AGENT-INSTRUCTIONS.md` before making changes.

Mandatory workflow:
1. Complete and report Phase 0 audit first.
2. Do not begin broad refactoring until the maintainer reviews the audit and architecture proposal.
3. Follow the compatibility, testing, security, Windows build, CI/CD, and acceptance requirements in `agent-docs/`.
4. Update `agent-docs/12-DECISIONS-AND-STATUS.md` at every phase boundary.
5. Do not publish a GitHub Release without explicit maintainer approval.

When instructions conflict, prioritize data safety, security, reproducibility, and the release acceptance criteria. Ask for maintainer clarification rather than silently weakening a requirement.
