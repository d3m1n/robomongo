#pragma once
// assert_util compatibility shim for legacy mongo:: namespace
#include <stdexcept>
#include <string>

namespace mongo {

class AssertionException : public std::runtime_error {
public:
    AssertionException(const std::string& msg, int code = 0)
        : std::runtime_error(msg), _code(code) {}
    int getCode() const { return _code; }
private:
    int _code;
};

class MsgAssertionException : public AssertionException {
public:
    MsgAssertionException(int code, const std::string& msg)
        : AssertionException(msg, code) {}
};

class ParseMsgAssertionException : public AssertionException {
public:
    ParseMsgAssertionException(int code, const std::string& msg,
                               int offset = 0, const std::string& reason = "")
        : AssertionException(msg, code), _offset(offset), _reason(reason) {}
    int offset() const { return _offset; }
    std::string reason() const { return _reason; }
private:
    int _offset;
    std::string _reason;
};

class DBException : public AssertionException {
public:
    DBException(const std::string& msg, int code = 0)
        : AssertionException(msg, code) {}
};

[[noreturn]] inline void uasserted(int code, const std::string& msg) {
    throw AssertionException(msg, code);
}

inline void uassert(int code, const std::string& msg, bool cond) {
    if (!cond) uasserted(code, msg);
}

[[noreturn]] inline void msgasserted(int code, const std::string& msg) {
    throw MsgAssertionException(code, msg);
}

inline void massert(int code, const std::string& msg, bool cond) {
    if (!cond) msgasserted(code, msg);
}

// uassertStatusOK helper (Status-based)
template <typename T>
inline void uassertStatusOK(const T& statusOrWith) {
    if (!statusOrWith.isOK()) {
        uasserted(statusOrWith.getCode(), statusOrWith.reason());
    }
}

} // namespace mongo