#pragma once
// Logger severity compatibility for legacy mongo:: namespace
#include <string>

namespace mongo {
namespace logger {

class LogSeverity {
public:
    enum SeverityLevel {
        kSevere = 0,
        kError = 1,
        kWarning = 2,
        kInfo = 3,
        kLog = 4,
        kDebug = 5
    };

    // Allow mongo::logger::LogSeverity::Info() / ::Error() / ::Warning() / ::Debug()
    static LogSeverity Severe() { return LogSeverity(kSevere); }
    static LogSeverity Error() { return LogSeverity(kError); }
    static LogSeverity Warning() { return LogSeverity(kWarning); }
    static LogSeverity Info() { return LogSeverity(kInfo); }
    static LogSeverity Log() { return LogSeverity(kLog); }
    static LogSeverity Debug(int /*level*/ = 0) { return LogSeverity(kDebug); }

    LogSeverity() : _severity(kInfo) {}
    LogSeverity(int severity) : _severity(severity) {}

    int toInt() const { return _severity; }
    bool operator==(const LogSeverity& other) const { return _severity == other._severity; }
    bool operator!=(const LogSeverity& other) const { return _severity != other._severity; }

private:
    int _severity;
};

}  // namespace logger
}  // namespace mongo