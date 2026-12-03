#pragma once
// pcrecpp compatibility shim (legacy ScriptEngine pre-processing; regex features
// will be replaced by the mongosh adapter in Phase 3 — no real regex needed here)
#include <string>
#include <vector>

// PCRE option flags (values match upstream PCRE for source compatibility)
#define PCRE_CASELESS          0x00000001
#define PCRE_MULTILINE         0x00000002
#define PCRE_DOTALL            0x00000004
#define PCRE_EXTENDED          0x00000008
#define PCRE_ANCHORED          0x00000010
#define PCRE_NEWLINE_CR        0x00100000
#define PCRE_NEWLINE_LF        0x00200000
#define PCRE_NEWLINE_CRLF      0x00300000
#define PCRE_NEWLINE_ANYCRLF   0x00500000
#define PCRE_NEWLINE_ANY       0x00400000

namespace pcrecpp {

class RE_Options {
public:
    RE_Options() : _options(0) {}
    explicit RE_Options(unsigned int options) : _options(options) {}
    unsigned int options() const { return _options; }
private:
    unsigned int _options;
};

class RE {
public:
    explicit RE(const std::string& pattern) : _pattern(pattern) {}
    RE(const std::string& pattern, const RE_Options& /*options*/) : _pattern(pattern) {}
    const std::string& pattern() const { return _pattern; }

    // Stub replacement: copies input unchanged (no regex engine in the shim).
    // The legacy use (shell statement rewriting) is fully superseded by mongosh.
    bool GlobalReplace(const std::string& /*rewrite*/, std::string* str) const {
        if (str) return false; // nothing replaced
        return false;
    }
    bool FullMatch(const std::string&, const std::string&) const { return false; }
    bool PartialMatch(const std::string&) const { return false; }
private:
    std::string _pattern;
};

} // namespace pcrecpp