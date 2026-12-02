/**
 * DpapiCredentialStore — Windows DPAPI-backed credential storage.
 * Replaces the legacy SimpleCrypt (XOR) with proper OS-backed encryption.
 */
#pragma once

#include "ICredentialStore.h"
#include <string>
#include <vector>
#include <map>
#include <optional>
#include <fstream>
#include <filesystem>
#include <chrono>
#include <memory>

#include <windows.h>
#include <dpapi.h>
#include <wincrypt.h>

namespace robomongo {
namespace adapters {

class DpapiCredentialStore : public ICredentialStore {
public:
    explicit DpapiCredentialStore(const std::filesystem::path& storePath = getDefaultStorePath());
    ~DpapiCredentialStore() override = default;

    // ICredentialStore interface
    Result<void> initialize() override;
    Result<void> unlock() override;
    Result<void> lock() override;
    bool isLocked() const override { return locked_; }
    std::string getStorePath() const override { return storePath_.string(); }

    Result<CredentialEntry> add(const CredentialEntry& entry) override;
    Result<CredentialEntry> get(const std::string& id) override;
    Result<void> update(const CredentialEntry& entry) override;
    Result<void> remove(const std::string& id) override;
    Result<std::vector<CredentialEntry>> listAll() override;
    Result<std::vector<CredentialEntry>> findByLabel(const std::string& label) override;
    Result<std::vector<CredentialEntry>> findByUsername(const std::string& username) override;

    Result<std::vector<CredentialEntry>> addBatch(const std::vector<CredentialEntry>& entries) override;
    Result<void> removeAll() override;

    Result<MigrationResult> migrateFromLegacy() override;
    int getStoreVersion() const override { return kCurrentVersion; }

    Result<std::string> exportEncrypted(const std::string& passphrase) override;
    Result<void> importEncrypted(const std::string& encryptedBlob, const std::string& passphrase) override;

    Result<bool> verifyIntegrity() override;
    Result<void> changeMasterKey() override;

    std::size_t count() const override { return credentials_.size(); }
    std::int64_t getStoreSizeBytes() const override;

private:
    static constexpr int kCurrentVersion = 2;
    static constexpr int kLegacyVersion = 1;

    std::filesystem::path storePath_;
    std::string storeFileName_ = "credentials.json";
    std::string legacyKeyFileName_ = "robo3t.key";
    bool locked_ = true;
    std::map<std::string, StoredCredential> credentials_;

    // Default store path: %APPDATA%/Robo3T/credentials.json
    static std::filesystem::path getDefaultStorePath();

    // DPAPI encryption/decryption
    Result<std::string> dpapiEncrypt(const std::string& plaintext);
    Result<std::string> dpapiDecrypt(const std::string& ciphertext);

    // Legacy SimpleCrypt migration
    Result<std::string> legacyDecrypt(const std::string& ciphertext);
    std::optional<std::string> readLegacyKey();

    // JSON serialization
    Result<std::string> serializeToJson();
    Result<void> deserializeFromJson(const std::string& json);
    Result<void> saveToDisk();
    Result<void> loadFromDisk();

    // Helper
    std::string generateId();
    std::string nowIso8601();
    std::chrono::system_clock::time_point parseIso8601(const std::string& s);
};

}  // namespace adapters
}  // namespace robomongo