/**
 * MongoAdapter — concrete IMongoAdapter implementation over mongocxx.
 *
 * The legacy MongoWorker path still talks to the compat shim (mongo::DBClientBase);
 * this adapter is the modern replacement that Phase 2/3 wires in incrementally.
 */
#pragma once

#include <memory>

#include "IMongoAdapter.h"

namespace robomongo {
namespace adapters {

class MongoAdapter : public IMongoAdapter {
public:
    MongoAdapter();
    ~MongoAdapter() override;

    // Connection lifecycle
    Result<void> connect(const ConnectParams& params) override;
    void disconnect() override;
    bool isConnected() const override;

    // Server info & capabilities
    Result<ConnectionInfo> getConnectionInfo() override;
    Result<ServerStatus> getServerStatus() override;
    CapabilitySet getCapabilities() const override;

    // Database/collection metadata
    Result<std::vector<std::string>> listDatabases() override;
    Result<std::vector<std::string>> listCollections(const std::string& database) override;
    Result<std::vector<IndexInfo>> listIndexes(const std::string& database, const std::string& collection) override;
    Result<std::string> createIndex(const std::string& database, const std::string& collection, const IndexSpec& spec) override;
    Result<void> dropIndex(const std::string& database, const std::string& collection, const std::string& indexName) override;

    // CRUD operations
    Result<Document> findOne(const std::string& database, const std::string& collection, const FindOptions& opts) override;
    Result<std::unique_ptr<Cursor>> find(const std::string& database, const std::string& collection, const FindOptions& opts) override;
    Result<UpdateResult> insertOne(const std::string& database, const std::string& collection, const Document& document) override;
    Result<WriteResult> insertMany(const std::string& database, const std::string& collection, const std::vector<Document>& documents) override;
    Result<UpdateResult> updateOne(const std::string& database, const std::string& collection, const Document& filter, const Document& update, const UpdateOptions& opts) override;
    Result<WriteResult> updateMany(const std::string& database, const std::string& collection, const Document& filter, const Document& update, const UpdateOptions& opts) override;
    Result<DeleteResult> deleteOne(const std::string& database, const std::string& collection, const Document& filter, const DeleteOptions& opts) override;
    Result<DeleteResult> deleteMany(const std::string& database, const std::string& collection, const Document& filter, const DeleteOptions& opts) override;

    // Aggregation
    Result<std::unique_ptr<Cursor>> aggregate(const std::string& database, const std::string& collection, const std::vector<Document>& pipeline, const AggregateOptions& opts) override;

    // Explain
    Result<ExplainResult> explain(const std::string& database, const std::string& collection, const FindOptions& opts) override;

    // Collection stats
    Result<Document> getCollectionStats(const std::string& database, const std::string& collection) override;

    // Database / admin commands
    Result<Document> runCommand(const std::string& database, const Document& command) override;
    Result<Document> adminCommand(const Document& command) override;

private:
    class Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace adapters
}  // namespace robomongo
