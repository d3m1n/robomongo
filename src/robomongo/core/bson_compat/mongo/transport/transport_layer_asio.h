#pragma once
// transport_layer compatibility shim
namespace mongo {
namespace transport {

class TransportLayerASIO {
public:
    struct Options {
        bool enableIPv6 = false;
        enum Mode { kEgress } mode = kEgress;
    };
    TransportLayerASIO(Options, void*) {}
    bool setup() { return true; }
    bool start() { return true; }
};

}  // namespace transport
}  // namespace mongo