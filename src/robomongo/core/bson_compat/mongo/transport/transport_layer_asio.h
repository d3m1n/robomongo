#pragma once
// transport_layer compatibility shim
#include "mongo/base/status.h"

namespace mongo {
namespace transport {

class TransportLayerASIO {
public:
    struct Options {
        bool enableIPv6 = false;
        enum Mode { kEgress } mode = kEgress;
    };
    TransportLayerASIO(Options, void*) {}
    mongo::Status setup() { return mongo::Status::OK(); }
    mongo::Status start() { return mongo::Status::OK(); }
};

}  // namespace transport
}  // namespace mongo