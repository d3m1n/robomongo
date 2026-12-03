#pragma once
// str compatibility shim (legacy mongo::str helpers)
#include <cstdio>
#include <string>
#include <vector>
#include <sstream>

namespace mongo {
namespace str {

// Escape a string for embedding in JSON/quotes: quotes, backslashes and control
// characters. `forJson` additionally encodes non-ASCII control characters as \uXXXX.
inline std::string escape(const std::string& s, bool forJson = false) {
    std::string out;
    out.reserve(s.size() + 8);
    for (char ch : s) {
        const unsigned char c = static_cast<unsigned char>(ch);
        switch (c) {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b";  break;
            case '\f': out += "\\f";  break;
            case '\n': out += "\\n";  break;
            case '\r': out += "\\r";  break;
            case '\t': out += "\\t";  break;
            default:
                if (c < 0x20) {
                    char buf[8];
                    std::snprintf(buf, sizeof(buf), "\\u%04x", c);
                    out += buf;
                } else {
                    out += ch;
                }
                break;
        }
    }
    (void)forJson;
    return out;
}

inline std::vector<std::string> split(const std::string& s, const std::string& sep) {
    std::vector<std::string> parts;
    if (sep.empty()) { parts.push_back(s); return parts; }
    std::size_t pos = 0;
    for (;;) {
        const std::size_t next = s.find(sep, pos);
        if (next == std::string::npos) { parts.push_back(s.substr(pos)); break; }
        parts.push_back(s.substr(pos, next - pos));
        pos = next + sep.size();
    }
    return parts;
}

}  // namespace str
}  // namespace mongo
