#pragma once
// Platform compatibility for legacy mongo:: namespace (empty shim)
#include <cstdint>
#include <string>

#ifdef _WIN32
#include <winsock2.h>
#endif