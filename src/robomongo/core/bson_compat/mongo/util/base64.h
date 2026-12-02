#pragma once
// base64 compatibility shim
#include <string>
#include <vector>

namespace mongo {
namespace base64 {

inline std::string encode(const std::string& input) { return input; }
inline std::string decode(const std::string& input) { return input; }
inline bool validate(const std::string&) { return true; }

}  // namespace base64
}  // namespace mongo