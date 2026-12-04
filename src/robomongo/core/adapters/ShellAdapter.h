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
        std::unique_ptr<QProcess> process;
        std::atomic<std::uint64_t> seq{0};
        std::string buffer;
        std::string stderrBuffer;
        std::mutex mutex;
        std::condition_variable cv;
        std::string pendingResponse;
        bool responseReady = false;
        bool ready = false;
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
};

}  // namespace adapters
}  // namespace robomongo
