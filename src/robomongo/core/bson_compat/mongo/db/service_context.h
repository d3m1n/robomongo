#pragma once
// service_context compatibility shim
// main.cpp calls:
//   serviceContext->setTransportLayer(std::make_unique<TransportLayerASIO>(...));
//   auto tl = serviceContext->getTransportLayer();
//   uassertStatusOK(tl->setup());  uassertStatusOK(tl->start());
#include <memory>
#include "mongo/util/assert_util.h"
#include "mongo/base/status.h"

namespace mongo {

// Minimal Status-returning transport layer contract used by main.cpp
class TransportLayer {
public:
    virtual ~TransportLayer() = default;
    virtual Status setup() = 0;
    virtual Status start() = 0;
};

class ServiceContext {
public:
    static ServiceContext* make() { return new ServiceContext(); }

    template <typename T>
    void setTransportLayer(std::unique_ptr<T> t) {
        _tl = std::shared_ptr<T>(std::move(t));
    }

    template <typename T>
    T* getTransportLayer() {
        return static_cast<T*>(_tl.get());
    }

    // Non-template getter for legacy code that uses 'auto tlPtr = getTransportLayer()'
    TransportLayer* getTransportLayer() {
        return static_cast<TransportLayer*>(_tl.get());
    }

    virtual ~ServiceContext() = default;

private:
    std::shared_ptr<void> _tl;  // type-erased transport layer
};

inline ServiceContext* getGlobalServiceContext() {
    static ServiceContext* ctx = ServiceContext::make();
    return ctx;
}
inline void setGlobalServiceContext(ServiceContext* ctx) { (void)ctx; }

}  // namespace mongo