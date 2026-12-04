#pragma once

#include <QtGlobal>
#include <QFile>

#include <QString>
#include <QMutex>

#include <functional>
#include <memory>

namespace Robomongo
{
    /**
     * LogSink — persistent, thread-safe, failure-safe log file writer.
     *
     * Plain (non-QObject) component used by Logger; depends on QtCore only,
     * so it (and the Qt message relay below) is safe before QApplication.
     *
     *   - write() is mutex-protected (multiple threads OK).
     *   - Rotates when the file reaches maxBytes: "robomongo.log" -> "robomongo.log.1"
     *     (exactly one previous generation is preserved).
     *   - On any file failure the sink disables itself instead of warning-spamming
     *     (which would recurse through the Qt message handler).
     *   - A destroyed sink stays safe for an already-installed message relay
     *     (the relay owns the sink through a shared_ptr).
     */
    class LogSink
    {
    public:
        // maxBytes is injectable for tests; production uses the Logger constant.
        explicit LogSink(long maxBytes = 5 * 1024 * 1024);
        ~LogSink();

        LogSink(const LogSink &) = delete;
        LogSink &operator=(const LogSink &) = delete;

        // Prepares the sink for path; called before (or lazily at) first write.
        void open(const QString &path);

        // Appends one pre-formatted line (newline is added if missing).
        // No-op when the sink is disabled (open failed) or not opened yet.
        void write(const QString &line);

        bool isEnabled() const;

        // Flush + close. Called by the owner on shutdown.
        void close();

    private:
        void openLocked(const QString &path);
        void closeLocked();
        void rotateLocked();

        QMutex _mutex;
        QString _path;
        QFile *_file = nullptr;
#ifdef Q_OS_WIN
        FILE *_osFile = nullptr;   // CRT stream wrapping the shared Win32 handle
#endif
        bool _enabled = false;
        long _maxBytes;
        long _written = 0;
    };

    /**
     * Qt message relay — installs a qInstallMessageHandler that routes Qt
     * messages (debug/info/warning/critical/fatal) into the sink and
     * OutputDebugStringA. Never touches GUI objects and never emits Qt log
     * messages itself (a thread_local re-entrancy guard prevents recursion).
     *
     * The relay owns the sink through shared_ptr, so a relay installed with
     * Logger's sink stays safe even if Logger is destroyed during shutdown.
     */
    void installQtMessageRelay(const std::shared_ptr<LogSink> &sink);

    // Test seam: a probe executed by the relay handler AFTER the re-entrancy
    // guard is held. Used to verify nested-delivery recursion protection.
    // Production code never sets it. Pass nullptr to clear.
    void setQtRelayProbe(std::function<void()> probe);

    // Exposed for tests: the handler function installed by installQtMessageRelay.
    // Calling it directly is recursion-guarded (nested calls are dropped).
    void qtMessageRelayHandler(QtMsgType type, const QMessageLogContext &context, const QString &message);

    // Formats one relay line (exposed for tests).
    QString formatQtMessage(QtMsgType type, const QMessageLogContext &context, const QString &message);
}
