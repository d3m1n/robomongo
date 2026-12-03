// Legacy mongo compatibility constants used by BsonUtils / BsonTreeModel
// Mapped to corresponding bsoncxx extended JSON field names.
//
// The old mongo:: namespace used bare enumerator names (e.g. jstOID, bdtUUID).
// This header provides them as constexpr strings so the legacy code compiles
// against the modern bsoncxx driver without renaming every reference.
namespace mongo {

// Legacy JSON field name constants
constexpr const char* jstOID     = "$oid";
constexpr const char* jstNULL    = "$null";
constexpr const char* RegEx      = "$regex";
constexpr const char* bsonTimestamp = "$timestamp";
constexpr const char* bdtUUID    = "$binary";
constexpr const char* bdtUUIDAlt = "$uuid";  // alternative encoding

// Legacy BSON type aliases (mapped to scoped enum BinDataType)
inline BinDataType bdtUUID() { return BinDataType::UUID; }
inline BinDataType bdtBinary() { return BinDataType::ByteArray; }

// Legacy extended-JSON utility functions (stub declarations)
std::string buildJsonString(const BSONObj& obj, bool pretty = false);
bool isArray(const BSONElement& element);
bool isDocument(const BSONElement& element);
int elementsCount(const BSONObj& obj);
std::string binDataType(BSONElement element);  // returns subtype string

} // namespace mongo