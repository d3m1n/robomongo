#pragma once
// scripting engine compatibility shim
#include <string>

namespace mongo {
class Scope;
class ScriptEngine {
public:
    virtual ~ScriptEngine() = default;
    virtual Scope* createScope() { return nullptr; }
};
inline bool isShell() { return false; }
}  // namespace mongo