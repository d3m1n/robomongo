#pragma once
// time_support compatibility shim
#include <string>
#include <cstdint>

namespace mongo {

using Date_t = int64_t;

inline Date_t fromMillisSinceEpoch(int64_t ms) { return ms; }

}  // namespace mongo