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

std::string ShellAdapter::findBridgeScriptPath() const {
    // Search order:
    // 1. App directory / bridge / bridge.js
    // 2. App directory / ../core/adapters/bridge / bridge.js (library build dir)
    // 3. Source root / poc / mongosh-ipc / bridge / bridge.js
    // 4. Current working directory / poc / mongosh-ipc / bridge / bridge.js

    QString appDir = QCoreApplication::applicationDirPath();
    QString p1 = appDir + "/bridge/bridge.js";
    if (QFileInfo::exists(p1)) return p1.toStdString();

    QString p2 = appDir + "/../core/adapters/bridge/bridge.js";
    if (QFileInfo::exists(p2)) return QFileInfo(p2).canonicalFilePath().toStdString();

    QString p3 = appDir + "/../../poc/mongosh-ipc/bridge/bridge.js";
    if (QFileInfo::exists(p3)) return QFileInfo(p3).canonicalFilePath().toStdString();

    QString p4 = QDir::currentPath() + "/poc/mongosh-ipc/bridge/bridge.js";
    if (QFileInfo::exists(p4)) return QFileInfo(p4).canonicalFilePath().toStdString();

    return "poc/mongosh-ipc/bridge/bridge.js";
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
    return !_sessions.empty();
}

std::size_t ShellAdapter::activeSessionCount() const {
    std::lock_guard<std::mutex> lock(_sessionsMutex);
    return _sessions.size();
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

    sp->process = std::make_unique<QProcess>();
    
    // Capture stderr for debugging
    QObject::connect(sp->process.get(), &QProcess::readyReadStandardError, [sp, this]() {
        QByteArray data = sp->process->readAllStandardError();
        std::string text = data.toStdString();
        std::lock_guard<std::mutex> lock(sp->mutex);
        sp->stderrBuffer += text;
        qDebug() << "mongosh stderr:" << QString::fromStdString(text);
        FILE* logFile = fopen("D:\\shell_adapter_debug.log", "a");
        if (logFile) {
            fprintf(logFile, "stderr signal: %s\n", text.c_str());
            fclose(logFile);
        }
    });
    
    QObject::connect(sp->process.get(), QOverload<QProcess::ProcessError>::of(&QProcess::errorOccurred), [sp, this](QProcess::ProcessError error) {
        std::lock_guard<std::mutex> lock(sp->mutex);
        sp->stderrBuffer += "ProcessError: " + std::to_string(static_cast<int>(error)) + "\n";
        qDebug() << "mongosh process error:" << static_cast<int>(error);
        FILE* logFile = fopen("D:\\shell_adapter_debug.log", "a");
        if (logFile) {
            fprintf(logFile, "ProcessError signal: %d\n", static_cast<int>(error));
            fclose(logFile);
        }
    });
    
    QObject::connect(sp->process.get(), QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished), [sp, this](int exitCode, QProcess::ExitStatus exitStatus) {
        std::lock_guard<std::mutex> lock(sp->mutex);
        sp->stderrBuffer += "Process finished with exit code " + std::to_string(exitCode) + ", status " + std::to_string(static_cast<int>(exitStatus)) + "\n";
        qDebug() << "mongosh process finished:" << exitCode << exitStatus;
        FILE* logFile = fopen("D:\\shell_adapter_debug.log", "a");
        if (logFile) {
            fprintf(logFile, "Process finished signal: exitCode=%d, exitStatus=%d\n", exitCode, static_cast<int>(exitStatus));
            fclose(logFile);
        }
    });
    
    // Build process command line
    QString program = QString::fromStdString(_mongoshPath);
    QStringList args;
    
    for (const auto& arg : _mongoshArgs) {
        args << QString::fromStdString(arg);
    }
    
    args << "--quiet";
    args << "--file" << QString::fromStdString(_bridgeScriptPath);
    args << QString::fromStdString(params.uri);
    
    // Setup output handlers
    QObject::connect(sp->process.get(), &QProcess::readyReadStandardOutput, [sp, this]() {
        {
            FILE* logFile = fopen("D:\\shell_adapter_debug.log", "a");
            if (logFile) {
                fprintf(logFile, "readyReadStandardOutput signal received\n");
                fclose(logFile);
            }
        }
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
            
            {
                FILE* logFile = fopen("D:\\shell_adapter_debug.log", "a");
                if (logFile) {
                    fprintf(logFile, "Parsed line: %s\n", line.c_str());
                    fclose(logFile);
                }
            }
            
            handleProcessOutput(*sp, line);
        }
    });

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
    
    {
        FILE* logFile = fopen("D:\\shell_adapter_debug.log", "w");
        if (logFile) {
            fprintf(logFile, "Starting mongosh: %s\n", qUtf8Printable(program + " " + args.join(" ")));
            fprintf(logFile, "Working directory: %s\n", qUtf8Printable(mongoshDir));
            fprintf(logFile, "Environment PATH: %s\n", qUtf8Printable(qEnvironmentVariable("PATH")));
            fprintf(logFile, "NODE_OPTIONS: %s\n", qUtf8Printable(qEnvironmentVariable("NODE_OPTIONS")));
            fclose(logFile);
        }
    }
    
    sp->process->start(program, args);
    
    if (!sp->process->waitForStarted(5000)) {
        FILE* logFile = fopen("D:\\shell_adapter_debug.log", "a");
        if (logFile) {
            fprintf(logFile, "Process state after waitForStarted: %d\n", sp->process->state());
            fprintf(logFile, "Process error: %s\n", qUtf8Printable(sp->process->errorString()));
            fclose(logFile);
        }
        return Result<ShellSessionId>::failure("Failed to start mongosh process: " + sp->process->errorString().toStdString() + " (state: " + std::to_string(static_cast<int>(sp->process->state())) + ")");
    }
    
    {
        FILE* logFile = fopen("D:\\shell_adapter_debug.log", "a");
        if (logFile) {
            fprintf(logFile, "Process started successfully, PID: %lld\n", sp->process->processId());
            fprintf(logFile, "Process state after start: %d\n", sp->process->state());
            fclose(logFile);
        }
    }
    
    // Wait for ready frame - increased timeout to 30s
    {
        FILE* logFile = fopen("D:\\shell_adapter_debug.log", "a");
        if (logFile) {
            fprintf(logFile, "Waiting for SYS ready frame...\n");
            fclose(logFile);
        }
    }
    auto readyRes = waitForResponse(*sp, std::chrono::seconds(30));
    if (!readyRes.ok) {
        {
            FILE* logFile = fopen("D:\\shell_adapter_debug.log", "a");
            if (logFile) {
                fprintf(logFile, "TIMEOUT waiting for ready. Buffer size: %zu, stderr size: %zu\n", sp->buffer.size(), sp->stderrBuffer.size());
                if (!sp->buffer.empty()) {
                    fprintf(logFile, "Buffer content: %s\n", sp->buffer.c_str());
                }
                if (!sp->stderrBuffer.empty()) {
                    fprintf(logFile, "stderr content: %s\n", sp->stderrBuffer.c_str());
                }
                fclose(logFile);
            }
        }
        sp->process->kill();
        return Result<ShellSessionId>::failure("mongosh bridge startup failed: " + readyRes.error);
    }

    sp->ready = true;
    sp->session.connected = true;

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
        if (!sendRes.ok) return Result<ShellSessionId>::failure(sendRes.error);

        auto authRes = waitForResponse(*sp, std::chrono::seconds(15));
        if (!authRes.ok) return Result<ShellSessionId>::failure("Authentication failed: " + authRes.error);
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

    if (sp && sp->process && sp->process->state() != QProcess::NotRunning) {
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
        result.value = parsed.value("value", "");
        result.typename_ = parsed.value("typename", "unknown");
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
    std::shared_ptr<SessionProcess> sp;
    {
        std::lock_guard<std::mutex> lock(_sessionsMutex);
        auto it = _sessions.find(sessionId);
        if (it == _sessions.end()) return Result<void>::failure("Session not found");
        sp = it->second;
    }

    // mongosh IPC bridge interrupts by process kill / restart
    return killSession(sessionId);
}

Result<void> ShellAdapter::killSession(ShellSessionId sessionId) {
    return closeSession(sessionId);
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
    // Reset response state under lock, then release before entering event loop
    {
        std::lock_guard<std::mutex> lock(proc.mutex);
        proc.responseReady = false;
        proc.pendingResponse.clear();
    }

    qDebug() << "waitForResponse: waiting for response, timeout:" << waitTimeout.count() << "ms";

    // QProcess signals need a running Qt event loop to be delivered.
    // Use QEventLoop with QTimer to pump events while waiting.
    QEventLoop eventLoop;
    QTimer timer;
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
        if (proc.responseReady) {
            eventLoop.quit();
        }
    });
    pollTimer.start();
    timer.start();
    
    // Process events until timeout or response received
    eventLoop.exec();
    
    pollTimer.stop();
    timer.stop();
    
    // Check result under lock
    std::lock_guard<std::mutex> lock(proc.mutex);
    if (!proc.responseReady) {
        qDebug() << "waitForResponse: TIMEOUT - buffer:" << proc.buffer.c_str() << ", stderr:" << proc.stderrBuffer.c_str();
        return Result<std::string>::failure("Timed out waiting for response from mongosh process");
    }

    qDebug() << "waitForResponse: got response:" << proc.pendingResponse.c_str();
    return Result<std::string>::success(proc.pendingResponse);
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
            }
        } catch (...) {}
    } else if (line.rfind("OUT ", 0) == 0) {
        if (_outputCallback) {
            std::string outJson = line.substr(4);
            try {
                auto j = json::parse(outJson);
                ShellOutput output;
                output.stdoutText = j.value("text", "");
                output.sessionId = std::to_string(proc.id);
                _outputCallback(output);
            } catch (...) {}
        }
    }
}

}  // namespace adapters
}  // namespace robomongo
