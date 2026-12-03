#pragma once
// scripting engine compatibility shim
//
// The legacy JS engine (MozJS) was removed along with the old mongo driver.
// Script execution is now delegated to mongosh via ShellAdapter (Phase 3).
// This shim provides the legacy `mongo::ScriptEngine` / `mongo::Scope`
// surface so the legacy ScriptEngine.cpp compiles; operations are no-ops
// returning safe defaults until the mongosh wiring replaces them.

#include <string>
#include <vector>
#include <map>
#include <functional>

#include "../../bson_compat.h"

namespace mongo {

class Scope;

// ---- ScriptEngine shim ----
class ScriptEngine {
public:
    using ScopeInitCallback = void (*)(Scope&, const std::string& db, void* data);
    using ConnectCallback = void (*)(void* env, const std::string& host,
                                     const std::string& db, const std::string& user,
                                     const std::string& pass);

    ScriptEngine() = default;
    virtual ~ScriptEngine() = default;

    // Legacy statics used by ScriptEngine.cpp
    static void setup() {}
    static void setConnectCallback(ConnectCallback cb) { _connectCallback = cb; }
    static ConnectCallback connectCallback() { return _connectCallback; }

    void setScopeInitCallback(ScopeInitCallback cb) { _scopeInitCallback = cb; }
    ScopeInitCallback scopeInitCallback() const { return _scopeInitCallback; }
    void enableJIT(bool) {}

    virtual Scope* newScope();

private:
    static ConnectCallback _connectCallback;
    ScopeInitCallback _scopeInitCallback = nullptr;
};

// Global engine accessors (legacy API)
void setGlobalScriptEngine(ScriptEngine* engine);
ScriptEngine* getGlobalScriptEngine();

// ---- Scope shim ----
class Scope {
public:
    Scope() = default;
    virtual ~Scope() = default;

    // Execute a script. Returns true on success.
    // Signature preserved from legacy: exec(code, name, printResult, reportError, assertOnError, timeoutMs)
    virtual bool exec(const std::string& code, const std::string& name = "unknown",
                      bool printResult = false, bool reportError = true,
                      bool assertOnError = true, unsigned int timeoutMs = 0);

    // Execute a script file. Returns true on success.
    virtual bool execFile(const std::string& filename, bool printResult = false,
                          bool reportError = true, bool assertOnError = true,
                          unsigned int timeoutMs = 0);

    // Invoke a function safely; returns -1 on error.
    virtual int invokeSafe(const std::string& function, const BSONObj* args,
                           const BSONObj* recv = nullptr, unsigned int timeoutMs = 0);

    // Retrieve the value of a field produced by the last invocation.
    virtual void append(BSONObjBuilder& builder, const std::string& /*key*/,
                        const std::string& fieldName);

    virtual void reset() {}

    // Typed getters (return safe defaults in the shim)
    virtual bool getBoolean(const std::string& fieldName) { return getNumber(fieldName) != 0; }
    virtual BSONObj getObject(const std::string& fieldName) {
        auto it = _objs.find(fieldName);
        if (it != _objs.end()) return it->second;
        return BSONObj();
    }
    virtual BSONObj getObjectField(const std::string& fieldName) { return getObject(fieldName); }
    virtual int getNumberInt(const std::string& fieldName) {
        return static_cast<int>(getNumber(fieldName));
    }
    virtual std::string getString(const std::string& fieldName);

    // Typed setters
    virtual void setString(const std::string& fieldName, const std::string& value) {
        _vars[fieldName] = value;
    }
    virtual void setBoolean(const std::string& fieldName, bool value) {
        _vars[fieldName] = value ? "1" : "0";
    }
    virtual void setNumber(const std::string& fieldName, double value) {
        _vars[fieldName] = std::to_string(value);
    }
    virtual void setElement(const std::string& fieldName, const BSONElement& value) {
        (void)fieldName; (void)value;
    }
    virtual void setObject(const std::string& fieldName, const BSONObj& value) {
        (void)fieldName; (void)value;
    }

    virtual double getNumber(const std::string& fieldName);
    virtual bool hasField(const std::string& fieldName) const {
        return _vars.count(fieldName) != 0;
    }

protected:
    std::string getStringField(const std::string& fieldName);

    std::map<std::string, std::string> _vars;   // simple string-backed store
    std::map<std::string, BSONObj> _objs;
};

inline bool isShell() { return false; }

}  // namespace mongo