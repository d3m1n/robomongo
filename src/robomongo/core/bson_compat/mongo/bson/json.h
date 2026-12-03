#pragma once
// json compatibility shim for legacy shell/bson/json.cpp
#include "../bson/bsonobj.h"
#include "mongo/base/status.h"

namespace mongo {

// Forward declarations for extended JSON parse support
inline Status dateFromISOString(const std::string& iso, std::int64_t* outMs) {
    // Simple ISO 8601 parser: YYYY-MM-DDTHH:MM:SS(.sss)Z
    (void)iso;
    (void)outMs;
    return Status(ErrorCodes::FailedToParse, "ISO date parsing not implemented in shim");
}

} // namespace mongo