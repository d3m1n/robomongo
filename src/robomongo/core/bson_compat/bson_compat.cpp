#include "bson_compat.h"

#include <sstream>
#include <iomanip>

namespace mongo {

std::string toHexLower(const std::string& s) {
    return toHexLower(s.data(), static_cast<int>(s.size()));
}

std::string toHexLower(const void* data, int len) {
    const auto* bytes = static_cast<const unsigned char*>(data);
    std::ostringstream ss;
    for (int i = 0; i < len; ++i) {
        ss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(bytes[i]);
    }
    return ss.str();
}

std::string fromHex(const std::string& hex) {
    // Byte-per-two-characters decode (legacy mongo::fromHex over a full string).
    std::string result;
    if (hex.size() % 2 != 0) return result;
    result.reserve(hex.size() / 2);
    auto nibble = [](char c) -> int {
        if (c >= '0' && c <= '9') return c - '0';
        if (c >= 'a' && c <= 'f') return c - 'a' + 10;
        if (c >= 'A' && c <= 'F') return c - 'A' + 10;
        return -1;
    };
    for (std::size_t i = 0; i + 1 < hex.size(); i += 2) {
        const int hi = nibble(hex[i]);
        const int lo = nibble(hex[i + 1]);
        if (hi < 0 || lo < 0) return std::string();
        result.push_back(static_cast<char>((hi << 4) | lo));
    }
    return result;
}

std::string toHexLower(const void* data, int len) {
    const auto* bytes = static_cast<const unsigned char*>(data);
    std::ostringstream ss;
    for (int i = 0; i < len; ++i) {
        ss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(bytes[i]);
    }
    return ss.str();
}

std::string digestToString(const std::string& input) {
    return toHexLower(input).substr(0, 32);
}

// Definitions for the globals declared in mongo/util/net/ssl_options.h. The
// legacy driver had these in libmongoclient; the shim owns them here.
SSLParams sslGlobalParams;
serverGlobalParamsType serverGlobalParams;

} // namespace mongo