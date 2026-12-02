/**
 * IShellAdapter — Abstract interface for mongosh integration.
 * Allows swapping implementations (mongosh IPC, mock, etc.).
 */
#pragma once

#include <string>
#include <vector>
#include <optional>
#include <chrono>

#include <bsoncxx/document/view.hpp>
#include <bsoncxx/document/value.hpp>

namespace robomongo {
namespace adapters {

// Forward declarations
struct ShellSession;
struct ShellExecuteOptions;
struct ShellExecuteResult;
struct ShellOutput;

// Result type for fallible operations
template <typename T>
struct Result {
    bool ok = false;
    std::optional<T> value;
    std::string error;
    std::string errorCategory;
    int errorCode = 0;
    std::string errorCodeName;

    static Result<T> success(T v) { Result r; r.ok = true; r.value = std::move(v); return r; }
    static Result<T> failure(std::string msg, std::string cat = "unknown", int code = 0, std::string codeName = "") {
        Result r; r.ok = false; r.error = std::move(msg); r.errorCategory = std::move(cat); r.errorCode = code; r.errorCodeName = std::move(codeName); return r;
    }
};

// Result<void> specialization
template <>
struct Result<void> {
    bool ok = false;
    std::string error;
    std::string errorCategory;
    int errorCode = 0;
    std::string errorCodeName;

    static Result<void> success() { Result r; r.ok = true; return r; }
    static Result<void> failure(std::string msg, std::string cat = "unknown", int code = 0, std::string codeName = "") {
        Result r; r.ok = false; r.error = std::move(msg); r.errorCategory = std::move(cat); r.errorCode = code; r.errorCodeName = std::move(codeName); return r;
    }
};

// Shell session identifier
using ShellSessionId = std::uint64_t;

// Shell connection parameters (shared with IMongoAdapter::ConnectParams)
struct ShellConnectParams {
    std::string uri;
    std::string authDatabase = "admin";
    std::optional<std::string> username;
    std::optional<std::string> password;
    std::optional<std::string> authMechanism;  // SCRAM-SHA-1, SCRAM-SHA-256, MONGODB-X509, etc.
};

// Shell execution options
struct ShellExecuteOptions {
    enum class Mode { Expression, Script } mode = Mode::Expression;
    std::optional<std::chrono::milliseconds> timeout;
    bool canonicalEjson = true;  // true = canonical Extended JSON, false = relaxed
};

// Execution result
struct ShellExecuteResult {
    std::string value;          // Canonical Extended JSON string
    std::string typename_;      // "object", "array", "number", "string", "null", etc.
    bool isPromise = false;     // true if result is a pending promise (not awaited)
    bool exhausted = false;     // true if cursor exhausted (for cursor results)
};

// Captured shell output (stdout/stderr)
struct ShellOutput {
    std::string stdoutText;
    std::string stderrText;
    std::string sessionId;      // associated session ID
    std::int64_t requestId = 0; // originating request ID
};

// Shell session state
struct ShellSession {
    ShellSessionId id = 0;
    std::string uri;
    std::string authDatabase;
    std::string currentDatabase;  // current "db" in shell
    bool connected = false;
    std::chrono::system_clock::time_point createdAt;
    std::chrono::system_clock::time_point lastActivity;
    std::vector<std::string> history;  // local history (not mongosh's .mongosh_history.sqlite)
};

// ============================================================================
// IShellAdapter — Pure virtual interface for mongosh integration
// ============================================================================

class IShellAdapter {
public:
    virtual ~IShellAdapter() = default;

    // Session lifecycle
    virtual Result<ShellSessionId> createSession(const ShellConnectParams& params) = 0;
    virtual Result<void> closeSession(ShellSessionId sessionId) = 0;
    virtual Result<ShellSession> getSession(ShellSessionId sessionId) = 0;
    virtual std::vector<ShellSessionId> listSessions() const = 0;

    // Execution
    virtual Result<ShellExecuteResult> execute(ShellSessionId sessionId, const std::string& code, const ShellExecuteOptions& opts = {}) = 0;

    // Cancellation & control
    virtual Result<void> interrupt(ShellSessionId sessionId) = 0;  // interrupt current operation
    virtual Result<void> killSession(ShellSessionId sessionId) = 0; // force-terminate session process

    // History
    virtual Result<std::vector<std::string>> getHistory(ShellSessionId sessionId) = 0;
    virtual Result<void> addToHistory(ShellSessionId sessionId, const std::string& code) = 0;
    virtual Result<void> clearHistory(ShellSessionId sessionId) = 0;

    // Output capture (async, via callback or polling)
    using OutputCallback = std::function<void(const ShellOutput&)>;
    virtual void setOutputCallback(OutputCallback cb) = 0;

    // Shell process management
    virtual bool isRunning() const = 0;
    virtual std::size_t activeSessionCount() const = 0;

    // Configuration
    virtual void setMongoshPath(const std::string& path) = 0;
    virtual void setMongoshArgs(const std::vector<std::string>& args) = 0;
};

}  // namespace adapters
}  // namespace robomongo