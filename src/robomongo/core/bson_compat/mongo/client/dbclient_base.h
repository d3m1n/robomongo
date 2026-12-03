#pragma once
// DBClientBase compatibility shim for legacy mongo:: namespace
// Provides the legacy transport API surface used by MongoClient.cpp / MongoWorker.cpp
// Actual operations will be routed through IMongoAdapter in Phase 3.
#include "../bson/bsonobj.h"
#include "../util/net/hostandport.h"
#include <string>
#include <vector>
#include <list>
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
    virtual BSONObj findOne(const std::string& ns, const Query& q) { (void)ns; (void)q; return BSONObj(); }
    virtual void insert(const std::string& ns, const BSONObj& obj) { (void)ns; (void)obj; }
    virtual void update(const std::string& ns, Query q, const BSONObj& obj, bool upsert = false, bool multi = false) { (void)ns; (void)q; (void)obj; (void)upsert; (void)multi; }
    virtual void remove(const std::string& ns, Query q, bool justOne = false) { (void)ns; (void)q; (void)justOne; }

    // Indexes
    virtual void dropIndex(const std::string& ns, const std::string& indexName) { (void)ns; (void)indexName; }
    virtual void createIndex(const std::string& ns, const BSONObj& keys) { (void)ns; (void)keys; }
    virtual std::list<BSONObj> getIndexSpecs(const std::string& ns) { (void)ns; return {}; }

    // Collections/DB
    virtual void createCollection(const std::string& ns, long long size = 0, bool capped = false, int max = 0, BSONObj info = BSONObj()) { (void)ns; (void)size; (void)capped; (void)max; (void)info; }
    virtual void dropCollection(const std::string& ns) { (void)ns; }
    virtual void dropDatabase(const std::string& db, int = 0) { (void)db; }
    virtual bool collectionExists(const std::string& ns) { (void)ns; return false; }

    // Error handling
    virtual std::string getLastError(const std::string& db = "") { (void)db; return ""; }

    // Auth
    virtual void auth(const BSONObj& params) { (void)params; }

    // Namespace helpers
    static std::string nsToDatabase(const std::string& ns) {
        auto dot = ns.find('.');
        return (dot != std::string::npos) ? ns.substr(0, dot) : ns;
    }
};

} // namespace mongo