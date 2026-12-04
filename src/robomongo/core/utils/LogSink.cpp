#include "robomongo/core/utils/LogSink.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QTextStream>
#include <QThread>

#ifdef Q_OS_WIN
#include <windows.h>
#include <fcntl.h>
#include <io.h>
#include <cstdio>
#endif

#include <atomic>
#include <thread>

namespace Robomongo
{
    namespace
    {
        // Re-entrancy + lifetime state for the installed Qt message relay.
        // (The recursion guard itself is thread_local inside the handler.)
        std::shared_ptr<LogSink> g_relaySink;
        std::function<void()> g_relayProbe;

        const char *qtSeverity(QtMsgType type)
        {
            switch (type) {
                case QtDebugMsg:    return "DEBUG";
                case QtInfoMsg:     return "INFO";
                case QtWarningMsg:  return "WARN";
                case QtCriticalMsg: return "ERROR";
                case QtFatalMsg:    return "ERROR";
            }
            return "UNKNOWN";
        }

        QString currentThreadId()
        {
            return QString("0x%1").arg(reinterpret_cast<quintptr>(QThread::currentThreadId()), 0, 16);
        }
    }

    // ------------------------------------------------------------------ LogSink

    LogSink::LogSink(long maxBytes)
        : _maxBytes(maxBytes > 0 ? maxBytes : 5 * 1024 * 1024)
    {
    }

    LogSink::~LogSink()
    {
        close();
    }

    void LogSink::open(const QString &path)
    {
        QMutexLocker lock(&_mutex);
        openLocked(path);
    }

    void LogSink::openLocked(const QString &path)
    {
        if (_enabled)
            return;

        _path = path;

#ifdef Q_OS_WIN
        // Open with full sharing so external readers (a developer tailing the
        // log, tests) can access the file while the application holds it. The
        // FILE* is wrapped in a QFile with DontCloseHandle: LogSink keeps
        // owning the OS handle and closes it in closeLocked().
        HANDLE handle = CreateFileW(reinterpret_cast<const wchar_t *>(path.toStdWString().c_str()),
                                    FILE_APPEND_DATA,
                                    FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                                    nullptr,
                                    OPEN_ALWAYS,
                                    FILE_ATTRIBUTE_NORMAL,
                                    nullptr);
        if (handle == INVALID_HANDLE_VALUE) {
            _enabled = false;
            return;
        }

        int fd = _open_osfhandle(reinterpret_cast<intptr_t>(handle), _O_APPEND | _O_TEXT);
        if (fd == -1) {
            CloseHandle(handle);
            _enabled = false;
            return;
        }

        FILE *file = _fdopen(fd, "a");
        if (!file) {
            _close(fd);
            _enabled = false;
            return;
        }

        // Unbuffered: fwrite must reach the OS immediately so the log is
        // readable (and persists) without waiting for close/flush.
        setvbuf(file, nullptr, _IONBF, 0);

        // NOTE: the stream is written via CRT fwrite in write() — wrapping it
        // in a QFile and using QFile::write silently discards bytes here.
        _osFile = file;
        _file = nullptr;   // POSIX-only member; unused on Windows
        _enabled = true;
        _written = static_cast<long>(QFile(path).size());
#else
        _file = new QFile(path);
        if (_file->open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
            _enabled = true;
            _written = static_cast<long>(_file->size());
        } else {
            delete _file;
            _file = nullptr;
            _enabled = false;
        }
#endif
    }

    bool LogSink::isEnabled() const
    {
        return _enabled;
    }

    void LogSink::closeLocked()
    {
        if (_file) {
            if (_file->isOpen())
                _file->close();
            delete _file;
            _file = nullptr;
        }
#ifdef Q_OS_WIN
        if (_osFile) {
            fclose(_osFile);
            _osFile = nullptr;
        }
#endif
        _enabled = false;
    }

    void LogSink::close()
    {
        QMutexLocker lock(&_mutex);
        closeLocked();
    }

    void LogSink::rotateLocked()
    {
        // Detach from the file so the rename below is not blocked by our own
        // handle, then reopen a fresh active file. closeLocked() clears
        // _enabled; openLocked() re-establishes it (both handle kinds).
        closeLocked();

        // Atomic-ish generation swap: rename the active log to ".1". If the
        // rename fails (locked destination), try copy+remove; if that fails
        // too, keep the active file and retry rotation on the next oversized
        // write — the previous generation is never lost to a half-finished swap.
        const QString previous = _path + ".1";
        QFile::remove(previous);
        const bool renamed = QFile::rename(_path, previous);
        if (!renamed) {
            if (QFile::copy(_path, previous))
                QFile::remove(_path);
            else {
                openLocked(_path);
                return;
            }
        }
        openLocked(_path);
    }

    void LogSink::write(const QString &line)
    {
        QMutexLocker lock(&_mutex);
        if (!_enabled)
            return;

        QByteArray utf8 = line.toUtf8();
        if (!utf8.endsWith('\n'))
            utf8.append('\n');

        if (_written + utf8.size() > _maxBytes) {
            rotateLocked();
            if (!_enabled)
                return;
            utf8 = line.toUtf8();
            if (!utf8.endsWith('\n'))
                utf8.append('\n');
        }

#ifdef Q_OS_WIN
        // Empirically (2026-12-05, minimal repro): QFile::write on a QFile
        // wrapping this CRT FILE* returns success but discards the bytes
        // (OS file size stays 0). Plain CRT fwrite on the same FILE* works
        // and is immediately visible to shared readers. The stream is
        // unbuffered (setvbuf _IONBF at open), so this lands on disk at once.
        if (!_osFile)
            return;
        const size_t written = fwrite(utf8.constData(), 1, static_cast<size_t>(utf8.size()), _osFile);
        if (written != static_cast<size_t>(utf8.size()) || ferror(_osFile)) {
            closeLocked();
            return;
        }
        _written += static_cast<long>(written);
#else
        if (!_file)
            return;
        const qint64 written = _file->write(utf8);
        if (written < 0) {
            closeLocked();
            return;
        }
        _written += static_cast<long>(written);
#endif
    }

    // ------------------------------------------------------- Qt message relay

    QString formatQtMessage(QtMsgType type, const QMessageLogContext &context, const QString &message)
    {
        QString location;
        if (context.file && *context.file) {
            location = QString(" [%1:%2").arg(context.file).arg(context.line);
            if (context.function && *context.function)
                location += QString(" (%1)").arg(context.function);
            location += "]";
        }

        QString category;
        if (context.category && *context.category)
            category = QString(" (%1)").arg(context.category);

        return QString("[%1] [%2] [%3]%4%5: %6")
            .arg(QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz"))
            .arg(qtSeverity(type))
            .arg(currentThreadId())
            .arg(category)
            .arg(location)
            .arg(message.simplified());
    }

    void qtMessageRelayHandler(QtMsgType type, const QMessageLogContext &context, const QString &message)
    {
        // Fatal handling must never be swallowed by the re-entrancy guard:
        // a fatal arriving while the guard is held (nested same-thread call)
        // still has to abort the process. Best-effort persist first.
        const bool fatal = (type == QtFatalMsg);

        // Re-entrancy guard: logging machinery itself can emit Qt warnings
        // (e.g. QFile on a closed device). Only SAME-THREAD re-entry is
        // dropped; messages from other threads keep flowing (the sink is
        // mutex-protected). Nested calls are mirrored to the debugger so they
        // are never fully invisible.
        static thread_local bool relayInside = false;
        if (relayInside && !fatal) {
#ifdef Q_OS_WIN
            OutputDebugStringA("[robo3t relay] nested Qt message dropped\n");
#endif
            return;
        }
        relayInside = true;

        try {
            // Test seam: runs while the guard is held, so a nested handler
            // invocation from here exercises the recursion path.
            if (g_relayProbe)
                g_relayProbe();

            const QString line = formatQtMessage(type, context, message);

            if (g_relaySink) {
                g_relaySink->write(line);
            }

#ifdef Q_OS_WIN
            const QByteArray debugLine = line.toUtf8();
            OutputDebugStringA(debugLine.constData());
            OutputDebugStringA("\n");
#endif

            // Preserve Qt fatal semantics: the default handler aborts the
            // process. Our relay must not swallow it.
            if (fatal) {
                relayInside = false;
                std::abort();
            }
        } catch (...) {
            // Logging must never throw into Qt's delivery path.
        }

        relayInside = false;
    }

    void installQtMessageRelay(const std::shared_ptr<LogSink> &sink)
    {
        g_relaySink = sink;
        qInstallMessageHandler(&qtMessageRelayHandler);
    }

    void setQtRelayProbe(std::function<void()> probe)
    {
        g_relayProbe = std::move(probe);
    }
}
