#pragma once

#include "ShellAdapter.h"

// Forward declarations for GUI types (avoid header dependency cycle)
// Full definitions in MongoShellResult.h
namespace Robomongo {
    class MongoShellResult;
    class MongoShellExecResult;
    struct AggrInfo;
}

// BSON types needed for document parsing
#include <bsoncxx/document/view.hpp>
#include <bsoncxx/builder/core.hpp>

namespace Robomongo {

// Bridge to convert ShellExecuteResult (string JSON from mongosh) 
// to MongoShellExecResult (vector<MongoShellResult> for GUI consumption)
class ShellAdapterBridge
{
public:
    // Convert shell adapter execution result to mongo shell result
    // Payload is Canonical Extended JSON (to preserve BSON types)
    static MongoShellExecResult toMongoResult(
        const robomongo::adapters::ShellExecuteResult& shellResult,
        bool timeoutReached = false
    );

    // Parse a BSON document from canonical EJSON string
    static bsoncxx::document::value parseDocument(const std::string& ejson);

    // Check if a value is a BSON array (EJSON $array indicator or JS array)
    static bool isArray(const std::string& jsonStr);

private:
    // Helper to build MongoShellResult from parsed BSON
    static MongoShellResult buildResult(const bsoncxx::document::view& doc, const std::string& statement);
};

} // namespace Robomongo