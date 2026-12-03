#pragma once
// DBClientBase compatibility shim for legacy mongo:: namespace
#include "../bson/bsonobj.h"
#include "../util/net/hostandport.h"
#include "../base/status.h"
#include "../db/index_spec.h"
#include <string>
#include <vector>
#include <list>
#include <set>
#include <memory>

namespace mongo {

// Minimal Query type (legacy)
class Query {
public:
    Query() {}
    Query(const BSONObj& obj) : _obj(obj) {}
    Query(const std::string& json);
    BSONObj getFilter() const { return _obj; }
    Query& sort(const std::string& field) { _sort = field; return *this; }
    Query& show() { return *this; }
    BSONObj obj() const { return _obj; }
    std::string _sort;
private:
    BSONObj _obj;
};

// Minimal DBClientCursor
class DBClientCursor {
public:
    DBClientCursor() {}
    bool more() { return false; }
    BSONObj next() { return BSONObj(); }
};

// Forward declaration for primaryFuture type alias
using primaryFuture = std::shared_ptr<Status>;

// Minimal DBClientBase (legacy transport, being migrated to IMongoAdapter)
class DBClientBase {
public:
    virtual ~DBClientBase() = default;

    // Commands
    virtual bool runCommand(const std::string& dbname, const BSONObj& cmd, BSONObj& result) { (void)dbname; (void)cmd; (void)result; return false; }

    // Metadata
    virtual std::list<std::string> getDatabaseNames() { return {}; }
    virtual std::list<BSONObj> getCollectionInfos(const std::string& dbname) { (void)dbname; return {}; }
    virtual std::list<std::string> getCollectionNames(const std::string& db) { (void)db; return {}; }
    virtual bool exists(const std::string& ns) { (void)ns; return false; }

    // CRUD
    virtual std::unique_ptr<DBClientCursor> query(const std::string& ns, Query q, int limit = 0, int skip = 0) { (void)ns; (void)q; (void)limit; (void)skip; return nullptr; }
    virtual std::unique_ptr<DBClientCursor> query(const std::string& ns, const BSONObj& q, const BSONObj* proj = nullptr, int limit = 0, int skip = 0, const BSONObj* sort = nullptr, int opts = 0) { (void)ns; (void)q; (void)proj; (void)limit; (void)skip; (void)sort; (void)opts; return nullptr; }
    virtual std::unique_ptr<DBClientCursor> query(const std::string& ns, const BSONObj& q, int limit, int skip, const BSONObj* sort, int opts, int batchSize) { (void)ns; (void)q; (void)limit; (void)skip; (void)sort; (void)opts; (void)batchSize; return nullptr; }
    virtual BSONObj findOne(const std::string& ns, const Query& q) { (void)ns; (void)q; return BSONObj(); }
    virtual void insert(const std::string& ns, const BSONObj& obj) { (void)ns; (void)obj; }
    virtual void update(const std::string& ns, Query q, const BSONObj& obj, bool upsert = false, bool multi = false) { (void)ns; (void)q; (void)obj; (void)upsert; (void)multi; }
    virtual void remove(const std::string& ns, Query q, bool justOne = false) { (void)ns; (void)q; (void)justOne; }

    // Indexes
    virtual void dropIndex(const std::string& ns, const std::string& indexName) { (void)ns; (void)indexName; }
    virtual void createIndex(const std::string& ns, const IndexSpec& spec) { (void)ns; (void)spec; }
    virtual void createIndex(const std::string& ns, const BSONObj& keys) { (void)ns; (void)keys; }
    virtual std::list<BSONObj> getIndexSpecs(const std::string& ns) { (void)ns; return {}; }

    // Collections/DB
    virtual void createCollection(const std::string& ns) { (void)ns; }  // 1-arg overload
    virtual bool createCollection(const std::string& ns, long long size, bool capped, int max, BSONObj* info) { (void)ns; (void)size; (void)capped; (void)max; (void)info; return true; }
    virtual bool dropCollection(const std::string& ns, const WriteConcernOptions& = WriteConcernOptions(), BSONObj* = nullptr) { (void)ns; return true; }
    virtual bool dropDatabase(const std::string& db, const WriteConcernOptions& = WriteConcernOptions(), BSONObj* = nullptr) { (void)db; return true; }
    virtual bool collectionExists(const std::string& ns) { (void)ns; return false; }

    // Error handling
    virtual std::string getLastError(const std::string& db = "") { (void)db; return ""; }

    // Connection state
    virtual bool isStillConnected() { return false; }
    virtual bool checkConnection() { return false; }

    // Auth
    virtual void auth(const BSONObj& params) { (void)params; }

    // Namespace helpers
    static std::string nsToDatabase(const std::string& ns) {
        auto dot = ns.find('.');
        return (dot != std::string::npos) ? ns.substr(0, dot) : ns;
    }
};

} // namespace mongo