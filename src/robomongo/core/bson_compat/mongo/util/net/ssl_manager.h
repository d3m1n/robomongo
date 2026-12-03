#pragma once
// ssl_manager compatibility shim
#include <string>
#include <atomic>
#include "mongo/util/net/ssl_options.h"

namespace mongo {

// Legacy SSLManager stub (modern driver handles TLS internally)
class SSLManager {
public:
    SSLManager() {}
};

inline SSLManager* getSSLManager(const std::string& = "") { static SSLManager mgr; return &mgr; }

} // namespace mongo