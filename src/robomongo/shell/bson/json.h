/**
*    Copyright (C) 2008 10gen Inc.
*    Modified for bsoncxx-based implementation (Robo 3T modernization).
*
*    Licensed under the GNU Affero General Public License, version 3.
*/

#pragma once

#include <string>

#include "mongo/bson/bsonobj.h"
#include "mongo/base/status.h"
#include "robomongo/core/Enums.h"
#include "mongo/util/assert_util.h"

namespace mongo {
namespace Robomongo {

// Re-export legacy exception types for GUI catch blocks
using mongo::MsgAssertionException;
using mongo::ParseMsgAssertionException;

/**
 * Create a BSONObj from a JSON string. Supports standard MongoDB Extended
 * JSON as handled by bsoncxx::from_json. Robo 3T-specific extensions
 * (ISODate(), UUID variants, unquoted keys) are handled on a best-effort
 * basis via a pre-processing normalizer.
 *
 * @throws MsgAssertionException if parsing fails.
 */
BSONObj fromjson(const char* jsonString, int* len = nullptr);
BSONObj fromjson(const std::string& str);

/**
 * Convert BSON to a JSON string using the specified format.
 */
std::string tojson(const BSONObj& obj, JsonStringFormat format = TenGen, bool pretty = false);
std::string tojson(const BSONArray& arr, JsonStringFormat format = TenGen, bool pretty = false);

/**
 * Returns true if the string starts with '[' (after whitespace).
 */
bool isArray(const char* str);
bool isArray(const std::string& str);
bool isArray(StringData str);

/**
 * Offset of the parse cursor (kept for legacy callers; always 0 in shim).
 */
class JParse {
public:
    explicit JParse(StringData str);
    int offset() const { return _offset; }
private:
    int _offset = 0;
};

} /* namespace Robomongo */
} /* namespace mongo */