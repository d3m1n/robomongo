#pragma once
// DBClientConnection compatibility shim
#include "dbclient_base.h"

namespace mongo {

class DBClientConnection : public DBClientBase {
public:
    DBClientConnection() {}
    bool runCommand(const std::string& dbname, const BSONObj& cmd, BSONObj& result) override { return true; }
    std::list<std::string> getDatabaseNames() override { return {}; }
    void auth(const BSONObj&) {}
};

class DBClientReplicaSet : public DBClientBase {
public:
    DBClientReplicaSet() {}
    bool runCommand(const std::string& dbname, const BSONObj& cmd, BSONObj& result) override { return true; }
    std::list<std::string> getDatabaseNames() override { return {}; }
};

}  // namespace mongo