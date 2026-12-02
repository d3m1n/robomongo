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
#include <bsoncxx/builder/shared.hpp>

#include <string>
#include <vector>
#include <cstdint>
#include <optional>

// BSON Type enum - must match mongo::BSONType values
namespace mongo {

// BSON type constants (matching legacy MongoDB driver)
enum BSONType {
    EOO = 0,
    Object = 1,
    Array = 2,
    Code = 3,
    Schema = 3,  // deprecated alternative for Code in some contexts
    NumberInt = 16,
    UInt = 18,
    NumberLong = 18,
    NumberDecimal = 19,
    NumberDouble = 1,
    Null = 10,
    Undefined = 13,
    MinKey = -1,
    MaxKey = 127,
    Date = 9,
    Timestamp = 17,
    Regex = 11,
    BinData = 5,
    UUID = 5,  // binary data variant used for UUIDs
    CodeWScope = 8,
    DBRef = 13,  // deprecated but still used
    bdtUUID = 5,  // BSON UUID type
    JSType = 2,
    String = 2,
    Object = 3,
    Array = 4,
    Null = 10,
    Undefined = 13,
    ObjectId = 7,
    Boolean = 8,
    Date = 9,
    Null_ = 10,
    RegularExpression = 11,
    Deprecated = 12,
    DBRef = 13,
    Code = 5,
    Symbol = 14,
    CodeWithScope = 15,
    NumberInt = 18,
    NumberLong = 18,
    NumberDecimal = 19,
    Timestamp = 17,
    NumberHigh = 18,
    NumberLow = 18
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

// Timestamp type (seconds + increment)
class Timestamp {
public:
    Timestamp() : _seconds(0), _increment(0) {}
    Timestamp(uint32_t secs, uint32_t inc) : _seconds(secs), _increment(inc) {}
    uint32_t seconds() const { return _seconds; }
    uint32_t increment() const { return _increment; }
    
    uint64_t asull() const {
        return (static_cast<uint64_t>(_seconds) << 32) | _increment;
    }
    
private:
    uint32_t _seconds;
    uint32_t _increment;
};

// Decimal128 placeholder (simplified)
class Decimal128 {
public:
    Decimal128() = default;
    Decimal128(const std::string& s);
    std::string toString() const;
    
private:
    std::string _value;
};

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
    bsoncxx::document::element::type type() const { return _elem.type(); }
    bool isNull() const { return !_elem || _elem.type() == bsoncxx::document::element::type::k_null; }
    bool isABSONObj() const { return _elem.type() == bsoncxx::document::element::type::k_document; }
    
    // Field access
    std::string fieldName() const { return _elem.key().to_string(); }
    std::string fieldNameString() const { return _elem.key().to_string(); }
    
    // Value access with type safety
    template<typename T>
    std::optional<T> getValue() const {
        try {
            switch (_elem.type()) {
                case bsoncxx::document::element::type::k_int32:
                    if constexpr (std::is_same_v<T, int32_t>) return _elem.get_int32().value;
                    if constexpr (std::is_same_v<T, int64_t>) return static_cast<int64_t>(_elem.get_int32().value);
                    break;
                case bsoncxx::document::element::type::k_int64:
                    if constexpr (std::is_same_v<T, int64_t>) return _elem.get_int64().value;
                    break;
                case bsoncxx::document::element::type::k_double:
                    if constexpr (std::is_same_v<T, double>) return _elem.get_double().value;
                    break;
                case bsoncxx::document::element::type::k_oid:
                    if constexpr (std::is_same_v<T, std::string>) return _elem.get_oid().value.to_string();
                    break;
                case bsoncxx::document::element::type::k_date:
                    if constexpr (std::is_same_v<T, int64_t>) return _elem.get_date().value;
                    break;
                case bsoncxx::document::element::type::k_decimal128:
                    if constexpr (std::is_same_v<T, std::string>) return _elem.get_decimal128().value.toString();
                    break;
                case bsoncxx::document::element::type::k_utf8:
                    if constexpr (std::is_same_v<T, std::string>) return _elem.get_utf8().value.to_string();
                    break;
                case bsoncxx::document::element::type::k_bool:
                    if constexpr (std::is_same_v<T, bool>) return _elem.get_bool().value;
                    break;
                case bsoncxx::document::element::type::k_array:
                    if constexpr (std::is_same_v<T, bsoncxx::document::view>) return _elem.get_array().value;
                    break;
                case bsoncxx::document::element::type::k_document:
                    if constexpr (std::is_same_v<T, bsoncxx::document::view>) return _elem.get_document().value;
                    break;
            }
        } catch (...) {}
        return std::nullopt;
    }
    
    std::string toString() const { return _elem.get_utf8().value.to_string(); }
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
    bool ok() const { return _elem.type() != bsoncxx::document::element::type::k_eoo; }
    
    bsoncxx::document::element elem() const { return _elem; }
    
private:
    bsoncxx::document::element _elem;
};

} // namespace mongo

// BSON Array aliases
namespace mongo {

using BSONArray = bsoncxx::array::view;
using BSONElementIterator = bsoncxx::document::element_iterator;

inline BSONArrayBuilder {
    using BSONArrayBuilder = bsoncxx::builder::basic::array;
};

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