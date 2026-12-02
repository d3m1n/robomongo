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
#include <cstring>
#include <utility>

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

    static StringData toStringData(const std::string& s) { return StringData(s.data(), s.size()); }

private:
    StringData(const char* d, size_t n) : _data(d), _size(n) {}
    const char* _data;
    size_t _size;
};

// Date type wrapper (milliseconds since epoch)
using Date_t = int64_t;

// ObjectId class
class OID {
public:
    OID() = default;
    OID(const std::string& s) : _oid(s), _valid(s.size() == 24) {}
    OID(const char* s, size_t len) : _oid(s, len), _valid(len == 24) {}
    std::string str() const { return _oid; }
    const std::string& toString() const { return _oid; }
    bool isvalid() const { return _valid; }
    static OID fromString(const std::string& s) { return OID(s); }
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

} // namespace mongo

namespace mongo { class BSONElement; }

// ============================================================================
// BSONObj - legacy wrapper class over bsoncxx::document::view
// ============================================================================
namespace mongo {

class BSONObj {
public:
    BSONObj() = default;
    BSONObj(bsoncxx::document::view v) : _view(v) {}
    BSONObj(bsoncxx::document::value v) : _owned(std::move(v)), _view(_owned.view()) {}

    bool isValid() const { return static_cast<bool>(_view); }
    bool isEmpty() const { return !_view || _view.empty(); }
    int nFields() const { return _view ? static_cast<int>(_view.length()) : 0; }
    int getFieldNames(std::vector<std::string>& names) const {
        names.clear();
        if (!_view) return 0;
        for (auto el : _view) names.emplace_back(std::string(el.key()));
        return static_cast<int>(names.size());
    }

    BSONElement getField(const char* name) const;
    BSONElement operator[](const char* name) const { return getField(name); }
    BSONElement operator[](std::string name) const { return getField(name.c_str()); }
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
    const_iterator begin() const { return _view ? _view.begin() : const_iterator(); }
    const_iterator end() const { return _view ? _view.end() : const_iterator(); }

    bsoncxx::document::view view() const { return _view; }

private:
    bsoncxx::document::value _owned;
    bsoncxx::document::view _view;
};

} // namespace mongo

// ============================================================================
// BSONElement - legacy wrapper over bsoncxx::document::element
// ============================================================================
namespace mongo {

class BSONElement {
public:
    BSONElement() = default;
    BSONElement(bsoncxx::document::element e) : _elem(e) {}

    bsoncxx::type type() const { return _elem.type(); }
    bool isNull() const { return !_elem || _elem.type() == bsoncxx::type::k_null; }
    bool isABSONObj() const { return _elem.type() == bsoncxx::type::k_document; }
    bool eoo() const { return !_elem; }
    bool ok() const { return static_cast<bool>(_elem); }

    std::string fieldName() const { return std::string(_elem.key()); }
    std::string fieldNameString() const { return std::string(_elem.key()); }

    template<typename T>
    std::optional<T> getValue() const {
        try {
            switch (_elem.type()) {
                case bsoncxx::type::k_int32:
                    if constexpr (std::is_same_v<T, int32_t>) return _elem.get_int32().value;
                    if constexpr (std::is_same_v<T, int64_t>) return static_cast<int64_t>(_elem.get_int32().value);
                    if constexpr (std::is_same_v<T, double>) return static_cast<double>(_elem.get_int32().value);
                    break;
                case bsoncxx::type::k_int64:
                    if constexpr (std::is_same_v<T, int64_t>) return _elem.get_int64().value;
                    if constexpr (std::is_same_v<T, double>) return static_cast<double>(_elem.get_int64().value);
                    break;
                case bsoncxx::type::k_double:
                    if constexpr (std::is_same_v<T, double>) return _elem.get_double().value;
                    if constexpr (std::is_same_v<T, int64_t>) return static_cast<int64_t>(_elem.get_double().value);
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
                default: break;
            }
        } catch (...) {}
        return std::nullopt;
    }

    std::string toString() const {
        try {
            switch (_elem.type()) {
                case bsoncxx::type::k_string: return std::string(_elem.get_string().value);
                case bsoncxx::type::k_int32: return std::to_string(_elem.get_int32().value);
                case bsoncxx::type::k_int64: return std::to_string(_elem.get_int64().value);
                case bsoncxx::type::k_double: return std::to_string(_elem.get_double().value);
                case bsoncxx::type::k_bool: return _elem.get_bool().value ? "true" : "false";
                case bsoncxx::type::k_oid: return _elem.get_oid().value.to_string();
                case bsoncxx::type::k_null: return "null";
                default: break;
            }
        } catch (...) {}
        return "";
    }
    std::string jsonString() const { return toString(); }
    std::string String() const { return std::string(_elem.get_string().value); }
    std::string string() const { return String(); }

    double number() const {
        if (auto v = getValue<double>()) return *v;
        return 0.0;
    }
    int64_t asInt64() const {
        if (auto v = getValue<int64_t>()) return *v;
        if (auto v = getValue<double>()) return static_cast<int64_t>(*v);
        return 0;
    }
    double Double() const { return number(); }
    int Integer() const { return static_cast<int>(asInt64()); }
    long long Long() const { return asInt64(); }
    bool Boolean() const { return getValue<bool>().value_or(false); }
    bool Bool() const { return Boolean(); }
    BSONObj Obj() const {
        try {
            if (_elem.type() == bsoncxx::type::k_document) return BSONObj(_elem.get_document().value);
        } catch (...) {}
        return BSONObj();
    }
    BSONObj obj() const { return Obj(); }
    BSONObj subobj() const { return Obj(); }
    std::string date() const {
        try { return std::to_string(_elem.get_date().value); } catch (...) { return ""; }
    }
    std::string regex() const {
        try { return std::string(_elem.get_regex().pattern); } catch (...) { return ""; }
    }
    std::string code() const {
        try { return std::string(_elem.get_code().value); } catch (...) { return ""; }
    }
    OID OIDValue() const {
        try { return OID(_elem.get_oid().value.to_string()); } catch (...) { return OID(); }
    }

    bsoncxx::document::element elem() const { return _elem; }

private:
    bsoncxx::document::element _elem;
};

} // namespace mongo

// ============================================================================
// BSONObj method implementations (BSONElement is complete)
// ============================================================================
namespace mongo {

inline BSONElement BSONObj::getField(const char* name) const {
    if (!_view) return BSONElement();
    return BSONElement(_view[name]);
}

inline bool BSONObj::hasField(const char* name) const {
    return _view && static_cast<bool>(_view[name]);
}

inline BSONElement BSONObj::firstElement() const {
    if (!_view) return BSONElement();
    for (auto el : _view) return BSONElement(el);
    return BSONElement();
}

inline std::string BSONObj::getStringField(const char* name) const {
    if (!_view) return "";
    try {
        auto el = _view[name];
        if (el && el.type() == bsoncxx::type::k_string) return std::string(el.get_string().value);
    } catch (...) {}
    return "";
}

inline BSONObj BSONObj::getObjectField(const char* name) const {
    if (!_view) return BSONObj();
    try {
        auto el = _view[name];
        if (el && el.type() == bsoncxx::type::k_document) return BSONObj(el.get_document().value);
    } catch (...) {}
    return BSONObj();
}

inline bool BSONObj::getBoolField(const char* name) const {
    if (!_view) return false;
    try {
        auto el = _view[name];
        if (el && el.type() == bsoncxx::type::k_bool) return el.get_bool().value;
    } catch (...) {}
    return false;
}

inline int BSONObj::getIntField(const char* name) const {
    if (!_view) return 0;
    try {
        auto el = _view[name];
        if (!el) return 0;
        switch (el.type()) {
            case bsoncxx::type::k_int32: return el.get_int32().value;
            case bsoncxx::type::k_int64: return static_cast<int>(el.get_int64().value);
            case bsoncxx::type::k_double: return static_cast<int>(el.get_double().value);
            default: return 0;
        }
    } catch (...) {}
    return 0;
}

inline long long BSONObj::getLongField(const char* name) const {
    if (!_view) return 0;
    try {
        auto el = _view[name];
        if (!el) return 0;
        switch (el.type()) {
            case bsoncxx::type::k_int32: return el.get_int32().value;
            case bsoncxx::type::k_int64: return el.get_int64().value;
            case bsoncxx::type::k_double: return static_cast<long long>(el.get_double().value);
            default: return 0;
        }
    } catch (...) {}
    return 0;
}

inline double BSONObj::getNumberField(const char* name) const {
    if (!_view) return 0;
    try {
        auto el = _view[name];
        if (!el) return 0;
        switch (el.type()) {
            case bsoncxx::type::k_int32: return el.get_int32().value;
            case bsoncxx::type::k_int64: return static_cast<double>(el.get_int64().value);
            case bsoncxx::type::k_double: return el.get_double().value;
            default: return 0;
        }
    } catch (...) {}
    return 0;
}

inline std::string BSONObj::toString() const {
    if (!_view) return "{}";
    return bsoncxx::to_json(_view);
}

} // namespace mongo

// ============================================================================
// BSON Array aliases + free functions
// ============================================================================
namespace mongo {

using BSONArray = bsoncxx::array::view;
using BSONArrayBuilder = bsoncxx::builder::basic::array;
using BSONElementIterator = bsoncxx::document::view::iterator;

inline BSONElement getField(const BSONObj& obj, const char* name) { return obj.getField(name); }
inline bool hasField(const BSONObj& obj, const char* name) { return obj.hasField(name); }
inline BSONElement firstElement(const BSONObj& obj) { return obj.firstElement(); }
inline int elementsCount(const BSONObj& obj) { return obj.nFields(); }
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

} // namespace mongo