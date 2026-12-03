#pragma once
// global_conn_pool compatibility shim
#include "dbclient_rs.h"

namespace mongo {

class DBConnectionPool {
public:
    DBConnectionPool() {}
};

inline DBConnectionPool& getGlobalConnectionPool() {
    static DBConnectionPool pool;
    return pool;
}

}  // namespace mongo