/**
 * IMongoAdapter — Abstract interface for MongoDB operations.
 * Allows swapping implementations (mongocxx, mock, etc.).
 */
#pragma once

#include <string>
#include <vector>
#include <optional>
#include <variant>
#include <chrono>

#include <bsoncxx/document/view.hpp>
#include <bsoncxx/document/value.hpp>
#include <bsoncxx/builder/basic/document.hpp>
#include <bsoncxx/builder/basic/array.hpp>

namespace robomongo {
namespace adapters {

// Forward declarations
struct ConnectParams;
struct Document;
struct Cursor;
struct FindOptions;
struct UpdateOptions;
struct DeleteOptions;
struct AggregateOptions;
struct IndexSpec;
struct IndexInfo;
struct ExplainResult;
struct ServerStatus;
struct CapabilitySet;
struct ConnectionInfo;
struct UpdateResult;
struct DeleteResult;
struct WriteResult;

// Result type for fallible operations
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

// Connection parameters
struct ConnectParams {
    std::string uri;
    std::string authDatabase = "admin";
    std::optional<std::string> username;
    std::optional<std::string> password;
    std::optional<std::string> authMechanism;  // SCRAM-SHA-1, SCRAM-SHA-256, MONGODB-X509, etc.
    // TLS options
    bool tlsEnabled = false;
    std::optional<std::string> tlsCertificateKeyFile;
    std::optional<std::string> tlsCertificateKeyFilePassword;
    std::optional<std::string> tlsCAFile;
    std::optional<std::string> tlsCRLFile;
    bool tlsAllowInvalidHostnames = false;
    bool tlsAllowInvalidCertificates = false;
    // SSH tunnel
    bool sshEnabled = false;
    std::optional<std::string> sshHost;
    std::optional<std::uint16_t> sshPort;
    std::optional<std::string> sshUser;
    std::optional<std::string> sshPassword;
    std::optional<std::string> sshPrivateKeyFile;
    std::optional<std::string> sshPassphrase;
};

// Document wrapper around bsoncxx::document::value/view
struct Document {
    bsoncxx::document::value owned;   // for owned documents (insert, update)
    bsoncxx::document::view view;     // for read-only access

    Document() = default;
    explicit Document(bsoncxx::document::value&& v) : owned(std::move(v)), view(owned.view()) {}
    explicit Document(bsoncxx::document::view v) : view(v) {}

    // Convert to canonical Extended JSON string
    std::string toCanonicalJson() const {
        return bsoncxx::to_json(view, bsoncxx::ExtendedJsonMode::k_canonical);
    }
    // Convert to relaxed Extended JSON string
    std::string toRelaxedJson() const {
        return bsoncxx::to_json(view, bsoncxx::ExtendedJsonMode::k_relaxed);
    }

    // Access field by name (returns empty optional if missing/wrong type)
    template <typename T>
    std::optional<T> getField(std::string_view name) const {
        auto elem = view[name];
        if (!elem) return std::nullopt;
        try {
            return elem.get_value().get<T>();
        } catch (...) {
            return std::nullopt;
        }
    }
};

// Find options
struct FindOptions {
    std::optional<Document> filter;
    std::optional<Document> projection;
    std::optional<Document> sort;
    std::optional<std::int64_t> skip;
    std::optional<std::int64_t> limit;
    std::optional<Document> collation;
    std::optional<std::int64_t> maxTimeMs;
    std::optional<bool> noCursorTimeout;
    std::optional<bool> allowPartialResults;
};

// Update options
struct UpdateOptions {
    std::optional<bool> upsert = false;
    std::optional<bool> bypassDocumentValidation = false;
    std::optional<Document> collation;
    std::optional<Document> arrayFilters;
    std::optional<Document> hint;
    std::optional<Document> let;
};

// Delete options
struct DeleteOptions {
    std::optional<Document> collation;
    std::optional<Document> hint;
};

// Aggregate options
struct AggregateOptions {
    std::optional<bool> allowDiskUse = false;
    std::optional<std::int64_t> maxTimeMs;
    std::optional<Document> collation;
    std::optional<Document> hint;
    std::optional<Document> let;
};

// Cursor for iterating results
struct Cursor {
    virtual ~Cursor() = default;
    virtual bool next() = 0;
    virtual std::optional<Document> current() const = 0;
    virtual bool exhausted() const = 0;
    virtual void close() = 0;
};

// Index specification
struct IndexSpec {
    Document keys;                    // e.g., { "field": 1, "other": -1 }
    std::optional<std::string> name;  // auto-generated if not provided
    std::optional<bool> unique = false;
    std::optional<bool> sparse = false;
    std::optional<Document> partialFilterExpression;
    std::optional<std::int64_t> expireAfterSeconds;
    std::optional<Document> weights;
    std::optional<std::string> defaultLanguage;
    std::optional<std::string> languageOverride;
    std::optional<std::int32_t> version;
    std::optional<Document> wildcardProjection;
};

struct IndexInfo {
    std::string name;
    Document keys;
    bool unique = false;
    bool sparse = false;
    std::optional<Document> partialFilterExpression;
    std::optional<std::int64_t> expireAfterSeconds;
    std::optional<Document> weights;
    std::optional<std::string> defaultLanguage;
    std::optional<std::string> languageOverride;
    std::optional<std::int32_t> version;
    std::optional<Document> wildcardProjection;
};

struct ExplainResult {
    Document plan;
    std::optional<std::int32_t> explainVersion;
};

struct ServerStatus {
    std::string version;
    std::vector<std::int32_t> versionArray;
    std::int32_t maxWireVersion = 0;
    std::int32_t minWireVersion = 0;
    bool isMaster = false;
    bool isWritablePrimary = false;
    std::optional<std::string> setName;
    std::vector<std::string> hosts;
    std::vector<std::string> authMechanisms;
};

struct CapabilitySet {
    bool supportsAggregationPipeline = false;
    bool supportsTransactions = false;
    bool supportsChangeStreams = false;
    bool supportsShardedTransactions = false;
    bool supportsSCRAMSHA256 = false;
    bool supportsTLS13 = false;
    std::int32_t maxWireVersion = 0;
    std::int32_t minWireVersion = 0;
    // Feature flags
    bool supportsFindWithProjection = true;
    bool supportsAggregationCursor = true;
    bool supportsIndexesWithPartialFilter = false;
    bool supportsCreateIndexesWithCommitQuorum = false;
};

struct ConnectionInfo {
    std::string mongocxxVersion;
    std::string bsoncxxVersion;
    std::string protocolVersion;
    std::int64_t pid = 0;
    bool connected = false;
    std::optional<ServerStatus> serverStatus;
    std::optional<CapabilitySet> capabilities;
    std::string buildInfo;
};

struct UpdateResult {
    std::int64_t matchedCount = 0;
    std::int64_t modifiedCount = 0;
    std::int64_t upsertedCount = 0;
    std::optional<bsoncxx::types::value> upsertedId;
};

struct DeleteResult {
    std::int64_t deletedCount = 0;
};

struct WriteResult {
    std::int64_t insertedCount = 0;
    std::int64_t matchedCount = 0;
    std::int64_t modifiedCount = 0;
    std::int64_t deletedCount = 0;
    std::int64_t upsertedCount = 0;
    std::vector<bsoncxx::types::value> upsertedIds;
};

// ============================================================================
// IMongoAdapter — Pure virtual interface for MongoDB operations
// ============================================================================

class IMongoAdapter {
public:
    virtual ~IMongoAdapter() = default;

    // Connection lifecycle
    virtual Result<void> connect(const ConnectParams& params) = 0;
    virtual void disconnect() = 0;
    virtual bool isConnected() const = 0;

    // Server info & capabilities
    virtual Result<ConnectionInfo> getConnectionInfo() = 0;
    virtual Result<ServerStatus> getServerStatus() = 0;
    virtual CapabilitySet getCapabilities() const = 0;

    // Database/collection metadata
    virtual Result<std::vector<std::string>> listDatabases() = 0;
    virtual Result<std::vector<std::string>> listCollections(const std::string& database) = 0;
    virtual Result<std::vector<IndexInfo>> listIndexes(const std::string& database, const std::string& collection) = 0;
    virtual Result<std::string> createIndex(const std::string& database, const std::string& collection, const IndexSpec& spec) = 0;
    virtual Result<void> dropIndex(const std::string& database, const std::string& collection, const std::string& indexName) = 0;

    // CRUD operations
    virtual Result<Document> findOne(const std::string& database, const std::string& collection, const FindOptions& opts) = 0;
    virtual Result<std::unique_ptr<Cursor>> find(const std::string& database, const std::string& collection, const FindOptions& opts) = 0;
    virtual Result<UpdateResult> insertOne(const std::string& database, const std::string& collection, const Document& document) = 0;
    virtual Result<WriteResult> insertMany(const std::string& database, const std::string& collection, const std::vector<Document>& documents) = 0;
    virtual Result<UpdateResult> updateOne(const std::string& database, const std::string& collection, const Document& filter, const Document& update, const UpdateOptions& opts = {}) = 0;
    virtual Result<WriteResult> updateMany(const std::string& database, const std::string& collection, const Document& filter, const Document& update, const UpdateOptions& opts = {}) = 0;
    virtual Result<DeleteResult> deleteOne(const std::string& database, const std::string& collection, const Document& filter, const DeleteOptions& opts = {}) = 0;
    virtual Result<DeleteResult> deleteMany(const std::string& database, const std::string& collection, const Document& filter, const DeleteOptions& opts = {}) = 0;

    // Aggregation
    virtual Result<std::unique_ptr<Cursor>> aggregate(const std::string& database, const std::string& collection, const std::vector<Document>& pipeline, const AggregateOptions& opts = {}) = 0;

    // Explain
    virtual Result<ExplainResult> explain(const std::string& database, const std::string& collection, const FindOptions& opts) = 0;

    // Collection stats
    virtual Result<Document> getCollectionStats(const std::string& database, const std::string& collection) = 0;

    // Database commands
    virtual Result<Document> runCommand(const std::string& database, const Document& command) = 0;

    // Admin commands
    virtual Result<Document> adminCommand(const Document& command) = 0;
};

}  // namespace adapters
}  // namespace robomongo