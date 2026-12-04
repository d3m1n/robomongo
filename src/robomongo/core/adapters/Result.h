/**
 * Common Result type for adapter operations.
 * Shared by IMongoAdapter and IShellAdapter.
 */
#pragma once

#include <string>
#include <vector>
#include <optional>
#include <chrono>
#include <cstdint>
#include <type_traits>

namespace robomongo {
namespace adapters {

// Result type for fallible operations
template <typename T>
struct Result {
    bool ok = false;
    std::optional<T> value;
    std::string error;
    std::string errorCategory;
    int errorCode = 0;
    std::string errorCodeName;

    static Result<T> success(T v) { Result r; r.ok = true; r.value = std::move(v); return r; }
    static Result<T> failure(std::string msg, std::string cat = "unknown", int code = 0, std::string codeName = "") {
        Result r; r.ok = false; r.error = std::move(msg); r.errorCategory = std::move(cat); r.errorCode = code; r.errorCodeName = std::move(codeName); return r;
    }
};

// Explicit specialization: std::optional<void> is ill-formed, so the void
// result carries no value member.
template <>
struct Result<void> {
    bool ok = false;
    std::string error;
    std::string errorCategory;
    int errorCode = 0;
    std::string errorCodeName;

    static Result<void> success() { Result r; r.ok = true; return r; }
    static Result<void> failure(std::string msg, std::string cat = "unknown", int code = 0, std::string codeName = "") {
        Result r; r.ok = false; r.error = std::move(msg); r.errorCategory = std::move(cat); r.errorCode = code; r.errorCodeName = std::move(codeName); return r;
    }
};

}  // namespace adapters
}  // namespace robomongo