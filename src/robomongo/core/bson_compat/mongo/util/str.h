#pragma once
// str compatibility shim
#include <string>
#include <vector>
#include <sstream>

namespace mongo {
namespace str {

inline std::string escape(const std::string& s) { return s; }
inline std::vector<std::string> split(const std::string&, const std::string&) { return {}; }

}  // namespace str
}  // namespace mongo