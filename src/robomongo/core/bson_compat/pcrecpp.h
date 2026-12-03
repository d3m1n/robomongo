#pragma once
// pcrecpp compatibility shim.
//
// The legacy code (HexUtils UUID normalization, ScriptEngine statement rewriting)
// only needs pattern matching and global replace, which std::regex provides.
// Differences from PCRE that matter here are handled explicitly:
//   - rewrite strings: PCRE `\1..\9` map to std::regex `$1..$9`; a literal `$`
//     is escaped as `$$`.
//   - PCRE_CASELESS maps to std::regex::icase; the newline-mode and multiline
//     flags are covered by std::regex default behaviour on single-line input.
#include <memory>
#include <regex>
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

// PCRE rewrite strings reference groups as \1..\9; std::regex uses $1..$9.
// A lone '$' in the rewrite is literal and must be escaped for std::regex.
inline std::string pcreToStdRewrite(const std::string& rewrite) {
    std::string out;
    out.reserve(rewrite.size() + 8);
    for (std::size_t i = 0; i < rewrite.size(); ++i) {
        const char c = rewrite[i];
        if (c == '\\' && i + 1 < rewrite.size() && rewrite[i + 1] >= '1' && rewrite[i + 1] <= '9') {
            out += '$';
            out += rewrite[++i];
        } else if (c == '$') {
            out += "$$";
        } else if (c == '\\') {
            out += "\\";  // keep escape sequences as they are
        } else {
            out += c;
        }
    }
    return out;
}

class RE {
public:
    explicit RE(const std::string& pattern) : _pattern(pattern), _options(0) { compile(); }
    RE(const std::string& pattern, const RE_Options& options)
        : _pattern(pattern), _options(options.options()) { compile(); }

    const std::string& pattern() const { return _pattern; }

    // Replace every match of the pattern in *str; returns true when it changed.
    bool GlobalReplace(const std::string& rewrite, std::string* str) const {
        if (!str || !_regex) return false;
        const std::string replaced = std::regex_replace(*str, *_regex, pcreToStdRewrite(rewrite));
        const bool changed = replaced != *str;
        *str = replaced;
        return changed;
    }

    // pcrecpp's three-argument form.
    bool GlobalReplace(const std::string& rewrite, const std::string& from, std::string* to) const {
        if (!to || !_regex) return false;
        const std::string replaced = std::regex_replace(from, *_regex, pcreToStdRewrite(rewrite));
        *to = replaced;
        return replaced != from;
    }

    bool FullMatch(const std::string& s) const {
        return _regex && std::regex_match(s, *_regex);
    }
    bool PartialMatch(const std::string& s) const {
        return _regex && std::regex_search(s, *_regex);
    }

    // Legacy capture-taking forms. Captures are not extracted by this shim; the
    // call sites in this repository only use GlobalReplace and PartialMatch.
    bool FullMatch(const std::string& s, const std::string&) const { return FullMatch(s); }

private:
    void compile() {
        std::regex::flag_type flags = std::regex::ECMAScript;
        if (_options & PCRE_CASELESS) flags |= std::regex::icase;
        try {
            _regex = std::make_shared<std::regex>(_pattern, flags);
        } catch (const std::regex_error&) {
            _regex.reset();  // invalid pattern: every match attempt reports no match
        }
    }

    std::string _pattern;
    unsigned int _options;
    std::shared_ptr<std::regex> _regex;
};

}  // namespace pcrecpp
