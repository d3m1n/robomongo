#pragma once
// service_context compatibility shim
// main.cpp calls:
//   serviceContext->setTransportLayer(std::make_unique<TransportLayerASIO>(...));
//   auto tl = serviceContext->getTransportLayer<TransportLayerASIO>();
//   uassertStatusOK(tl->setup());  uassertStatusOK(tl->start());
// NOTE: always use the TEMPLATE getter with the exact stored type. The former
// non-template overload performed static_cast<TransportLayer*>(_tl.get()) on a
// type-erased void* whose object has no vtable for that interface - a
// deterministic 0xC0000005 at startup (main.cpp TransportLayerASIO::setup()).
// It was removed so misuse is a compile error, not a crash.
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

    // Typed getter: returns the exact stored type; no cross-hierarchy casting.
    template <typename T>
    T* getTransportLayer() {
        return static_cast<T*>(_tl.get());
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