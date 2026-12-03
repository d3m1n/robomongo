#pragma once
// DBClientConnection / DBClientReplicaSet compatibility shim
#include "dbclient_base.h"
#include "mongo/base/status.h"
#include "mongo/util/net/hostandport.h"
#include <string>
#include <vector>

namespace mongo {

// ReadPreference stub
struct ReadPreference {
    enum ReadMode { PrimaryOnly, PrimaryPreferred, SecondaryOnly, SecondaryPreferred, Nearest };
};

struct TagSet {
    TagSet() {}
};

struct ReadPreferenceSetting {
    ReadPreferenceSetting(ReadPreference::ReadMode mode = ReadPreference::PrimaryOnly, const TagSet& = TagSet())
        : mode(mode) {}
    ReadPreference::ReadMode mode;
};

inline std::int64_t Milliseconds(std::int64_t ms) { return ms; }

class DBClientConnection : public DBClientBase {
public:
    DBClientConnection() {}
    DBClientConnection(bool autoConnect, double timeoutSec = 0) { (void)autoConnect; (void)timeoutSec; }

    mongo::Status connect(const HostAndPort& server, const std::string& /*auth*/) {
        (void)server;
        return mongo::Status::OK();
    }
    void tagAsDocDb(bool /*enable*/) {}

    bool runCommand(const std::string& dbname, const BSONObj& cmd, BSONObj& result) override { (void)dbname; (void)cmd; (void)result; return false; }
    std::list<std::string> getDatabaseNames() override { return {}; }
};

class DBClientReplicaSet : public DBClientBase {
public:
    DBClientReplicaSet() {}
    DBClientReplicaSet(const std::string& setName, const std::vector<HostAndPort>& servers,
                       const std::string& /*appName*/, double timeoutSec = 0)
        : _setName(setName), _servers(servers) { (void)timeoutSec; }

    mongo::Status connect() { return mongo::Status::OK(); }
    HostAndPort getSuspectedPrimaryHostAndPort() const { return HostAndPort(); }
    std::string getSetName() const { return _setName; }

    bool runCommand(const std::string& dbname, const BSONObj& cmd, BSONObj& result) override { (void)dbname; (void)cmd; (void)result; return false; }
    std::list<std::string> getDatabaseNames() override { return {}; }

private:
    std::string _setName;
    std::vector<HostAndPort> _servers;
};

}  // namespace mongo