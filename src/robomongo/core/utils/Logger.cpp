#include "robomongo/core/utils/Logger.h"

#include "robomongo/core/utils/LogSink.h"

#include <iostream>

#include <QDateTime>
#include <QDir>
#include <QMetaType>
#include <QThread>

#include "robomongo/core/AppRegistry.h"
#include "robomongo/core/domain/App.h"
#include "robomongo/core/EventBus.h"
#include "robomongo/core/settings/SettingsManager.h"
#include "robomongo/core/utils/QtUtils.h"

namespace Robomongo
{
    namespace
    {
        // Rotated to "robomongo.log.1" when the active file reaches this size.
        constexpr long LOG_MAX_BYTES = 5 * 1024 * 1024;

        QString logFilePath()
        {
            return QDir::toNativeSeparators(
                QString("%1/%2").arg(QDir::tempPath(), PROJECT_NAME_LOWERCASE ".log"));
        }

        QString severityToken(mongo::logger::LogSeverity level)
        {
            // Uniform uppercase severity for the persistent file, e.g. "INFO".
            QString token = QString::fromStdString(level.toStringData());
            return token.toUpper();
        }

        QString currentThreadId()
        {
            return QString("0x%1").arg(reinterpret_cast<quintptr>(QThread::currentThreadId()), 0, 16);
        }
    }

    Logger::Logger()
    {
        // Persistent sink: opened lazily at the first message so that even very
        // early startup failures are captured. The sink is failure-safe and
        // rotates to "robomongo.log.1" at LOG_MAX_BYTES.
        //
        // NOTE: an earlier revision deleted the log file here when it exceeded
        // 5 MB, but nothing ever wrote to that file (dead behavior). File
        // writing is implemented now; startup no longer deletes previous logs.
        _sink = std::make_shared<LogSink>(LOG_MAX_BYTES);
        _sink->open(logFilePath());
    }

    Logger::~Logger()
    {
        // Deliberately do NOT close the sink here: the Qt message relay (if
        // installed) holds a shared_ptr to it and must stay able to persist
        // late messages during shutdown. The OS handle is released when the
        // last owner (usually the relay's static shared_ptr) is destroyed.
        _sink.reset();
    }

    void Logger::installQtMessageRelay()
    {
        ::Robomongo::installQtMessageRelay(_sink);
    }

    void Logger::print(const char *mess, mongo::logger::LogSeverity level, bool notify)
    {
        print(std::string(mess), level, notify);
    }

    void Logger::print(const std::string &mess, mongo::logger::LogSeverity level, bool notify)
    {
        print(QtUtils::toQString(mess), level, notify);
    }

    void Logger::print(const QString &msg, mongo::logger::LogSeverity level, bool notify)
    {
        if (!notify)
            return;

        // Make uniform log level strings e.g "Error: ", "Info: " etc...
        auto logLevelStr = QString::fromStdString(level.toStringData());
        if (!logLevelStr.isEmpty()) {
            // QString::operator[] yields a QChar by value, so capitalize by
            // rebuilding rather than assigning through the subscript.
            logLevelStr = logLevelStr.at(0).toUpper() + logLevelStr.mid(1).toLower();
            logLevelStr += ": ";
        }

        // Persist first (file survives even if a UI slot throws) ...
        _sink->write(QString("[%1] [%2] [%3] %4")
            .arg(QDateTime::currentDateTime().toString("yyyy-MM-dd hh:mm:ss.zzz"))
            .arg(severityToken(level))
            .arg(currentThreadId())
            .arg(msg.simplified()));

        // ... then notify the UI (direct connection on the main thread, queued
        // from worker threads; no receivers before MainWindow = dropped there).
        emit printed(logLevelStr + msg.simplified(), level);
    }

    void sendLog(
        QObject *sender, LogEvent::LogLevel const& severity,
        std::string const& msg, bool const informUser /*= false*/)
    {
        AppRegistry::instance().bus()->send(
            AppRegistry::instance().app(),
            new LogEvent(sender, msg, severity, informUser)
        );
    }

    void debugLog(std::string_view msg) {
        if (!AppRegistry::instance().settingsManager()->debugMode())
            return;

        std::cout << msg << std::endl;
    }
}
