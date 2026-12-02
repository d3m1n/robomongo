#pragma once
// service_context compatibility shim
namespace mongo {

class ServiceContext {
public:
    static ServiceContext* make() { return new ServiceContext(); }
    template <typename T>
    void setTransportLayer(T* t) {}
    template <typename T>
    T* getTransportLayer() { return nullptr; }
    virtual ~ServiceContext() {}
};

inline ServiceContext* getGlobalServiceContext() { static ServiceContext* ctx = ServiceContext::make(); return ctx; }
inline void setGlobalServiceContext(ServiceContext* ctx) { (void)ctx; }

}  // namespace mongo