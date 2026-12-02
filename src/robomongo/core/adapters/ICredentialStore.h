/**
 * ICredentialStore — Abstract interface for secure credential storage.
 * Windows implementation uses DPAPI (CryptProtectData/CryptUnprotectData).
 */
#pragma once

#include <string>
#include <vector>
#include <optional>
#include <chrono>
#include <map>
#include <functional>

namespace robomongo {
namespace adapters {

// Credential entry
struct CredentialEntry {
    std::string id;                    // unique identifier for this credential
    std::string label;                 // user-visible label (e.g., "Production DB")
    std::string username;
    std::string password;              // plaintext (only in memory, never stored)
    std::string mechanism;             // SCRAM-SHA-1, SCRAM-SHA-256, X.509, etc.
    std::string authDatabase = "admin";
    std::optional<std::string> sshPrivateKeyPath;
    std::optional<std::string> sshPassphrase;
    std::optional<std::string> tlsCertificatePath;
    std::optional<std::string> tlsPassword;
    std::optional<std::string> tlsCAPath;
    std::chrono::system_clock::time_point createdAt;
    std::chrono::system_clock::time_point updatedAt;
    std::optional<std::string> notes;
};

// Stored credential blob (encrypted)
struct StoredCredential {
    std::string id;
    std::string label;
    std::string username;
    std::string encryptedPassword;      // DPAPI-encrypted
    std::string mechanism;
    std::string authDatabase;
    std::optional<std::string> encryptedSshPrivateKeyPath;
    std::optional<std::string> encryptedSshPassphrase;
    std::optional<std::string> encryptedTlsCertificatePath;
    std::optional<std::string> encryptedTlsPassword;
    std::optional<std::string> encryptedTlsCAPath;
    std::chrono::system_clock::time_point createdAt;
    std::chrono::system_clock::time_point updatedAt;
    std::optional<std::string> notes;
    int version = 2;  // credential format version (1 = SimpleCrypt, 2 = DPAPI)
};

// Result type
template <typename T>
struct Result {
    bool ok = false;
    std::optional<T> value;
    std::string error;
    std::string errorCategory;
    int errorCode = 0;
    std::string errorCodeName;

    static Result<T> success(T v) { Result r; r.ok = true; r.value = std::move(v); return r; }
    static Result<T> failure(std::string msg, std::string cat = "unknown", int code = 0, std::string codeName = "") {
        Result r; r.ok = false; r.error = std::move(msg); r.errorCategory = std::move(cat); r.errorCode = code; r.errorCodeName = std::move(codeName); return r;
    }
};

// Result<void> specialization
template <>
struct Result<void> {
    bool ok = false;
    std::string error;
    std::string errorCategory;
    int errorCode = 0;
    std::string errorCodeName;

    static Result<void> success() { Result r; r.ok = true; return r; }
    static Result<void> failure(std::string msg, std::string cat = "unknown", int code = 0, std::string codeName = "") {
        Result r; r.ok = false; r.error = std::move(msg); r.errorCategory = std::move(cat); r.errorCode = code; r.errorCodeName = std::move(codeName); return r;
    }
};

// Migration result
struct MigrationResult {
    int migratedCount = 0;
    int failedCount = 0;
    std::vector<std::string> failedIds;
    std::vector<std::string> skippedIds;
    std::string summary;
};

// ============================================================================
// ICredentialStore — Pure virtual interface for secure credential storage
// ============================================================================

class ICredentialStore {
public:
    virtual ~ICredentialStore() = default;

    // Store management
    virtual Result<void> initialize() = 0;           // initialize store (create files, etc.)
    virtual Result<void> unlock() = 0;               // unlock store (DPAPI requires user context)
    virtual Result<void> lock() = 0;                 // lock store
    virtual bool isLocked() const = 0;
    virtual std::string getStorePath() const = 0;

    // CRUD operations
    virtual Result<CredentialEntry> add(const CredentialEntry& entry) = 0;
    virtual Result<CredentialEntry> get(const std::string& id) = 0;
    virtual Result<void> update(const CredentialEntry& entry) = 0;
    virtual Result<void> remove(const std::string& id) = 0;
    virtual Result<std::vector<CredentialEntry>> listAll() = 0;
    virtual Result<std::vector<CredentialEntry>> findByLabel(const std::string& label) = 0;
    virtual Result<std::vector<CredentialEntry>> findByUsername(const std::string& username) = 0;

    // Bulk operations
    virtual Result<std::vector<CredentialEntry>> addBatch(const std::vector<CredentialEntry>& entries) = 0;
    virtual Result<void> removeAll() = 0;  // dangerous, use with caution

    // Migration
    virtual Result<MigrationResult> migrateFromLegacy() = 0;  // migrate from SimpleCrypt format
    virtual int getStoreVersion() const = 0;                  // current store format version

    // Import/Export (for backup/restore)
    virtual Result<std::string> exportEncrypted(const std::string& passphrase) = 0;  // export all as encrypted blob
    virtual Result<void> importEncrypted(const std::string& encryptedBlob, const std::string& passphrase) = 0;

    // Verification
    virtual Result<bool> verifyIntegrity() = 0;  // check for tampering/corruption
    virtual Result<void> changeMasterKey() = 0;  // re-encrypt all with new DPAPI context (user changed password)

    // Statistics
    virtual std::size_t count() const = 0;
    virtual std::int64_t getStoreSizeBytes() const = 0;
};

}  // namespace adapters
}  // namespace robomongo