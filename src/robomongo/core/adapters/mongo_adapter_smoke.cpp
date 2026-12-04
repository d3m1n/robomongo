// Smoke test for MongoAdapter against a real MongoDB server (ADR-0002 evidence).
//
// Target:  mongodb://127.0.0.1:27142 (isolated dev container rmg-smoke-42, mongo:4.2)
// Build:   see build-scripts/build-adapter-smoke.ps1
// Purpose: validates connect / listDatabases / insert / find / update / delete
//          through the modern driver bridge before MongoWorker consumes it.

#include "MongoAdapter.h"

#include <algorithm>
#include <iostream>

using namespace robomongo::adapters;

static int failures = 0;
#define CHECK(cond, name)                                                     \
    do {                                                                      \
        if (cond) { std::cout << "PASS " << name << "\n"; }                   \
        else { std::cout << "FAIL " << name << "\n"; ++failures; }            \
    } while (0)

namespace {
bsoncxx::document::value makeFilter(const char* name) {
    using namespace bsoncxx::builder::basic;
    return make_document(kvp("name", name));
}
}  // namespace

int main(int argc, char** argv) {
    MongoAdapter adapter;

    ConnectParams params;
    // Optional override: smoke.exe mongodb://host:port (used by the smoke
    // script to test multiple server versions).
    params.uri = (argc > 1) ? argv[1] : "mongodb://127.0.0.1:27142";
    auto conn = adapter.connect(params);
    CHECK(conn.ok, "connect to " + params.uri);
    if (!conn.ok) {
        std::cout << "error: " << conn.error << "\n";
        return 1;
    }
    CHECK(adapter.isConnected(), "isConnected after connect");

    auto caps = adapter.getCapabilities();
    CHECK(caps.maxWireVersion >= 8, "server reports wire version >= 8 (4.2)");

    auto dbs = adapter.listDatabases();
    CHECK(dbs.ok, "listDatabases executes");

    // Scratch collection through insert/find/update/delete.
    const std::string db = "robo3t_adapter_smoke";
    const std::string coll = "items";

    bsoncxx::builder::basic::document b;
    b.append(bsoncxx::builder::basic::kvp("name", "alpha"));
    b.append(bsoncxx::builder::basic::kvp("value", 42));
    Document doc{b.extract()};

    auto ins = adapter.insertOne(db, coll, doc);
    CHECK(ins.ok, "insertOne");
    CHECK(ins.ok && ins.value->upsertedCount == 1, "insertOne reports inserted id");

    FindOptions fo;
    fo.filter = Document(makeFilter("alpha"));
    auto one = adapter.findOne(db, coll, fo);
    CHECK(one.ok, "findOne by filter");
    CHECK(one.ok && one.value->getField<std::int32_t>("value").value_or(-1) == 42,
          "findOne returns inserted field");
    CHECK(one.ok && one.value->getField<std::string>("name").value_or("") == "alpha",
          "findOne returns string field");

    // Update through $set.
    Document filter{makeFilter("alpha")};
    bsoncxx::builder::basic::document updateB;
    bsoncxx::builder::basic::document setB;
    setB.append(bsoncxx::builder::basic::kvp("value", 43));
    updateB.append(bsoncxx::builder::basic::kvp("$set", setB.extract()));
    auto upd = adapter.updateOne(db, coll, filter, Document(updateB.extract()), UpdateOptions{});
    CHECK(upd.ok && upd.value->modifiedCount == 1, "updateOne modifies 1");

    auto one2 = adapter.findOne(db, coll, fo);
    CHECK(one2.ok && one2.value->getField<std::int32_t>("value").value_or(-1) == 43,
          "findOne sees the updated value");

    // Cleanup and disconnect.
    auto del = adapter.deleteOne(db, coll, filter, DeleteOptions{});
    CHECK(del.ok && del.value->deletedCount == 1, "deleteOne removes 1");

    // listCollections sees the scratch database created above.
    auto cols = adapter.listCollections(db);
    CHECK(cols.ok && !cols.value->empty(), "listCollections returns the scratch collection");
    CHECK(cols.ok && std::find(cols.value->begin(), cols.value->end(), "items") != cols.value->end(),
          "listCollections includes 'items'");

    // listIndexes: the default _id_ index must exist on the collection.
    auto idx = adapter.listIndexes(db, coll);
    CHECK(idx.ok && !idx.value->empty(), "listIndexes returns entries");
    CHECK(idx.ok && std::any_of(idx.value->begin(), idx.value->end(),
                                [](const IndexInfo& i) { return i.name == "_id_"; }),
          "listIndexes includes the default _id_ index");
    CHECK(idx.ok && idx.value->front().keys.view().begin() != idx.value->front().keys.view().end(),
          "index entry carries its key spec");

    adapter.disconnect();
    CHECK(!adapter.isConnected(), "disconnect");

    std::cout << (failures == 0 ? "ALL PASS" : "FAILURES: " + std::to_string(failures)) << "\n";
    return failures == 0 ? 0 : 1;
}
