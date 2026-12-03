#pragma once
// hostandport compatibility shim
#include <ostream>
#include <string>

namespace mongo {

class HostAndPort {
public:
    HostAndPort() {}
    HostAndPort(const std::string& host, int port) : _host(host), _port(port) {}
    explicit HostAndPort(const std::string& hostAndPort) { splitHostAndPort(hostAndPort); }
    static HostAndPort fromString(const std::string& s) { return HostAndPort(s); }
    std::string host() const { return _host; }
    int port() const { return _port; }
    bool empty() const { return _host.empty(); }
    std::string toString() const { return _host + (hasPort() ? ":" + std::to_string(_port) : ""); }
    bool hasPort() const { return _port != 0; }
    bool operator==(const HostAndPort& o) const { return _host == o._host && _port == o._port; }
    bool operator<(const HostAndPort& o) const {
        if (_host != o._host) return _host < o._host;
        return _port < o._port;
    }private:
    void splitHostAndPort(const std::string& s) {
        auto colon = s.rfind(':');
        if (colon != std::string::npos) {
            _host = s.substr(0, colon);
            _port = std::stoi(s.substr(colon + 1));
        } else {
            _host = s; _port = 0;
        }
    }
    std::string _host;
    int _port = 0;
};

inline std::ostream& operator<<(std::ostream& os, const HostAndPort& hp) {
    return os << hp.toString();
}

}  // namespace mongo