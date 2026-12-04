#pragma once

#include "IShellAdapter.h"

#include <memory>
#include <mutex>
#include <unordered_map>
#include <atomic>
#include <thread>
#include <queue>
#include <condition_variable>

#include <QProcess>
#include <QObject>

namespace robomongo {
namespace adapters {

/**
 * ShellAdapterImpl — Implementation of IShellAdapter using mongosh child process
 * communicating over NDJSON IPC stdin/stdout protocol.
 */
class ShellAdapter : public QObject, public IShellAdapter {
    Q_OBJECT

public:
    ShellAdapter(QObject* parent = nullptr);
    ~ShellAdapter() override;

    // IShellAdapter interface
    Result<ShellSessionId> createSession(const ShellConnectParams& params) override;
    Result<void> closeSession(ShellSessionId sessionId) override;
    Result<ShellSession> getSession(ShellSessionId sessionId) override;
    std::vector<ShellSessionId> listSessions() const override;

    Result<ShellExecuteResult> execute(
        ShellSessionId sessionId,
        const std::string& code,
        const ShellExecuteOptions& opts = {}
    ) override;

    Result<void> interrupt(ShellSessionId sessionId) override;
    Result<void> killSession(ShellSessionId sessionId) override;

    Result<std::vector<std::string>> getHistory(ShellSessionId sessionId) override;
    Result<void> addToHistory(ShellSessionId sessionId, const std::string& code) override;
    Result<void> clearHistory(ShellSessionId sessionId) override;

    void setOutputCallback(OutputCallback cb) override;

    bool isRunning() const override;
    std::size_t activeSessionCount() const override;

    void setMongoshPath(const std::string& path) override;
    void setMongoshArgs(const std::vector<std::string>& args) override;

private:
    struct SessionProcess {
        ShellSessionId id = 0;
        ShellSession session;
        ShellConnectParams params;  // kept so interrupt() can restart the bridge
        std::unique_ptr<QProcess> process;
        std::atomic<std::uint64_t> seq{0};
        std::string buffer;
        std::string stderrBuffer;
        std::mutex mutex;
        std::condition_variable cv;
        std::string pendingResponse;
        bool responseReady = false;
        bool ready = false;
        // Set by the errorOccurred/finished handlers so waitForResponse can
        // fail fast instead of waiting out the full timeout after a crash.
        // Stored redacted (see failProcess) — safe for GUI logs.
        bool processFailed = false;
        std::string failMessage;  // human-readable, credential-redacted
    };

    std::string _mongoshPath = "mongosh";
    std::vector<std::string> _mongoshArgs;
    std::string _bridgeScriptPath;

    mutable std::mutex _sessionsMutex;
    std::unordered_map<ShellSessionId, std::shared_ptr<SessionProcess>> _sessions;
    std::atomic<ShellSessionId> _nextSessionId{1};

    OutputCallback _outputCallback;

    std::string findBridgeScriptPath() const;
    Result<void> sendRequest(SessionProcess& proc, const std::string& jsonReq);
    Result<std::string> waitForResponse(SessionProcess& proc, std::chrono::milliseconds timeout);
    void handleProcessOutput(SessionProcess& proc, const std::string& line);

    // Starts (or restarts) the mongosh bridge process for an existing session:
    // wires handlers, launches the process, waits for the SYS ready frame.
    // Resets transient per-process state; preserves session id/history.
    Result<void> startBridge(const std::shared_ptr<SessionProcess>& sp);
    // Connects stderr/error/finished/stdout handlers for proc->process.
    void wireProcessHandlers(const std::shared_ptr<SessionProcess>& sp);
    // Marks the process failed and wakes any waitForResponse waiter.
    static void failProcess(SessionProcess& proc, const std::string& message);
    // Strips credentials from a mongodb:// URI for logging and error text.
    static std::string redactUri(const std::string& uri);
};

}  // namespace adapters
}  // namespace robomongo
