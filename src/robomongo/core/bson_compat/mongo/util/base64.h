#pragma once
// base64 compatibility shim for the legacy mongo::base64 API.
#include <cstdint>
#include <ostream>
#include <sstream>
#include <string>

namespace mongo {
namespace base64 {

inline const char* alphabet() {
    return "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
}

// Legacy signature: write the base64 encoding of `len` bytes into a stream.
inline void encode(std::ostream& out, const char* data, int len) {
    const auto* bytes = reinterpret_cast<const unsigned char*>(data);
    int i = 0;
    for (; i + 3 <= len; i += 3) {
        const std::uint32_t v = (static_cast<std::uint32_t>(bytes[i]) << 16) |
                                (static_cast<std::uint32_t>(bytes[i + 1]) << 8) |
                                static_cast<std::uint32_t>(bytes[i + 2]);
        out.put(alphabet()[(v >> 18) & 0x3f]);
        out.put(alphabet()[(v >> 12) & 0x3f]);
        out.put(alphabet()[(v >> 6) & 0x3f]);
        out.put(alphabet()[v & 0x3f]);
    }
    const int rest = len - i;
    if (rest == 1) {
        const std::uint32_t v = static_cast<std::uint32_t>(bytes[i]) << 16;
        out.put(alphabet()[(v >> 18) & 0x3f]);
        out.put(alphabet()[(v >> 12) & 0x3f]);
        out.put('=');
        out.put('=');
    } else if (rest == 2) {
        const std::uint32_t v = (static_cast<std::uint32_t>(bytes[i]) << 16) |
                                (static_cast<std::uint32_t>(bytes[i + 1]) << 8);
        out.put(alphabet()[(v >> 18) & 0x3f]);
        out.put(alphabet()[(v >> 12) & 0x3f]);
        out.put(alphabet()[(v >> 6) & 0x3f]);
        out.put('=');
    }
}

inline std::string encode(const std::string& input) {
    std::ostringstream out;
    encode(out, input.data(), static_cast<int>(input.size()));
    return out.str();
}

// Sink overload for string output (legacy callers pass a stream or a string).
inline void encode(std::string& out, const char* data, int len) {
    std::ostringstream ss;
    encode(ss, data, len);
    out += ss.str();
}

inline int decodeChar(char c) {
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= '0' && c <= '9') return c - '0' + 52;
    if (c == '+') return 62;
    if (c == '/') return 63;
    return -1;
}

inline std::string decode(const std::string& input) {
    std::string out;
    int buffer = 0, bits = 0;
    for (char c : input) {
        const int v = decodeChar(c);
        if (v < 0) continue;
        buffer = (buffer << 6) | v;
        bits += 6;
        if (bits >= 8) {
            bits -= 8;
            out.push_back(static_cast<char>((buffer >> bits) & 0xff));
        }
    }
    return out;
}

inline bool validate(const std::string& s) {
    for (char c : s)
        if (decodeChar(c) < 0 && c != '=') return false;
    return true;
}

}  // namespace base64
}  // namespace mongo
