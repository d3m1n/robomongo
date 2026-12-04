#include "UriParser.h"

#include <algorithm>
#include <cctype>
#include <sstream>
#include <vector>

namespace robomongo {
namespace adapters {

// Percent-decode a string
std::string percentDecode(const std::string& input) {
    std::string output;
    output.reserve(input.size());
    
    for (size_t i = 0; i < input.size(); ++i) {
        if (input[i] == '%' && i + 2 < input.size()) {
            std::string hex = input.substr(i + 1, 2);
            try {
                int value = std::stoi(hex, nullptr, 16);
                output.push_back(static_cast<char>(value));
                i += 2;
            } catch (...) {
                output.push_back(input[i]);
            }
        } else if (input[i] == '+') {
            output.push_back(' ');
        } else {
            output.push_back(input[i]);
        }
    }
    return output;
}

// Parse key=value pair from query string
void parseKeyValue(const std::string& pair, std::string& keyOut, std::string& valueOut) {
    size_t eqPos = pair.find('=');
    if (eqPos == std::string::npos) {
        keyOut = percentDecode(pair);
        valueOut.clear();
    } else {
        keyOut = percentDecode(pair.substr(0, eqPos));
        valueOut = percentDecode(pair.substr(eqPos + 1));
    }
}

// Parse query string into key-value pairs
void parseQueryString(const std::string& queryString, std::vector<std::pair<std::string, std::string>>& params) {
    std::stringstream ss(queryString);
    std::string pair;
    while (std::getline(ss, pair, '&')) {
        if (!pair.empty()) {
            std::string key, value;
            parseKeyValue(pair, key, value);
            if (!key.empty()) {
                params.emplace_back(std::move(key), std::move(value));
            }
        }
    }
}

} // namespace robomongo::adapters

// ============================================================================
// UriParser implementation
// ============================================================================

bool robomongo::adapters::UriParser::isValidScheme(const std::string& uri) {
    return uri.rfind("mongodb://", 0) == 0 || uri.rfind("mongodb+srv://", 0) == 0;
}

std::string robomongo::adapters::UriParser::percentDecode(const std::string& input) {
    return robomongo::adapters::percentDecode(input);
}

void robomongo::adapters::UriParser::parseQueryParams(const std::string& queryString, ConnectParams& params) {
    std::vector<std::pair<std::string, std::string>> params_list;
    parseQueryString(queryString, params_list);
    
    for (const auto& [key, value] : params_list) {
        // Map query parameters to ConnectParams fields
        if (key == "authSource" || key == "authsource") {
            params.authDatabase = value;
        } else if (key == "authMechanism" || key == "authmechanic") {
            params.authMechanism = value;
        } else if (key == "replicaSet" || key == "replicaset") {
            // Store replica set name for later use
            // Could add to ConnectParams if needed
        } else if (key == "readPreference" || key == "readpreference") {
            // Store read preference
        } else if (key == "maxStalenessSeconds" || key == "maxstalenessseconds") {
            // Store max staleness
        } else if (key == "retryWrites" || key == "retrywrites") {
            if (value == "true" || value == "1") {
                // params.retryWrites = true; // if field exists
            }
        } else if (key == "retryReads" || key == "retryreads") {
            if (value == "true" || value == "1") {
                // params.retryReads = true; // if field exists
            }
        } else if (key == "maxPoolSize" || key == "maxpoolsize") {
            // params.maxPoolSize = std::stoi(value); // if field exists
        } else if (key == "minPoolSize" || key == "minpoolsize") {
            // params.minPoolSize = std::stoi(value); // if field exists
        } else if (key == "maxIdleTimeMS" || key == "maxidletimems") {
            // params.maxIdleTimeMs = std::stoi(value); // if field exists
        } else if (key == "waitQueueTimeoutMS" || key == "waitqueuetimeoutms") {
            // params.waitQueueTimeoutMs = std::stoi(value); // if field exists
        } else if (key == "connectTimeoutMS" || key == "connecttimeoutms") {
            // params.connectTimeoutMs = std::stoi(value); // if field exists
        } else if (key == "socketTimeoutMS" || key == "sockettimeoutms") {
            // params.socketTimeoutMs = std::stoi(value); // if field exists
        } else if (key == "serverSelectionTimeoutMS" || key == "serverselectiontimeoutms") {
            // params.serverSelectionTimeoutMs = std::stoi(value); // if field exists
        } else if (key == "heartbeatFrequencyMS" || key == "heartbeatfrequencyms") {
            // params.heartbeatFrequencyMs = std::stoi(value); // if field exists
        } else if (key == "tls" || key == "ssl") {
            if (value == "true" || value == "1") {
                // Will be handled by URI parsing
            }
        } else if (key == "tlsCertificateKeyFile" || key == "tlscertificatekeyfile") {
            // params.tlsCertificateKeyFile = value; // if field exists
        } else if (key == "tlsCertificateKeyFilePassword" || key == "tlscertificatekeyfilepassword") {
            // params.tlsCertificateKeyFilePassword = value; // if field exists
        } else if (key == "tlsCAFile" || key == "tlscacfile") {
            // params.tlsCAFile = value; // if field exists
        } else if (key == "tlsAllowInvalidCertificates" || key == "tlsallowinvalidcertificates") {
            if (value == "true" || value == "1") {
                // params.tlsAllowInvalidCertificates = true; // if field exists
            }
        } else if (key == "tlsAllowInvalidHostnames" || key == "tlsallowinvalidhostnames") {
            if (value == "true" || value == "1") {
                // params.tlsAllowInvalidHostnames = true; // if field exists
            }
        } else if (key == "tlsCRLFile" || key == "tlscrlfile") {
            // params.tlsCRLFile = value; // if field exists
        }
        // Note: Unknown parameters are silently ignored
    }
}

bool robomongo::adapters::UriParser::parseSrvHosts(const std::string& srvHost, std::vector<std::string>& hosts, std::string& errorOut) {
    // For mongodb+srv:// URIs, we need to resolve SRV records
    // This requires DNS resolution which is platform-specific
    // For now, return the host as-is with a note
    errorOut = "SRV record resolution not yet implemented; use standard mongodb:// URI";
    return false;
}

bool robomongo::adapters::UriParser::parse(const std::string& uri, ConnectParams& params, std::string& errorOut) {
    // Validate scheme
    if (!isValidScheme(uri)) {
        errorOut = "Invalid URI scheme: must start with mongodb:// or mongodb+srv://";
        return false;
    }

    // Check for mongodb+srv:// scheme
    bool isSrv = uri.rfind("mongodb+srv://", 0) == 0;
    std::string rest = uri.substr(isSrv ? strlen("mongodb+srv://") : strlen("mongodb://"));

    // Handle SRV records
    if (isSrv) {
        // Find the end of the host part (before query parameters)
        size_t queryPos = rest.find('?');
        std::string hostPart = (queryPos != std::string::npos) ? rest.substr(0, queryPos) : rest;
        
        std::string srvError;
        if (!parseSrvHosts(hostPart, *reinterpret_cast<std::vector<std::string>*>(nullptr), errorOut)) {
            return false;
        }
        // SRV resolution not yet implemented
    }

    // Find the end of the authority part (before path or query)
    size_t authorityEnd = rest.find('/');
    size_t queryPos = rest.find('?');
    
    std::string authority;
    std::string queryString;
    
    if (authorityEnd != std::string::npos) {
        if (queryPos != std::string::npos && queryPos < authorityEnd) {
            // Query before path - treat as query only
            authority = rest.substr(0, queryPos);
            queryString = rest.substr(queryPos + 1);
        } else {
            authority = rest.substr(0, authorityEnd);
            if (queryPos != std::string::npos) {
                queryString = rest.substr(queryPos + 1);
            }
        }
    } else if (queryPos != std::string::npos) {
        authority = rest.substr(0, queryPos);
        queryString = rest.substr(queryPos + 1);
    } else {
        authority = rest;
    }

    // Parse authority: [user[:password]@]host[:port][,host[:port]]...
    size_t atPos = authority.find('@');
    std::string userInfo;
    std::string hostPortPart;
    
    if (atPos != std::string::npos) {
        userInfo = authority.substr(0, atPos);
        hostPortPart = authority.substr(atPos + 1);
    } else {
        hostPortPart = authority;
    }

    // Parse user info (username:password)
    if (!userInfo.empty()) {
        size_t colonPos = userInfo.find(':');
        if (colonPos != std::string::npos) {
            params.username = percentDecode(userInfo.substr(0, colonPos));
            params.password = percentDecode(userInfo.substr(colonPos + 1));
        } else {
            params.username = percentDecode(userInfo);
        }
    }

    // Parse host:port pairs (comma-separated for replica sets)
    // For simplicity, we only handle the first host:port here
    // Replica set hosts could be parsed from the comma-separated list
    size_t commaPos = hostPortPart.find(',');
    std::string firstHostPort = (commaPos != std::string::npos) ? hostPortPart.substr(0, commaPos) : hostPortPart;
    
    size_t colonPos = firstHostPort.rfind(':'); // Use rfind to handle IPv6 addresses
    if (colonPos != std::string::npos && colonPos != firstHostPort.length() - 1) {
        // Check if it's an IPv6 address (contains '[')
        size_t bracketEnd = firstHostPort.find(']');
        if (bracketEnd != std::string::npos && bracketEnd < colonPos) {
            // IPv6 address with port
            std::string hostPart = firstHostPort.substr(0, bracketEnd + 1);
            std::string portPart = firstHostPort.substr(colonPos + 1);
            
            // Remove brackets from IPv6
            if (hostPart.front() == '[' && hostPart.back() == ']') {
                hostPart = hostPart.substr(1, hostPart.size() - 2);
            }
            
            // URI already contains the host:port, keep as-is
        }
    }

    // Parse query parameters
    size_t queryStart = uri.find('?');
    if (queryStart != std::string::npos) {
        std::string queryString = uri.substr(queryStart + 1);
        parseQueryParams(queryString, params);
    }

    // Store original URI
    params.uri = uri;

    return true;
}  // namespace adapters
}  // namespace robomongo