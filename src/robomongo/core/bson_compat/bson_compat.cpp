#include "bson_compat.h"

#include <sstream>
#include <iomanip>
#include <ctime>

namespace mongo {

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

std::string digestToString(const std::string& input) {
    return toHexLower(input).substr(0, 32);
}

} // namespace mongo