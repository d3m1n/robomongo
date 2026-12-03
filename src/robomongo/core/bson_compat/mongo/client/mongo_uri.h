#pragma once
// mongo_uri compatibility shim
#include <string>
#include <vector>
#include "dbclient_base.h"
#include "mongo/util/net/hostandport.h"

namespace mongo {

class ConnectionString;

class MongoURI {
public:
    MongoURI() {}
    static MongoURI parse(const std::string& url) { MongoURI u; u._url = url; return u; }
    std::string database() const { return _db; }
    std::string username() const { return _user; }
    std::string password() const { return _pass; }
    bool hasAuth() const { return !_user.empty(); }
    std::string replicaSet() const { return _rs; }
    HostAndPort getHostAndPort() const { return _host; }
    std::vector<HostAndPort> getServers() const { return { _host }; }
    std::string toString() const { return _url; }
    int options() const { return 0; }
    bool ssl() const { return false; }
private:
    std::string _url, _db, _user, _pass, _rs;
    HostAndPort _host;
};

class ConnectionString {
public:
    ConnectionString() {}
    ConnectionString(const HostAndPort& hp) : _host(hp) {}
    std::string toString() const { return _host.toString(); }
    std::vector<HostAndPort> getServers() const { return { _host }; }
    std::string getSetName() const { return ""; }
private:
    HostAndPort _host;
};

}  // namespace mongo