# 08 — Security Requirements

## Threat model

The application handles database credentials, certificates, private keys, shell scripts, database content, and remote network connections. Treat all as sensitive.

## Credential handling

- Never log passwords, tokens, private keys, or full secret-bearing URIs.
- Prefer Windows Credential Manager/DPAPI or another supported OS credential store.
- Encrypt stored secrets at rest using OS-backed protection.
- Do not invent custom cryptography.
- Provide a way to remove saved credentials.
- Avoid storing secrets in plaintext configuration or shell history.
- Redact secrets in crash reports and diagnostic bundles.

## TLS

- Validate certificates by default.
- Do not silently disable hostname or chain validation.
- Make insecure TLS options explicit, visibly warned, and off by default.
- Test custom CA and client certificate behavior.
- Do not downgrade TLS automatically after a failure.

## Shell execution

- Shell scripts can perform destructive database operations. Preserve explicit user execution intent.
- Do not auto-run downloaded or imported scripts.
- Clearly distinguish shell input from application-generated commands.
- Restrict IPC endpoints to the current user/session.
- Validate message sizes and protocol fields.
- Handle child-process crashes without corrupting application state.

## Supply chain

- Pin dependencies and build actions.
- Scan dependencies and generated binaries.
- Generate SBOM and license notices.
- Verify checksums and provenance for downloaded runtimes.
- Record upstream source and patch set for vendored components.
- Review all binary redistribution rights.

## Vulnerability management

Classify findings:
- Critical/High: release blocker unless a documented, approved exception is justified.
- Medium: must have remediation plan and owner.
- Low: track in backlog.

Do not suppress scanner findings without documenting rationale and compensating controls.

## Privacy

- No telemetry by default unless explicitly designed, documented, and user-consented.
- Diagnostic uploads must be opt-in and previewable.
- Do not transmit database content or credentials.
