// Smoke test for ShellAdapter against a real MongoDB server via mongosh IPC.
//
// Target:  mongodb://127.0.0.1:27142 (isolated dev container rmg-smoke-42)
// Purpose: validates createSession + execute over the NDJSON IPC bridge
//          (ADR-0001: mongosh integration) before MongoShell consumes it.
//          Also covers Phase 4 shell behaviors: cancellation (interrupt
//          preserves the session), error handling (fail-fast on process
//          death, clear startup errors) and startup behavior.
//
// Build: see build-scripts/build-shell-smoke.ps1

#include "ShellAdapter.h"

#include <QCoreApplication>
#include <chrono>
#include <cstdlib>
#include <iostream>

using namespace robomongo::adapters;

static int failures = 0;
#define CHECK(cond, name)                                                     \
    do {                                                                      \
        if (cond) { std::cout << "PASS " << name << "\n"; }                   \
        else { std::cout << "FAIL " << name << "\n"; ++failures; }            \
    } while (0)

// Measures wall-clock time of a lambda in milliseconds.
template <typename F>
static long long measureMs(F&& f) {
    auto start = std::chrono::steady_clock::now();
    f();
    auto end = std::chrono::steady_clock::now();
    return std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
}

static ShellConnectParams makeParams(const std::string& uri) {
    ShellConnectParams params;
    params.uri = uri;
    params.authDatabase = "admin";
    return params;
}

// Configures an adapter the same way the application does (node + mongosh.js).
// ROBO3T_MONGOSH_JS overrides the entry-script path (CI runners install the
// mongosh npm package somewhere else than the local dev layout).
static void configureDefault(ShellAdapter& adapter) {
    // QProcess needs a real executable: the "mongosh" on PATH is a node shim,
    // so launch node with the installed mongosh entry script instead.
    adapter.setMongoshPath("node");
    const char* overrideJs = std::getenv("ROBO3T_MONGOSH_JS");
    if (overrideJs && *overrideJs) {
        adapter.setMongoshArgs({ overrideJs });
    } else {
        adapter.setMongoshArgs({ "C:\\Program Files\\nodejs\\node_modules\\mongosh\\bin\\mongosh.js" });
    }
}

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);
    const std::string uri = (argc > 1) ? argv[1] : "mongodb://127.0.0.1:27142";

    ShellAdapter adapter;
    configureDefault(adapter);

    // ------------------------------------------------------------------
    // 1. Session lifecycle + basic execution (pre-existing behavior)
    // ------------------------------------------------------------------
    auto created = adapter.createSession(makeParams(uri));
    CHECK(created.ok, "createSession returns a session");
    if (!created.ok) {
        std::cout << "error: " << created.error << "\n";
        return 1;
    }
    const ShellSessionId id = *created.value;
    CHECK(adapter.activeSessionCount() == 1, "one active session");
    CHECK(adapter.isRunning(), "isRunning true after create");

    // Output capture (OUT frames routed through the callback)
    std::string capturedOutput;
    adapter.setOutputCallback([&capturedOutput](const ShellOutput& out) {
        capturedOutput += out.stdoutText;
    });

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

    // print() returns undefined; its completion value must not break execute,
    // and the printed text must arrive via the OUT-frame callback.
    auto rPrint = adapter.execute(id, "print('hello-bridge-out')", opts);
    CHECK(rPrint.ok, "print() executes (undefined completion value handled) ("
          + (rPrint.ok ? "ok" : rPrint.error) + ")");
    CHECK(rPrint.ok && capturedOutput.find("hello-bridge-out") != std::string::npos,
          "print() output captured via callback");

    auto h = adapter.getHistory(id);
    CHECK(h.ok && !h.value->empty(), "history is non-empty after executions");

    // ------------------------------------------------------------------
    // 2. Cancellation: interrupt() must preserve the session
    //    (bridge protocol: cancellationByProcessTermination — the adapter
    //     terminates the operation by killing the bridge process, then
    //     transparently restarts it for the SAME session)
    // ------------------------------------------------------------------
    {
        auto interrupted = adapter.interrupt(id);
        CHECK(interrupted.ok, "interrupt returns ok (" + (interrupted.ok ? std::string("ok") : interrupted.error) + ")");

        auto sessionAfter = adapter.getSession(id);
        CHECK(sessionAfter.ok, "session still registered after interrupt");

        CHECK(adapter.activeSessionCount() == 1, "still one active session after interrupt");

        auto rAfter = adapter.execute(id, "2 + 3", opts);
        CHECK(rAfter.ok && rAfter.value->value.find("5") != std::string::npos,
              "execute works after interrupt (" + (rAfter.ok ? rAfter.value->value : rAfter.error) + ")");

        auto hAfter = adapter.getHistory(id);
        CHECK(hAfter.ok && !hAfter.value->empty(), "history preserved across interrupt");
    }

    // ------------------------------------------------------------------
    // 3. killSession(): force-terminate removes the session
    // ------------------------------------------------------------------
    {
        auto killed = adapter.killSession(id);
        CHECK(killed.ok, "killSession returns ok");
        auto sessionAfter = adapter.getSession(id);
        CHECK(!sessionAfter.ok, "session removed after killSession");
        CHECK(adapter.activeSessionCount() == 0, "no active sessions after killSession");
        CHECK(!adapter.isRunning(), "isRunning false after killSession");
    }

    // ------------------------------------------------------------------
    // 4. Error handling: unknown session fails fast with clear error
    // ------------------------------------------------------------------
    {
        long long ms = measureMs([&] {
            auto r = adapter.execute(99999, "1", opts);
            CHECK(!r.ok && r.error.find("Session not found") != std::string::npos,
                  "execute on unknown session fails with clear error");
        });
        CHECK(ms < 2000, "unknown-session execute fails fast (" + std::to_string(ms) + " ms)");
    }

    // ------------------------------------------------------------------
    // 5. Error handling: process death fails fast (no full-timeout wait)
    //    mongosh exposes the Node global `process`; process.exit(1) kills
    //    the bridge mid-request. The adapter must report failure as soon
    //    as the process dies instead of waiting out the whole timeout.
    // ------------------------------------------------------------------
    {
        auto created2 = adapter.createSession(makeParams(uri));
        CHECK(created2.ok, "second createSession returns a session");
        if (created2.ok) {
            const ShellSessionId id2 = *created2.value;
            ShellExecuteOptions timeoutOpts = opts;
            timeoutOpts.timeout = std::chrono::milliseconds(20000);
            long long ms = 0;
            std::string err;
            ms = measureMs([&] {
                auto r = adapter.execute(id2, "process.exit(1)", timeoutOpts);
                if (!r.ok) err = r.error;
            });
            CHECK(ms < 15000,
                  "process death fails fast (" + std::to_string(ms) + " ms): " + err);
            CHECK(!err.empty() && err.find("exit") != std::string::npos,
                  "process-death error mentions exit (" + err + ")");

            // The dead session must be cleanable without hanging.
            auto closed = adapter.closeSession(id2);
            CHECK(closed.ok, "closeSession on dead process returns ok");
            CHECK(adapter.activeSessionCount() == 0, "no sessions after closing dead process");
        }
    }

    // ------------------------------------------------------------------
    // 6. Startup behavior: bad mongosh executable fails fast, clear error
    // ------------------------------------------------------------------
    {
        ShellAdapter badAdapter;
        badAdapter.setMongoshPath("definitely-not-a-real-executable-xyz");
        long long ms = 0;
        std::string err;
        ms = measureMs([&] {
            auto r = badAdapter.createSession(makeParams(uri));
            if (!r.ok) err = r.error;
        });
        CHECK(!err.empty() && err.find("Failed to start") != std::string::npos,
              "bad executable startup error is clear (" + err + ")");
        CHECK(ms < 15000, "bad executable fails fast (" + std::to_string(ms) + " ms)");
    }

    // ------------------------------------------------------------------
    // 7. Startup behavior: unreachable server must not produce a working
    //    session (mongosh exits when the initial connection fails), and
    //    the failure must carry a non-empty diagnostic.
    // ------------------------------------------------------------------
    {
        ShellAdapter downAdapter;
        configureDefault(downAdapter);
        std::string err;
        auto r = downAdapter.createSession(makeParams("mongodb://127.0.0.1:1"));
        if (!r.ok) err = r.error;
        CHECK(!r.ok, "createSession to unreachable server fails");
        CHECK(!err.empty(), "unreachable-server error is non-empty (" + err + ")");
    }

    std::cout << (failures == 0 ? "ALL PASS" : "FAILURES: " + std::to_string(failures)) << "\n";
    return failures == 0 ? 0 : 1;
}
