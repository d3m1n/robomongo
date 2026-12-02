#include "bson_compat.h"

#include <bsoncxx/types.hpp>
#include <sstream>
#include <iomanip>
#include <ctime>

namespace mongo {

// StringData implementation
StringData StringData::toStringData(const std::string& s) {
    return StringData(s.data());
}

// OID implementation
OID::OID(const std::string& s) : _oid(s), _valid(s.size() == 24) {}

OID::OID(const char* s, size_t len) : _oid(s, len), _valid(len == 24) {}

OID OID::fromString(const std::string& s) {
    return OID(s);
}

std::string OID::str() const {
    return _oid;
}

// Timestamp implementation
// Already defined inline in header

// Decimal128 implementation
Decimal128::Decimal128(const std::string& s) : _value(s) {}

std::string Decimal128::toString() const {
    return _value;
}

// BSONElement implementation helpers

// Hex utilities
std::string toHexLower(const std::string& s) {
    std::ostringstream ss;
    for (unsigned char c : s) {
        ss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(c);
    }
    return ss.str();
}

std::string fromHex(const std::string& hex) {
    std::string result;
    if (hex.size() % 2 != 0) return result;
    
    for (size_t i = 0; i < hex.size(); i += 2) {
        char c = 0;
        std::istringstream iss(hex.substr(i, 2));
        iss >> std::hex >> c;
        result.push_back(c);
    }
    return result;
}

// MD5-style digest (placeholder - actual MD5 would need OpenSSL)
std::string digestToString(const std::string& input) {
    // Return hex of input (placeholder - real MD5 needed)
    return toHexLower(input).substr(0, 32);
}

// Global SSL params definition
SSLParams sslGlobalParams;
serverGlobalParamsType serverGlobalParams;
ShellGlobalParams shellGlobalParams;

} // namespace mongo