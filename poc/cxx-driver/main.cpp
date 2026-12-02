// mongocxx vertical slice: proves the modern driver works on MSVC x64 against
// the target server matrix with auth, TLS intent, CRUD, and BSON fidelity.
//
// Build: see build-scripts/build-cxx-slice.ps1
// Run:   cxx-slice.exe <uri> <user> <password> [authDb]

#define BSONCXX_POLY_USE_STD
#include <bsoncxx/config/prelude.hpp>

// The bsoncxx 4.x headers define `bsoncxx::v1::stdx` for polyfills, but public
// headers reference `stdx` unqualified. Bring the polyfill namespace into the
// global scope so that bsoncxx headers (which use `stdx::string_view`
// unqualified) can find it.
// The stdx polyfill headers define types in `bsoncxx::v1::stdx`. We bring that
// namespace into the global scope as `stdx` so unqualified references work.
namespace bsoncxx { namespace v1 { namespace stdx { } } }
namespace stdx = bsoncxx::v1::stdx;

#include <bsoncxx/stdx/string_view.hpp>
#include <bsoncxx/stdx/optional.hpp>

// mongocxx vertical slice: proves the modern driver works on MSVC x64 against
// the target server matrix with auth, TLS intent, CRUD, and BSON fidelity.
//
// Build: see build-scripts/build-cxx-slice.ps1
// Run:   cxx-slice.exe <uri> <user> <password> [authDb]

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
#include <mongocxx/stdx.hpp>
#include <mongocxx/uri.hpp>

using bsoncxx::builder::basic::kvp;
using bsoncxx::builder::basic::make_document;
using bsoncxx::builder::basic::make_array;