#pragma once
// replica_set_monitor compatibility shim
#include <string>
#include <vector>
#include <memory>
#include <set>
#include <map>
#include <future>
#include "mongo/util/net/hostandport.h"
#include "mongo/base/status.h"
#include "dbclient_rs.h"  // for ReadPreference, TagSet, ReadPreferenceSetting

namespace mongo {

// Future-like class that wraps a HostAndPort result
// Simulates a future that's already completed
class HostAndPortFuture {
public:
    HostAndPortFuture() : _host(HostAndPort()) {}
    HostAndPortFuture(HostAndPort h) : _host(h) {}
    
    HostAndPort get() const { return _host; }
    Status waitNoThrow() const { return Status::OK(); }
    
private:
    HostAndPort _host;
};

class ReplicaSetMonitor {
public:
    ReplicaSetMonitor() {}
    
    std::string getName() const { return _setName; }
    std::vector<HostAndPort> getHosts() const { return _hosts; }
    HostAndPort getMasterHost() const { return _master; }
    HostAndPortFuture getHostOrRefresh(const ReadPreferenceSetting&, int64_t /*millis*/) const {
        return HostAndPortFuture(_master);
    }
    bool isHostUp(const HostAndPort&) const { return true; }
    std::string getServerAddress() const { return _setName; }
    
    static std::shared_ptr<ReplicaSetMonitor> createIfNeeded(
        const std::string& name, 
        const std::set<HostAndPort>& /*members*/) {
        auto inst = std::make_shared<ReplicaSetMonitor>();
        inst->setName(name);  // Use setter instead of direct member access
        return inst;
    }
    
private:
    friend class ReplicaSetMonitorManager;
    friend class ReplicaSetMonitor;
    void setName(const std::string& n) { _setName = n; }
    std::string _setName;
    std::vector<HostAndPort> _hosts;
    HostAndPort _master;
};

class ReplicaSetMonitorManager {
public:
    ReplicaSetMonitorManager() {}
    
    ReplicaSetMonitor* getMonitor(const std::string& name) {
        // Return existing or new monitor
        auto it = _monitors.find(name);
        if (it != _monitors.end()) return it->second.get();
        auto m = std::make_shared<ReplicaSetMonitor>();
        m->setName(name);  // Use setter
        _monitors[name] = m;
        return _monitors[name].get();
    }
    
private:
    std::map<std::string, std::shared_ptr<ReplicaSetMonitor>> _monitors;
};

inline ReplicaSetMonitorManager globalRSMonitorManager;

} // namespace mongo