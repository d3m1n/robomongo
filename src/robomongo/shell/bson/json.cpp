/**
*    Copyright (C) 2008 10gen Inc.
*    Reimplemented on bsoncxx for Robo 3T modernization (ADR-0002).
*
*    Licensed under the GNU Affero General Public License, version 3.
*/

#define _CRT_SECURE_NO_WARNINGS
#include "robomongo/shell/bson/json.h"

#include <sstream>
#include <cctype>
#include <cstring>

#include "mongo/util/assert_util.h"
#include "mongo/bson/bsonobj.h"
#include "robomongo/core/Enums.h"

namespace mongo {
namespace Robomongo {

// ============================================================================
// Helpers: pre-process Robo 3T JSON extensions into standard Extended JSON
// ============================================================================

namespace {

// Normalize Robo 3T / MongoDB shell extensions into standard Extended JSON.
// Uses simple manual scanning rather than std::regex to avoid MSVC issues
// with raw string literals containing parentheses and quotes.
std::string normalizeJsonExtensions(const std::string& input) {
    std::string out;
    out.reserve(input.size() + 32);
    size_t i = 0;
    while (i < input.size()) {
        // Try to match known constructors
        if (input.compare(i, 8, "ISODate(") == 0) {
            size_t start = i + 8;
            size_t endQ = input.find('"', start);
            if (endQ != std::string::npos) {
                size_t endP = input.find(')', endQ + 1);
                if (endP != std::string::npos) {
                    std::string dateStr = input.substr(start + 1, endQ - start - 1);
                    out += "{\"$date\":\"" + dateStr + "\"}";
                    i = endP + 1;
                    continue;
                }
            }
            out += input[i++];
            continue;
        }
        if (input.compare(i, 7, "newDate(") == 0 || input.compare(i, 5, "Date(") == 0) {
            size_t parenPos = (input[i] == 'n') ? i + 7 : i + 4;
            if (input[parenPos - 1] == '(') {
                size_t endP = input.find(')', parenPos);
                if (endP != std::string::npos) {
                    std::string num = input.substr(parenPos, endP - parenPos);
                    // Trim whitespace
                    size_t b = num.find_first_not_of(" \t");
                    size_t e = num.find_last_not_of(" \t");
                    if (b != std::string::npos && std::all_of(num.begin()+b, num.begin()+e+1, ::isdigit)) {
                        out += "{\"$date\":" + num.substr(b, e - b + 1) + "}";
                        i = endP + 1;
                        continue;
                    }
                }
            }
            out += input[i++];
            continue;
        }
        if (input.compare(i, 10, "NumberLong(") == 0) {
            size_t start = i + 10;
            size_t endP = input.find(')', start);
            if (endP != std::string::npos) {
                std::string num = input.substr(start, endP - start);
                // Strip quotes
                size_t b = num.find_first_not_of(" \t\"");
                size_t e = num.find_last_not_of(" \t\"");
                if (b != std::string::npos) {
                    out += "{\"$numberLong\":\"" + num.substr(b, e - b + 1) + "\"}";
                    i = endP + 1;
                    continue;
                }
            }
            out += input[i++];
            continue;
        }
        if (input.compare(i, 13, "NumberDecimal(") == 0) {
            size_t start = i + 13;
            size_t endP = input.find(')', start);
            if (endP != std::string::npos) {
                std::string num = input.substr(start + 1, endP - start - 1);
                out += "{\"$numberDecimal\":\"" + num + "\"}";
                i = endP + 1;
                continue;
            }
            out += input[i++];
            continue;
        }
        if (input.compare(i, 9, "NumberInt(") == 0) {
            size_t start = i + 9;
            size_t endP = input.find(')', start);
            if (endP != std::string::npos) {
                std::string num = input.substr(start, endP - start);
                size_t b = num.find_first_not_of(" \t");
                size_t e = num.find_last_not_of(" \t");
                if (b != std::string::npos) {
                    out += num.substr(b, e - b + 1);
                    i = endP + 1;
                    continue;
                }
            }
            out += input[i++];
            continue;
        }
        if (input.compare(i, 9, "ObjectId(") == 0) {
            size_t start = i + 9;
            size_t endQ = input.find('"', start);
            if (endQ != std::string::npos) {
                size_t endP = input.find(')', endQ + 1);
                if (endP != std::string::npos) {
                    std::string oid = input.substr(start + 1, endQ - start - 1);
                    out += "{\"$oid\":\"" + oid + "\"}";
                    i = endP + 1;
                    continue;
                }
            }
            out += input[i++];
            continue;
        }
        if (input.compare(i, 10, "Timestamp(") == 0) {
            size_t start = i + 10;
            size_t endP = input.find(')', start);
            if (endP != std::string::npos) {
                std::string args = input.substr(start, endP - start);
                size_t comma = args.find(',');
                if (comma != std::string::npos) {
                    std::string sec = args.substr(0, comma);
                    std::string inc = args.substr(comma + 1);
                    auto trim = [](std::string& s) {
                        size_t b = s.find_first_not_of(" \t");
                        size_t e = s.find_last_not_of(" \t");
                        return (b != std::string::npos) ? s.substr(b, e - b + 1) : "";
                    };
                    out += "{\"$timestamp\":{\"t\":" + trim(sec) + ",\"i\":" + trim(inc) + "}}";
                    i = endP + 1;
                    continue;
                }
            }
            out += input[i++];
            continue;
        }
        // UUID variants
        const char* uuidNames[] = {"UUID(", "JUUID(", "LUUID(", "NUUID(", "CSUUID(", "PYUUID("};
        bool matched = false;
        for (const char* name : uuidNames) {
            size_t len = strlen(name);
            if (input.compare(i, len, name) == 0) {
                size_t start = i + len;
                size_t endQ = input.find('"', start);
                if (endQ != std::string::npos) {
                    size_t endP = input.find(')', endQ + 1);
                    if (endP != std::string::npos) {
                        std::string hex = input.substr(start + 1, endQ - start - 1);
                        out += "{\"$binary\":{\"base64\":\"" + hex + "\",\"subType\":\"04\"}}";
                        i = endP + 1;
                        matched = true;
                        break;
                    }
                }
            }
        }
        if (matched) continue;
        if (input.compare(i, 7, "MinKey(") == 0) {
            size_t endP = input.find(')', i + 7);
            if (endP != std::string::npos) { out += "{\"$minKey\":1}"; i = endP + 1; continue; }
        }
        if (input.compare(i, 7, "MaxKey(") == 0) {
            size_t endP = input.find(')', i + 7);
            if (endP != std::string::npos) { out += "{\"$maxKey\":1}"; i = endP + 1; continue; }
        }

        out += input[i++];
    }
    return out;
}

// Quote unquoted field names so bsoncxx::from_json accepts them.
// e.g. { field: 1 } -> { "field": 1 }
std::string quoteUnquotedKeys(const std::string& input) {
    std::string out;
    out.reserve(input.size() + 16);
    bool inString = false;
    char quoteChar = 0;
    char prev = 0;

    for (size_t i = 0; i < input.size(); ++i) {
        char c = input[i];

        if (inString) {
            out += c;
            if (c == '\\' && i + 1 < input.size()) { out += input[++i]; continue; }
            if (c == quoteChar) inString = false;
            prev = c;
            continue;
        }

        // Outside strings: detect start of an unquoted key
        if (std::isalpha(static_cast<unsigned char>(c)) || c == '_' || c == '$') {
            if (prev == '{' || prev == ',' || std::isspace(static_cast<unsigned char>(prev))) {
                // Scan forward for the key name
                size_t j = i;
                while (j < input.size() && (std::isalnum(static_cast<unsigned char>(input[j])) || input[j] == '_' || input[j] == '$'))
                    ++j;
                size_t k = j;
                while (k < input.size() && std::isspace(static_cast<unsigned char>(input[k]))) ++k;
                if (k < input.size() && input[k] == ':') {
                    // This is an unquoted key — quote it
                    out += '"';
                    out.append(input, i, j - i);
                    out += '"';
                    i = j - 1; // skip ahead (loop will ++i)
                    prev = '"';
                    continue;
                }
            }
        }

        if (c == '"' || c == '\'') {
            inString = true;
            quoteChar = c;
        }
        out += c;
        prev = c;
    }
    return out;
}

std::string preprocessJson(const std::string& input) {
    return quoteUnquotedKeys(normalizeJsonExtensions(input));
}

} // anonymous namespace

// ============================================================================
// fromjson
// ============================================================================

BSONObj fromjson(const char* jsonString, int* len) {
    if (!jsonString || jsonString[0] == '\0') {
        if (len) *len = 0;
        return BSONObj();
    }

    std::string normalized = preprocessJson(jsonString);
    try {
        auto value = bsoncxx::from_json(normalized);
        BSONObj result(value);
        if (len) *len = static_cast<int>(strlen(jsonString));
        return result;
    } catch (const std::exception& e) {
        throw MsgAssertionException(16619,
            std::string("Failed to parse JSON: ") + e.what());
    }
}

BSONObj fromjson(const std::string& str) {
    return fromjson(str.c_str());
}

// ============================================================================
// tojson
// ============================================================================

std::string tojson(const BSONObj& obj, JsonStringFormat format, bool pretty) {
    (void)format;
    (void)pretty;
    try {
        return bsoncxx::to_json(obj.view());
    } catch (...) {
        return "{}";
    }
}

std::string tojson(const BSONArray& arr, JsonStringFormat format, bool pretty) {
    (void)format;
    (void)pretty;
    try {
        return bsoncxx::to_json(arr);
    } catch (...) {
        return "[]";
    }
}

// ============================================================================
// isArray
// ============================================================================

bool isArray(const char* str) {
    if (!str) return false;
    const char* p = str;
    while (*p && std::isspace(static_cast<unsigned char>(*p))) ++p;
    return *p == '[';
}

bool isArray(const std::string& str) {
    return isArray(str.c_str());
}

bool isArray(StringData str) {
    return isArray(std::string(str));
}

// ============================================================================
// JParse (stub — kept for legacy header compatibility)
// ============================================================================

JParse::JParse(StringData str) : _offset(0) {
    (void)str;
}

} /* namespace Robomongo */
} /* namespace mongo */