#pragma once
// replica_set_monitor compatibility shim
#include <string>
#include <vector>
#include "mongo/util/net/hostandport.h"

namespace mongo {

class ReplicaSetMonitor {
public:
    ReplicaSetMonitor() {}
    std::string getSetName() const { return ""; }
    std::vector<HostAndPort> getHosts() const { return {}; }
    HostAndPort getMasterHost() const { return HostAndPort(); }
    bool isHostUp(const HostAndPort&) const { return false; }
};

class ReplicaSetMonitorManager {
public:
    ReplicaSetMonitorManager() {}
    ReplicaSetMonitor* getMonitor(const std::string&) { return &_stub; }
private:
    ReplicaSetMonitor _stub;
};

inline ReplicaSetMonitorManager globalRSMonitorManager;

} // namespace mongo