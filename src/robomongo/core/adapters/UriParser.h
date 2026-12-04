/**
 * URI Parser for MongoDB Connection Strings
 * Parses MongoDB connection strings (mongodb:// or mongodb+srv://) and populates ConnectParams
 */
#pragma once

#include "IMongoAdapter.h"
#include <string>
#include <vector>
#include <optional>
#include <string_view>

namespace robomongo {
namespace adapters {

class UriParser {
public:
    // Parse a MongoDB URI and populate ConnectParams
    // Returns true on success, false on failure (error message in errorOut)
    static bool parse(const std::string& uri, ConnectParams& params, std::string& errorOut);

    // Parse SRV record hosts from mongodb+srv:// URI
    static bool parseSrvHosts(const std::string& srvHost, std::vector<std::string>& hosts, std::string& errorOut);

    // Extract query parameters from URI
    static void parseQueryParams(const std::string& queryString, ConnectParams& params);

    // Validate that the URI scheme is supported
    static bool isValidScheme(const std::string& uri);

private:
    // Helper to percent-decode URL-encoded strings
    static std::string percentDecode(const std::string& input);
};

}  // namespace adapters
}  // namespace robomongo