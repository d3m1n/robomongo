#pragma once

// BSON Compatibility Shim
// Maps legacy mongo:: BSON types to bsoncxx equivalents
// This allows gradual migration from legacy mongo driver to mongocxx

#include <bsoncxx/document/view.hpp>
#include <bsoncxx/document/value.hpp>
#include <bsoncxx/builder/basic/document.hpp>
#include <bsoncxx/builder/basic/array.hpp>
#include <bsoncxx/types.hpp>
#include <bsoncxx/json.hpp>
#include <bsoncxx/oid.hpp>
#include <bsoncxx/array/view.hpp>
#include <bsoncxx/array/value.hpp>

#include <string>
#include <vector>
#include <cstdint>
#include <optional>

// BSON Type enum - must match mongo::BSONType values
namespace mongo {

// BSON type constants (matching legacy MongoDB driver)
// BsonUtils templates use: Bool, String, Array, NumberInt, NumberDouble, NumberLong
enum BSONType {
    MinKey = -1,
    EOO = 0,
    NumberDouble = 1,
    String = 2,
    Object = 3,
    Array = 4,
    BinData = 5,
    Undefined = 6,
    oid = 7,
    Bool = 8,
    Date = 9,
    Null = 10,
    Regex = 11,
    DBRef = 12,
    Code = 13,
    Symbol = 14,
    CodeWScope = 15,
    NumberInt = 16,
    Timestamp = 17,
    NumberLong = 18,
    NumberDecimal = 19,
    MaxKey = 127
};

// StringData helper class
class StringData {
public:
    StringData() : _data(nullptr), _size(0) {}
    StringData(const char* s) : _data(s), _size(s ? strlen(s) : 0) {}
    StringData(const std::string& s) : _data(s.data()), _size(s.size()) {}
    StringData(const std::string_view s) : _data(s.data()), _size(s.size()) {}
    
    const char* rawData() const { return _data; }
    size_t size() const { return _size; }
    operator std::string() const { return std::string(_data, _size); }
    
    static StringData toStringData(const std::string& s);
    
private:
    const char* _data;
    size_t _size;
};

// Date type wrapper (milliseconds since epoch)
using Date_t = int64_t;

// ObjectId class
class OID {
public:
    OID() = default;
    OID(const std::string& s);
    OID(const char* s, size_t len);
    OID(const OID& other) = default;
    OID& operator=(const OID& other) = default;
    
    std::string str() const;
    const std::string& toString() const { return _oid; }
    bool isvalid() const { return _valid; }
    
    static OID fromString(const std::string& s);
    
private:
    std::string _oid;
    bool _valid = false;
};

// UUID encoding types
enum UUIDEncoding {
    DefaultEncoding = 0,
    JavaLegacy = 1,
    CSharpLegacy = 2,
    PythonLegacy = 3
};

// BinDataType enum (for binary data subtypes)
enum BinDataType {
    BinData = 0,
    ByteArray = 4,
    UUID = 4,
    MD5 = 3,
    Function = 1,
    OldBinary = 3,
    Custom = 0x80,
    bdtUUID = 4
};

// Timestamp and Decimal128 are tag types provided by bsoncxx; 
// the BSONType enum values Timestamp/Date/Decimal128 coexist with
// bsoncxx::types::b_timestamp/b_decimal128 used internally.

} // namespace mongo

// BSONObj aliases and wrappers
namespace mongo {

// BSONObj wraps bsoncxx::document::view or value
using BSONObj = bsoncxx::document::view;
using BSONObjBuilder = bsoncxx::builder::basic::document;

// BSONElement type - we use a wrapper for type-safe access
class BSONElement {
public:
    BSONElement() = default;
    BSONElement(bsoncxx::document::element e) : _elem(e) {}
    
    // Type checking
    bsoncxx::type type() const { return _elem.type(); }
    bool isNull() const { return !_elem || _elem.type() == bsoncxx::type::k_null; }
    bool isABSONObj() const { return _elem.type() == bsoncxx::type::k_document; }
    
    // Field access
    std::string fieldName() const { return std::string(_elem.key()); }
    std::string fieldNameString() const { return std::string(_elem.key()); }
    
    // Value access with type safety
    template<typename T>
    std::optional<T> getValue() const {
        try {
            switch (_elem.type()) {
                case bsoncxx::type::k_int32:
                    if constexpr (std::is_same_v<T, int32_t>) return _elem.get_int32().value;
                    if constexpr (std::is_same_v<T, int64_t>) return static_cast<int64_t>(_elem.get_int32().value);
                    break;
                case bsoncxx::type::k_int64:
                    if constexpr (std::is_same_v<T, int64_t>) return _elem.get_int64().value;
                    break;
                case bsoncxx::type::k_double:
                    if constexpr (std::is_same_v<T, double>) return _elem.get_double().value;
                    break;
                case bsoncxx::type::k_oid:
                    if constexpr (std::is_same_v<T, std::string>) return _elem.get_oid().value.to_string();
                    break;
                case bsoncxx::type::k_date:
                    if constexpr (std::is_same_v<T, int64_t>) return _elem.get_date().value;
                    break;
                case bsoncxx::type::k_decimal128:
                    if constexpr (std::is_same_v<T, std::string>) return _elem.get_decimal128().value.to_string();
                    break;
                case bsoncxx::type::k_string:
                    if constexpr (std::is_same_v<T, std::string>) return std::string(_elem.get_string().value);
                    break;
                case bsoncxx::type::k_bool:
                    if constexpr (std::is_same_v<T, bool>) return _elem.get_bool().value;
                    break;
                case bsoncxx::type::k_array:
                    if constexpr (std::is_same_v<T, bsoncxx::document::view>) return _elem.get_array().value;
                    break;
                case bsoncxx::type::k_document:
                    if constexpr (std::is_same_v<T, bsoncxx::document::view>) return _elem.get_document().value;
                    break;
            }
        } catch (...) {}
        return std::nullopt;
    }
    
    std::string toString() const { return std::string(_elem.get_string().value); }
    double number() const { 
        if (auto v = getValue<double>()) return *v;
        if (auto v = getValue<int64_t>()) return static_cast<double>(*v);
        return 0.0;
    }
    int64_t asInt64() const {
        if (auto v = getValue<int64_t>()) return *v;
        if (auto v = getValue<double>()) return static_cast<int64_t>(*v);
        return 0;
    }
    bool Boolean() const { return getValue<bool>().value_or(false); }
    
    bool eoo() const { return !_elem; }
    bool ok() const { return static_cast<bool>(_elem); }
    
    bsoncxx::document::element elem() const { return _elem; }
    
private:
    bsoncxx::document::element _elem;
};

} // namespace mongo

// BSON Array aliases
namespace mongo {

using BSONArray = bsoncxx::array::view;
using BSONArrayBuilder = bsoncxx::builder::basic::array;
using BSONElementIterator = bsoncxx::document::view::iterator;

} // namespace mongo

// BSON Builder extensions
namespace mongo {

// Helper to get BSON element from object
inline BSONElement getField(const BSONObj& obj, const char* name) {
    auto elem = obj[name];
    return BSONElement(elem);
}

inline bool hasField(const BSONObj& obj, const char* name) {
    return obj[name];
}

inline BSONElement firstElement(const BSONObj& obj) {
    auto it = obj.begin();
    if (it != obj.end()) return BSONElement(*it);
    return BSONElement();
}

inline int elementsCount(const BSONObj& obj) {
    return static_cast<int>(obj.length());
}

// JSON utilities
inline std::string toJsonString(const BSONObj& obj, bool pretty = false) {
    return bsoncxx::to_json(obj, pretty ? bsoncxx::ExtendedJsonMode::k_relaxed : bsoncxx::ExtendedJsonMode::k_relaxed);
}

} // namespace mongo

// Utility functions in mongo namespace
namespace mongo {

// From BSON utilities
inline std::string fromJson(const std::string& json) { return json; }

// Hash and hex utilities
std::string toHexLower(const std::string& s);
std::string fromHex(const std::string& hex);
std::string digestToString(const std::string& input);

} // namespace mongo