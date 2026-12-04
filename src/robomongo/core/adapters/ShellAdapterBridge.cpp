#include "ShellAdapterBridge.h"

#include <bsoncxx/json.hpp>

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
    
    // shellResult.value is already a Canonical EJSON string from mongosh
    // Use it directly as the response
    MongoShellResult result(shellResult.typename_, shellResult.value,
                            {}, 0, "", AggrInfo());
    results.push_back(result);
    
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
    
    // Convert BSONObj to JSON string using bsoncxx
    std::string jsonStr = bsoncxx::to_json(bsoncxx::document::view(obj.objdata(), obj.objsize()));
    
    MongoShellResult result(statement, jsonStr,
                           documents, 0, statement, AggrInfo());
    
    return result;
}

} // namespace Robomongo