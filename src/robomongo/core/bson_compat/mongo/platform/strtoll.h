#pragma once
// strtoll compatibility shim (Windows has _strtoll/_strtoui64)
#include <cstdlib>
#include <cstdint>

namespace mongo {
using ::strtoll;
using ::strtoull;
} // namespace mongo