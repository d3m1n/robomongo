#pragma once
// socket_utils compatibility shim
namespace mongo {

inline void enableIPv6(bool) {}

}  // namespace mongo