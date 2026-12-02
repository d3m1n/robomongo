#pragma once
// DBClientBase compatibility shim for legacy mongo:: namespace
// Provides a minimal no-op base so legacy transport code can compile.
#include "../bson/bsonobj.h"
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

// Minimal DBClientBase (legacy transport, being migrated to IMongoAdapter)
class DBClientBase {
public:
    virtual ~DBClientBase() = default;
    virtual bool runCommand(const std::string& dbname, const BSONObj& cmd, BSONObj& result) = 0;
    virtual std::list<std::string> getDatabaseNames() = 0;
    // ... more to be added as migration proceeds
};

}  // namespace mongo