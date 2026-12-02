#pragma once
// Log compatibility shim for legacy mongo:: namespace
#include "../logger/log_severity.h"
#include <iostream>

namespace mongo {
namespace logger {

// Minimal log stream shim
struct LogStream {
    template <typename T>
    LogStream& operator<<(const T&) { return *this; }
    LogStream& operator<<(std::ostream& (*)(std::ostream&)) { return *this; }
};

inline LogStream log() { return LogStream(); }
inline LogStream error() { return LogStream(); }

}  // namespace logger
}  // namespace mongo