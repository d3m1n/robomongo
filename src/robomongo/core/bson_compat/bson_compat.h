#pragma once

// ============================================================================
// BSON Compatibility Shim
// Maps legacy mongo:: BSON types to bsoncxx equivalents so the legacy
// Robo 3T code compiles against the modern driver (mongocxx/bsoncxx 4.4.0).
// See ADR-0002.
// ============================================================================

#include <bsoncxx/document/view.hpp>
#include <bsoncxx/document/value.hpp>
#include <bsoncxx/builder/basic/document.hpp>
#include <bsoncxx/builder/basic/array.hpp>
#include <bsoncxx/types.hpp>
#include <bsoncxx/json.hpp>
#include <bsoncxx/oid.hpp>
#include <bsoncxx/array/view.hpp>
#include <bsoncxx/array/value.hpp>
#include <bsoncxx/types/bson_value/view.hpp>
#include <bsoncxx/types/bson_value/value.hpp>

#include <string>
#include <vector>
#include <cstdint>
#include <cstring>
#include <ctime>
#include <cstdio>
#include <optional>
#include <memory>
#include <utility>
#include <chrono>
#include <ostream>
#include <sstream>
#include <iomanip>
#include <set>
#include "mongo/util/assert_util.h"

// Forward declare BSONElement and BSONObj for BSONArrayBuilder
namespace mongo { class BSONElement; class BSONObj; }

// ============================================================================
// Core types
// ============================================================================
namespace mongo {

// ---- BSONType (unscoped: BsonUtils templates use bare enumerator names) ----
// Duplicate values with distinct names are legal and give the legacy aliases
// (jstOID, jstNULL, RegEx, bsonTimestamp) that the old mongo:: driver exposed.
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
    jstOID = 7,
    Bool = 8,
    Date = 9,
    Null = 10,
    jstNULL = 10,
    Regex = 11,
    RegEx = 11,
    DBRef = 12,
    Code = 13,
    Symbol = 14,
    CodeWScope = 15,
    NumberInt = 16,
    Timestamp = 17,
    bsonTimestamp = 17,
    NumberLong = 18,
    NumberDecimal = 19,
    MaxKey = 127
};

// ---- BinDataType (SCOPED enum: avoids the mongo::BinData / BSONType::BinData
//      clash; legacy code reaches subtypes as BinDataType::X) ----
// Subtype values follow the legacy driver: 3 = legacy UUID (bdtUUID),
// 4 = RFC-compliant UUID (newUUID).
enum class BinDataType : std::uint8_t {
    BinData = 0,
    Function = 1,
    ByteArray_DEPRECATED = 2,
    OldBinary = 2,
    UUIDDeprecated = 3,
    bdtUUID = 3,
    ByteArray = 4,
    UUID = 4,
    newUUID = 4,
    MD5 = 5,
    Custom = 0x80
};

inline BinDataType& operator<<=(BinDataType& lhs, int rhs) { lhs = static_cast<BinDataType>(rhs); return lhs; }

// Namespace-level aliases: legacy code writes mongo::bdtUUID / mongo::newUUID
// as values (the legacy BinDataType enum was unscoped).
inline constexpr BinDataType bdtUUID = BinDataType::bdtUUID;
inline constexpr BinDataType newUUID = BinDataType::newUUID;

inline std::ostream& operator<<(std::ostream& os, BinDataType t) {
    return os << static_cast<int>(t);
}

// ---- JsonStringFormat (legacy formatting modes used by BsonUtils) ----
enum JsonStringFormat {
    Legacy = 0,
    TenGen = 1,
    Strict = 2,
    Relaxed = 3
};

// ---- UUIDEncoding ----
enum UUIDEncoding {
    DefaultEncoding = 0,
    JavaLegacy = 1,
    CSharpLegacy = 2,
    PythonLegacy = 3
};

// ---- Date (milliseconds since epoch) ----
// A class rather than an alias: legacy code treats Date_t as an object
// (`d.toMillisSinceEpoch()`) and also writes `Date_t d = elem.date()`.
class Date_t {
public:
    Date_t() = default;
    Date_t(std::int64_t ms) : _ms(ms) {}
    explicit Date_t(std::chrono::milliseconds ms) : _ms(ms.count()) {}
    std::int64_t toMillisSinceEpoch() const { return _ms; }
    std::chrono::milliseconds toChrono() const { return std::chrono::milliseconds(_ms); }
    // Legacy Date_t::toString(): ISO-8601 UTC ("2024-01-02T03:04:05.000Z").
    std::string toString() const {
        const std::time_t secs = static_cast<std::time_t>(_ms / 1000);
        const int millis = static_cast<int>(_ms % 1000);
        std::tm tm{};
#if defined(_WIN32)
        gmtime_s(&tm, &secs);
#else
        gmtime_r(&secs, &tm);
#endif
        char buf[40];
        std::snprintf(buf, sizeof(buf), "%04d-%02d-%02dT%02d:%02d:%02d.%03dZ",
                      tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday,
                      tm.tm_hour, tm.tm_min, tm.tm_sec, millis);
        return std::string(buf);
    }
    operator std::int64_t() const { return _ms; }
    bool operator==(const Date_t& o) const { return _ms == o._ms; }
    bool operator!=(const Date_t& o) const { return _ms != o._ms; }
    bool operator<(const Date_t& o) const { return _ms < o._ms; }
private:
    std::int64_t _ms = 0;
};

// ---- StringData ----
class StringData {
public:
    StringData() : _data(""), _size(0) {}
    StringData(const char* s) : _data(s ? s : ""), _size(s ? std::strlen(s) : 0) {}
    StringData(const std::string& s) : _data(s.data()), _size(s.size()) {}
    StringData(const std::string_view s) : _data(s.data()), _size(s.size()) {}

    const char* rawData() const { return _data; }
    std::size_t size() const { return _size; }
    bool empty() const { return _size == 0; }
    char operator[](std::size_t i) const { return _data[i]; }
    operator std::string() const { return std::string(_data, _size); }
    std::string toString() const { return std::string(_data, _size); }

    bool operator==(const StringData& o) const {
        return _size == o._size && std::memcmp(_data, o._data, _size) == 0;
    }
    bool operator!=(const StringData& o) const { return !(*this == o); }
    bool operator==(const char* s) const { return *this == StringData(s); }
    bool operator!=(const char* s) const { return !(*this == s); }
    int compare(const StringData& o) const {
        std::size_t minLen = (_size < o._size) ? _size : o._size;
        int r = std::memcmp(_data, o._data, minLen);
        if (r != 0) return r;
        return static_cast<int>(_size) - static_cast<int>(o._size);
    }

    static StringData toStringData(const std::string& s) {
        return StringData(s.data(), s.size());
    }

private:
    StringData(const char* d, std::size_t n) : _data(d), _size(n) {}
    const char* _data;
    std::size_t _size;
};

// StringData stream output (for ostringstream usage in legacy code)
inline std::ostream& operator<<(std::ostream& os, const StringData& sd) {
    os.write(sd.rawData(), static_cast<std::streamsize>(sd.size()));
    return os;
}

// ---- OID ----
class OID {
public:
    OID() = default;
    explicit OID(const std::string& s) : _oid(s), _valid(s.size() == 24) {}
    OID(const char* s, std::size_t len) : _oid(s, len), _valid(len == 24) {}
    std::string str() const { return _oid; }
    const std::string& toString() const { return _oid; }
    bool isvalid() const { return _valid; }
    static OID fromString(const std::string& s) { return OID(s); }
    bool operator==(const OID& o) const { return _oid == o._oid; }
    bool operator!=(const OID& o) const { return _oid != o._oid; }
private:
    std::string _oid;
    bool _valid = false;
};

inline std::ostream& operator<<(std::ostream& os, const OID& o) { return os << o.str(); }

// ---- Timestamp ----
// Named TimestampData, not Timestamp: BSONType already has an unscoped
// `Timestamp` enumerator in namespace mongo, and the two would collide.
class TimestampData {
public:
    TimestampData() = default;
    TimestampData(std::uint32_t secs, std::uint32_t inc) : _seconds(secs), _increment(inc) {}
    std::uint32_t seconds() const { return _seconds; }
    std::uint32_t getSecs() const { return _seconds; }
    std::uint32_t increment() const { return _increment; }
    std::uint32_t getInc() const { return _increment; }
    std::uint64_t asull() const {
        return (static_cast<std::uint64_t>(_seconds) << 32) | _increment;
    }
    bool operator==(const TimestampData& o) const { return asull() == o.asull(); }
private:
    std::uint32_t _seconds = 0;
    std::uint32_t _increment = 0;
};

// ---- Decimal128 ----
class Decimal128 {
public:
    Decimal128() = default;
    explicit Decimal128(const std::string& s) : _value(s) {}
    std::string toString() const { return _value; }
private:
    std::string _value;
};

// Legacy helpers referenced by HexUtils / shell code.
// Declarations only — NOT marked inline: the definitions live in
// bson_compat.cpp, and an inline-marked declaration with an out-of-line
// definition lets MSVC inline everything away and emit no symbol at all
// (observed as LNK2019 on mongo::fromHex / mongo::toHexLower).
inline BinDataType newUUIDType() { return BinDataType::newUUID; }
std::string toHexLower(const std::string& s);
std::string fromHex(const std::string& hex);
std::string toHexLower(const void* data, int len);
std::string digestToString(const std::string& input);

// ---- StringBuilder (legacy mongo::StringBuilder: a stream-like string) ----
class StringBuilder {
public:
    StringBuilder() = default;
    explicit StringBuilder(const std::string& s) : _value(s) {}

    template<typename T>
    StringBuilder& operator<<(const T& v) {
        std::ostringstream os;
        os << v;
        _value += os.str();
        return *this;
    }
    StringBuilder& operator<<(std::ostream& (*manip)(std::ostream&)) {
        std::ostringstream os;
        os << manip;
        _value += os.str();
        return *this;
    }
    StringBuilder& operator<<(char c) { _value.push_back(c); return *this; }

    StringBuilder& operator<<(BinDataType t) {
        _value += std::to_string(static_cast<int>(t));
        return *this;
    }

    const std::string& str() const { return _value; }
    std::string toString() const { return _value; }
    operator std::string() const { return _value; }
    const char* c_str() const { return _value.c_str(); }
    std::size_t size() const { return _value.size(); }
    bool empty() const { return _value.empty(); }
    StringBuilder& operator<<(const StringBuilder& other) { _value += other._value; return *this; }

private:
    std::string _value;
};

// BSON macro for inline BSON construction: BSON("key" << "value" << "key2" << 42)
// Implemented as a helper that builds from a bsoncxx basic document.
#define BSON(obj_expr) ::mongo::buildBson([&](::mongo::BSONObjBuilder& b) { b << obj_expr; })

// WriteConcernOptions stub
struct WriteConcernOptions {
    enum WMode { W1 = 1, WMajority = 2, WAll = 3 };
    WriteConcernOptions() {}
};

// verify macro (assert that doesn't get compiled out in release)
inline void verify_impl(bool cond, const char* expr, const char* file, int line) {
    if (!cond) {
        throw AssertionException(
            std::string("verify failed: ") + expr + " at " + file + ":" + std::to_string(line));
    }
}
#define verify(expr) ::mongo::verify_impl(static_cast<bool>(expr), #expr, __FILE__, __LINE__)

} // namespace mongo

// Forward declare AssertionException for verify macro
namespace mongo { class AssertionException; }

// ============================================================================
// BSONObj — legacy wrapper class over bsoncxx::document::view
// ============================================================================
namespace mongo {

class BSONObj {
public:
    // Default: empty document. _owned is a shared_ptr so default ctor works.
    BSONObj() = default;

    BSONObj(bsoncxx::document::view v) : _view(v) {}
    BSONObj(bsoncxx::document::value v)
        : _owned(std::make_shared<bsoncxx::document::value>(std::move(v))),
          _view(_owned->view()) {}

    operator bool() const { return !_view.empty(); }
    bool isValid() const { return !_view.empty(); }
    bool isEmpty() const { return _view.empty(); }
    int nFields() const { return static_cast<int>(_view.length()); }

    int getFieldNames(std::vector<std::string>& names) const {
        names.clear();
        for (auto el : _view) names.emplace_back(std::string(el.key()));
        return static_cast<int>(names.size());
    }

    BSONElement getField(const char* name) const;
    BSONElement operator[](const char* name) const;
    BSONElement operator[](const std::string& name) const;
    bool hasField(const char* name) const;
    BSONElement firstElement() const;

    std::string getStringField(const char* name) const;
    BSONObj getObjectField(const char* name) const;
    bool getBoolField(const char* name) const;
    int getIntField(const char* name) const;
    long long getLongField(const char* name) const;
    double getNumberField(const char* name) const;

    std::string toString() const;
    std::string jsonString() const { return toString(); }
    std::string json() const { return toString(); }
    BSONObj obj() const { return *this; }
    BSONObj getOwned() const { return *this; }
    bool isABSONObj() const { return true; }

    BSONObj getObjectField(const std::string& name) const { return getObjectField(name.c_str()); }

    // Robo 3T extension: a BSONObj explicitly flagged as an array (the legacy
    // shell called markAsArray(); a plain document is judged by its keys).
    void markAsArray() { _isArray = true; }
    bool isArray() const {
        if (_isArray) return true;
        if (_view.empty()) return true;
        for (auto el : _view) {
            std::string key(el.key());
            if (key.empty()) return false;
            for (char c : key)
                if (c < '0' || c > '9') return false;
        }
        return true;
    }

    using const_iterator = bsoncxx::document::view::const_iterator;
    const_iterator begin() const { return _view.begin(); }
    const_iterator end() const { return _view.end(); }

    bsoncxx::document::view view() const { return _view; }

private:
    std::shared_ptr<bsoncxx::document::value> _owned;
    bsoncxx::document::view _view;
    bool _isArray = false;  // set by markAsArray() (Robo 3T shell extension)
};

} // namespace mongo

// ============================================================================
// BSONElement — legacy wrapper over bsoncxx::document::element
// ============================================================================
namespace mongo {

// bsoncxx type -> legacy BSONType. Legacy code switches on bare enumerator
// names, so the shim must hand back BSONType, not bsoncxx::type.
inline BSONType toBSONType(bsoncxx::type t) {
    switch (t) {
        case bsoncxx::type::k_double:        return NumberDouble;
        case bsoncxx::type::k_string:        return String;
        case bsoncxx::type::k_document:      return Object;
        case bsoncxx::type::k_array:         return Array;
        case bsoncxx::type::k_binary:        return BinData;
        case bsoncxx::type::k_undefined:     return Undefined;
        case bsoncxx::type::k_oid:           return oid;
        case bsoncxx::type::k_bool:          return Bool;
        case bsoncxx::type::k_date:          return Date;
        case bsoncxx::type::k_null:          return Null;
        case bsoncxx::type::k_regex:         return Regex;
        case bsoncxx::type::k_dbpointer:     return DBRef;
        case bsoncxx::type::k_code:          return Code;
        case bsoncxx::type::k_symbol:        return Symbol;
        case bsoncxx::type::k_codewscope:    return CodeWScope;
        case bsoncxx::type::k_int32:         return NumberInt;
        case bsoncxx::type::k_timestamp:     return Timestamp;
        case bsoncxx::type::k_int64:         return NumberLong;
        case bsoncxx::type::k_decimal128:    return NumberDecimal;
        case bsoncxx::type::k_maxkey:        return MaxKey;
        case bsoncxx::type::k_minkey:        return MinKey;
        default:                             return EOO;
    }
}

class BSONElement {
public:
    BSONElement() = default;
    BSONElement(bsoncxx::document::element e)
        : _value(e.get_value()), _key(std::string(e.key())), _eoo(false) {}
    BSONElement(bsoncxx::types::bson_value::view v, const std::string& key = "")
        : _value(v), _key(key), _eoo(false) {}

    // Legacy code switches on BSONType enumerators (BsonUtils, BsonTreeModel).
    BSONType type() const { return toBSONType(_value.type()); }
    bsoncxx::type nativeType() const { return _value.type(); }
    bool isNull() const { return _value.type() == bsoncxx::type::k_null; }
    bool isABSONObj() const { return _value.type() == bsoncxx::type::k_document; }
    // A default-constructed element is the end-of-object marker legacy loops test.
    bool eoo() const { return _eoo; }
    bool ok() const { return !_eoo; }

    std::string fieldName() const { return _key; }
    std::string fieldNameString() const { return _key; }

    template<typename T>
    std::optional<T> getValue() const {
        try {
            switch (_value.type()) {
                case bsoncxx::type::k_int32:
                    if constexpr (std::is_same_v<T, std::int32_t>) return _value.get_int32().value;
                    if constexpr (std::is_same_v<T, std::int64_t>) return static_cast<std::int64_t>(_value.get_int32().value);
                    if constexpr (std::is_same_v<T, double>)      return static_cast<double>(_value.get_int32().value);
                    break;
                case bsoncxx::type::k_int64:
                    if constexpr (std::is_same_v<T, std::int64_t>) return _value.get_int64().value;
                    if constexpr (std::is_same_v<T, double>)       return static_cast<double>(_value.get_int64().value);
                    break;
                case bsoncxx::type::k_double:
                    if constexpr (std::is_same_v<T, double>)       return _value.get_double().value;
                    if constexpr (std::is_same_v<T, std::int64_t>) return static_cast<std::int64_t>(_value.get_double().value);
                    break;
                case bsoncxx::type::k_oid:
                    if constexpr (std::is_same_v<T, std::string>)  return _value.get_oid().value.to_string();
                    break;
                case bsoncxx::type::k_date:
                    if constexpr (std::is_same_v<T, std::int64_t>) return _value.get_date().value.count();
                    break;
                case bsoncxx::type::k_decimal128:
                    if constexpr (std::is_same_v<T, std::string>)  return _value.get_decimal128().value.to_string();
                    break;
                case bsoncxx::type::k_string:
                    if constexpr (std::is_same_v<T, std::string>)  return std::string(_value.get_string().value);
                    break;
                case bsoncxx::type::k_bool:
                    if constexpr (std::is_same_v<T, bool>)         return _value.get_bool().value;
                    break;
                case bsoncxx::type::k_array:
                    if constexpr (std::is_same_v<T, bsoncxx::array::view>) return _value.get_array().value;
                    break;
                case bsoncxx::type::k_document:
                    if constexpr (std::is_same_v<T, bsoncxx::document::view>) return _value.get_document().value;
                    break;
                default: break;
            }
        } catch (...) {}
        return std::nullopt;
    }

    std::string toString() const {
        try {
            switch (_value.type()) {
                case bsoncxx::type::k_string:  return std::string(_value.get_string().value);
                case bsoncxx::type::k_int32:   return std::to_string(_value.get_int32().value);
                case bsoncxx::type::k_int64:   return std::to_string(_value.get_int64().value);
                case bsoncxx::type::k_double:  return std::to_string(_value.get_double().value);
                case bsoncxx::type::k_bool:    return _value.get_bool().value ? "true" : "false";
                case bsoncxx::type::k_oid:     return _value.get_oid().value.to_string();
                case bsoncxx::type::k_null:    return "null";
                default: break;
            }
        } catch (...) {}
        return "";
    }
    // Legacy toString(withFieldName): renders `field: value` or just the value.
    std::string toString(bool withFieldName) const {
        return withFieldName ? (_key.empty() ? toString() : _key + ": " + toString()) : toString();
    }
    std::string jsonString() const { return toString(); }
    std::string String() const { return std::string(_value.get_string().value); }
    std::string string() const { return String(); }

    double number() const {
        if (auto v = getValue<double>()) return *v;
        return 0.0;
    }
    std::int64_t asInt64() const {
        if (auto v = getValue<std::int64_t>()) return *v;
        if (auto v = getValue<double>()) return static_cast<std::int64_t>(*v);
        return 0;
    }
    double Double() const { return number(); }
    int Integer() const { return static_cast<int>(asInt64()); }
    long long Long() const { return asInt64(); }
    bool Boolean() const { return getValue<bool>().value_or(false); }
    bool Bool() const { return Boolean(); }

    BSONObj Obj() const {
        try {
            if (_value.type() == bsoncxx::type::k_document)
                return BSONObj(_value.get_document().value);
        } catch (...) {}
        return BSONObj();
    }
    BSONObj obj() const { return Obj(); }
    BSONObj subobj() const { return Obj(); }

    // Legacy date(): Date_t value.
    Date_t date() const { return Date(); }
    std::string regex() const {
        try { return std::string(_value.get_regex().regex); } catch (...) { return ""; }
    }
    // Legacy regexFlags(): options string of a regex element ('i', 'm', 'x'...).
    // Returned as a static empty string when absent so `for (const char* f = ...; *f; ++f)` is safe.
    const char* regexFlags() const {
        static const char kEmpty[1] = {0};
        try {
            if (_value.type() == bsoncxx::type::k_regex)
                return _value.get_regex().options.data();
        } catch (...) {}
        return kEmpty;
    }
    // Legacy codeWScopeObject(): the scope document of a CodeWScope element.
    BSONObj codeWScopeObject() const {
        try {
            if (_value.type() == bsoncxx::type::k_codewscope)
                return BSONObj(_value.get_codewscope().scope);
        } catch (...) {}
        return BSONObj();
    }
    std::string code() const {
        try { return std::string(_value.get_code().code); } catch (...) { return ""; }
    }
    // Legacy _asCode() — internal method used by MongoFunction
    std::string _asCode() const { return code(); }

    // Array() — get the elements of an array as a vector of BSONElement.
    // bsoncxx array elements carry no key, but legacy callers iterate them with
    // BSONObjIterator semantics and read fieldName() (e.g. to detect gaps), so
    // the positional index is supplied as the key.
    std::vector<BSONElement> Array() const {
        std::vector<BSONElement> result;
        try {
            if (_value.type() == bsoncxx::type::k_array) {
                int index = 0;
                for (auto el : _value.get_array().value)
                    result.emplace_back(el.get_value(), std::to_string(index++));
            }
        } catch (...) {}
        return result;
    }

    // ---- legacy raw accessors (BSONElement API of the old mongo:: driver) ----
    const char* valuestr() const {
        try {
            switch (_value.type()) {
                case bsoncxx::type::k_string:  return _value.get_string().value.data();
                case bsoncxx::type::k_symbol:  {
                    auto sym = _value.get_symbol();
                    return sym.symbol.data();
                }
                case bsoncxx::type::k_code:    {
                    auto code = _value.get_code();
                    return code.code.data();
                }
                default: break;
            }
        } catch (...) {}
        return "";
    }
    // Legacy valuestrsize() includes the terminating null byte.
    int valuestrsize() const {
        try {
            switch (_value.type()) {
                case bsoncxx::type::k_string:  return static_cast<int>(_value.get_string().value.size()) + 1;
                case bsoncxx::type::k_symbol:  {
                    auto sym = _value.get_symbol();
                    return static_cast<int>(sym.symbol.size()) + 1;
                }
                case bsoncxx::type::k_code:    {
                    auto code = _value.get_code();
                    return static_cast<int>(code.code.size()) + 1;
                }
                default: break;
            }
        } catch (...) {}
        return 0;
    }

    std::int32_t _numberInt() const { return static_cast<std::int32_t>(asInt64()); }
    std::int64_t _numberLong() const { return asInt64(); }
    double _numberDouble() const { return number(); }
    Decimal128 _numberDecimal() const {
        try {
            if (_value.type() == bsoncxx::type::k_decimal128)
                return Decimal128(_value.get_decimal128().value.to_string());
        } catch (...) {}
        return Decimal128();
    }
    int Int() const { return Integer(); }
    std::int64_t safeNumberLong() const { return asInt64(); }
    std::int64_t numberLong() const { return asInt64(); }
    double numberDouble() const { return number(); }
    std::int32_t numberInt() const { return _numberInt(); }
    Decimal128 numberDecimal() const { return _numberDecimal(); }
    bool boolean() const { return Boolean(); }

    // Binary subtype + payload. binData(len) fills len and returns the bytes.
    BinDataType binDataType() const {
        try {
            if (_value.type() == bsoncxx::type::k_binary) {
                auto bin = _value.get_binary();
                return static_cast<BinDataType>(static_cast<std::uint8_t>(bin.sub_type));
            }
        } catch (...) {}
        return BinDataType::BinData;
    }
    const char* binData(int& len) const {
        try {
            if (_value.type() == bsoncxx::type::k_binary) {
                auto bin = _value.get_binary();
                len = static_cast<int>(bin.size);
                return reinterpret_cast<const char*>(bin.bytes);
            }
        } catch (...) {}
        len = 0;
        return "";
    }

    OID dbRefOid() const {
        try {
            if (_value.type() == bsoncxx::type::k_dbpointer) {
                auto dbptr = _value.get_dbpointer();
                // In bsoncxx 4.x, b_dbpointer has: collection (string_view) and value (oid directly)
                return OID(dbptr.value.to_string());
            }
        } catch (...) {}
        return OID();
    }
    std::string dbRefNamespace() const {
        try {
            if (_value.type() == bsoncxx::type::k_dbpointer) {
                auto dbptr = _value.get_dbpointer();
                return std::string(dbptr.collection);
            }
        } catch (...) {}
        return "";
    }

    TimestampData timestamp() const {
        try {
            if (_value.type() == bsoncxx::type::k_timestamp) {
                auto ts = _value.get_timestamp();
                return TimestampData(ts.timestamp, ts.increment);
            }
        } catch (...) {}
        return TimestampData();
    }
    std::uint32_t timestampInc() const { return timestamp().increment(); }
    // Legacy timestampTime(): seconds as a Date_t.
    Date_t timestampTime() const { return Date_t(static_cast<std::int64_t>(timestamp().seconds()) * 1000); }

    Date_t Date() const {
        try {
            if (_value.type() == bsoncxx::type::k_date)
                return Date_t(_value.get_date().value.count());
        } catch (...) {}
        return Date_t(0);
    }

    // Binary payload of any value (legacy elem value pointer semantics).
    bsoncxx::types::bson_value::view rawValue() const { return _value; }
    OID OIDValue() const {
        try { return OID(_value.get_oid().value.to_string()); } catch (...) { return OID(); }
    }
    // Legacy __oid() method
    std::string __oid() const {
        try { return _value.get_oid().value.to_string(); } catch (...) { return ""; }
    }

    bsoncxx::types::bson_value::view value() const { return _value; }
    // Legacy elem() — kept for internal adapter use; may be null for array elements
    bsoncxx::document::element elem() const { return {}; }
    
    // Legacy embeddedObject() — returns the embedded BSON document
    BSONObj embeddedObject() const {
        try {
            if (_value.type() == bsoncxx::type::k_document)
                return BSONObj(_value.get_document().value);
        } catch (...) {}
        return BSONObj();
    }

private:
    bsoncxx::types::bson_value::view _value;
    std::string _key;
    // bsoncxx has no end-of-object element; a default-constructed BSONElement is
    // what legacy loops (`while (!e.eoo())`) use as the sentinel.
    bool _eoo = true;
};

} // namespace mongo

// ============================================================================
// BSONCode — legacy wrapper for JavaScript code in BSON (bsoncxx::types::b_code)
// ============================================================================
namespace mongo {

class BSONCode {
public:
    BSONCode() = default;
    explicit BSONCode(const std::string& code) : _code(code) {}
    explicit BSONCode(const char* code) : _code(code ? code : "") {}
    const std::string& code() const { return _code; }
    operator std::string() const { return _code; }

private:
    std::string _code;
};

} // namespace mongo

// ============================================================================
// BSONObj out-of-line definitions (BSONElement is now complete)
// ============================================================================
namespace mongo {

inline BSONElement BSONObj::getField(const char* name) const {
    // Legacy contract: a missing field returns the end-of-object element —
    // it must never throw. Constructing BSONElement from an unset element
    // calls element::get_value(), which surfaces
    // "cannot return the type of uninitialized element: view is invalid"
    // as a connection error (defect D-16: SSH-tunneled connections to
    // servers answering ok:0 — e.g. auth-required — failed with that
    // cryptic message instead of the server's own error).
    bsoncxx::document::element el = _view[name];
    if (!el)
        return BSONElement();
    return BSONElement(el);
}

inline bool BSONObj::hasField(const char* name) const {
    return static_cast<bool>(_view[name]);
}

inline BSONElement BSONObj::firstElement() const {
    for (auto el : _view) return BSONElement(el);
    return BSONElement();
}

inline BSONElement BSONObj::operator[](const char* name) const {
    return getField(name);
}

inline BSONElement BSONObj::operator[](const std::string& name) const {
    return getField(name.c_str());
}

inline std::string BSONObj::getStringField(const char* name) const {
    try {
        auto el = _view[name];
        if (el && el.type() == bsoncxx::type::k_string)
            return std::string(el.get_string().value);
    } catch (...) {}
    return "";
}

inline BSONObj BSONObj::getObjectField(const char* name) const {
    try {
        auto el = _view[name];
        if (el && el.type() == bsoncxx::type::k_document)
            return BSONObj(el.get_document().value);
    } catch (...) {}
    return BSONObj();
}

inline bool BSONObj::getBoolField(const char* name) const {
    try {
        auto el = _view[name];
        if (el && el.type() == bsoncxx::type::k_bool) return el.get_bool().value;
    } catch (...) {}
    return false;
}

inline int BSONObj::getIntField(const char* name) const {
    try {
        auto el = _view[name];
        if (!el) return 0;
        switch (el.type()) {
            case bsoncxx::type::k_int32:  return el.get_int32().value;
            case bsoncxx::type::k_int64:  return static_cast<int>(el.get_int64().value);
            case bsoncxx::type::k_double: return static_cast<int>(el.get_double().value);
            default: return 0;
        }
    } catch (...) {}
    return 0;
}

inline long long BSONObj::getLongField(const char* name) const {
    try {
        auto el = _view[name];
        if (!el) return 0;
        switch (el.type()) {
            case bsoncxx::type::k_int32:  return el.get_int32().value;
            case bsoncxx::type::k_int64:  return el.get_int64().value;
            case bsoncxx::type::k_double: return static_cast<long long>(el.get_double().value);
            default: return 0;
        }
    } catch (...) {}
    return 0;
}

inline double BSONObj::getNumberField(const char* name) const {
    try {
        auto el = _view[name];
        if (!el) return 0;
        switch (el.type()) {
            case bsoncxx::type::k_int32:  return el.get_int32().value;
            case bsoncxx::type::k_int64:  return static_cast<double>(el.get_int64().value);
            case bsoncxx::type::k_double: return el.get_double().value;
            default: return 0;
        }
    } catch (...) {}
    return 0;
}

inline std::string BSONObj::toString() const {
    return bsoncxx::to_json(_view);
}

} // namespace mongo

// ============================================================================
// Array aliases + free functions
// ============================================================================
namespace mongo {

using BSONArray = bsoncxx::array::view;
using BSONElementIterator = bsoncxx::document::view::iterator;

// BSONArrayBuilder wrapper - provides legacy API for bsoncxx array builder
class BSONArrayBuilder {
public:
    BSONArrayBuilder() : _impl(std::make_shared<ArrayBuilderImpl>()) {}
    
    BSONArrayBuilder& append(const BSONObj& obj) {
        _impl->arr.append(bsoncxx::document::value(obj.view()));
        return *this;
    }
    BSONArrayBuilder& append(const BSONElement& elem) {
        _impl->arr.append(elem.value());
        return *this;
    }
    BSONArrayBuilder& append(int32_t val) {
        _impl->arr.append(val);
        return *this;
    }
    BSONArrayBuilder& append(int64_t val) {
        _impl->arr.append(val);
        return *this;
    }
    BSONArrayBuilder& append(double val) {
        _impl->arr.append(val);
        return *this;
    }
    BSONArrayBuilder& append(bool val) {
        _impl->arr.append(val);
        return *this;
    }
    BSONArrayBuilder& append(const std::string& val) {
        _impl->arr.append(val);
        return *this;
    }
    BSONArrayBuilder& append(const char* val) {
        _impl->arr.append(std::string(val));
        return *this;
    }
    
    BSONObj done() {
        auto arr = _impl->arr.extract();
        // BSON arrays and documents share the same binary layout; cast to document view.
        return BSONObj(bsoncxx::document::view(arr.data(), arr.length()));
    }
    
private:
    struct ArrayBuilderImpl {
        bsoncxx::builder::basic::array arr;
    };
    std::shared_ptr<ArrayBuilderImpl> _impl;
};

// ============================================================================
// BSONObjBuilder — legacy wrapper over bsoncxx::builder::basic::document
// Provides the append-style API used by shell/bson/json.cpp
// ============================================================================
namespace detail {
    struct BSONBuilderImpl {
        bsoncxx::builder::basic::document doc;
        bool finished = false;
    };
} // namespace detail

class BSONObjBuilder {
public:
    BSONObjBuilder() : _impl(std::make_shared<detail::BSONBuilderImpl>()) {}

    // --- string ---
    BSONObjBuilder& append(const std::string& key, const std::string& value) {
        _impl->doc.append(bsoncxx::builder::basic::kvp(key, value));
        return *this;
    }
    BSONObjBuilder& append(const std::string& key, const char* value) {
        _impl->doc.append(bsoncxx::builder::basic::kvp(key, std::string(value)));
        return *this;
    }
    // --- numbers ---
    BSONObjBuilder& append(const std::string& key, int value) {
        _impl->doc.append(bsoncxx::builder::basic::kvp(key, static_cast<std::int32_t>(value)));
        return *this;
    }
    BSONObjBuilder& append(const std::string& key, long long value) {
        _impl->doc.append(bsoncxx::builder::basic::kvp(key, static_cast<std::int64_t>(value)));
        return *this;
    }
    BSONObjBuilder& append(const std::string& key, unsigned int value) {
        _impl->doc.append(bsoncxx::builder::basic::kvp(key, static_cast<std::int64_t>(value)));
        return *this;
    }
    BSONObjBuilder& append(const std::string& key, size_t value) {
        _impl->doc.append(bsoncxx::builder::basic::kvp(key, static_cast<std::int64_t>(value)));
        return *this;
    }
    BSONObjBuilder& append(const std::string& key, double value) {
        _impl->doc.append(bsoncxx::builder::basic::kvp(key, value));
        return *this;
    }
    BSONObjBuilder& append(const std::string& key, bool value) {
        _impl->doc.append(bsoncxx::builder::basic::kvp(key, value));
        return *this;
    }
    // --- OID ---
    BSONObjBuilder& append(const std::string& key, const OID& value) {
        try {
            _impl->doc.append(bsoncxx::builder::basic::kvp(key, bsoncxx::oid(value.str())));
        } catch (...) {}
        return *this;
    }
    // --- BSONCode (JavaScript code) ---
    BSONObjBuilder& append(const std::string& key, const BSONCode& value) {
        try {
            _impl->doc.append(bsoncxx::builder::basic::kvp(key,
                bsoncxx::types::b_code{value.code()}));
        } catch (...) {}
        return *this;
    }
    // --- BSONObj (embedded document) ---
    BSONObjBuilder& append(const std::string& key, const BSONObj& value) {
        try {
            _impl->doc.append(bsoncxx::builder::basic::kvp(key,
                bsoncxx::document::value(value.view())));
        } catch (...) {}
        return *this;
    }
    // --- BSONElement ---
    BSONObjBuilder& append(const std::string& key, const BSONElement& value) {
        try {
            _impl->doc.append(bsoncxx::builder::basic::kvp(key, value.value()));
        } catch (...) {}
        return *this;
    }
    // Legacy single-arg append(element) — uses element's fieldName as key
    BSONObjBuilder& append(const BSONElement& element) {
        try {
            _impl->doc.append(bsoncxx::builder::basic::kvp(element.fieldName(), element.value()));
        } catch (...) {}
        return *this;
    }
    // --- specialized appends ---
    BSONObjBuilder& appendBool(const std::string& key, bool value) {
        _impl->doc.append(bsoncxx::builder::basic::kvp(key, value));
        return *this;
    }
    BSONObjBuilder& appendNull(const std::string& key) {
        _impl->doc.append(bsoncxx::builder::basic::kvp(key, bsoncxx::types::b_null{}));
        return *this;
    }
    BSONObjBuilder& appendUndefined(const std::string& key) {
        _impl->doc.append(bsoncxx::builder::basic::kvp(key, bsoncxx::types::b_undefined{}));
        return *this;
    }
    BSONObjBuilder& appendMinKey(const std::string& key) {
        _impl->doc.append(bsoncxx::builder::basic::kvp(key, bsoncxx::types::b_minkey{}));
        return *this;
    }
    BSONObjBuilder& appendMaxKey(const std::string& key) {
        _impl->doc.append(bsoncxx::builder::basic::kvp(key, bsoncxx::types::b_maxkey{}));
        return *this;
    }
    BSONObjBuilder& appendDate(const std::string& key, const Date_t& ms) {
        _impl->doc.append(bsoncxx::builder::basic::kvp(key,
            bsoncxx::types::b_date{ms.toChrono()}));
        return *this;
    }
    BSONObjBuilder& appendRegex(const std::string& key, const std::string& pattern,
                                const std::string& options = "") {
        _impl->doc.append(bsoncxx::builder::basic::kvp(key,
            bsoncxx::types::b_regex{pattern, options}));
        return *this;
    }
    BSONObjBuilder& appendBinData(const std::string& key, int len, BinDataType type, const char* data) {
        std::uint8_t subtype = static_cast<std::uint8_t>(type);
        bsoncxx::types::b_binary bin{bsoncxx::binary_sub_type(subtype),
                                     static_cast<std::uint32_t>(len),
                                     reinterpret_cast<const std::uint8_t*>(data)};
        _impl->doc.append(bsoncxx::builder::basic::kvp(key, bin));
        return *this;
    }
    template<typename T>
    BSONObjBuilder& appendNumber(const std::string& key, const T& value) {
        return append(key, value);
    }
    // Decimal128
    BSONObjBuilder& appendNumber(const std::string& key, const Decimal128& value) {
        try {
            _impl->doc.append(bsoncxx::builder::basic::kvp(key,
                bsoncxx::types::b_decimal128{bsoncxx::decimal128(value.toString())}));
        } catch (...) {
            _impl->doc.append(bsoncxx::builder::basic::kvp(key, 0.0));
        }
        return *this;
    }

    // --- sub-objects ---
    BSONObjBuilder subobjStart(const std::string& key) {
        auto child = std::make_shared<detail::BSONBuilderImpl>();
        BSONObjBuilder sub(child, key);
        sub._parentImpl = _impl;
        return sub;
    }
    BSONObjBuilder subarrayStart(const std::string& key) {
        auto child = std::make_shared<detail::BSONBuilderImpl>();
        BSONObjBuilder sub(child, key);
        sub._parentImpl = _impl;
        sub._isArray = true;
        return sub;
    }

    // --- finalize ---
    BSONObj done() {
        if (_impl->finished) return BSONObj();
        _impl->finished = true;
        if (_parentImpl) {
            auto result = BSONObj(_impl->doc.extract());
            _parentImpl->doc.append(
                bsoncxx::builder::basic::kvp(_parentKey,
                    bsoncxx::document::value(result.view())));
            return result;  // Return the built sub-document/array
        }
        return BSONObj(_impl->doc.extract());
    }

    BSONObj obj() {
        return done();
    }

    // Streaming operator for BSONElement (b << element)
    BSONObjBuilder& operator<<(const BSONElement& element) {
        append(element);
        return *this;
    }
    // Streaming operator for values (b << value) — alternates key, value, key, value...
    template<typename T>
    BSONObjBuilder& operator<<(const T& val) {
        if (_streamExpectKey) {
            _streamKey = std::string(val);
            _streamExpectKey = false;
        } else {
            append(_streamKey, val);
            _streamExpectKey = true;
        }
        return *this;
    }
    // Explicit overload for std::string (avoids ambiguity with const char*)
    BSONObjBuilder& operator<<(const std::string& val) {
        if (_streamExpectKey) {
            _streamKey = val;
            _streamExpectKey = false;
        } else {
            append(_streamKey, val);
            _streamExpectKey = true;
        }
        return *this;
    }
    
    // appendArray — append a BSONArray (from BSONArrayBuilder or BSONObj)
    BSONObjBuilder& appendArray(const std::string& key, const BSONObj& arr) {
        try {
            _impl->doc.append(bsoncxx::builder::basic::kvp(key, bsoncxx::document::value(arr.view())));
        } catch (...) {}
        return *this;
    }
    BSONObjBuilder& appendArray(const char* key, const BSONObj& arr) {
        return appendArray(std::string(key), arr);
    }
    
    
    // appendElements — copy all fields from another BSONObj
    BSONObjBuilder& appendElements(const BSONObj& src) {
        for (auto el : src.view()) {
            try {
                _impl->doc.append(bsoncxx::builder::basic::kvp(
                    std::string(el.key()), el.get_value()));
            } catch (...) {}
        }
        return *this;
    }

    bsoncxx::builder::basic::document& internal() { return _impl->doc; }

private:
    BSONObjBuilder(std::shared_ptr<detail::BSONBuilderImpl> impl, const std::string& parentKey)
        : _impl(impl), _parentKey(parentKey) {}

    std::string _streamKey;
    bool _streamExpectKey = true;
    std::shared_ptr<detail::BSONBuilderImpl> _impl;
    std::shared_ptr<detail::BSONBuilderImpl> _parentImpl;
    std::string _parentKey;
    bool _isArray = false;
};

inline BSONElement getField(const BSONObj& obj, const char* name) { return obj.getField(name); }
inline bool hasField(const BSONObj& obj, const char* name) { return obj.hasField(name); }
inline BSONElement firstElement(const BSONObj& obj) { return obj.firstElement(); }
inline int elementsCount(const BSONObj& obj) { return obj.nFields(); }

// BSON macro helper: builds a BSONObj from a lambda that appends to a builder
template <typename Fn>
inline BSONObj buildBson(Fn&& fn) {
    BSONObjBuilder b;
    fn(b);
    return b.obj();
}

// ============================================================================
// BSONObjIterator — legacy iterator over BSONObj fields
// ============================================================================
class BSONObjIterator {
public:
    BSONObjIterator() : _current(), _end() {}
    explicit BSONObjIterator(const BSONObj& obj)
        : _current(obj.view().begin()), _end(obj.view().end()) {}
    bool more() { return _current != _end; }
    BSONElement next() {
        if (_current == _end) return BSONElement();
        return BSONElement(*_current++);
    }
private:
    bsoncxx::document::view::iterator _current;
    bsoncxx::document::view::iterator _end;
};

inline BSONElement indexOf(const BSONObj& obj, int index) {
    if (index < 0) return BSONElement();
    int i = 0;
    for (auto el : obj.view()) {
        if (i == index) return BSONElement(el);
        ++i;
    }
    return BSONElement();
}

inline std::string toJsonString(const BSONObj& obj, bool /*pretty*/ = false) {
    return bsoncxx::to_json(obj.view());
}

// Namespace helper: extract database name from "database.collection" string
inline std::string nsToDatabase(const std::string& ns) {
    auto dot = ns.find('.');
    return (dot != std::string::npos) ? ns.substr(0, dot) : ns;
}

// Hex / digest utilities (implemented in bson_compat.cpp)
std::string toHexLower(const std::string& s);
std::string fromHex(const std::string& hex);
std::string digestToString(const std::string& input);

} // namespace mongo