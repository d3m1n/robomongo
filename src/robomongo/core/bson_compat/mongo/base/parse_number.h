#pragma once
// parse_number compatibility shim
#include <string>
#include <cstdint>
#include <cstdlib>
#include "mongo/base/status.h"

namespace mongo {

template <typename T>
inline Status parseNumberFromString(const std::string& s, T* out);

template <>
inline Status parseNumberFromString<int>(const std::string& s, int* out) {
    char* end = nullptr;
    long long v = std::strtoll(s.c_str(), &end, 10);
    if (end == s.c_str()) return Status(ErrorCodes::FailedToParse, "not a number");
    *out = static_cast<int>(v);
    return Status::OK();
}
template <>
inline Status parseNumberFromString<long long>(const std::string& s, long long* out) {
    char* end = nullptr;
    *out = std::strtoll(s.c_str(), &end, 10);
    if (end == s.c_str()) return Status(ErrorCodes::FailedToParse, "not a number");
    return Status::OK();
}
template <>
inline Status parseNumberFromString<double>(const std::string& s, double* out) {
    char* end = nullptr;
    *out = std::strtod(s.c_str(), &end);
    if (end == s.c_str()) return Status(ErrorCodes::FailedToParse, "not a number");
    return Status::OK();
}
template <>
inline Status parseNumberFromString<std::uint32_t>(const std::string& s, std::uint32_t* out) {
    char* end = nullptr;
    *out = static_cast<std::uint32_t>(std::strtoul(s.c_str(), &end, 10));
    if (end == s.c_str()) return Status(ErrorCodes::FailedToParse, "not a number");
    return Status::OK();
}

} // namespace mongo