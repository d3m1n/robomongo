#pragma once
// BSONArrayBuilder compatibility shim
#include "../../bson_compat.h"

namespace mongo {

// BSONArrayBuilder wrapper - provides legacy API for bsoncxx array builder
// This is needed because bsoncxx::builder::basic::array doesn't have a done() method
class BSONArrayBuilder {
public:
    BSONArrayBuilder() : _impl(std::make_shared<ArrayBuilderImpl>()) {}
    
    BSONArrayBuilder& append(const BSONObj& obj) {
        _impl->arr.append(bsoncxx::document::value(obj.view()));
        return *this;
    }
    BSONArrayBuilder& append(const BSONElement& elem) {
        _impl->arr.append(elem.value());
        return *this;
    }
    BSONArrayBuilder& append(int32_t val) {
        _impl->arr.append(val);
        return *this;
    }
    BSONArrayBuilder& append(int64_t val) {
        _impl->arr.append(val);
        return *this;
    }
    BSONArrayBuilder& append(double val) {
        _impl->arr.append(val);
        return *this;
    }
    BSONArrayBuilder& append(bool val) {
        _impl->arr.append(val);
        return *this;
    }
    BSONArrayBuilder& append(const std::string& val) {
        _impl->arr.append(val);
        return *this;
    }
    BSONArrayBuilder& append(const char* val) {
        _impl->arr.append(std::string(val));
        return *this;
    }
    
    // Returns BSONArray that can be appended to a BSONObjBuilder
    BSONObj done() {
        return BSONObj(_impl->arr.extract());
    }
    
private:
    struct ArrayBuilderImpl {
        bsoncxx::builder::basic::array arr;
    };
    std::shared_ptr<ArrayBuilderImpl> _impl;
};

} // namespace mongo