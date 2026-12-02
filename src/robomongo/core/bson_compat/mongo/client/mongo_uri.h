#pragma once
// mongo_uri compatibility shim
#include <string>
#include "dbclient_base.h"
#include "util/net/hostandport.h"

namespace mongo {

class ConnectionString;

class MongoURI {
public:
    MongoURI() {}
    static MongoURI parse(const std::string& url);
    std::string database() const { return _db; }
    std::string username() const { return _user; }
    std::string password() const { return _pass; }
    bool hasAuth() const { return !_user.empty(); }
    std::string replicaSet() const { return _rs; }
    HostAndPort getHostAndPort() const { return _host; }
    std::string toString() const { return _url; }
    int options() const { return 0; }
private:
    std::string _url, _db, _user, _pass, _rs;
    HostAndPort _host;
};

class ConnectionString {
public:
    ConnectionString() {}
    ConnectionString(const HostAndPort& hp) : _host(hp) {}
    std::string toString() const { return _host.toString(); }
    std::string getServers() const { return _host.toString(); }
private:
    HostAndPort _host;
};

}  // namespace mongo