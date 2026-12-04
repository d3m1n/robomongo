#pragma once

#include <QObject>
#include <QString>
#include <string>

#include <mongo/logger/log_severity.h>

#include "robomongo/core/events/MongoEvents.h"
#include "robomongo/core/utils/SingletonPattern.hpp"

#include <memory>

namespace Robomongo
{
    class LogSink;

    class Logger : public QObject, public Patterns::LazySingleton<Logger>
    {
        Q_OBJECT
        friend class Patterns::LazySingleton<Logger>;

    public:
        void print(const char *msg, mongo::logger::LogSeverity level, bool notify);
        void print(const std::string &msg, mongo::logger::LogSeverity level, bool notify);
        void print(const QString &msg, mongo::logger::LogSeverity level, bool notify);

        /**
         * Installs the Qt message relay (qInstallMessageHandler) backed by this
         * Logger's persistent sink. Call once, as early in main() as possible:
         * the relay is QtCore-only and safe before QApplication (see
         * docs/Logging-Implementation-Progress.md, initialization audit).
         */
        void installQtMessageRelay();

    Q_SIGNALS:
        void printed(const QString &msg, mongo::logger::LogSeverity level);

    private:
        Logger();
        ~Logger();

        // Persistent file sink (%TEMP%/robomongo.log). Every message accepted by
        // print() is appended here in addition to being emitted to the UI.
        std::shared_ptr<LogSink> _sink;
    };

    // Use in main thread
    template<typename T>
    inline void LOG_MSG(const T &msg, mongo::logger::LogSeverity level, bool notify = true)
    {
        return Logger::instance().print(msg, level, notify);
    }

    // Use in worker threads (e.g. MongoWorker) to log anything
    // Sends LogEvent to main thread (App class)
    void sendLog(
        QObject *sender, LogEvent::LogLevel const& severity,
        std::string const& msg, bool const informUser = false
    );

    void debugLog(std::string_view msg);
}
