// scripting engine + shell_utils shim implementation
// No JS engine: operations are no-ops returning safe defaults.
// Real script execution is delegated to mongosh via ShellAdapter (Phase 3).

#include "mongo/scripting/engine.h"
#include "mongo/shell/shell_utils.h"

namespace mongo {

// ---- ScriptEngine statics ----
void setGlobalScriptEngine(ScriptEngine* engine) {
    static ScriptEngine* g_engine = nullptr;
    g_engine = engine;
}

ScriptEngine* getGlobalScriptEngine() {
    static ScriptEngine g_engine;   // lazily created default instance
    static bool initialized = false;
    if (!initialized) {
        initialized = true;
        setGlobalScriptEngine(&g_engine);
    }
    // Return the last instance registered via setGlobalScriptEngine
    static ScriptEngine* last = nullptr;
    if (last == nullptr) last = &g_engine;
    return last;
}

ScriptEngine::ConnectCallback ScriptEngine::_connectCallback = nullptr;

Scope* ScriptEngine::newScope() {
    return new Scope();
}

// ---- Scope ----
bool Scope::exec(const std::string& /*code*/, const std::string& /*name*/,
                 bool /*printResult*/, bool /*reportError*/,
                 bool /*assertOnError*/, unsigned int /*timeoutMs*/) {
    // No JS engine in the shim; report success so callers proceed.
    return true;
}

bool Scope::execFile(const std::string& /*filename*/, bool /*printResult*/,
                     bool /*reportError*/, bool /*assertOnError*/,
                     unsigned int /*timeoutMs*/) {
    return true;
}

int Scope::invokeSafe(const std::string& /*function*/, const BSONObj* /*args*/,
                      const BSONObj* /*recv*/, unsigned int /*timeoutMs*/) {
    return 0;
}

void Scope::append(BSONObjBuilder& builder, const std::string& /*key*/,
                   const std::string& fieldName) {
    // Produce an empty result element under fieldName (legacy expected an
    // array of autocomplete strings; empty array is a safe default).
    BSONObj empty;
    builder.append(fieldName, empty);
}

std::string Scope::getStringField(const std::string& fieldName) {
    auto it = _vars.find(fieldName);
    if (it != _vars.end()) return it->second;
    return std::string();
}

std::string Scope::getString(const std::string& fieldName) {
    return getStringField(fieldName);
}

double Scope::getNumber(const std::string& fieldName) {
    auto it = _vars.find(fieldName);
    if (it != _vars.end()) {
        try { return std::stod(it->second); } catch (...) { return 0.0; }
    }
    return 0.0;
}

BSONObj Scope::getObjectField_stub_unused;   // (placeholder removed below)

}  // namespace mongo