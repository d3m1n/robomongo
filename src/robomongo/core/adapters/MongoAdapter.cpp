#include "IMongoAdapter.h"
#include "MongoAdapter.h"
#include <bsoncxx/builder/basic/document.hpp>
#include <bsoncxx/builder/basic/array.hpp>
#include <bsoncxx/builder/basic/kvp.hpp>
#include <bsoncxx/json.hpp>
#include <bsoncxx/types.hpp>
#include <mongocxx/client.hpp>
#include <mongocxx/uri.hpp>
#include <mongocxx/options/find.hpp>
#include <mongocxx/options/update.hpp>
#include <mongocxx/options/delete.hpp>
#include <mongocxx/options/aggregate.hpp>
#include <mongocxx/options/index.hpp>
#include <mongocxx/exception/exception.hpp>

namespace robomongo {
namespace adapters {

// ============================================================================
// Helper functions
// ============================================================================

namespace {
bsoncxx::document::value docToBson(const Document& doc) {
    if (doc.owned) return std::move(doc.owned);
    return bsoncxx::document::value(doc.view);
}

bsoncxx::document::view docToView(const Document& doc) {
    if (doc.owned) return doc.owned.view();
    return doc.view;
}

bsoncxx::document::value optsToBson(const std::optional<Document>& opt) {
    if (opt) return docToBson(*opt);
    return bsoncxx::document::value{};
}

mongocxx::options::find makeFindOptions(const FindOptions& opts) {
    mongocxx::options::find findOpts;
    if (opts.filter) findOpts.filter(docToView(*opts.filter));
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
    if (opts.arrayFilters) {
        bsoncxx::array::value arr = bsoncxx::builder::basic::make_array(*opts.arrayFilters);
        updateOpts.array_filters(std::move(arr));
    }
    if (opts.hint) updateOpts.hint(docToView(*opts.hint));
    if (opts.let) updateOpts.let(docToView(*opts.let));
    return updateOpts;
}

mongocxx::options::delete_options makeDeleteOptions(const DeleteOptions& opts) {
    mongocxx::options::delete_options deleteOpts;
    if (opts.collation) deleteOpts.collation(docToView(*opts.collation));
    if (opts.hint) deleteOpts.hint(docToView(*opts.hint));
    return deleteOpts;
}

mongocxx::options::aggregate makeAggregateOptions(const AggregateOptions& opts) {
    mongocxx::options::aggregate aggOpts;
    if (opts.allowDiskUse) aggOpts.allow_disk_use(*opts.allowDiskUse);
    if (opts.maxTimeMs) aggOpts.max_time(std::chrono::milliseconds(*opts.maxTimeMs));
    if (opts.collation) aggOpts.collation(docToView(*opts.collation));
    if (opts.hint) aggOpts.hint(docToView(*opts.hint));
    if (opts.let) aggOpts.let(docToView(*opts.let));
    return aggOpts;
}

IndexInfo indexViewToInfo(const bsoncxx::document::view& view) {
    IndexInfo info;
    info.name = view["name"].get_string().value.to_string();
    info.keys = Document(view["key"].get_document().view());
    info.unique = view["unique"].get_bool().value_or(false);
    info.sparse = view["sparse"].get_bool().value_or(false);
    if (auto pfe = view["partialFilterExpression"]; pfe) info.partialFilterExpression = Document(pfe.get_document().view());
    if (auto efs = view["expireAfterSeconds"]; efs) info.expireAfterSeconds = efs.get_int64().value;
    if (auto w = view["weights"]; w) info.weights = Document(w.get_document().view());
    if (auto dl = view["defaultLanguage"]; dl) info.defaultLanguage = dl.get_string().value.to_string();
    if (auto lo = view["languageOverride"]; lo) info.languageOverride = lo.get_string().value.to_string();
    if (auto v = view["version"]; v) info.version = v.get_int32().value;
    if (auto wp = view["wildcardProjection"]; wp) info.wildcardProjection = Document(wp.get_document().view());
    return info;
}

CapabilitySet detectCapabilities(const mongocxx::database& adminDb) {
    CapabilitySet caps;
    try {
        auto hello = adminDb.run_command(bsoncxx::builder::basic::make_document(bsoncxx::builder::basic::kvp("hello", 1)));
        auto v = hello.view();
        caps.maxWireVersion = v["maxWireVersion"].get_int32().value_or(0);
        caps.minWireVersion = v["minWireVersion"].get_int32().value_or(0);
        caps.isMaster = v["ismaster"].get_bool().value_or(false);
        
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
                    auto mechStr = mech.get_string().value.to_string();
                    if (mechStr.find("SCRAM-SHA-256") != std::string::npos) {
                        caps.supportsSCRAMSHA256 = true;
                    }
                }
            }
        } catch (...) { /* ignore */ }
        
    } catch (...) { /* ignore */ }
    return caps;
}
} // namespace

// ============================================================================
// MongoAdapter implementation
// ============================================================================

class MongoAdapter::Impl {
public:
    Impl() = default;
    
    mongocxx::instance instance;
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
        
        // Build credential-bearing URI if credentials provided
        if (params.username && params.password) {
            std::string prefix = "mongodb://";
            if (params.uri.rfind(prefix, 0) == 0) {
                // Insert credentials into URI
                std::string rest = params.uri.substr(strlen("mongodb://"));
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
            std::string authDb = params.authDatabase.value_or("admin");
            if (uriStr.find("authSource=") == std::string::npos) {
                uriStr += (uriStr.find('?') == std::string::npos ? "?" : "&");
                uriStr += "authSource=" + authDb;
            }
        }
        
        impl_->uri = mongocxx::uri{uriStr};
        impl_->client = mongocxx::client{*impl_->uri};
        
        // Test connection
        auto adminDb = impl_->client->database("admin");
        auto ping = adminDb.run_command(bsoncxx::builder::basic::make_document(
            bsoncxx::builder::basic::kvp("ping", 1)
        ));
        
        if (!ping.view()["ok"].get_bool().value_or(false)) {
            return Result<void>::failure("Ping failed", "connection");
        }
        
        impl_->currentAuthDb = params.authDatabase.value_or("admin");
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
        info.serverStatus->version = v["version"].get_string().value.to_string();
        info.serverStatus->maxWireVersion = v["maxWireVersion"].get_int32().value_or(0);
        info.serverStatus->minWireVersion = v["minWireVersion"].get_int32().value_or(0);
        info.serverStatus->isMaster = v["ismaster"].get_bool().value_or(false);
        info.serverStatus->isWritablePrimary = v["isWritablePrimary"].get_bool().value_or(false);
        
        if (auto am = impl_->client->database("admin").run_command(
                bsoncxx::builder::basic::make_document(
                    bsoncxx::builder::basic::kvp("getParameter", 1),
                    bsoncxx::builder::basic::kvp("authenticationMechanisms", 1)
                )
            ).view()["authenticationMechanisms"]; am) {
            for (auto&& mech : am.get_array().value) {
                info.serverStatus->authMechanisms.push_back(mech.get_string().value.to_string());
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
        ss.version = v["version"].get_string().value.to_string();
        ss.versionArray = {v["versionArray"][0].get_int32().value,
                          v["versionArray"][1].get_int32().value,
                          v["versionArray"][2].get_int32().value};
        ss.maxWireVersion = v["maxWireVersion"].get_int32().value_or(0);
        ss.minWireVersion = v["minWireVersion"].get_int32().value_or(0);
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
            dbs.push_back(db["name"].get_string().value.to_string());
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
            cols.push_back(col["name"].get_string().value.to_string());
        }
        return Result<std::vector<std::string>>::success(cols);
    } catch (const std::exception& e) {
        return Result<std::vector<std::string>>::failure(e.what(), "server_command");
    }
}

Result<std::vector<IndexInfo>> MongoAdapter::listIndexes(const std::string& database, const std::string& collection) {
    if (!impl_->connected) return Result<std::vector<std::string>>::failure("Not connected", "not_connected");
    
    try {
        auto coll = impl_->client->database(database)[collection];
        std::vector<IndexInfo> indexes;
        for (auto&& idx : coll.list_indexes()) {
            indexes.push_back(indexViewToInfo(idx.view()));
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
        auto keys = docToBson(spec.keys);
        mongocxx::options::index idxOpts;
        if (spec.name) idxOpts.name(*spec.name);
        if (spec.unique) idxOpts.unique(*spec.unique);
        if (spec.sparse) idxOpts.sparse(*spec.sparse);
        if (spec.partialFilterExpression) idxOpts.partial_filter_expression(docToView(*spec.partialFilterExpression));
        if (spec.expireAfterSeconds) idxOpts.expire_after_seconds(std::chrono::seconds(*spec.expireAfterSeconds));
        if (spec.weights) idxOpts.weights(docToView(*spec.weights));
        if (spec.defaultLanguage) idxOpts.default_language(*spec.defaultLanguage);
        if (spec.languageOverride) idxOpts.language_override(*spec.languageOverride);
        if (spec.version) idxOpts.version(*spec.version);
        if (spec.wildcardProjection) idxOpts.wildcard_projection(docToView(*spec.wildcardProjection));
        
        auto name = coll.create_index(keys.view(), idxOpts);
        return Result<std::string>::success(name);
    } catch (const std::exception& e) {
        return Result<std::string>::failure(e.what(), "server_command");
    }
}

Result<void> MongoAdapter::dropIndex(const std::string& database, const std::string& collection, const std::string& indexName) {
    if (!impl_->connected) return Result<void>::failure("Not connected", "not_connected");
    
    try {
        auto coll = impl_->client->database(database)[collection];
        coll.drop_index(indexName);
        return Result<void>::success();
    } catch (const std::exception& e) {
        return Result<void>::failure(e.what(), "server_command");
    }
}

Result<Document> MongoAdapter::findOne(const std::string& database, const std::string& collection, const FindOptions& opts) {
    if (!impl_->connected) return Result<Document>::failure("Not connected", "not_connected");
    
    try {
        auto coll = impl_->client->database(database)[collection];
        auto opts = makeFindOptions(opts);
        opts.limit(1);
        auto cursor = coll.find({}, opts);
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

Result<Document> MongoAdapter::insertOne(const std::string& database, const std::string& collection, const Document& document) {
    if (!impl_->connected) return Result<Document>::failure("Not connected", "not_connected");
    
    try {
        auto coll = impl_->client->database(database)[collection];
        auto result = coll.insert_one(docToView(document));
        if (!result) return Result<Document>::failure("Insert failed", "server_command");
        
        // Return the inserted document with _id
        Document resultDoc = document;
        if (result->inserted_id()) {
            auto idDoc = bsoncxx::builder::basic::make_document(
                bsoncxx::builder::basic::kvp("_id", result->inserted_id().get_oid().value)
            );
            // Merge _id into result
            // For simplicity, return the original document
        }
        return Result<Document>::success(document);
    } catch (const std::exception& e) {
        return Result<Document>::failure(e.what(), "server_command");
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
        wr.insertedCount = static_cast<int64_t>(result->inserted_count());
        for (auto&& [idx, id] : result->inserted_ids()) {
            wr.upsertedIds.push_back(id);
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
        ur.matchedCount = result->matched_count();
        ur.modifiedCount = result->modified_count();
        ur.upsertedCount = result->upserted_count();
        if (result->upserted_id()) ur.upsertedId = result->upserted_id()->get_value();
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
        wr.matchedCount = result->matched_count();
        wr.modifiedCount = result->modified_count();
        wr.upsertedCount = result->upserted_count();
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
        dr.deletedCount = result->deleted_count();
        return Result<DeleteResult>::success(dr);
    } catch (const std::exception& e) {
        return Result<DeleteResult>::failure(e.what(), "server_command");
    }
}

Result<DeleteResult> MongoAdapter::deleteMany(const std::string& database, const std::string& collection, const Document& filter, const DeleteOptions& opts) {
    if (!impl_->connected) return Result<WriteResult>::failure("Not connected", "not_connected");
    
    try {
        auto coll = impl_->client->database(database)[collection];
        auto result = coll.delete_many(docToView(filter), makeDeleteOptions(opts));
        if (!result) return Result<WriteResult>::failure("Delete many failed", "server_command");
        
        WriteResult wr;
        wr.deletedCount = result->deleted_count();
        return Result<WriteResult>::success(wr);
    } catch (const std::exception& e) {
        return Result<WriteResult>::failure(e.what(), "server_command");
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
        auto coll = impl_->client->database(database)[collection];
        auto opts = makeFindOptions(opts);
        auto cursor = coll.find({}, opts);
        auto explained = cursor.explain();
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