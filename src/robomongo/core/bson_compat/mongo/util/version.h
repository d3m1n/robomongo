#pragma once
// version_string compatibility shim
namespace mongo {
inline const char* versionString() { return "compat"; }
}  // namespace mongo