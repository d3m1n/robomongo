// Smoke test for ShellAdapter against a real MongoDB server via mongosh IPC.
//
// Target:  mongodb://127.0.0.1:27142 (isolated dev container rmg-smoke-42)
// Purpose: validates createSession + execute over the NDJSON IPC bridge
//          (ADR-0001: mongosh integration) before MongoShell consumes it.
//
// Build: see build-scripts/build-shell-smoke.ps1

#include "ShellAdapter.h"

#include <QCoreApplication>
#include <iostream>

using namespace robomongo::adapters;

static int failures = 0;
#define CHECK(cond, name)                                                     \
    do {                                                                      \
        if (cond) { std::cout << "PASS " << name << "\n"; }                   \
        else { std::cout << "FAIL " << name << "\n"; ++failures; }            \
    } while (0)

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);
    const std::string uri = (argc > 1) ? argv[1] : "mongodb://127.0.0.1:27142";

    ShellAdapter adapter;
    // QProcess needs a real executable: the "mongosh" on PATH is a node shim,
    // so launch node with the installed mongosh entry script instead.
    adapter.setMongoshPath("node");
    adapter.setMongoshArgs({ "C:\\Program Files\\nodejs\\node_modules\\mongosh\\bin\\mongosh.js" });

    ShellConnectParams params;
    params.uri = uri;
    params.authDatabase = "admin";

    auto created = adapter.createSession(params);
    CHECK(created.ok, "createSession returns a session");
    if (!created.ok) {
        std::cout << "error: " << created.error << "\n";
        return 1;
    }
    const ShellSessionId id = *created.value;
    CHECK(adapter.activeSessionCount() == 1, "one active session");
    CHECK(adapter.isRunning(), "isRunning true after create");

    ShellExecuteOptions opts;
    opts.mode = ShellExecuteOptions::Mode::Expression;

    auto r1 = adapter.execute(id, "1 + 1", opts);
    CHECK(r1.ok, "execute 1+1 returns ok");
    CHECK(r1.ok && r1.value->value.find("2") != std::string::npos,
          "1+1 evaluates to 2 (" + (r1.ok ? r1.value->value : "err") + ")");

    auto r2 = adapter.execute(id, "db.version()", opts);
    CHECK(r2.ok && !r2.value->value.empty(),
          "db.version() returns a version (" + (r2.ok ? r2.value->value : "err") + ")");

    // Insert + count in expression mode (mongosh awaits shell-api promises automatically)
    auto r3 = adapter.execute(id, "db.getSiblingDB('robo3t_shell_smoke').items.insertOne({n:1})", opts);
    CHECK(r3.ok, "insertOne executes");

    auto r4 = adapter.execute(id, "db.getSiblingDB('robo3t_shell_smoke').items.countDocuments({})", opts);
    CHECK(r4.ok && r4.value->value.find("1") != std::string::npos,
          "countDocuments returns 1 (" + (r4.ok ? r4.value->value : "err") + ")");

    auto r5 = adapter.execute(id, "db.getSiblingDB('robo3t_shell_smoke').dropDatabase(); 'ok'", opts);
    CHECK(r5.ok, "dropDatabase executes");

    auto h = adapter.getHistory(id);
    CHECK(h.ok && !h.value->empty(), "history is non-empty after executions");

    auto closed = adapter.closeSession(id);
    CHECK(closed.ok, "closeSession returns ok");
    CHECK(adapter.activeSessionCount() == 0, "no active sessions after close");

    std::cout << (failures == 0 ? "ALL PASS" : "FAILURES: " + std::to_string(failures)) << "\n";
    return failures == 0 ? 0 : 1;
}