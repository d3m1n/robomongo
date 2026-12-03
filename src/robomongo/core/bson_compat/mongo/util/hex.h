#pragma once
// hex compatibility shim. The real implementations live in bson_compat
// (mongo::toHexLower / mongo::fromHex over std::string and raw buffers).
#include "../../bson_compat.h"
