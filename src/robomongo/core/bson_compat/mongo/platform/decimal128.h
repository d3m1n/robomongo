#pragma once
// decimal128 compatibility shim
#include <string>
#include <cstdint>
#include <utility>

namespace mongo {

class Decimal128Value {
public:
    Decimal128Value() = default;
    explicit Decimal128Value(const std::string& s) : _str(s) {}
    std::string toString() const { return _str; }
private:
    std::string _str;
};

} // namespace mongo