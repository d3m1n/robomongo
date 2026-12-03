#pragma once
// Legacy mongo compatibility constants used by BsonUtils / BsonTreeModel.
//
// The bare names the old mongo:: driver exposed as BSON type enumerators
// (jstOID, jstNULL, RegEx, bsonTimestamp, oid, ...) are provided by BSONType in
// bson_compat.h, so nothing here may shadow them.
#include "../bson_compat.h"

namespace mongo {

// Legacy binary-subtype helper. mongo::bdtUUID and mongo::newUUID themselves are
// BinDataType values declared in bson_compat.h.
inline BinDataType bdtBinary() { return BinDataType::ByteArray; }

// Legacy JSON field-name constants (not BSONType names, so they are safe here).
constexpr const char* jsonOidField     = "$oid";
constexpr const char* jsonNullField    = "$null";
constexpr const char* jsonRegexField   = "$regex";
constexpr const char* jsonTimestampField = "$timestamp";
constexpr const char* jsonBinaryField  = "$binary";

}  // namespace mongo
