#pragma once
// mongo_uri compatibility shim
//
// Provides the legacy mongo::MongoURI / mongo::ConnectionString surface used by
// ConnectionBasicTab.cpp. URI parsing is implemented locally (no mongocxx URI
// dependency) so GUI code compiles and behaves predictably; the URI string is
// still forwarded to the mongosh adapter at connection time.

#include <string>
#include <vector>
#include <map>
#include "dbclient_base.h"
#include "mongo/util/net/hostandport.h"
#include "mongo/base/status.h"

namespace mongo {
namespace transport {

// Legacy SSL mode enum (matches mongo-cxx-driver values used by Robo 3T)
enum class ConnectSSLMode { kDisableSSL = 0, kEnableSSL = 1 };

}  // namespace transport

// Legacy connection type (nested in ConnectionString upstream; hoisted here
// so both MongoURI and ConnectionString can reference it)
enum class ConnectionType { INVALID = -1, MASTER = 0, PAIR = 1, SET = 2 };

// Minimal optional-like wrapper (legacy code uses stdx::optional's get_value_or)
class UriOption {
public:
    UriOption() {}
    explicit UriOption(const std::string& v) : _has(true), _value(v) {}
    std::string get_value_or(const std::string& def) const { return _has ? _value : def; }
    bool has_value() const { return _has; }
    const std::string& value() const { return _value; }
private:
    bool _has = false;
    std::string _value;
};

class ConnectionString;

class MongoURI {
public:
    MongoURI() {}

    // Parse "mongodb://[user:pwd@]h1[:p1][,h2[:p2]][/db][?opt=val&...]"
    static StatusWith<MongoURI> parse(const std::string& url) {
        MongoURI out;
        out._url = url;

        std::string rest = url;
        // scheme
        const std::string prefix = "mongodb://";
        const std::string prefixSrv = "mongodb+srv://";
        if (rest.rfind(prefixSrv, 0) == 0) {
            out._srv = true;
            rest = rest.substr(prefixSrv.size());
        } else if (rest.rfind(prefix, 0) == 0) {
            rest = rest.substr(prefix.size());
        } else {
            return StatusWith<MongoURI>(Status(ErrorCodes::FailedToParse,
                "Unsupported URI scheme (expected mongodb://)"));
        }

        // query string
        auto qpos = rest.find('?');
        if (qpos != std::string::npos) {
            out._query = rest.substr(qpos + 1);
            rest = rest.substr(0, qpos);
        }

        // credentials
        auto atpos = rest.find('@');
        if (atpos != std::string::npos) {
            std::string cred = rest.substr(0, atpos);
            rest = rest.substr(atpos + 1);
            auto colon = cred.find(':');
            if (colon != std::string::npos) {
                out._user = cred.substr(0, colon);
                out._pass = cred.substr(colon + 1);
            } else {
                out._user = cred;
            }
        }

        // path (database)
        auto slash = rest.find('/');
        if (slash != std::string::npos) {
            out._db = rest.substr(slash + 1);
            rest = rest.substr(0, slash);
        }

        // hosts
        if (rest.empty())
            return StatusWith<MongoURI>(Status(ErrorCodes::FailedToParse,
                "Empty host list in URI"));
        std::string hosts = rest;
        std::vector<HostAndPort> servers;
        std::size_t start = 0;
        while (true) {
            auto comma = hosts.find(',', start);
            std::string one = (comma == std::string::npos)
                ? hosts.substr(start) : hosts.substr(start, comma - start);
            if (!one.empty()) {
                if (one.find(':') != std::string::npos)
                    servers.push_back(HostAndPort::fromString(one));
                else
                    servers.push_back(HostAndPort(one, 27017));
            }
            if (comma == std::string::npos) break;
            start = comma + 1;
        }
        out._servers = servers;

        // query options
        std::map<std::string, std::string> opts;
        {
            std::string q = out._query;
            std::size_t pos = 0;
            while (pos < q.size()) {
                auto amp = q.find('&', pos);
                std::string kv = (amp == std::string::npos) ? q.substr(pos) : q.substr(pos, amp - pos);
                auto eq = kv.find('=');
                if (eq != std::string::npos)
                    opts[kv.substr(0, eq)] = kv.substr(eq + 1);
                else
                    opts[kv] = "";
                if (amp == std::string::npos) break;
                pos = amp + 1;
            }
        }
        out._options = opts;

        auto rsIt = opts.find("replicaSet");
        if (rsIt != opts.end())
            out._rs = rsIt->second;
        if (out._servers.size() > 1 || !out._rs.empty())
            out._type = ConnectionType::SET;
        else
            out._type = ConnectionType::MASTER;

        // ssl / tls options
        if (opts.count("ssl") || opts.count("tls")) {
            out._sslMode = transport::ConnectSSLMode::kEnableSSL;
        }

        return StatusWith<MongoURI>(out);
    }

    // ---- legacy accessors used by the GUI ----
    ConnectionType type() const { return _type; }
    const std::vector<HostAndPort>& getServers() const { return _servers; }
    std::string getSetName() const { return _rs; }
    std::string getUser() const { return _user; }
    std::string getPassword() const { return _pass; }
    std::string getAuthenticationDatabase() const {
        auto it = _options.find("authSource");
        return (it != _options.end()) ? it->second : _db;
    }
    std::string getDatabase() const { return _db; }
    UriOption getOption(const std::string& name) const {
        auto it = _options.find(name);
        return (it != _options.end()) ? UriOption(it->second) : UriOption();
    }
    transport::ConnectSSLMode getSSLMode() const { return _sslMode; }
    std::string toString() const { return _url; }

private:
    std::string _url, _db, _user, _pass, _rs, _query;
    bool _srv = false;
    std::vector<HostAndPort> _servers;
    std::map<std::string, std::string> _options;
    ConnectionType _type = ConnectionType::MASTER;
    transport::ConnectSSLMode _sslMode = transport::ConnectSSLMode::kDisableSSL;
};

class ConnectionString {
public:
    using ConnectionType = mongo::ConnectionType;

    ConnectionString() {}
    ConnectionString(const HostAndPort& hp) : _host(hp) {}
    explicit ConnectionString(const std::string& s) : _host(s) {}
    std::string toString() const { return _host.toString(); }
    std::vector<HostAndPort> getServers() const { return { _host }; }
    std::string getSetName() const { return ""; }
    ConnectionType type() const { return ConnectionType::MASTER; }
private:
    HostAndPort _host;
};

}  // namespace mongo