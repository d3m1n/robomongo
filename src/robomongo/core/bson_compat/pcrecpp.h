#pragma once
// pcrecpp compatibility shim (legacy dbshell only; no real regex support)
#include <string>
#include <vector>

namespace pcrecpp {

class RE {
public:
    explicit RE(const std::string& pattern) : _pattern(pattern) {}
    const std::string& pattern() const { return _pattern; }
    bool FullMatch(const std::string&, const std::string&) { return false; }
    bool PartialMatch(const std::string&) { return false; }
private:
    std::string _pattern;
};

} // namespace pcrecpp