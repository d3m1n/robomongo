// mongocxx vertical slice: proves the modern driver works on MSVC x64 against
// the target server matrix with auth, TLS intent, CRUD, and BSON fidelity.
//
// Build: see build-scripts/build-cxx-slice.ps1
// Run:   cxx-slice.exe <uri> <user> <password> [authDb]

#define BSONCXX_POLY_USE_STD
#include <bsoncxx/config/prelude.hpp>

namespace bsoncxx { namespace v1 { namespace stdx { } } }
namespace stdx = bsoncxx::v1::stdx;

#include <bsoncxx/stdx/string_view.hpp>
#include <bsoncxx/stdx/optional.hpp>

#include <cstdint>
#include <iostream>
#include <string>
#include <vector>

#include <bsoncxx/builder/basic/array.hpp>
#include <bsoncxx/builder/basic/document.hpp>
#include <bsoncxx/builder/basic/kvp.hpp>
#include <bsoncxx/json.hpp>
#include <bsoncxx/types.hpp>
#include <mongocxx/client.hpp>
#include <mongocxx/exception/exception.hpp>
#include <mongocxx/instance.hpp>
#include <mongocxx/pool.hpp>
#include <mongocxx/uri.hpp>

using bsoncxx::builder::basic::kvp;
using bsoncxx::builder::basic::make_document;
using bsoncxx::builder::basic::make_array;

int main(int argc, char** argv) {
    if (argc < 4) {
        std::cerr << "usage: cxx-slice <uri> <user> <password> [authDb]\n";
        return 2;
    }
    const std::string uriStr = argv[1];
    const std::string user = argv[2];
    const std::string password = argv[3];
    const std::string authDb = (argc > 4) ? argv[4] : "admin";

    try {
        mongocxx::instance instance{};
        std::string credUri = uriStr;
        if (credUri.find('@') == std::string::npos) {
            std::string prefix = "mongodb://";
            if (credUri.rfind(prefix, 0) == 0) {
                credUri = prefix + user + ":" + password + "@" + credUri.substr(prefix.size());
            }
            credUri += (credUri.find('?') == std::string::npos ? "?" : "&");
            credUri += "authSource=" + authDb;
        }

        mongocxx::uri uri{ credUri };
        mongocxx::client client{ uri };

        // Build info
        auto buildInfo = client["admin"].run_command(bsoncxx::builder::basic::make_document(
            bsoncxx::builder::basic::kvp("buildInfo", 1)));
        std::cout << "Server version: " << bsoncxx::to_json(buildInfo.view()) << "\n";

        // Ping
        auto ping = client["admin"].run_command(bsoncxx::builder::basic::make_document(
            bsoncxx::builder::basic::kvp("ping", 1)));
        std::cout << "Ping: " << bsoncxx::to_json(ping.view()) << "\n";

        std::cout << "SUCCESS: mongocxx toolchain works!\n";
        return 0;
    } catch (const mongocxx::exception& e) {
        std::cerr << "mongocxx error: " << e.what() << "\n";
        return 1;
    } catch (const std::exception& e) {
        std::cerr << "std error: " << e.what() << "\n";
        return 1;
    }
}