#pragma once
// shell_utils compatibility shim
// Legacy shell helpers; execution is delegated to mongosh via ShellAdapter.

#include <string>

namespace mongo {

class Scope;

namespace shell_utils {

// Last "db = connect(...)" string produced by ScriptEngine::init (legacy).
extern std::string dbConnect;

// Legacy scope initialization hook (no-op in the shim — mongosh sets up
// its own environment when the ShellAdapter launches it).
void initScope(Scope& scope, const std::string& dbName, void* data = nullptr);

// Legacy connect notification hook (no-op in the shim).
void onConnect(void* env, const std::string& host, const std::string& db,
               const std::string& user, const std::string& pass);

}  // namespace shell_utils
}  // namespace mongo