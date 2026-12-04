#include "IMongoAdapter.h"
#include "MongoAdapter.h"
#include "UriParser.h"

#include <bsoncxx/builder/basic/document.hpp>
#include <bsoncxx/builder/basic/array.hpp>
#include <bsoncxx/builder/basic/kvp.hpp>
#include <bsoncxx/json.hpp>
#include <bsoncxx/types.hpp>
#include <mongocxx/client.hpp>
#include <mongocxx/hint.hpp>
#include <mongocxx/instance.hpp>
#include <mongocxx/uri.hpp>
#include <mongocxx/options/find.hpp>
#include <mongocxx/options/update.hpp>
#include <mongocxx/options/delete.hpp>
#include <mongocxx/options/aggregate.hpp>
#include <mongocxx/options/index.hpp>
#include <mongocxx/exception/exception.hpp>

#if defined(_WIN32)
#include <windows.h>
#endif

namespace robomongo {
namespace adapters {

// ============================================================================
// Helper functions
// ============================================================================

namespace {

// Typed field accessors: element::get_X() throws when the field is absent or of
// another type, and the 4.x types carry `.value` (no value_or). These helpers
// return a default instead, matching the lenient legacy behaviour.
std::string getStringField(const bsoncxx::document::view& v, std::string_view key, std::string def = {}) {
    if (auto el = v[key]; el && el.type() == bsoncxx::type::k_string)
        return std::string(el.get_string().value);
    return def;
}

std::int32_t getInt32Field(const bsoncxx::document::view& v, std::string_view key, std::int32_t def = 0) {
    if (auto el = v[key]; el) {
        try {
            if (el.type() == bsoncxx::type::k_int32) return el.get_int32().value;
            if (el.type() == bsoncxx::type::k_int64) return static_cast<std::int32_t>(el.get_int64().value);
        } catch (...) {}
    }
    return def;
}

bool getBoolField(const bsoncxx::document::view& v, std::string_view key, bool def = false) {
    if (auto el = v[key]; el && el.type() == bsoncxx::type::k_bool)
        return el.get_bool().value;
    return def;
}

std::int64_t getInt64Field(const bsoncxx::document::view& v, std::string_view key, std::int64_t def = 0) {
    if (auto el = v[key]; el) {
        try {
            if (el.type() == bsoncxx::type::k_int64) return el.get_int64().value;
            if (el.type() == bsoncxx::type::k_int32) return static_cast<std::int64_t>(el.get_int32().value);
        } catch (...) {}
    }
    return def;
}

// A Document resolves its view through view() (owned buffer or borrowed),
// so copying a Document is safe. document::value(view) copies the bytes,
// which is what the driver needs for owned requests.
bsoncxx::document::value docToBson(const Document& doc) {
    return bsoncxx::document::value(doc.view());
}

bsoncxx::document::view docToView(const Document& doc) {
    return doc.view();
}

bsoncxx::document::value optsToBson(const std::optional<Document>& opt) {
    if (opt) return docToBson(*opt);
    return bsoncxx::builder::basic::make_document();
}

// mongocxx::hint is its own type in 4.x; build it from the document view.
mongocxx::hint makeHint(const Document& doc) {
    return mongocxx::hint{docToView(doc)};
}

mongocxx::options::find makeFindOptions(const FindOptions& opts) {
    mongocxx::options::find findOpts;
    // NOTE: the filter is a positional argument of collection::find, not an option.
    if (opts.projection) findOpts.projection(docToView(*opts.projection));
    if (opts.sort) findOpts.sort(docToView(*opts.sort));
    if (opts.skip) findOpts.skip(static_cast<std::int64_t>(*opts.skip));
    if (opts.limit) findOpts.limit(static_cast<std::int64_t>(*opts.limit));
    if (opts.maxTimeMs) findOpts.max_time(std::chrono::milliseconds(*opts.maxTimeMs));
    if (opts.noCursorTimeout && *opts.noCursorTimeout) findOpts.no_cursor_timeout(true);
    if (opts.allowPartialResults && *opts.allowPartialResults) findOpts.allow_partial_results(true);
    if (opts.collation) findOpts.collation(docToView(*opts.collation));
    return findOpts;
}

mongocxx::options::update makeUpdateOptions(const UpdateOptions& opts) {
    mongocxx::options::update updateOpts;
    if (opts.upsert) updateOpts.upsert(*opts.upsert);
    if (opts.bypassDocumentValidation) updateOpts.bypass_document_validation(*opts.bypassDocumentValidation);
    if (opts.collation) updateOpts.collation(docToView(*opts.collation));
    if (opts.arrayFilters.size() > 0) {
        // Each filter is a separate element of the BSON array.
        bsoncxx::builder::basic::array arr;
        for (const auto& filter : opts.arrayFilters)
            arr.append(docToView(filter));
        updateOpts.array_filters(arr.extract());
    }
    if (opts.hint) updateOpts.hint(makeHint(*opts.hint));
    if (opts.let) updateOpts.let(docToView(*opts.let));
    return updateOpts;
}

mongocxx::options::delete_options makeDeleteOptions(const DeleteOptions& opts) {
    mongocxx::options::delete_options deleteOpts;
    if (opts.collation) deleteOpts.collation(docToView(*opts.collation));
    if (opts.hint) deleteOpts.hint(makeHint(*opts.hint));
    return deleteOpts;
}

mongocxx::options::aggregate makeAggregateOptions(const AggregateOptions& opts) {
    mongocxx::options::aggregate aggOpts;
    if (opts.allowDiskUse) aggOpts.allow_disk_use(*opts.allowDiskUse);
    if (opts.maxTimeMs) aggOpts.max_time(std::chrono::milliseconds(*opts.maxTimeMs));
    if (opts.collation) aggOpts.collation(docToView(*opts.collation));
    if (opts.hint) aggOpts.hint(makeHint(*opts.hint));
    if (opts.let) aggOpts.let(docToView(*opts.let));
    return aggOpts;
}

IndexInfo indexViewToInfo(const bsoncxx::document::view& view) {
    IndexInfo info;
    info.name = getStringField(view, "name");
    info.keys = Document(view["key"].get_document().view());
    info.unique = getBoolField(view, "unique");
    info.background = getBoolField(view, "background");
    info.sparse = getBoolField(view, "sparse");
    if (auto pfe = view["partialFilterExpression"]; pfe) info.partialFilterExpression = Document(pfe.get_document().view());
    if (auto efs = view["expireAfterSeconds"]; efs) info.expireAfterSeconds = getInt64Field(view, "expireAfterSeconds");
    if (auto w = view["weights"]; w) info.weights = Document(w.get_document().view());
    if (auto dl = view["default_language"]; dl) info.defaultLanguage = getStringField(view, "default_language");
    if (auto lo = view["language_override"]; lo) info.languageOverride = getStringField(view, "language_override");
    if (auto v = view["version"]; v) info.version = getInt32Field(view, "version");
    if (auto wp = view["wildcardProjection"]; wp) info.wildcardProjection = Document(wp.get_document().view());
    return info;
}

CapabilitySet detectCapabilities(mongocxx::database& adminDb) {
    CapabilitySet caps;
    try {
        auto hello = adminDb.run_command(bsoncxx::builder::basic::make_document(bsoncxx::builder::basic::kvp("hello", 1)));
        auto v = hello.view();
        caps.maxWireVersion = getInt32Field(v, "maxWireVersion");
        caps.minWireVersion = getInt32Field(v, "minWireVersion");
        
        // MongoDB 4.2+ features
        caps.supportsAggregationPipeline = caps.maxWireVersion >= 8;
        caps.supportsSCRAMSHA256 = caps.maxWireVersion >= 8;
        caps.supportsTransactions = caps.maxWireVersion >= 9;  // MongoDB 4.0+
        caps.supportsChangeStreams = caps.maxWireVersion >= 7; // MongoDB 3.6+
        
        // Get auth mechanisms
        try {
            auto am = adminDb.run_command(bsoncxx::builder::basic::make_document(
                bsoncxx::builder::basic::kvp("getParameter", 1),
                bsoncxx::builder::basic::kvp("authenticationMechanisms", 1)
            ));
            auto amView = am.view();
            if (auto mechanisms = amView["authenticationMechanisms"]; mechanisms) {
                for (auto&& mech : mechanisms.get_array().value) {
                    auto mechStr = std::string(mech.get_string().value);
                    if (mechStr.find("SCRAM-SHA-256") != std::string::npos) {
                        caps.supportsSCRAMSHA256 = true;
                    }
                }
            }
        } catch (...) { /* ignore */ }
        
    } catch (...) { /* ignore */ }
    return caps;
}

// mongocxx requires exactly ONE driver instance per process, alive for the
// whole process lifetime. Constructing it per adapter made the SECOND
// connection fail with "cannot create a mongocxx::instance object if one has
// already been created" (defect D-17) and let adapter destruction kill the
// driver under the others. Create it once (magic static); tolerate a foreign
// owner that already created one.
void ensureDriverInstance()
{
    try {
        static mongocxx::v_noabi::instance instance;
    } catch (const std::exception &) {
        // An instance already exists (created outside this class) — the
        // driver is initialized and usable.
    }
}
} // namespace

// ============================================================================
// MongoAdapter implementation
// ============================================================================

class MongoAdapter::Impl {
public:
    Impl()
    {
        ensureDriverInstance();
    }

    std::optional<mongocxx::uri> uri;
    std::optional<mongocxx::client> client;
    std::string currentAuthDb;
    CapabilitySet capabilities;
    bool connected = false;
};

MongoAdapter::MongoAdapter() : impl_(std::make_unique<Impl>()) {}
MongoAdapter::~MongoAdapter() = default;

Result<void> MongoAdapter::connect(const ConnectParams& params) {
    if (impl_->connected) return Result<void>::success();

    try {
        std::string uriStr = params.uri;
        
        // If URI is provided, parse it and merge with provided params
        if (!params.uri.empty()) {
            ConnectParams parsedParams = params;
            std::string error;
            if (UriParser::parse(params.uri, parsedParams, error)) {
                // Merge parsed params with provided params (provided params take precedence)
                if (!parsedParams.username && params.username) parsedParams.username = params.username;
                if (!parsedParams.password && params.password) parsedParams.password = params.password;
                if (!parsedParams.authMechanism && params.authMechanism) parsedParams.authMechanism = params.authMechanism;
                if (parsedParams.authDatabase == "admin" && params.authDatabase != "admin") parsedParams.authDatabase = params.authDatabase;
                if (!parsedParams.tlsEnabled && params.tlsEnabled) parsedParams.tlsEnabled = params.tlsEnabled;
                // ... merge other fields as needed
                
                // Use the original URI as base
                // parsedParams already has the parsed values
            } else {
                // Parse error, fall back to manual URI construction
            }
        }
        
        if (params.username && params.password) {
            std::string prefix = "mongodb://";
            if (uriStr.rfind(prefix, 0) == 0) {
                // Insert credentials into URI
                std::string rest = uriStr.substr(strlen("mongodb://"));
                size_t atPos = rest.find('@');
                if (atPos != std::string::npos) {
                    // Already has credentials, use as-is
                } else {
                    // Insert credentials before host
                    size_t slashPos = rest.find('/');
                    if (slashPos == std::string::npos) slashPos = rest.length();
                    std::string creds = *params.username + ":" + *params.password + "@";
                    std::string newUri = "mongodb://" + creds + rest.substr(slashPos);
                    uriStr = newUri;
                }
            }
            
            // Add authSource
            std::string authDb = params.authDatabase.empty() ? "admin" : params.authDatabase;
            if (uriStr.find("authSource=") == std::string::npos) {
                uriStr += (uriStr.find('?') == std::string::npos ? "?" : "&");
                uriStr += "authSource=" + authDb;
            }
        }
        
        // Auth mechanism (SCRAM-SHA-1 / SCRAM-SHA-256 / MONGODB-X509)
        if (params.authMechanism && uriStr.find("authMechanism=") == std::string::npos) {
            uriStr += (uriStr.find('?') == std::string::npos ? "?" : "&");
            uriStr += "authMechanism=" + *params.authMechanism;
        }

        // TLS options. tlsAllowInvalidCertificates also relaxes hostname
        // checking in the driver unless tlsAllowInvalidHostnames is set
        // explicitly, matching the legacy sslGlobalParams behaviour.
        if (params.tlsEnabled && uriStr.find("tls=") == std::string::npos) {
            uriStr += (uriStr.find('?') == std::string::npos ? "?" : "&");
            uriStr += "tls=true";
        }
        if (params.tlsEnabled) {
            if (params.tlsCertificateKeyFile && uriStr.find("tlsCertificateKeyFile=") == std::string::npos)
                uriStr += (uriStr.find('?') == std::string::npos ? "?" : "&") + std::string("tlsCertificateKeyFile=") + *params.tlsCertificateKeyFile;
            if (params.tlsCertificateKeyFilePassword && uriStr.find("tlsCertificateKeyFilePassword=") == std::string::npos)
                uriStr += (uriStr.find('?') == std::string::npos ? "?" : "&") + std::string("tlsCertificateKeyFilePassword=") + *params.tlsCertificateKeyFilePassword;
            if (params.tlsCAFile && uriStr.find("tlsCAFile=") == std::string::npos)
                uriStr += (uriStr.find('?') == std::string::npos ? "?" : "&") + std::string("tlsCAFile=") + *params.tlsCAFile;
            if (params.tlsAllowInvalidCertificates && uriStr.find("tlsAllowInvalidCertificates=") == std::string::npos)
                uriStr += (uriStr.find('?') == std::string::npos ? "?" : "&") + std::string("tlsAllowInvalidCertificates=true");
            if (params.tlsAllowInvalidHostnames && uriStr.find("tlsAllowInvalidHostnames=") == std::string::npos)
                uriStr += (uriStr.find('?') == std::string::npos ? "?" : "&") + std::string("tlsAllowInvalidHostnames=true");
        }
        
        impl_->uri = mongocxx::uri{uriStr};
        impl_->client = mongocxx::client{*impl_->uri};
        
        // Test connection
        auto adminDb = impl_->client->database("admin");
        auto ping = adminDb.run_command(bsoncxx::builder::basic::make_document(
            bsoncxx::builder::basic::kvp("ping", 1)
        ));
        
        // The ping reply's ok field may be a double (1.0), int32 or bool
        // depending on the server version; accept any truthy encoding.
        const auto& pingView = ping.view();
        bool pingOk = false;
        if (auto okEl = pingView["ok"]; okEl) {
            try {
                if (okEl.type() == bsoncxx::type::k_double) pingOk = okEl.get_double().value != 0.0;
                else if (okEl.type() == bsoncxx::type::k_int32) pingOk = okEl.get_int32().value != 0;
                else if (okEl.type() == bsoncxx::type::k_int64) pingOk = okEl.get_int64().value != 0;
                else if (okEl.type() == bsoncxx::type::k_bool) pingOk = okEl.get_bool().value;
            } catch (...) {}
        }
        if (!pingOk) {
            return Result<void>::failure("Ping failed", "connection");
        }
        
        impl_->currentAuthDb = params.authDatabase.empty() ? "admin" : params.authDatabase;
        impl_->capabilities = detectCapabilities(adminDb);
        impl_->connected = true;
        
        return Result<void>::success();
    } catch (const mongocxx::exception& e) {
        return Result<void>::failure(e.what(), "connection", 0, typeid(e).name());
    } catch (const std::exception& e) {
        return Result<void>::failure(e.what(), "connection");
    }
}

void MongoAdapter::disconnect() {
    impl_->client.reset();
    impl_->uri.reset();
    impl_->connected = false;
    impl_->capabilities = CapabilitySet{};
}

bool MongoAdapter::isConnected() const {
    return impl_->connected;
}

Result<ConnectionInfo> MongoAdapter::getConnectionInfo() {
    if (!impl_->connected) return Result<ConnectionInfo>::failure("Not connected", "not_connected");
    
    ConnectionInfo info;
    info.connected = true;
    info.protocolVersion = "1";
    info.pid = static_cast<int64_t>(GetCurrentProcessId());
    
    try {
        auto adminDb = impl_->client->database("admin");
        auto buildInfo = adminDb.run_command(
            bsoncxx::builder::basic::make_document(bsoncxx::builder::basic::kvp("buildInfo", 1))
        );
        info.buildInfo = bsoncxx::to_json(buildInfo.view());
        
        auto hello = impl_->client->database("admin").run_command(
            bsoncxx::builder::basic::make_document(bsoncxx::builder::basic::kvp("hello", 1))
        );
        auto v = hello.view();
        info.serverStatus = ServerStatus{};
        info.serverStatus->version = getStringField(v, "version");
        info.serverStatus->maxWireVersion = getInt32Field(v, "maxWireVersion");
        info.serverStatus->minWireVersion = getInt32Field(v, "minWireVersion");
        info.serverStatus->isMaster = getBoolField(v, "ismaster");
        info.serverStatus->isWritablePrimary = getBoolField(v, "isWritablePrimary");
        
        if (auto am = impl_->client->database("admin").run_command(
                bsoncxx::builder::basic::make_document(
                    bsoncxx::builder::basic::kvp("getParameter", 1),
                    bsoncxx::builder::basic::kvp("authenticationMechanisms", 1)
                )
            ).view()["authenticationMechanisms"]; am) {
            for (auto&& mech : am.get_array().value) {
                info.serverStatus->authMechanisms.push_back(std::string(mech.get_string().value));
            }
        }
        
        info.capabilities = impl_->capabilities;
    } catch (...) { /* ignore */ }
    
    return Result<ConnectionInfo>::success(info);
}

Result<ServerStatus> MongoAdapter::getServerStatus() {
    if (!impl_->connected) return Result<ServerStatus>::failure("Not connected", "not_connected");
    
    try {
        auto status = impl_->client->database("admin").run_command(
            bsoncxx::builder::basic::make_document(bsoncxx::builder::basic::kvp("serverStatus", 1))
        );
        auto v = status.view();
        ServerStatus ss;
        ss.version = getStringField(v, "version");
        // versionArray is an array of ints; read every element leniently.
        if (auto va = v["versionArray"]; va && va.type() == bsoncxx::type::k_array) {
            for (auto&& el : va.get_array().value) {
                try {
                    if (el.type() == bsoncxx::type::k_int32)
                        ss.versionArray.push_back(el.get_int32().value);
                    else if (el.type() == bsoncxx::type::k_int64)
                        ss.versionArray.push_back(static_cast<std::int32_t>(el.get_int64().value));
                } catch (...) { /* skip malformed entry */ }
            }
        }
        ss.maxWireVersion = getInt32Field(v, "maxWireVersion");
        ss.minWireVersion = getInt32Field(v, "minWireVersion");
        return Result<ServerStatus>::success(ss);
    } catch (const std::exception& e) {
        return Result<ServerStatus>::failure(e.what(), "server_command");
    }
}

CapabilitySet MongoAdapter::getCapabilities() const {
    return impl_->capabilities;
}

Result<std::vector<std::string>> MongoAdapter::listDatabases() {
    if (!impl_->connected) return Result<std::vector<std::string>>::failure("Not connected", "not_connected");
    
    try {
        auto adminDb = impl_->client->database("admin");
        auto result = adminDb.run_command(
            bsoncxx::builder::basic::make_document(
                bsoncxx::builder::basic::kvp("listDatabases", 1),
                bsoncxx::builder::basic::kvp("nameOnly", true)
            )
        );
        std::vector<std::string> dbs;
        for (auto&& db : result.view()["databases"].get_array().value) {
            dbs.push_back(std::string(db["name"].get_string().value));
        }
        return Result<std::vector<std::string>>::success(dbs);
    } catch (const std::exception& e) {
        return Result<std::vector<std::string>>::failure(e.what(), "server_command");
    }
}

Result<std::vector<std::string>> MongoAdapter::listCollections(const std::string& database) {
    if (!impl_->connected) return Result<std::vector<std::string>>::failure("Not connected", "not_connected");
    
    try {
        auto db = impl_->client->database(database);
        std::vector<std::string> cols;
        for (auto&& col : db.list_collections()) {
            cols.push_back(std::string(col["name"].get_string().value));
        }
        return Result<std::vector<std::string>>::success(cols);
    } catch (const std::exception& e) {
        return Result<std::vector<std::string>>::failure(e.what(), "server_command");
    }
}

Result<std::vector<IndexInfo>> MongoAdapter::listIndexes(const std::string& database, const std::string& collection) {
    if (!impl_->connected) return Result<std::vector<IndexInfo>>::failure("Not connected", "not_connected");
    
    try {
        auto coll = impl_->client->database(database)[collection];
        std::vector<IndexInfo> indexes;
        for (auto&& idx : coll.list_indexes()) {
            indexes.push_back(indexViewToInfo(idx));
        }
        return Result<std::vector<IndexInfo>>::success(indexes);
    } catch (const std::exception& e) {
        return Result<std::vector<IndexInfo>>::failure(e.what(), "server_command");
    }
}

Result<std::string> MongoAdapter::createIndex(const std::string& database, const std::string& collection, const IndexSpec& spec) {
    if (!impl_->connected) return Result<std::string>::failure("Not connected", "not_connected");
    
    try {
        auto coll = impl_->client->database(database)[collection];
        // In mongocxx 4.x the index options travel as a plain document
        // (collection::create_index takes view_or_value for both keys and
        // options), so build it from the spec here.
        using bsoncxx::builder::basic::kvp;
        using bsoncxx::builder::basic::make_document;
        bsoncxx::builder::basic::document opts;
        if (spec.name) opts.append(kvp("name", *spec.name));
        if (spec.unique && *spec.unique) opts.append(kvp("unique", true));
        if (spec.sparse && *spec.sparse) opts.append(kvp("sparse", true));
        if (spec.partialFilterExpression) opts.append(kvp("partialFilterExpression", docToBson(*spec.partialFilterExpression)));
        if (spec.expireAfterSeconds) opts.append(kvp("expireAfterSeconds", static_cast<std::int32_t>(*spec.expireAfterSeconds)));
        if (spec.weights) opts.append(kvp("weights", docToBson(*spec.weights)));
        if (spec.defaultLanguage) opts.append(kvp("default_language", *spec.defaultLanguage));
        if (spec.languageOverride) opts.append(kvp("language_override", *spec.languageOverride));
        if (spec.version) opts.append(kvp("v", static_cast<std::int32_t>(*spec.version)));
        if (spec.wildcardProjection) opts.append(kvp("wildcardProjection", docToBson(*spec.wildcardProjection)));
        
        auto result = coll.create_index(docToView(spec.keys), opts.extract());
        const std::string name = getStringField(result.view(), "name");
        return Result<std::string>::success(name);
    } catch (const std::exception& e) {
        return Result<std::string>::failure(e.what(), "server_command");
    }
}

Result<void> MongoAdapter::dropIndex(const std::string& database, const std::string& collection, const std::string& indexName) {
    if (!impl_->connected) return Result<void>::failure("Not connected", "not_connected");
    
    try {
        auto coll = impl_->client->database(database)[collection];
        coll.indexes().drop_one(indexName);
        return Result<void>::success();
    } catch (const std::exception& e) {
        return Result<void>::failure(e.what(), "server_command");
    }
}

Result<Document> MongoAdapter::findOne(const std::string& database, const std::string& collection, const FindOptions& opts) {
    if (!impl_->connected) return Result<Document>::failure("Not connected", "not_connected");
    
    try {
        auto coll = impl_->client->database(database)[collection];
        auto findOpts = makeFindOptions(opts);
        findOpts.limit(1);
        // findOne ignores the caller filter unless provided (matches prior
        // behaviour; the filter is a positional find argument).
        const bsoncxx::document::view_or_value filter =
            opts.filter ? bsoncxx::document::value(docToView(*opts.filter))
                        : bsoncxx::document::value(bsoncxx::builder::basic::make_document());
        auto cursor = coll.find(filter.view(), findOpts);
        for (auto&& doc : cursor) {
            return Result<Document>::success(Document(doc));
        }
        return Result<Document>::failure("Not found", "not_found");
    } catch (const std::exception& e) {
        return Result<Document>::failure(e.what(), "server_command");
    }
}

Result<std::unique_ptr<Cursor>> MongoAdapter::find(const std::string& database, const std::string& collection, const FindOptions& opts) {
    if (!impl_->connected) return Result<std::unique_ptr<Cursor>>::failure("Not connected", "not_connected");
    
    // For now, return a simple implementation
    // A full implementation would wrap mongocxx::cursor
    return Result<std::unique_ptr<Cursor>>::failure("Cursor iteration not fully implemented", "not_implemented");
}

Result<UpdateResult> MongoAdapter::insertOne(const std::string& database, const std::string& collection, const Document& document) {
    if (!impl_->connected) return Result<UpdateResult>::failure("Not connected", "not_connected");
    
    try {
        auto coll = impl_->client->database(database)[collection];
        auto result = coll.insert_one(docToView(document));
        if (!result) return Result<UpdateResult>::failure("Insert failed", "server_command");

        UpdateResult r;
        r.upsertedCount = 1;
        if (result->inserted_id().type() == bsoncxx::type::k_oid) {
            r.upsertedId = bsoncxx::types::value(result->inserted_id().get_oid().value);
        }
        return Result<UpdateResult>::success(std::move(r));
    } catch (const std::exception& e) {
        return Result<UpdateResult>::failure(e.what(), "server_command");
    }
}

Result<WriteResult> MongoAdapter::insertMany(const std::string& database, const std::string& collection, const std::vector<Document>& documents) {
    if (!impl_->connected) return Result<WriteResult>::failure("Not connected", "not_connected");
    
    try {
        auto coll = impl_->client->database(database)[collection];
        std::vector<bsoncxx::document::view> docs;
        docs.reserve(documents.size());
        for (const auto& doc : documents) docs.push_back(docToView(doc));
        
        auto result = coll.insert_many(docs);
        if (!result) return Result<WriteResult>::failure("Insert many failed", "server_command");
        
        WriteResult wr;
        wr.insertedCount = static_cast<std::int64_t>(result->inserted_count());
        // inserted_ids() is a map of position -> generated _id element.
        for (auto&& entry : result->inserted_ids()) {
            wr.upsertedIds.push_back(bsoncxx::types::value(entry.second.get_value()));
        }
        return Result<WriteResult>::success(wr);
    } catch (const std::exception& e) {
        return Result<WriteResult>::failure(e.what(), "server_command");
    }
}

Result<UpdateResult> MongoAdapter::updateOne(const std::string& database, const std::string& collection, const Document& filter, const Document& update, const UpdateOptions& opts) {
    if (!impl_->connected) return Result<UpdateResult>::failure("Not connected", "not_connected");
    
    try {
        auto coll = impl_->client->database(database)[collection];
        auto result = coll.update_one(docToView(filter), docToView(update), makeUpdateOptions(opts));
        if (!result) return Result<UpdateResult>::failure("Update failed", "server_command");
        
        UpdateResult ur;
        ur.matchedCount = static_cast<std::int64_t>(result->matched_count());
        ur.modifiedCount = static_cast<std::int64_t>(result->modified_count());
        ur.upsertedCount = static_cast<std::int64_t>(result->upserted_count());
        if (auto uid = result->upserted_id()) {
            if (uid->type() == bsoncxx::type::k_oid) {
                ur.upsertedId = bsoncxx::types::value(uid->get_oid().value);
            } else {
                // Non-OID _id: wrap the raw value.
                ur.upsertedId = bsoncxx::types::value(uid->get_value());
            }
        }
        return Result<UpdateResult>::success(ur);
    } catch (const std::exception& e) {
        return Result<UpdateResult>::failure(e.what(), "server_command");
    }
}

Result<WriteResult> MongoAdapter::updateMany(const std::string& database, const std::string& collection, const Document& filter, const Document& update, const UpdateOptions& opts) {
    if (!impl_->connected) return Result<WriteResult>::failure("Not connected", "not_connected");
    
    try {
        auto coll = impl_->client->database(database)[collection];
        auto result = coll.update_many(docToView(filter), docToView(update), makeUpdateOptions(opts));
        if (!result) return Result<WriteResult>::failure("Update many failed", "server_command");
        
        WriteResult wr;
        wr.matchedCount = static_cast<std::int64_t>(result->matched_count());
        wr.modifiedCount = static_cast<std::int64_t>(result->modified_count());
        wr.upsertedCount = static_cast<std::int64_t>(result->upserted_count());
        return Result<WriteResult>::success(wr);
    } catch (const std::exception& e) {
        return Result<WriteResult>::failure(e.what(), "server_command");
    }
}

Result<DeleteResult> MongoAdapter::deleteOne(const std::string& database, const std::string& collection, const Document& filter, const DeleteOptions& opts) {
    if (!impl_->connected) return Result<DeleteResult>::failure("Not connected", "not_connected");
    
    try {
        auto coll = impl_->client->database(database)[collection];
        auto result = coll.delete_one(docToView(filter), makeDeleteOptions(opts));
        if (!result) return Result<DeleteResult>::failure("Delete failed", "server_command");
        
        DeleteResult dr;
        dr.deletedCount = static_cast<std::int64_t>(result->deleted_count());
        return Result<DeleteResult>::success(dr);
    } catch (const std::exception& e) {
        return Result<DeleteResult>::failure(e.what(), "server_command");
    }
}

Result<DeleteResult> MongoAdapter::deleteMany(const std::string& database, const std::string& collection, const Document& filter, const DeleteOptions& opts) {
    if (!impl_->connected) return Result<DeleteResult>::failure("Not connected", "not_connected");
    
    try {
        auto coll = impl_->client->database(database)[collection];
        auto result = coll.delete_many(docToView(filter), makeDeleteOptions(opts));
        if (!result) return Result<DeleteResult>::failure("Delete many failed", "server_command");
        
        DeleteResult dr;
        dr.deletedCount = static_cast<std::int64_t>(result->deleted_count());
        return Result<DeleteResult>::success(dr);
    } catch (const std::exception& e) {
        return Result<DeleteResult>::failure(e.what(), "server_command");
    }
}

Result<std::unique_ptr<Cursor>> MongoAdapter::aggregate(const std::string& database, const std::string& collection, const std::vector<Document>& pipeline, const AggregateOptions& opts) {
    if (!impl_->connected) return Result<std::unique_ptr<Cursor>>::failure("Not connected", "not_connected");
    
    // Full implementation would wrap mongocxx::cursor
    return Result<std::unique_ptr<Cursor>>::failure("Aggregation cursor not fully implemented", "not_implemented");
}

Result<ExplainResult> MongoAdapter::explain(const std::string& database, const std::string& collection, const FindOptions& opts) {
    if (!impl_->connected) return Result<ExplainResult>::failure("Not connected", "not_connected");
    
    try {
        // MongoDB explains a find via the explain command wrapper.
        using bsoncxx::builder::basic::kvp;
        using bsoncxx::builder::basic::make_document;
        bsoncxx::builder::basic::document inner;
        inner.append(kvp("find", collection));
        if (opts.filter) inner.append(kvp("filter", docToBson(*opts.filter)));
        if (opts.sort) inner.append(kvp("sort", docToBson(*opts.sort)));
        if (opts.projection) inner.append(kvp("projection", docToBson(*opts.projection)));
        if (opts.skip) inner.append(kvp("skip", static_cast<std::int32_t>(*opts.skip)));
        if (opts.limit) inner.append(kvp("limit", static_cast<std::int32_t>(*opts.limit)));
        
        auto explained = impl_->client->database(database).run_command(make_document(
            kvp("explain", inner.extract()),
            kvp("verbosity", "queryPlanner")
        ));
        ExplainResult er;
        er.plan = Document(explained);
        return Result<ExplainResult>::success(er);
    } catch (const std::exception& e) {
        return Result<ExplainResult>::failure(e.what(), "server_command");
    }
}

Result<Document> MongoAdapter::getCollectionStats(const std::string& database, const std::string& collection) {
    if (!impl_->connected) return Result<Document>::failure("Not connected", "not_connected");
    
    try {
        auto stats = impl_->client->database(database).run_command(
            bsoncxx::builder::basic::make_document(
                bsoncxx::builder::basic::kvp("collStats", collection)
            )
        );
        return Result<Document>::success(Document(stats));
    } catch (const std::exception& e) {
        return Result<Document>::failure(e.what(), "server_command");
    }
}

Result<Document> MongoAdapter::runCommand(const std::string& database, const Document& command) {
    if (!impl_->connected) return Result<Document>::failure("Not connected", "not_connected");
    
    try {
        auto result = impl_->client->database(database).run_command(docToView(command));
        return Result<Document>::success(Document(result));
    } catch (const std::exception& e) {
        return Result<Document>::failure(e.what(), "server_command");
    }
}

Result<Document> MongoAdapter::adminCommand(const Document& command) {
    if (!impl_->connected) return Result<Document>::failure("Not connected", "not_connected");
    
    try {
        auto result = impl_->client->database("admin").run_command(docToView(command));
        return Result<Document>::success(Document(result));
    } catch (const std::exception& e) {
        return Result<Document>::failure(e.what(), "server_command");
    }
}

}  // namespace adapters
}  // namespace robomongo
