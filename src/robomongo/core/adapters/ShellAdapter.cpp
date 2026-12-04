#include "ShellAdapter.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDebug>
#include <QtGlobal>  // for QOverload
#include <QTimer>
#include <QEventLoop>

#include <nlohmann/json.hpp>

#include <regex>

using json = nlohmann::json;

namespace robomongo {
namespace adapters {

constexpr int PROTOCOL_VERSION = 1;

ShellAdapter::ShellAdapter(QObject* parent) : QObject(parent) {
    _bridgeScriptPath = findBridgeScriptPath();
}

ShellAdapter::~ShellAdapter() {
    std::lock_guard<std::mutex> lock(_sessionsMutex);
    for (auto& [id, proc] : _sessions) {
        if (proc && proc->process && proc->process->state() != QProcess::NotRunning) {
            proc->process->kill();
            proc->process->waitForFinished(1000);
        }
    }
}

std::string ShellAdapter::redactUri(const std::string& uri) {
    // user:password@host -> user:***@host ; also bare user@host is safe to keep.
    static const std::regex pattern("//([^:/@\\s]+):[^@/\\s]*@");
    return std::regex_replace(uri, pattern, "//$1:***@");
}

std::string ShellAdapter::findBridgeScriptPath() const {
    // Search order:
    // 1. App directory / bridge / bridge.js
    // 2. App directory / ../core/adapters/bridge / bridge.js (library build dir)
    // 3. Source root / poc / mongosh-ipc / bridge / bridge.js
    // 4. Current working directory / poc / mongosh-ipc / bridge / bridge.js
    //
    // Returns an empty string when not found; createSession() reports a clear
    // startup error instead of launching mongosh with a bogus script path.

    QString appDir = QCoreApplication::applicationDirPath();
    QString p1 = appDir + "/bridge/bridge.js";
    if (QFileInfo::exists(p1)) return p1.toStdString();

    QString p2 = appDir + "/../core/adapters/bridge/bridge.js";
    if (QFileInfo::exists(p2)) return QFileInfo(p2).canonicalFilePath().toStdString();

    QString p3 = appDir + "/../../poc/mongosh-ipc/bridge/bridge.js";
    if (QFileInfo::exists(p3)) return QFileInfo(p3).canonicalFilePath().toStdString();

    QString p4 = QDir::currentPath() + "/poc/mongosh-ipc/bridge/bridge.js";
    if (QFileInfo::exists(p4)) return QFileInfo(p4).canonicalFilePath().toStdString();

    return std::string();
}

void ShellAdapter::setMongoshPath(const std::string& path) {
    _mongoshPath = path;
}

void ShellAdapter::setMongoshArgs(const std::vector<std::string>& args) {
    _mongoshArgs = args;
}

void ShellAdapter::setOutputCallback(OutputCallback cb) {
    _outputCallback = cb;
}

bool ShellAdapter::isRunning() const {
    std::lock_guard<std::mutex> lock(_sessionsMutex);
    for (const auto& [id, proc] : _sessions) {
        if (proc && proc->process && proc->process->state() != QProcess::NotRunning) {
            return true;
        }
    }
    return false;
}

std::size_t ShellAdapter::activeSessionCount() const {
    std::lock_guard<std::mutex> lock(_sessionsMutex);
    return _sessions.size();
}

void ShellAdapter::failProcess(SessionProcess& proc, const std::string& message) {
    // Caller must hold proc.mutex.
    proc.processFailed = true;
    // Redact at the source: failMessage flows into Result::error and is logged
    // by callers (GUI log), so it must never carry credentials.
    proc.failMessage = redactUri(message);
    proc.responseReady = true;  // wake any waitForResponse waiter; it checks
                                // processFailed first and reports the failure
    proc.cv.notify_all();
}

void ShellAdapter::wireProcessHandlers(const std::shared_ptr<SessionProcess>& sp) {
    QProcess* process = sp->process.get();

    // Capture stderr for diagnostics. Redact before storing/logging: mongosh
    // diagnostics may echo the connection string, which can carry credentials.
    QObject::connect(process, &QProcess::readyReadStandardError, [sp]() {
        QByteArray data = sp->process->readAllStandardError();
        std::string text = ShellAdapter::redactUri(data.toStdString());
        std::lock_guard<std::mutex> lock(sp->mutex);
        sp->stderrBuffer += text;
        if (text.size() < 2000) {
            qDebug() << "mongosh stderr:" << QString::fromStdString(text);
        }
    });

    QObject::connect(process, QOverload<QProcess::ProcessError>::of(&QProcess::errorOccurred),
                     [sp](QProcess::ProcessError error) {
        std::string msg = "mongosh process error: " + sp->process->errorString().toStdString()
            + " (code " + std::to_string(static_cast<int>(error)) + ")";
        qDebug() << QString::fromStdString(ShellAdapter::redactUri(msg));
        std::lock_guard<std::mutex> lock(sp->mutex);
        ShellAdapter::failProcess(*sp, msg);
    });

    QObject::connect(process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
                     [sp](int exitCode, QProcess::ExitStatus exitStatus) {
        std::string msg = "mongosh process exited: exit code " + std::to_string(exitCode)
            + ", status " + std::to_string(static_cast<int>(exitStatus));
        qDebug() << QString::fromStdString(msg);
        std::lock_guard<std::mutex> lock(sp->mutex);
        ShellAdapter::failProcess(*sp, msg);
    });

    // Protocol frames from stdout
    QObject::connect(process, &QProcess::readyReadStandardOutput, [this, sp]() {
        QByteArray data = sp->process->readAllStandardOutput();
        std::string text = data.toStdString();

        std::lock_guard<std::mutex> lock(sp->mutex);
        sp->buffer += text;

        size_t pos;
        while ((pos = sp->buffer.find('\n')) != std::string::npos) {
            std::string line = sp->buffer.substr(0, pos);
            sp->buffer.erase(0, pos + 1);

            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (line.empty()) continue;

            handleProcessOutput(*sp, line);
        }
    });
}

Result<void> ShellAdapter::startBridge(const std::shared_ptr<SessionProcess>& sp) {
    if (_bridgeScriptPath.empty() || !QFileInfo::exists(QString::fromStdString(_bridgeScriptPath))) {
        return Result<void>::failure(
            "mongosh bridge script (bridge.js) not found; searched <app>/bridge/bridge.js, "
            "<app>/../core/adapters/bridge/bridge.js, <source>/poc/mongosh-ipc/bridge/bridge.js "
            "and <cwd>/poc/mongosh-ipc/bridge/bridge.js");
    }

    // Reset transient per-process state so a restart (interrupt) starts clean.
    {
        std::lock_guard<std::mutex> lock(sp->mutex);
        sp->buffer.clear();
        sp->stderrBuffer.clear();
        sp->pendingResponse.clear();
        sp->responseReady = false;
        sp->processFailed = false;
        sp->failMessage.clear();
        sp->ready = false;
    }

    sp->process = std::make_unique<QProcess>();
    wireProcessHandlers(sp);

    // Build process command line
    QString program = QString::fromStdString(_mongoshPath);
    QStringList args;

    for (const auto& arg : _mongoshArgs) {
        args << QString::fromStdString(arg);
    }

    args << "--quiet";
    args << "--file" << QString::fromStdString(_bridgeScriptPath);
    args << QString::fromStdString(sp->params.uri);

    // mongosh needs to run from its installation directory to find its modules.
    // When using "node" with mongosh.js, we need the mongosh module directory.
    // When using mongosh directly, it's the mongosh executable's directory.
    QString mongoshDir;
    if (_mongoshPath == "node" && !_mongoshArgs.empty()) {
        // When using node with mongosh.js as first arg, the working directory
        // should be the mongosh package directory.
        QString firstArg = QString::fromStdString(_mongoshArgs[0]);
        int lastSlash = firstArg.lastIndexOf('/');
        if (lastSlash == -1) lastSlash = firstArg.lastIndexOf('\\');
        if (lastSlash != -1) {
            mongoshDir = firstArg.left(lastSlash);
        } else {
            mongoshDir = "C:/Program Files/nodejs/node_modules/mongosh";
        }
    } else {
        // Direct mongosh executable - use its directory
        QString mongoshPath = QString::fromStdString(_mongoshPath);
        int lastSlash = mongoshPath.lastIndexOf('/');
        if (lastSlash == -1) lastSlash = mongoshPath.lastIndexOf('\\');
        if (lastSlash != -1) {
            mongoshDir = mongoshPath.left(lastSlash);
        } else {
            mongoshDir = "C:/Program Files/nodejs/node_modules/mongosh";
        }
    }
    sp->process->setWorkingDirectory(mongoshDir);

    // NOTE: no NODE_OPTIONS injection here. Node.js rejects unknown options in
    // NODE_OPTIONS ("--unbuffered is not allowed in NODE_OPTIONS", exit code 9),
    // which killed the bridge before it could emit SYS ready. node writes to
    // pipes unbuffered at the fd level, so no unbuffered flag is needed.
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    sp->process->setProcessEnvironment(env);

    qDebug() << "Starting mongosh:"
             << QString::fromStdString(redactUri(qUtf8Printable(program + " " + args.join(" "))))
             << "in" << mongoshDir;

    sp->process->start(program, args);

    if (!sp->process->waitForStarted(5000)) {
        return Result<void>::failure(
            "Failed to start mongosh process: " + sp->process->errorString().toStdString()
            + " (state: " + std::to_string(static_cast<int>(sp->process->state())) + ")");
    }

    // Wait for the ready frame. waitForResponse also exits early when the
    // process dies during startup (fail-fast, e.g. connection failure at
    // mongosh startup), instead of always waiting out the full timeout.
    auto readyRes = waitForResponse(*sp, std::chrono::seconds(30));
    if (!readyRes.ok) {
        qDebug() << "Bridge startup failed:"
                 << QString::fromStdString(redactUri(readyRes.error));
        sp->process->kill();
        sp->process->waitForFinished(2000);
        return Result<void>::failure("mongosh bridge startup failed: " + readyRes.error);
    }

    sp->ready = true;
    sp->session.connected = true;
    // A restarted bridge loses mongosh-side context (use <db> switches, user
    // globals), so reset the tracked current database to the session default.
    sp->session.currentDatabase = sp->params.authDatabase;
    return Result<void>::success();
}

Result<ShellSessionId> ShellAdapter::createSession(const ShellConnectParams& params) {
    auto sp = std::make_shared<SessionProcess>();
    sp->id = _nextSessionId++;
    sp->session.id = sp->id;
    sp->session.uri = params.uri;
    sp->session.authDatabase = params.authDatabase;
    sp->session.currentDatabase = params.authDatabase;
    sp->session.createdAt = std::chrono::system_clock::now();
    sp->session.lastActivity = sp->session.createdAt;
    sp->params = params;

    auto startRes = startBridge(sp);
    if (!startRes.ok) {
        return Result<ShellSessionId>::failure(startRes.error);
    }

    // Authenticate if credentials supplied
    if (params.username && !params.username->empty()) {
        json authReq = {
            {"protocolVersion", PROTOCOL_VERSION},
            {"id", ++sp->seq},
            {"sessionId", std::to_string(sp->id)},
            {"op", "auth"},
            {"payload", {
                {"user", *params.username},
                {"password", params.password.value_or("")},
                {"authDb", params.authDatabase},
                {"mechanism", params.authMechanism.value_or("SCRAM-SHA-256")}
            }}
        };

        auto sendRes = sendRequest(*sp, authReq.dump());
        if (!sendRes.ok) {
            // A started-but-unregistered process would leak; clean it up.
            if (sp->process) {
                sp->process->kill();
                sp->process->waitForFinished(2000);
            }
            return Result<ShellSessionId>::failure("Authentication request failed: " + sendRes.error);
        }

        auto authRes = waitForResponse(*sp, std::chrono::seconds(15));
        if (!authRes.ok) {
            if (sp->process) {
                sp->process->kill();
                sp->process->waitForFinished(2000);
            }
            return Result<ShellSessionId>::failure("Authentication failed: " + authRes.error);
        }
    }

    {
        std::lock_guard<std::mutex> lock(_sessionsMutex);
        _sessions[sp->id] = sp;
    }

    return Result<ShellSessionId>::success(sp->id);
}

Result<void> ShellAdapter::closeSession(ShellSessionId sessionId) {
    std::shared_ptr<SessionProcess> sp;
    {
        std::lock_guard<std::mutex> lock(_sessionsMutex);
        auto it = _sessions.find(sessionId);
        if (it == _sessions.end()) {
            return Result<void>::failure("Session not found");
        }
        sp = it->second;
        _sessions.erase(it);
    }

    sp->session.connected = false;

    if (sp->process && sp->process->state() != QProcess::NotRunning) {
        json quitReq = {
            {"protocolVersion", PROTOCOL_VERSION},
            {"id", ++sp->seq},
            {"sessionId", std::to_string(sp->id)},
            {"op", "quit"}
        };
        sendRequest(*sp, quitReq.dump());
        sp->process->waitForFinished(2000);
        if (sp->process->state() != QProcess::NotRunning) {
            sp->process->kill();
        }
    }

    return Result<void>::success();
}

Result<ShellSession> ShellAdapter::getSession(ShellSessionId sessionId) {
    std::lock_guard<std::mutex> lock(_sessionsMutex);
    auto it = _sessions.find(sessionId);
    if (it == _sessions.end()) {
        return Result<ShellSession>::failure("Session not found");
    }
    return Result<ShellSession>::success(it->second->session);
}

std::vector<ShellSessionId> ShellAdapter::listSessions() const {
    std::lock_guard<std::mutex> lock(_sessionsMutex);
    std::vector<ShellSessionId> result;
    for (const auto& [id, _] : _sessions) {
        result.push_back(id);
    }
    return result;
}

Result<ShellExecuteResult> ShellAdapter::execute(
    ShellSessionId sessionId,
    const std::string& code,
    const ShellExecuteOptions& opts
) {
    std::shared_ptr<SessionProcess> sp;
    {
        std::lock_guard<std::mutex> lock(_sessionsMutex);
        auto it = _sessions.find(sessionId);
        if (it == _sessions.end()) {
            return Result<ShellExecuteResult>::failure("Session not found");
        }
        sp = it->second;
    }

    if (!sp->ready) {
        return Result<ShellExecuteResult>::failure("Session is not ready");
    }

    sp->session.lastActivity = std::chrono::system_clock::now();

    json execReq = {
        {"protocolVersion", PROTOCOL_VERSION},
        {"id", ++sp->seq},
        {"sessionId", std::to_string(sp->id)},
        {"op", "eval"},
        {"payload", {
            {"code", code},
            {"mode", opts.mode == ShellExecuteOptions::Mode::Script ? "script" : "expression"},
            {"canonical", opts.canonicalEjson}
        }}
    };

    auto sendRes = sendRequest(*sp, execReq.dump());
    if (!sendRes.ok) return Result<ShellExecuteResult>::failure(sendRes.error);

    auto timeout = opts.timeout.value_or(std::chrono::milliseconds(30000));
    auto resStr = waitForResponse(*sp, timeout);
    if (!resStr.ok) return Result<ShellExecuteResult>::failure(resStr.error);

    try {
        auto parsed = json::parse(*resStr.value);
        if (!parsed.value("ok", false)) {
            std::string errMsg = "Execution failed";
            if (parsed.contains("error") && parsed["error"].is_object()) {
                errMsg = parsed["error"].value("message", errMsg);
            }
            return Result<ShellExecuteResult>::failure(errMsg);
        }

        ShellExecuteResult result;
        // The completion value may be JSON null (an expression evaluating to
        // undefined, e.g. print(...)); json::value() would throw type_error
        // converting null to std::string, so guard the types explicitly.
        if (parsed.contains("value") && parsed["value"].is_string()) {
            result.value = parsed["value"].get<std::string>();
        } else {
            result.value = "";
        }
        if (parsed.contains("typename") && parsed["typename"].is_string()) {
            result.typename_ = parsed["typename"].get<std::string>();
        } else {
            result.typename_ = "unknown";
        }
        result.isPromise = parsed.value("isPromise", false);
        result.exhausted = parsed.value("exhausted", false);

        // Add to session history on success
        {
            std::lock_guard<std::mutex> lock(_sessionsMutex);
            auto it = _sessions.find(sessionId);
            if (it != _sessions.end()) {
                it->second->session.history.push_back(code);
            }
        }
        return Result<ShellExecuteResult>::success(result);
    } catch (const std::exception& e) {
        return Result<ShellExecuteResult>::failure(std::string("JSON parse error on response: ") + e.what());
    }
}

Result<void> ShellAdapter::interrupt(ShellSessionId sessionId) {
    // Cancellation over the mongosh IPC bridge is documented as
    // cancellationByProcessTermination (the bridge is single-request and
    // synchronous, so there is no in-flight cancel op). Unlike killSession(),
    // interrupt() must leave a USABLE session: the bridge process is killed to
    // abort the running operation, then transparently restarted for the same
    // session id, preserving session state and history.
    // Latency note: restart adds ~3 s (kill wait) + ~5 s (process start) plus
    // up to 30 s (ready wait) per session; callers loop over sessions, so this
    // runs on the worker thread and may take tens of seconds in aggregate.
    // Accepted per review (Low finding): the GUI thread is never blocked.
    std::shared_ptr<SessionProcess> sp;
    {
        std::lock_guard<std::mutex> lock(_sessionsMutex);
        auto it = _sessions.find(sessionId);
        if (it == _sessions.end()) return Result<void>::failure("Session not found");
        sp = it->second;
    }

    // Phase A: terminate the current operation.
    if (sp->process && sp->process->state() != QProcess::NotRunning) {
        sp->process->kill();
        sp->process->waitForFinished(3000);
    }

    // Phase B: restart the bridge for the same session.
    auto startRes = startBridge(sp);
    if (!startRes.ok) {
        // Without a live bridge the session is unusable: drop it rather than
        // leave a zombie entry that fails on every later execute.
        std::lock_guard<std::mutex> lock(_sessionsMutex);
        _sessions.erase(sessionId);
        sp->session.connected = false;
        return Result<void>::failure("Interrupt failed, session terminated: " + startRes.error);
    }

    return Result<void>::success();
}

Result<void> ShellAdapter::killSession(ShellSessionId sessionId) {
    // Force-terminate: no graceful quit, the session is removed immediately.
    std::shared_ptr<SessionProcess> sp;
    {
        std::lock_guard<std::mutex> lock(_sessionsMutex);
        auto it = _sessions.find(sessionId);
        if (it == _sessions.end()) return Result<void>::failure("Session not found");
        sp = it->second;
        _sessions.erase(it);
    }

    sp->session.connected = false;

    if (sp->process && sp->process->state() != QProcess::NotRunning) {
        sp->process->kill();
        sp->process->waitForFinished(3000);
    }

    return Result<void>::success();
}

Result<std::vector<std::string>> ShellAdapter::getHistory(ShellSessionId sessionId) {
    std::lock_guard<std::mutex> lock(_sessionsMutex);
    auto it = _sessions.find(sessionId);
    if (it == _sessions.end()) return Result<std::vector<std::string>>::failure("Session not found");
    return Result<std::vector<std::string>>::success(it->second->session.history);
}

Result<void> ShellAdapter::addToHistory(ShellSessionId sessionId, const std::string& code) {
    std::lock_guard<std::mutex> lock(_sessionsMutex);
    auto it = _sessions.find(sessionId);
    if (it == _sessions.end()) return Result<void>::failure("Session not found");
    it->second->session.history.push_back(code);
    return Result<void>::success();
}

Result<void> ShellAdapter::clearHistory(ShellSessionId sessionId) {
    std::lock_guard<std::mutex> lock(_sessionsMutex);
    auto it = _sessions.find(sessionId);
    if (it == _sessions.end()) return Result<void>::failure("Session not found");
    it->second->session.history.clear();
    return Result<void>::success();
}

Result<void> ShellAdapter::sendRequest(SessionProcess& proc, const std::string& jsonReq) {
    if (!proc.process || proc.process->state() != QProcess::Running) {
        return Result<void>::failure("mongosh process is not running");
    }

    std::string message = "REQ " + jsonReq + "\n";
    qint64 bytesWritten = proc.process->write(message.c_str(), message.length());
    if (bytesWritten != static_cast<qint64>(message.length())) {
        return Result<void>::failure("Failed to write request to mongosh process stdin");
    }

    return Result<void>::success();
}

Result<std::string> ShellAdapter::waitForResponse(SessionProcess& proc, std::chrono::milliseconds waitTimeout) {
    // Reset response state under lock, then release before entering event loop.
    // processFailed is intentionally NOT reset here: a death detected between
    // the caller's sendRequest() and this call must stay visible, otherwise
    // the wakeup would be lost and we would wait out the whole timeout.
    {
        std::lock_guard<std::mutex> lock(proc.mutex);
        proc.responseReady = false;
        proc.pendingResponse.clear();
    }

    qDebug() << "waitForResponse: waiting for response, timeout:" << waitTimeout.count() << "ms";

    // QProcess signals need a running Qt event loop to be delivered.
    // Use QEventLoop with QTimer to pump events while waiting.
    // QTimer is declared before the event loop so it outlives it: locals are
    // destroyed in reverse order, and the loop's destroyed-guard calls
    // timer.stop() below (a destroyed QTimer here would be use-after-free).
    QTimer timer;
    QEventLoop eventLoop;
    timer.setSingleShot(true);
    timer.setInterval(waitTimeout.count());
    QObject::connect(&timer, &QTimer::timeout, &eventLoop, &QEventLoop::quit);
    QObject::connect(&eventLoop, &QEventLoop::destroyed, [&timer]() { timer.stop(); });

    // We need to periodically check responseReady from the event loop
    QTimer pollTimer;
    pollTimer.setInterval(50);  // Check every 50ms
    // Qt5: use 4-arg connect with explicit context to resolve signal overload
    QObject::connect(&pollTimer, &QTimer::timeout, &eventLoop, [&]() {
        std::lock_guard<std::mutex> lock(proc.mutex);
        if (proc.responseReady || proc.processFailed) {
            eventLoop.quit();
        }
    });
    pollTimer.start();
    timer.start();

    // Process events until timeout, response received, or process death
    eventLoop.exec();

    pollTimer.stop();
    timer.stop();

    // Check result under lock
    std::lock_guard<std::mutex> lock(proc.mutex);
    // A completed response wins over a later process exit: the operation
    // itself succeeded, the exit happened afterwards (e.g. quit).
    if (proc.responseReady && !proc.pendingResponse.empty()) {
        qDebug() << "waitForResponse: got response:" << proc.pendingResponse.c_str();
        return Result<std::string>::success(proc.pendingResponse);
    }

    if (proc.processFailed) {
        // failMessage is already a complete, human-readable sentence from
        // failProcess(); do not add another prefix.
        std::string msg = proc.failMessage.empty()
            ? std::string("mongosh process exited unexpectedly")
            : proc.failMessage;
        return Result<std::string>::failure(msg);
    }

    qDebug() << "waitForResponse: TIMEOUT";
    return Result<std::string>::failure("Timed out waiting for response from mongosh process");
}

void ShellAdapter::handleProcessOutput(SessionProcess& proc, const std::string& line) {
    if (line.rfind("RES ", 0) == 0) {
        proc.pendingResponse = line.substr(4);
        proc.responseReady = true;
        proc.cv.notify_all();
    } else if (line.rfind("SYS ", 0) == 0) {
        std::string sysJson = line.substr(4);
        try {
            auto j = json::parse(sysJson);
            // The ready frame uses "type": "ready", not "op": "ready".
            if (j.value("type", "") == "ready") {
                proc.pendingResponse = sysJson;
                proc.responseReady = true;
                proc.cv.notify_all();
            } else if (j.value("type", "") == "fatal") {
                // The bridge is broken (uncaught exception in mongosh). Surface
                // it to any waiter instead of letting the request time out.
                std::string detail = "bridge fatal";
                if (j.contains("error") && j["error"].is_object()) {
                    detail = j["error"].value("message", detail);
                }
                failProcess(proc, detail);
            }
            // "bye" arrives only after a quit/close; no waiter action needed.
        } catch (...) {}
    } else if (line.rfind("OUT ", 0) == 0) {
        if (_outputCallback) {
            std::string outJson = line.substr(4);
            try {
                auto j = json::parse(outJson);
                ShellOutput output;
                // The bridge tags each frame with the originating stream
                // ("stdout" | "stderr") — keep that distinction so consumers
                // can route print() output and errors differently.
                const std::string stream = j.value("stream", "stdout");
                const std::string text = j.value("text", "");
                if (stream == "stderr")
                    output.stderrText = text;
                else
                    output.stdoutText = text;
                output.sessionId = std::to_string(proc.id);
                _outputCallback(output);
            } catch (...) {}
        }
    }
}

}  // namespace adapters
}  // namespace robomongo
