// shell_utils compatibility shim implementation

#include "mongo/shell/shell_utils.h"
#include "mongo/scripting/engine.h"

namespace mongo {
namespace shell_utils {

std::string dbConnect;   // legacy "db = connect(...)" string

void initScope(Scope& /*scope*/, const std::string& /*dbName*/, void* /*data*/) {
    // Legacy scope initialization hook — no-op in the shim.
    // mongosh adapter sets up its own environment when launched.
}

void onConnect(void* /*env*/, const std::string& /*host*/, const std::string& /*db*/,
               const std::string& /*user*/, const std::string& /*pass*/) {
    // Legacy connect notification hook — no-op in the shim.
}

}  // namespace shell_utils
}  // namespace mongo