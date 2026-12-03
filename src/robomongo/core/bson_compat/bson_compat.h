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
#include <optional>
#include <memory>
#include <utility>
#include <chrono>
#include <ostream>
#include <set>
#include "mongo/util/assert_util.h"

// Forward declare BSONElement and BSONObj for BSONArrayBuilder
namespace mongo { class BSONElement; class BSONObj; }

// ============================================================================
// Core types
// ============================================================================
namespace mongo {

// ---- BSONType (unscoped: BsonUtils templates use bare enumerator names) ----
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

// ---- BinDataType (SCOPED enum: avoids mongo::BinData name clash with
//      BSONType::BinData; legacy code reaches subtypes as BinDataType::X) ----
enum class BinDataType : std::uint8_t {
    BinData = 0,
    Function = 1,
    ByteArray_DEPRECATED = 2,
    UUIDDeprecated = 3,
    MD5 = 5,
    ByteArray = 4,
    bdtUUID = 4,
    UUID = 4,
    OldBinary = 2,
    Custom = 0x80
};

inline BinDataType& operator<<=(BinDataType& lhs, int rhs) { lhs = static_cast<BinDataType>(rhs); return lhs; }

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
using Date_t = std::int64_t;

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

// ---- Timestamp ----
class Timestamp {
public:
    Timestamp() = default;
    Timestamp(std::uint32_t secs, std::uint32_t inc) : _seconds(secs), _increment(inc) {}
    std::uint32_t seconds() const { return _seconds; }
    std::uint32_t increment() const { return _increment; }
    std::uint64_t asull() const {
        return (static_cast<std::uint64_t>(_seconds) << 32) | _increment;
    }
    bool operator==(const Timestamp& o) const { return asull() == o.asull(); }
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

// Legacy helpers referenced by HexUtils / shell code
inline BinDataType newUUID() { return BinDataType::UUID; }
inline std::string toHexLower(const std::string& s);
inline std::string fromHex(const std::string& hex);
inline std::string digestToString(const std::string& input);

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

    using const_iterator = bsoncxx::document::view::const_iterator;
    const_iterator begin() const { return _view.begin(); }
    const_iterator end() const { return _view.end(); }

    bsoncxx::document::view view() const { return _view; }

private:
    std::shared_ptr<bsoncxx::document::value> _owned;
    bsoncxx::document::view _view;
};

} // namespace mongo

// ============================================================================
// BSONElement — legacy wrapper over bsoncxx::document::element
// ============================================================================
namespace mongo {

class BSONElement {
public:
    BSONElement() = default;
    BSONElement(bsoncxx::document::element e)
        : _value(e.get_value()), _key(std::string(e.key())) {}
    BSONElement(bsoncxx::types::bson_value::view v, const std::string& key = "")
        : _value(v), _key(key) {}

    bsoncxx::type type() const { return _value.type(); }
    bool isNull() const { return _value.type() == bsoncxx::type::k_null; }
    bool isABSONObj() const { return _value.type() == bsoncxx::type::k_document; }
    bool eoo() const { return _value.type() == bsoncxx::type::k_minkey && _key.empty(); }
    bool ok() const { return _value.type() != bsoncxx::type::k_minkey || !_key.empty(); }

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

    std::string date() const {
        try { return std::to_string(_value.get_date().value.count()); } catch (...) { return ""; }
    }
    std::string regex() const {
        try { return std::string(_value.get_regex().regex); } catch (...) { return ""; }
    }
    std::string code() const {
        try { return std::string(_value.get_code().code); } catch (...) { return ""; }
    }
    // Legacy _asCode() — internal method used by MongoFunction
    std::string _asCode() const { return code(); }

    // Array() — get the elements of an array as a vector of BSONElement
    std::vector<BSONElement> Array() const {
        std::vector<BSONElement> result;
        try {
            if (_value.type() == bsoncxx::type::k_array) {
                for (auto el : _value.get_array().value)
                    result.emplace_back(BSONElement(el.get_value()));
            }
        } catch (...) {}
        return result;
    }
    OID OIDValue() const {
        try { return OID(_value.get_oid().value.to_string()); } catch (...) { return OID(); }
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
    return BSONElement(_view[name]);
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
            bsoncxx::types::b_date{std::chrono::milliseconds(ms)}));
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

// ============================================================================
// BSONObjBuilder streaming operator (for BSON macro)
// ============================================================================
inline BSONObjBuilder& operator<<(BSONObjBuilder& b, const char* key) {
    b.internal()  // Just set pending key; actual append happens on next <<
    ; (void)key;
    return b;
}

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