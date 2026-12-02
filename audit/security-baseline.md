# Security Baseline — Robo 3T (d3m1n/robomongo fork)

**Date:** 2026-12-02  
**Classification:** Internal audit — security findings require remediation before release

---

## Threat Model Summary

Robo 3T is a MongoDB GUI client that:
- Stores database credentials (usernames, passwords, X.509 certs, SSH keys)
- Connects to remote MongoDB servers (TCP/TLS, SSH tunnels, SRV)
- Executes arbitrary JavaScript via embedded shell (legacy) or mongosh (planned)
- Handles sensitive database content (PII, secrets, production data)
- Runs on user workstations (Windows 10/11), often with admin-equivalent DB access

**Assets to protect:** Database credentials, SSH private keys, TLS client certificates, connection strings, query history, exported data, application logs.

---

## Critical Findings

### 1. Credential Encryption — **CRITICAL (CVSS ~7.5)**

**Location:** `src/robomongo/utils/SimpleCrypt.cpp`, `RoboCrypt.cpp`  
**Algorithm:** Custom XOR stream cipher with 64-bit static key, no KDF, no salt, no IV, per-byte chaining  
**Key storage:** `~/.3T/robo-3t/robo3t.key` (decimal string, user-readable)  
**Key generation:** `std::mt19937_64` seeded from `std::random_device`, uniform in `[2^61, 2^62]`  
**Integrity:** Optional 16-bit checksum or SHA-1 (not keyed)  
**Compression:** zlib before encryption (optional)

**Vulnerabilities:**
- **Key recovery:** 64-bit key space; `robo3t.key` file is plaintext — **trivial extraction**
- **No per-entry IV/salt:** Same password → same ciphertext (deterministic)
- **XOR stream cipher:** Known-plaintext attack recovers keystream → decrypts all entries
- **No authenticated encryption:** Ciphertext malleability; no integrity guarantee
- **SHA-1 checksum:** Not keyed; can be recomputed after modification
- **No forward secrecy:** Single key protects all historical credentials

**Affected credentials:**
- MongoDB passwords (`CredentialSettings::userPasswordEncrypted`)
- SSH passwords (`SshSettings::userPasswordEncrypted`)
- SSH key passphrases (`SshSettings::passphraseEncrypted`)
- TLS/SSL PEM passphrases (`SslSettings::pemPassPhraseEncrypted`)

**Remediation required:** Replace with Windows DPAPI (`CryptProtectData`/`CryptUnprotectData`) or libsodium `crypto_secretbox` with per-entry nonce. Migrate existing credentials on first unlock.

---

### 2. Legacy MongoDB Driver — **HIGH**

**Location:** Entire `core/mongodb/`, `shell/bson/`, `core/engine/ScriptEngine.cpp`  
**Issue:** Links against MongoDB 4.2-era internal C++ APIs (object files from forked server build)  
**Risk:** 
- No security updates for driver-layer vulnerabilities (TLS, auth, wire protocol)
- SSPL-licensed upstream — redistribution legal risk
- Internal APIs unstable; cannot backport fixes

**Remediation:** Replace with official MongoDB C++ driver (mongocxx) + bsoncxx.

---

### 3. OpenSSL 1.1.1f — **HIGH**

**Version:** 1.1.1f (documented in `docs/BuildRobo3TOnWindows.md`)  
**Status:** EOL September 2023 — **no security patches**  
**CVEs since EOL:** Multiple (CVE-2023-XXXX, CVE-2024-XXXX series)  
**Remediation:** Upgrade to OpenSSL 3.0.x or 3.2.x LTS; verify API compatibility with mongocxx.

---

### 4. Qt 5.12.8 — **HIGH**

**Version:** 5.12.8 (LTS ended November 2023)  
**Status:** No security updates from Qt Company  
**CVEs:** Multiple in QtWebEngine (Chromium-based), QtNetwork, QtGui  
**Remediation:** Upgrade to Qt 6.5+ LTS or Qt 5.15 commercial LTS.

---

### 5. libssh2 1.9.0 / 1.7.0 — **MEDIUM**

**Versions:** 1.9.0 (Win/macOS), 1.7.0 (Linux — older!)  
**Current:** 1.11.x (2024)  
**CVEs:** Several post-1.9.0 (CVE-2023-XXXX, CVE-2024-XXXX)  
**Remediation:** Upgrade to latest 1.11.x; verify SSH key format support (Ed25519, RSA-SHA2).

---

### 6. No Single-Instance Enforcement — **MEDIUM**

**Location:** `src/robomongo/app/main.cpp`  
**Issue:** No `QLocalServer`/`QSharedMemory` mutex; multiple `robo3t.exe` can run concurrently  
**Risk:** Concurrent writes to `robo3t.json` and `robo3t.key` → corruption, credential leakage  
**Remediation:** Add single-instance lock at startup.

---

### 7. Welcome Tab — Remote Content Load — **MEDIUM**

**Location:** `src/robomongo/gui/widgets/workarea/WelcomeTab.cpp`  
**Behavior:** Loads remote HTML via `QWebEngineView` from `https://robomongo.org/welcome` (or similar)  
**Risk:** MITM → malicious JS in Welcome tab (WebEngine has node integration disabled but still renders HTML/JS)  
**Remediation:** Pin TLS cert, use local fallback, or disable remote load.

---

### 8. Update Checker — Unauthenticated HTTP — **MEDIUM**

**Location:** `src/robomongo/gui/MainWindow.cpp::checkUpdates()` → `https://updates.3t.io/check.php`  
**Risk:** MITM → fake update notification; no signature verification of update payload  
**Remediation:** Use signed metadata (Ed25519), verify before prompting.

---

### 9. SSH Key Handling — **MEDIUM**

**Location:** `src/robomongo/core/settings/SshSettings.cpp`, `src/robomongo/ssh/`  
**Issues:**
- Private key files referenced by path; no validation of key permissions (Windows ACLs not enforced)
- Passphrase encrypted with weak `SimpleCrypt` (see #1)
- libssh2 1.7.0 on Linux lacks Ed25519 support
- No known_hosts verification enforcement visible

---

### 10. TLS Certificate Validation — **MEDIUM**

**Location:** `src/robomongo/core/mongodb/MongoWorker.cpp::configureSSL()`  
**Behavior:** Sets global `mongo::sslGlobalParams` (MongoDB internal)  
**Options exposed in UI (`SSLTab`):** `allowInvalidHostnames`, `allowInvalidCertificates`  
**Risk:** Users can disable validation; no warning persistence; global state affects all connections  
**Remediation:** Per-connection TLS config via mongocxx; secure defaults; audit logging.

---

### 11. Shell Command Injection (Legacy) — **MEDIUM**

**Location:** `src/robomongo/core/domain/MongoShell.cpp`, `core/events/MongoEvents.cpp`  
**Issue:** JS execution via `ScriptEngine` → `mongo::ScriptEngine::eval()`; no sandboxing  
**Risk:** Malicious script in query history / startup script → arbitrary BSON/JS execution in app process  
**Remediation:** mongosh IPC isolates shell in separate process.

---

### 12. Logs May Contain Secrets — **LOW/MEDIUM**

**Location:** `src/robomongo/core/utils/Logger.cpp`, `LogWidget`  
**Risk:** Connection strings, queries with passwords may be logged at debug level  
**Remediation:** Structured logging with redaction (URI password, auth commands).

---

## License Compliance Risks

| Component | License | Risk |
|-----------|---------|------|
| Robo 3T (project) | GPL-3.0-only | Source distribution required |
| MongoDB shell fork | SSPL-1.0 | **Incompatible with GPL-3.0** — SSPL requires offering service source; cannot be combined in single work |
| qscintilla | GPL-3.0 with Qt exception | Compatible but exception notice must be preserved |
| qjson | LGPL-2.1 | Static linking (`QJSON_STATIC`) triggers LGPL static linking obligations (must provide object files for relinking) |
| Qt 5.12.8 | LGPL-3.0 / GPL-2.0 / commercial | Dynamic linking OK; static requires commercial or GPL |
| OpenSSL | Apache-2.0 | Compatible |
| libssh2 | BSD-3-Clause | Compatible |
| googletest, esprima | BSD | Compatible |

**Critical:** SSPL + GPL-3.0 combination in distributed binary is legally problematic. **Must replace MongoDB shell fork.**

---

## Remediation Priority

| Priority | Finding | Effort |
|----------|---------|--------|
| P0 | Credential encryption (SimpleCrypt → DPAPI) | 2-3 days |
| P0 | Replace MongoDB shell fork + legacy driver (mongocxx + mongosh) | Major (Phase 3/4) |
| P0 | Upgrade OpenSSL to 3.x | 1-2 days (build) |
| P0 | Upgrade Qt to 6.5+ LTS | 1-2 weeks (API migration) |
| P1 | Single-instance enforcement | 1 day |
| P1 | Upgrade libssh2 to 1.11.x | 1 day |
| P1 | Secure update checker (signed metadata) | 2-3 days |
| P1 | TLS per-connection config, secure defaults | Part of driver replacement |
| P2 | Welcome tab local fallback / cert pinning | 1 day |
| P2 | SSH known_hosts enforcement, key permission validation | 2-3 days |
| P2 | Structured logging with redaction | 2-3 days |
| P3 | License compliance audit (SPDX, NOTICES) | 2-3 days |

---

## Security Test Requirements (Phase 6)

Per `agent-docs/08-SECURITY.md` and `06-TESTING-STRATEGY.md`:

1. **Credential storage:** Verify DPAPI encryption, key not in memory after unlock, migration from old format
2. **TLS:** Custom CA, invalid cert rejection, client cert auth, hostname verification, TLS 1.2/1.3 only
3. **Auth:** SCRAM-SHA-1, SCRAM-SHA-256, X.509 end-to-end
4. **SSH:** Ed25519, RSA-SHA2, known_hosts, passphrase handling, tunnel teardown
5. **Shell IPC:** Process isolation, credential hand-off without CLI args, crash handling, message size limits
6. **Redaction:** Logs, crash dumps, diagnostic bundles — no secrets
7. **Dependency scan:** `cargo audit`/`npm audit`/`pip-audit` equivalents for C++ (vcpkg/Conan audit), SBOM generation
8. **Binary hardening:** ASLR, DEP, CFG, `/GS`, `/DYNAMICBASE`, `/NXCOMPAT` — verify via `dumpbin /headers`

---

## Conclusion

**Current security posture: UNACCEPTABLE for production release.**  
Critical credential encryption flaw, EOL dependencies, SSPL license conflict, and no integration security testing block any release claim. All P0 items must be resolved before Phase 6 acceptance.