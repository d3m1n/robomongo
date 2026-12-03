#pragma once
// IndexSpec compatibility shim for legacy mongo:: namespace
#include "../bson/bsonobj.h"
#include <string>

namespace mongo {

// Stub for legacy IndexSpec
class IndexSpec {
public:
    IndexSpec() {}
    
    IndexSpec& name(const std::string& n) { _name = n; return *this; }
    IndexSpec& addKeys(const BSONObj& keys) { _keys = keys; return *this; }
    IndexSpec& addOptions(const BSONObj& opts) { _options = opts; return *this; }
    
    std::string name() const { return _name; }
    BSONObj keys() const { return _keys; }
    BSONObj options() const { return _options; }
    
private:
    std::string _name;
    BSONObj _keys;
    BSONObj _options;
};

} // namespace mongo