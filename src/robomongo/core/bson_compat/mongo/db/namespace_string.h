#pragma once
// namespace_string compatibility shim
#include <string>

namespace mongo {

class NamespaceString {
public:
    NamespaceString() {}
    NamespaceString(const std::string& db, const std::string& coll) : _ns(db + "." + coll) {}
    NamespaceString(const std::string& ns) : _ns(ns) {}
    std::string db() const { return _ns.substr(0, _ns.find('.')); }
    std::string coll() const { return _ns.substr(_ns.find('.') + 1); }
    std::string toString() const { return _ns; }
    std::string ns() const { return _ns; }
    static NamespaceString fromString(const std::string& ns) { return NamespaceString(ns); }
    bool isSystemNS() const { return coll().rfind("system.", 0) == 0; }
private:
    std::string _ns;
};

}  // namespace mongo