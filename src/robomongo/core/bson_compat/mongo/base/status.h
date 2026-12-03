#pragma once
// Status compatibility shim for legacy mongo:: namespace
#include <string>
#include <cstdint>

namespace mongo {

enum class ErrorCodes {
    OK = 0,
    BadValue = 2,
    FailedToParse = 9,
    Unauthorized = 13,
    NoReplicationEnabled = 20,
    UnknownError = 8,
    NamespaceNotFound = 26,
    IndexNotFound = 27,
    CommandNotFound = 59,
    NotMaster = 10107,
    FailedToParse2 = 9,
    InterruptedAtShutdown = 11600,
    Interrupted = 11601,
    InterruptedDueToReplStateChange = 11602,
    OutOfDiskSpace = 14031,
    DocumentValidationFailure = 121,
    DuplicateKey = 11000,
    MaxFailed = 1000
};

class Status {
public:
    Status() : _code(static_cast<int>(ErrorCodes::OK)), _reason("OK") {}
    Status(ErrorCodes code, const std::string& reason)
        : _code(static_cast<int>(code)), _reason(reason) {}
    Status(int code, const std::string& reason) : _code(code), _reason(reason) {}

    static Status OK() { return Status(); }
    static Status OKValue(const std::string& v) { Status s; s._reason = v; return s; }

    bool isOK() const { return _code == static_cast<int>(ErrorCodes::OK); }
    int code() const { return _code; }
    std::string codeString() const {
        switch (_code) {
            case 0: return "OK";
            case 2: return "BadValue";
            case 9: return "FailedToParse";
            case 13: return "Unauthorized";
            case 11000: return "DuplicateKey";
            default: return "UnknownError" + std::to_string(_code);
        }
    }
    const std::string& reason() const { return _reason; }
    std::string toString() const { return codeString() + ": " + _reason; }

    explicit operator bool() const { return isOK(); }
    bool operator==(const Status& o) const { return _code == o._code; }
    bool operator!=(const Status& o) const { return _code != o._code; }

private:
    int _code;
    std::string _reason;
};

// StatusWith<T> shim
template <typename T>
class StatusWith {
public:
    StatusWith(const T& v) : _value(v), _status(Status::OK()) {}
    StatusWith(T&& v) : _value(std::move(v)), _status(Status::OK()) {}
    StatusWith(const Status& s) : _status(s) {}

    bool isOK() const { return _status.isOK(); }
    const Status& getStatus() const { return _status; }
    const T& getValue() const { return _value; }
    T& getValue() { return _value; }
    explicit operator bool() const { return isOK(); }

private:
    T _value{};
    Status _status;
};

} // namespace mongo