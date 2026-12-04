#include "ShellAdapterBridge.h"

#include <bsoncxx/json.hpp>
#include <bsoncxx/builder/document.hpp>

#include "robomongo/core/utils/BsonUtils.h"
#include "robomongo/core/utils/QtUtils.h"
#include "robomongo/core/EventBus.h"

namespace Robomongo {

MongoShellExecResult ShellAdapterBridge::toMongoResult(
    const robomongo::adapters::ShellExecuteResult& shellResult,
    bool timeoutReached)
{
    std::vector<MongoShellResult> results;
    
    if (!shellResult.ok) {
        // Return error result
        return MongoShellExecResult(
            MongoShellExecResult(true, shellResult.value, timeoutReached)
        );
    }
    
    // Parse the Canonical EJSON output from mongosh
    // The value field contains the stringified result
    try {
        // Use bsoncxx to parse canonical EJSON
        auto doc = bsoncxx::from_json(shellResult.value);
        mongo::BSONObj obj(doc.view().elements());
        
        MongoShellResult result = buildResult(obj, shellResult.typename_);
        results.push_back(result);
    }
    catch (const std::exception& e) {
        // If parsing fails, return as string
        MongoShellResult result(shellResult.typename_, shellResult.value,
                                {}, 0, "", AggrInfo());
        results.push_back(result);
    }
    
    return MongoShellExecResult(results, "", true, false, "", timeoutReached);
}

mongo::BSONObj ShellAdapterBridge::parseDocument(const std::string& ejson)
{
    try {
        auto doc = bsoncxx::from_json(ejson);
        return mongo::BSONObj(doc.view().elements());
    }
    catch (const std::exception&) {
        return mongo::BSONObj();
    }
}

MongoShellResult ShellAdapterBridge::buildResult(
    const mongo::BSONObj& obj,
    const std::string& statement)
{
    std::vector<MongoDocumentPtr> documents;
    
    // Build result using BsonUtils
    MongoShellResult result(statement, BsonUtils::jsonString(obj, mongo::TenGen, 1),
                           documents, 0, statement, AggrInfo());
    
    return result;
}

} // namespace Robomongo