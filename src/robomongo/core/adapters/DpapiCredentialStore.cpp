#define _CRT_SECURE_NO_WARNINGS
#include "DpapiCredentialStore.h"
#include <nlohmann/json.hpp>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <random>
#include <algorithm>

#ifdef _WIN32
#include <Windows.h>
#include <Shlobj.h>
#include <knownfolders.h>
#pragma comment(lib, "Shell32.lib")
#pragma comment(lib, "Ole32.lib")
#endif

namespace robomongo {
namespace adapters {

using json = nlohmann::json;

// ============================================================================
// Static helpers
// ============================================================================

std::filesystem::path DpapiCredentialStore::getDefaultStorePath() {
    wchar_t* appData = nullptr;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_RoamingAppData, 0, nullptr, &appData))) {
        std::filesystem::path path(appData);
        CoTaskMemFree(appData);
        path /= L"Robo3T";
        return path;
    }
    // Fallback
    return std::filesystem::path(std::getenv("APPDATA")) / "Robo3T";
}

// ============================================================================
// Constructor / Destructor
// ============================================================================

DpapiCredentialStore::DpapiCredentialStore(const std::filesystem::path& storePath)
    : storePath_(storePath), locked_(true) {}

// ============================================================================
// DPAPI Encryption/Decryption
// ============================================================================

Result<std::string> DpapiCredentialStore::dpapiEncrypt(const std::string& plaintext) {
    if (plaintext.empty()) return Result<std::string>::success("");

    DATA_BLOB dataIn{};
    dataIn.cbData = static_cast<DWORD>(plaintext.size());
    dataIn.pbData = const_cast<BYTE*>(reinterpret_cast<const BYTE*>(plaintext.data()));

    DATA_BLOB dataOut{};
    BOOL result = CryptProtectData(
        &dataIn,
        L"Robo3T Credential Store",  // description
        nullptr,                      // optional entropy
        nullptr,                      // reserved
        nullptr,                      // prompt structure
        CRYPTPROTECT_UI_FORBIDDEN,    // no UI
        &dataOut
    );

    if (!result) {
        DWORD err = GetLastError();
        return Result<std::string>::failure(
            "CryptProtectData failed: " + std::to_string(err),
            "crypto", static_cast<int>(err), "DPAPI_ENCRYPT_FAILED"
        );
    }

    std::string resultStr(reinterpret_cast<char*>(dataOut.pbData), dataOut.cbData);
    LocalFree(dataOut.pbData);
    return Result<std::string>::success(resultStr);
}

Result<std::string> DpapiCredentialStore::dpapiDecrypt(const std::string& ciphertext) {
    if (ciphertext.empty()) return Result<std::string>::success("");

    DATA_BLOB dataIn{};
    dataIn.cbData = static_cast<DWORD>(ciphertext.size());
    dataIn.pbData = const_cast<BYTE*>(reinterpret_cast<const BYTE*>(ciphertext.data()));

    DATA_BLOB dataOut{};
    BOOL result = CryptUnprotectData(
        &dataIn,
        nullptr,              // description output (optional)
        nullptr,              // optional entropy
        nullptr,              // reserved
        nullptr,              // prompt structure
        CRYPTPROTECT_UI_FORBIDDEN,
        &dataOut
    );

    if (!result) {
        DWORD err = GetLastError();
        return Result<std::string>::failure(
            "CryptUnprotectData failed: " + std::to_string(err),
            "crypto", static_cast<int>(err), "DPAPI_DECRYPT_FAILED"
        );
    }

    std::string resultStr(reinterpret_cast<char*>(dataOut.pbData), dataOut.cbData);
    LocalFree(dataOut.pbData);
    return Result<std::string>::success(resultStr);
}

// ============================================================================
// Legacy SimpleCrypt Migration
// ============================================================================

std::optional<std::string> DpapiCredentialStore::readLegacyKey() {
    auto keyPath = storePath_ / legacyKeyFileName_;
    if (!std::filesystem::exists(keyPath)) return std::nullopt;

    std::ifstream file(keyPath);
    if (!file) return std::nullopt;

    std::string key;
    std::getline(file, key);
    return key.empty() ? std::nullopt : std::make_optional(key);
}

// SimpleCrypt decryption (ported from legacy Robo3T SimpleCrypt.cpp)
Result<std::string> DpapiCredentialStore::legacyDecrypt(const std::string& /*ciphertext*/) {
    // Legacy format: base64 encoded, version byte (0x03), flags byte, then XOR stream
    // This is a best-effort migration; if it fails, user must re-enter credentials.

    // For now, return failure to force re-entry
    // A full implementation would decode base64, check version, then XOR with the key
    return Result<std::string>::failure(
        "Legacy SimpleCrypt decryption not fully implemented; please re-enter credentials",
        "migration", 0, "LEGACY_DECRYPT_UNSUPPORTED"
    );
}

// ============================================================================
// JSON Serialization
// ============================================================================

Result<std::string> DpapiCredentialStore::serializeToJson() {
    json j;
    j["version"] = kCurrentVersion;
    j["credentials"] = json::array();

    for (const auto& [id, cred] : credentials_) {
        json c;
        c["id"] = cred.id;
        c["label"] = cred.label;
        c["username"] = cred.username;
        c["encryptedPassword"] = cred.encryptedPassword;
        c["mechanism"] = cred.mechanism;
        c["authDatabase"] = cred.authDatabase;
        if (cred.encryptedSshPrivateKeyPath) c["encryptedSshPrivateKeyPath"] = *cred.encryptedSshPrivateKeyPath;
        if (cred.encryptedSshPassphrase) c["encryptedSshPassphrase"] = *cred.encryptedSshPassphrase;
        if (cred.encryptedTlsCertificatePath) c["encryptedTlsCertificatePath"] = *cred.encryptedTlsCertificatePath;
        if (cred.encryptedTlsPassword) c["encryptedTlsPassword"] = *cred.encryptedTlsPassword;
        if (cred.encryptedTlsCAPath) c["encryptedTlsCAPath"] = *cred.encryptedTlsCAPath;
        c["createdAt"] = cred.createdAt.time_since_epoch().count();
        c["updatedAt"] = cred.updatedAt.time_since_epoch().count();
        if (cred.notes) c["notes"] = *cred.notes;
        c["version"] = cred.version;
        j["credentials"].push_back(c);
    }

    return Result<std::string>::success(j.dump(2));
}

Result<void> DpapiCredentialStore::deserializeFromJson(const std::string& jsonStr) {
    try {
        json j = json::parse(jsonStr);
        int version = j.value("version", 1);
        if (version > kCurrentVersion) {
            return Result<void>::failure("Store version " + std::to_string(version) + " is newer than supported " + std::to_string(kCurrentVersion), "version");
        }

        credentials_.clear();
        for (const auto& c : j["credentials"]) {
            StoredCredential cred;
            cred.id = c["id"].get<std::string>();
            cred.label = c["label"].get<std::string>();
            cred.username = c["username"].get<std::string>();
            cred.encryptedPassword = c["encryptedPassword"].get<std::string>();
            cred.mechanism = c["mechanism"].get<std::string>();
            cred.authDatabase = c.value("authDatabase", "admin");
            if (c.contains("encryptedSshPrivateKeyPath")) cred.encryptedSshPrivateKeyPath = c["encryptedSshPrivateKeyPath"].get<std::string>();
            if (c.contains("encryptedSshPassphrase")) cred.encryptedSshPassphrase = c["encryptedSshPassphrase"].get<std::string>();
            if (c.contains("encryptedTlsCertificatePath")) cred.encryptedTlsCertificatePath = c["encryptedTlsCertificatePath"].get<std::string>();
            if (c.contains("encryptedTlsPassword")) cred.encryptedTlsPassword = c["encryptedTlsPassword"].get<std::string>();
            if (c.contains("encryptedTlsCAPath")) cred.encryptedTlsCAPath = c["encryptedTlsCAPath"].get<std::string>();
            cred.createdAt = std::chrono::system_clock::time_point(std::chrono::milliseconds(c["createdAt"].get<int64_t>()));
            cred.updatedAt = std::chrono::system_clock::time_point(std::chrono::milliseconds(c["updatedAt"].get<int64_t>()));
            if (c.contains("notes")) cred.notes = c["notes"].get<std::string>();
            cred.version = c.value("version", 1);
            credentials_[cred.id] = std::move(cred);
        }
        return Result<void>::success();
    } catch (const std::exception& e) {
        return Result<void>::failure(std::string("JSON parse error: ") + e.what(), "serialization");
    }
}

Result<void> DpapiCredentialStore::saveToDisk() {
    auto jsonResult = serializeToJson();
    if (!jsonResult.ok) {
        return Result<void>::failure(jsonResult.error, jsonResult.errorCategory, jsonResult.errorCode, jsonResult.errorCodeName);
    }

    std::filesystem::create_directories(storePath_);
    auto filePath = storePath_ / storeFileName_;

    std::ofstream file(filePath);
    if (!file) {
        return Result<void>::failure("Cannot open credentials file for writing", "io");
    }

    file << *jsonResult.value;
    if (!file) {
        return Result<void>::failure("Failed to write credentials file", "io");
    }
    return Result<void>::success();
}

Result<void> DpapiCredentialStore::loadFromDisk() {
    auto filePath = storePath_ / storeFileName_;
    if (!std::filesystem::exists(filePath)) {
        return Result<void>::success();  // no store yet
    }

    std::ifstream file(filePath);
    if (!file) {
        return Result<void>::failure("Cannot open credentials file for reading", "io");
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    return deserializeFromJson(buffer.str());
}

// ============================================================================
// ICredentialStore Interface Implementation
// ============================================================================

Result<void> DpapiCredentialStore::initialize() {
    std::filesystem::create_directories(storePath_);
    auto loadResult = loadFromDisk();
    if (!loadResult.ok) return loadResult;

    // Try to unlock (will succeed if user profile is available)
    return unlock();
}

Result<void> DpapiCredentialStore::unlock() {
    if (!locked_) return Result<void>::success();

    // Test DPAPI by encrypting/decrypting a test string
    auto test = dpapiEncrypt("test");
    if (!test.ok) {
        return Result<void>::failure("DPAPI unlock failed: " + test.error, "crypto");
    }
    auto decryptTest = dpapiDecrypt(*test.value);
    if (!decryptTest.ok || !decryptTest.value || *decryptTest.value != "test") {
        return Result<void>::failure("DPAPI round-trip test failed", "crypto");
    }

    locked_ = false;
    return Result<void>::success();
}

Result<void> DpapiCredentialStore::lock() {
    locked_ = true;
    return Result<void>::success();
}

// ============================================================================
// CRUD Operations
// ============================================================================

std::string DpapiCredentialStore::generateId() {
    std::random_device rd;
    std::mt19937_64 gen(rd());
    std::uniform_int_distribution<uint64_t> dis;
    uint64_t part1 = dis(gen);
    uint64_t part2 = dis(gen);
    std::stringstream ss;
    ss << std::hex << std::setw(16) << std::setfill('0') << part1
       << std::hex << std::setw(16) << std::setfill('0') << part2;
    return ss.str();
}

std::string DpapiCredentialStore::nowIso8601() {
    auto now = std::chrono::system_clock::now();
    auto time = std::chrono::system_clock::to_time_t(now);
    std::tm tm = *std::gmtime(&time);
    std::stringstream ss;
    ss << std::put_time(&tm, "%Y-%m-%dT%H:%M:%SZ");
    return ss.str();
}

std::chrono::system_clock::time_point DpapiCredentialStore::parseIso8601(const std::string& s) {
    std::tm tm = {};
    std::stringstream ss(s);
    ss >> std::get_time(&tm, "%Y-%m-%dT%H:%M:%SZ");
    if (ss.fail()) return std::chrono::system_clock::now();
    return std::chrono::system_clock::from_time_t(std::mktime(&tm));
}

Result<CredentialEntry> DpapiCredentialStore::add(const CredentialEntry& entry) {
    if (locked_) return Result<CredentialEntry>::failure("Store is locked", "locked");

    // Encrypt sensitive fields
    auto pwdEnc = dpapiEncrypt(entry.password);
    if (!pwdEnc.ok) return Result<CredentialEntry>::failure(pwdEnc.error, pwdEnc.errorCategory);

    StoredCredential cred;
    cred.id = generateId();
    cred.label = entry.label;
    cred.username = entry.username;
    cred.encryptedPassword = *pwdEnc.value;
    cred.mechanism = entry.mechanism;
    cred.authDatabase = entry.authDatabase;
    cred.createdAt = std::chrono::system_clock::now();
    cred.updatedAt = cred.createdAt;
    cred.version = kCurrentVersion;
    cred.notes = entry.notes;

    // Encrypt optional fields
    if (entry.sshPrivateKeyPath) {
        auto enc = dpapiEncrypt(*entry.sshPrivateKeyPath);
        if (!enc.ok) return Result<CredentialEntry>::failure(enc.error, enc.errorCategory);
        cred.encryptedSshPrivateKeyPath = *enc.value;
    }
    if (entry.sshPassphrase) {
        auto enc = dpapiEncrypt(*entry.sshPassphrase);
        if (!enc.ok) return Result<CredentialEntry>::failure(enc.error, enc.errorCategory);
        cred.encryptedSshPassphrase = *enc.value;
    }
    if (entry.tlsCertificatePath) {
        auto enc = dpapiEncrypt(*entry.tlsCertificatePath);
        if (!enc.ok) return Result<CredentialEntry>::failure(enc.error, enc.errorCategory);
        cred.encryptedTlsCertificatePath = *enc.value;
    }
    if (entry.tlsPassword) {
        auto enc = dpapiEncrypt(*entry.tlsPassword);
        if (!enc.ok) return Result<CredentialEntry>::failure(enc.error, enc.errorCategory);
        cred.encryptedTlsPassword = *enc.value;
    }
    if (entry.tlsCAPath) {
        auto enc = dpapiEncrypt(*entry.tlsCAPath);
        if (!enc.ok) return Result<CredentialEntry>::failure(enc.error, enc.errorCategory);
        cred.encryptedTlsCAPath = *enc.value;
    }
    cred.notes = entry.notes;
    cred.version = kCurrentVersion;

    credentials_[cred.id] = std::move(cred);
    auto saveResult = saveToDisk();
    if (!saveResult.ok) return Result<CredentialEntry>::failure(saveResult.error, saveResult.errorCategory);

    // Return the entry with decrypted password for immediate use
    CredentialEntry result = entry;
    result.id = credentials_.rbegin()->second.id;
    return Result<CredentialEntry>::success(result);
}

Result<CredentialEntry> DpapiCredentialStore::get(const std::string& id) {
    if (locked_) return Result<CredentialEntry>::failure("Store is locked", "locked");

    auto it = credentials_.find(id);
    if (it == credentials_.end()) {
        return Result<CredentialEntry>::failure("Credential not found: " + id, "not_found");
    }

    const auto& cred = it->second;
    auto pwdDec = dpapiDecrypt(cred.encryptedPassword);
    if (!pwdDec.ok) return Result<CredentialEntry>::failure(pwdDec.error, pwdDec.errorCategory);

    CredentialEntry entry;
    entry.id = cred.id;
    entry.label = cred.label;
    entry.username = cred.username;
    entry.password = *pwdDec.value;
    entry.mechanism = cred.mechanism;
    entry.authDatabase = cred.authDatabase;
    entry.notes = cred.notes;

    if (cred.encryptedSshPrivateKeyPath) {
        auto dec = dpapiDecrypt(*cred.encryptedSshPrivateKeyPath);
        if (dec.ok && dec.value) entry.sshPrivateKeyPath = *dec.value;
    }
    if (cred.encryptedSshPassphrase) {
        auto dec = dpapiDecrypt(*cred.encryptedSshPassphrase);
        if (dec.ok && dec.value) entry.sshPassphrase = *dec.value;
    }
    if (cred.encryptedTlsCertificatePath) {
        auto dec = dpapiDecrypt(*cred.encryptedTlsCertificatePath);
        if (dec.ok && dec.value) entry.tlsCertificatePath = *dec.value;
    }
    if (cred.encryptedTlsPassword) {
        auto dec = dpapiDecrypt(*cred.encryptedTlsPassword);
        if (dec.ok && dec.value) entry.tlsPassword = *dec.value;
    }
    if (cred.encryptedTlsCAPath) {
        auto dec = dpapiDecrypt(*cred.encryptedTlsCAPath);
        if (dec.ok && dec.value) entry.tlsCAPath = *dec.value;
    }
    entry.notes = cred.notes;

    return Result<CredentialEntry>::success(entry);
}

Result<void> DpapiCredentialStore::update(const CredentialEntry& entry) {
    if (locked_) return Result<void>::failure("Store is locked", "locked");

    auto it = credentials_.find(entry.id);
    if (it == credentials_.end()) {
        return Result<void>::failure("Credential not found: " + entry.id, "not_found");
    }

    auto& cred = it->second;
    cred.label = entry.label;
    cred.username = entry.username;
    cred.mechanism = entry.mechanism;
    cred.authDatabase = entry.authDatabase;
    cred.updatedAt = std::chrono::system_clock::now();
    cred.notes = entry.notes;

    // Encrypt new password
    auto pwdEnc = dpapiEncrypt(entry.password);
    if (!pwdEnc.ok) return Result<void>::failure(pwdEnc.error, pwdEnc.errorCategory);
    cred.encryptedPassword = *pwdEnc.value;

    // Encrypt optional fields
    if (entry.sshPrivateKeyPath) {
        auto enc = dpapiEncrypt(*entry.sshPrivateKeyPath);
        if (!enc.ok) return Result<void>::failure(enc.error, enc.errorCategory);
        cred.encryptedSshPrivateKeyPath = *enc.value;
    }
    if (entry.sshPassphrase) {
        auto enc = dpapiEncrypt(*entry.sshPassphrase);
        if (!enc.ok) return Result<void>::failure(enc.error, enc.errorCategory);
        cred.encryptedSshPassphrase = *enc.value;
    }
    if (entry.tlsCertificatePath) {
        auto enc = dpapiEncrypt(*entry.tlsCertificatePath);
        if (!enc.ok) return Result<void>::failure(enc.error, enc.errorCategory);
        cred.encryptedTlsCertificatePath = *enc.value;
    }
    if (entry.tlsPassword) {
        auto enc = dpapiEncrypt(*entry.tlsPassword);
        if (!enc.ok) return Result<void>::failure(enc.error, enc.errorCategory);
        cred.encryptedTlsPassword = *enc.value;
    }
    if (entry.tlsCAPath) {
        auto enc = dpapiEncrypt(*entry.tlsCAPath);
        if (!enc.ok) return Result<void>::failure(enc.error, enc.errorCategory);
        cred.encryptedTlsCAPath = *enc.value;
    }
    cred.notes = entry.notes;

    return saveToDisk();
}

Result<void> DpapiCredentialStore::remove(const std::string& id) {
    if (locked_) return Result<void>::failure("Store is locked", "locked");

    auto it = credentials_.find(id);
    if (it == credentials_.end()) {
        return Result<void>::failure("Credential not found: " + id, "not_found");
    }
    credentials_.erase(it);
    return saveToDisk();
}

Result<std::vector<CredentialEntry>> DpapiCredentialStore::listAll() {
    if (locked_) return Result<std::vector<CredentialEntry>>::failure("Store is locked", "locked");

    std::vector<CredentialEntry> result;
    result.reserve(credentials_.size());

    for (const auto& [id, cred] : credentials_) {
        auto pwdDec = dpapiDecrypt(cred.encryptedPassword);
        if (!pwdDec.ok) continue;  // skip corrupted entries

        CredentialEntry entry;
        entry.id = cred.id;
        entry.label = cred.label;
        entry.username = cred.username;
        entry.password = *pwdDec.value;
        entry.mechanism = cred.mechanism;
        entry.authDatabase = cred.authDatabase;
        entry.notes = cred.notes;

        if (cred.encryptedSshPrivateKeyPath) {
            auto dec = dpapiDecrypt(*cred.encryptedSshPrivateKeyPath);
            if (dec.ok) entry.sshPrivateKeyPath = *dec.value;
        }
        if (cred.encryptedSshPassphrase) {
            auto dec = dpapiDecrypt(*cred.encryptedSshPassphrase);
            if (dec.ok) entry.sshPassphrase = *dec.value;
        }
        if (cred.encryptedTlsCertificatePath) {
            auto dec = dpapiDecrypt(*cred.encryptedTlsCertificatePath);
            if (dec.ok) entry.tlsCertificatePath = *dec.value;
        }
        if (cred.encryptedTlsPassword) {
            auto dec = dpapiDecrypt(*cred.encryptedTlsPassword);
            if (dec.ok) entry.tlsPassword = *dec.value;
        }
        if (cred.encryptedTlsCAPath) {
            auto dec = dpapiDecrypt(*cred.encryptedTlsCAPath);
            if (dec.ok) entry.tlsCAPath = *dec.value;
        }
        entry.notes = cred.notes;
        result.push_back(std::move(entry));
    }
    return Result<std::vector<CredentialEntry>>::success(result);
}

Result<std::vector<CredentialEntry>> DpapiCredentialStore::findByLabel(const std::string& label) {
    auto all = listAll();
    if (!all.ok) return all;

    std::vector<CredentialEntry> result;
    if (!all.value) return Result<std::vector<CredentialEntry>>::success(result);
    for (const auto& entry : *all.value) {
        if (entry.label == label) result.push_back(entry);
    }
    return Result<std::vector<CredentialEntry>>::success(result);
}

Result<std::vector<CredentialEntry>> DpapiCredentialStore::findByUsername(const std::string& username) {
    auto all = listAll();
    if (!all.ok) return all;

    std::vector<CredentialEntry> result;
    for (const auto& entry : *all.value) {
        if (entry.username == username) result.push_back(entry);
    }
    return Result<std::vector<CredentialEntry>>::success(result);
}

Result<std::vector<CredentialEntry>> DpapiCredentialStore::addBatch(const std::vector<CredentialEntry>& entries) {
    std::vector<CredentialEntry> added;
    for (const auto& entry : entries) {
        auto result = add(entry);
        if (result.ok) added.push_back(*result.value);
    }
    return Result<std::vector<CredentialEntry>>::success(added);
}

Result<void> DpapiCredentialStore::removeAll() {
    if (locked_) return Result<void>::failure("Store is locked", "locked");
    credentials_.clear();
    return saveToDisk();
}

// ============================================================================
// Migration
// ============================================================================

Result<MigrationResult> DpapiCredentialStore::migrateFromLegacy() {
    // This would read the old SimpleCrypt format and re-encrypt with DPAPI
    // For now, return a result indicating manual migration needed
    MigrationResult result;
    result.migratedCount = 0;
    result.failedCount = 0;
    result.summary = "Legacy migration not automated; please re-enter credentials manually";
    return Result<MigrationResult>::success(result);
}

// ============================================================================
// Import/Export
// ============================================================================

Result<std::string> DpapiCredentialStore::exportEncrypted(const std::string& /*passphrase*/) {
    // Export all credentials as a passphrase-encrypted blob
    // For now, not implemented
    return Result<std::string>::failure("Export not yet implemented", "not_implemented");
}

Result<void> DpapiCredentialStore::importEncrypted(const std::string& /*encryptedBlob*/, const std::string& /*passphrase*/) {
    return Result<void>::failure("Import not yet implemented", "not_implemented");
}

// ============================================================================
// Verification & Maintenance
// ============================================================================

Result<bool> DpapiCredentialStore::verifyIntegrity() {
    // Try to decrypt all credentials to verify integrity
    for (const auto& [id, cred] : credentials_) {
        auto pwdDec = dpapiDecrypt(cred.encryptedPassword);
        if (!pwdDec.ok) return Result<bool>::failure("Credential " + id + " failed integrity check: " + pwdDec.error, "integrity");
    }
    return Result<bool>::success(true);
}

Result<void> DpapiCredentialStore::changeMasterKey() {
    // Re-encrypt all credentials with new DPAPI context
    // DPAPI handles key rotation automatically when user password changes,
    // but this forces re-encryption with current context
    for (auto& [id, cred] : credentials_) {
        auto pwdDec = dpapiDecrypt(cred.encryptedPassword);
        if (!pwdDec.ok || !pwdDec.value) continue;
        auto newEnc = dpapiEncrypt(*pwdDec.value);
        if (newEnc.ok && newEnc.value) cred.encryptedPassword = *newEnc.value;

        if (cred.encryptedSshPrivateKeyPath) {
            auto dec = dpapiDecrypt(*cred.encryptedSshPrivateKeyPath);
            if (dec.ok && dec.value) {
                auto enc = dpapiEncrypt(*dec.value);
                if (enc.ok && enc.value) cred.encryptedSshPrivateKeyPath = *enc.value;
            }
        }
        if (cred.encryptedSshPassphrase) {
            auto dec = dpapiDecrypt(*cred.encryptedSshPassphrase);
            if (dec.ok && dec.value) {
                auto enc = dpapiEncrypt(*dec.value);
                if (enc.ok && enc.value) cred.encryptedSshPassphrase = *enc.value;
            }
        }
        if (cred.encryptedTlsCertificatePath) {
            auto dec = dpapiDecrypt(*cred.encryptedTlsCertificatePath);
            if (dec.ok && dec.value) {
                auto enc = dpapiEncrypt(*dec.value);
                if (enc.ok && enc.value) cred.encryptedTlsCertificatePath = *enc.value;
            }
        }
        if (cred.encryptedTlsPassword) {
            auto dec = dpapiDecrypt(*cred.encryptedTlsPassword);
            if (dec.ok && dec.value) {
                auto enc = dpapiEncrypt(*dec.value);
                if (enc.ok && enc.value) cred.encryptedTlsPassword = *enc.value;
            }
        }
        if (cred.encryptedTlsCAPath) {
            auto dec = dpapiDecrypt(*cred.encryptedTlsCAPath);
            if (dec.ok && dec.value) {
                auto enc = dpapiEncrypt(*dec.value);
                if (enc.ok && enc.value) cred.encryptedTlsCAPath = *enc.value;
            }
        }
    }
    return saveToDisk();
}

// ============================================================================
// Statistics
// ============================================================================

std::int64_t DpapiCredentialStore::getStoreSizeBytes() const {
    auto filePath = storePath_ / storeFileName_;
    if (std::filesystem::exists(filePath)) {
        return std::filesystem::file_size(filePath);
    }
    return 0;
}

}  // namespace adapters
}  // namespace robomongo