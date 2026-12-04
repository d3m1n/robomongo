// Unit tests for the persistent logging core: LogSink (file write, rotation,
// concurrency, failure safety) and the Qt message relay (severity mapping,
// context metadata, recursion guard). QtCore-only, deliberately exercised
// WITHOUT a QApplication to prove logging works before the GUI stack exists.

#include "robomongo/core/utils/LogSink.h"

#include <gtest/gtest.h>

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QThread>

#include <atomic>
#include <fstream>
#include <thread>
#include <vector>

namespace
{
    // std::ifstream opens with shared-read access, so it can read while the
    // sink keeps its QFile handle open (a second QFile cannot).
    QString readAll(const QString &path)
    {
        std::ifstream stream(path.toStdWString(), std::ios::in | std::ios::binary);
        if (!stream)
            return QString();
        std::string content((std::istreambuf_iterator<char>(stream)),
                            std::istreambuf_iterator<char>());
        return QString::fromUtf8(content.data(), static_cast<int>(content.size()));
    }

    // Delivers one message through the installed relay machinery.
    void emitQtMessage(QtMsgType type, const QString &message)
    {
        QMessageLogContext context(__FILE__, __LINE__, Q_FUNC_INFO, nullptr);
        Robomongo::qtMessageRelayHandler(type, context, message);
    }
}

TEST(LogSink, WritesAndFormatsLines)
{
    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    const QString path = dir.path() + "/robomongo.log";

    Robomongo::LogSink sink(1024 * 1024);
    sink.open(path);
    ASSERT_TRUE(sink.isEnabled());

    sink.write("[2026-12-05 10:00:00.000] [INFO] [0x1] hello world");
    sink.write("second line");
    sink.close();

    const QString content = readAll(path);
    ASSERT_FALSE(content.isEmpty());
    EXPECT_TRUE(content.contains("hello world"));
    EXPECT_TRUE(content.contains("second line"));
    // write() terminates each line exactly once.
    EXPECT_EQ(2, content.count('\n'));
}

TEST(LogSink, RotationKeepsOneGeneration)
{
    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    const QString path = dir.path() + "/robomongo.log";

    // Tiny limit: every ~10-char line triggers rotation bookkeeping.
    Robomongo::LogSink sink(64);
    sink.open(path);
    ASSERT_TRUE(sink.isEnabled());

    for (int i = 0; i < 50; ++i)
        sink.write(QString("rotation test line %1").arg(i));
    sink.close();

    // One generation is preserved: the active file is near the limit and the
    // previous generation holds the tail of the pre-rotation content.
    QFileInfo current(path);
    QFileInfo previous(path + ".1");
    EXPECT_TRUE(current.exists());
    EXPECT_TRUE(previous.exists());
    EXPECT_LE(current.size(), 64 + 256);
    const QString previousContent = readAll(previous.filePath());
    EXPECT_FALSE(previousContent.isEmpty());
    EXPECT_TRUE(previousContent.contains("rotation test line"));
}

TEST(LogSink, ConcurrentWritesAreLineSafe)
{
    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    const QString path = dir.path() + "/robomongo.log";

    Robomongo::LogSink sink(64 * 1024 * 1024);
    sink.open(path);
    ASSERT_TRUE(sink.isEnabled());

    constexpr int kThreads = 8;
    constexpr int kLinesPerThread = 200;
    std::vector<std::thread> threads;
    for (int t = 0; t < kThreads; ++t) {
        threads.emplace_back([&sink, t] {
            for (int i = 0; i < kLinesPerThread; ++i)
                sink.write(QString("thread %1 line %2 with some padding text").arg(t).arg(i));
        });
    }
    for (auto &th : threads)
        th.join();
    sink.close();

    const QString content = readAll(path);
    EXPECT_EQ(kThreads * kLinesPerThread, content.count('\n'));
}

TEST(LogSink, OpenFailureDisablesSinkSafely)
{
    // A path whose parent directories do not exist cannot be opened.
    // (Self-contained: a missing subdirectory inside a valid temp dir is
    // machine-independent, unlike an assumption about drive letters.)
    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    Robomongo::LogSink sink(1024 * 1024);
    sink.open(dir.path() + "/missing-subdir/robomongo.log");
    EXPECT_FALSE(sink.isEnabled());

    // Writes must be a safe no-op, not a crash.
    sink.write("this must be silently dropped");
    EXPECT_FALSE(sink.isEnabled());
}

TEST(QtMessageRelay, RoutesSeveritiesAndContext)
{
    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    auto sink = std::make_shared<Robomongo::LogSink>(1024 * 1024);
    sink->open(dir.path() + "/robomongo.log");
    ASSERT_TRUE(sink->isEnabled());

    Robomongo::installQtMessageRelay(sink);

    emitQtMessage(QtDebugMsg, "relay debug message");
    emitQtMessage(QtInfoMsg, "relay info message");
    emitQtMessage(QtWarningMsg, "relay warning message");
    emitQtMessage(QtCriticalMsg, "relay critical message");
    sink->close();

    const QString content = readAll(dir.path() + "/robomongo.log");
    EXPECT_TRUE(content.contains("[DEBUG]"));
    EXPECT_TRUE(content.contains("[INFO]"));
    EXPECT_TRUE(content.contains("[WARN]"));
    EXPECT_TRUE(content.contains("[ERROR]"));
    EXPECT_TRUE(content.contains("relay debug message"));
    EXPECT_TRUE(content.contains("relay critical message"));
    // Source location metadata from QMessageLogContext is present.
    EXPECT_TRUE(content.contains("LogSink_test.cpp"));

    // Restore the default handler so later tests are unaffected.
    qInstallMessageHandler(nullptr);
}

TEST(QtMessageRelay, RecursionIsGuarded)
{
    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    auto sink = std::make_shared<Robomongo::LogSink>(1024 * 1024);
    sink->open(dir.path() + "/robomongo.log");

    Robomongo::installQtMessageRelay(sink);

    // Real nested delivery: the probe runs while the re-entrancy guard is
    // held, so its handler call hits the guard and must be dropped.
    Robomongo::setQtRelayProbe([] {
        QMessageLogContext nestedContext(__FILE__, __LINE__, Q_FUNC_INFO, nullptr);
        Robomongo::qtMessageRelayHandler(QtWarningMsg, nestedContext, "NESTED dropped message");
    });

    QMessageLogContext context(__FILE__, __LINE__, Q_FUNC_INFO, nullptr);
    Robomongo::qtMessageRelayHandler(QtWarningMsg, context, "outer probe message");

    Robomongo::setQtRelayProbe(nullptr);

    const QString content = readAll(dir.path() + "/robomongo.log");
    EXPECT_EQ(1, content.count("outer probe message"));
    EXPECT_EQ(0, content.count("NESTED dropped message"));

    qInstallMessageHandler(nullptr);
}

TEST(QtMessageRelay, CrossThreadMessagesAreNotDropped)
{
    // The re-entrancy guard is per-thread: same-thread recursion is dropped,
    // but a message delivered from ANOTHER thread while this thread holds the
    // guard must still be persisted (multi-threaded apps log concurrently).
    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    auto sink = std::make_shared<Robomongo::LogSink>(1024 * 1024);
    sink->open(dir.path() + "/robomongo.log");

    Robomongo::installQtMessageRelay(sink);

    std::atomic<bool> crossDone{false};
    Robomongo::setQtRelayProbe([&crossDone] {
        // CRITICAL: clear the probe first. This probe runs on the outer
        // thread while its guard is held; the nested cross-thread delivery
        // is NOT dropped (the guard is per-thread), so a still-installed
        // probe would spawn an unbounded thread chain.
        Robomongo::setQtRelayProbe(nullptr);
        std::thread cross([] {
            QMessageLogContext ctx(__FILE__, __LINE__, Q_FUNC_INFO, nullptr);
            Robomongo::qtMessageRelayHandler(QtInfoMsg, ctx, "CROSS THREAD MESSAGE PERSISTED");
        });
        cross.join();
        crossDone = true;
    });

    QMessageLogContext context(__FILE__, __LINE__, Q_FUNC_INFO, nullptr);
    Robomongo::qtMessageRelayHandler(QtWarningMsg, context, "outer guard message");

    Robomongo::setQtRelayProbe(nullptr);
    ASSERT_TRUE(crossDone);

    sink->close();
    const QString content = readAll(dir.path() + "/robomongo.log");
    EXPECT_EQ(1, content.count("outer guard message"));
    EXPECT_EQ(1, content.count("CROSS THREAD MESSAGE PERSISTED"));

    qInstallMessageHandler(nullptr);
}

// NOTE: the cross-thread behavior of the relay guard is covered by
// QtMessageRelay.CrossThreadMessagesAreNotDropped above.
TEST(QtMessageRelay, SinkOutlivesLoggerStyleOwner)
{
    // Mirrors Logger ownership: Logger destroyed before the process ends while
    // the relay keeps its shared_ptr - late Qt messages must still persist.
    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    const QString path = dir.path() + "/robomongo.log";

    {
        auto sink = std::make_shared<Robomongo::LogSink>(1024 * 1024);
        sink->open(path);
        Robomongo::installQtMessageRelay(sink);
        // shared_ptr `sink` goes out of scope here; the relay keeps it alive.
    }

    emitQtMessage(QtWarningMsg, "message after owner destruction");
    const QString content = readAll(path);
    EXPECT_TRUE(content.contains("message after owner destruction"));

    qInstallMessageHandler(nullptr);
}

TEST(QtMessageRelay, WorksWithoutQApplication)
{
    // This whole test binary intentionally creates no QApplication: the relay
    // and sink must function with QtCore alone (early startup diagnostics).
    QTemporaryDir dir;
    ASSERT_TRUE(dir.isValid());
    auto sink = std::make_shared<Robomongo::LogSink>(1024 * 1024);
    sink->open(dir.path() + "/robomongo.log");
    ASSERT_TRUE(sink->isEnabled());

    Robomongo::installQtMessageRelay(sink);
    emitQtMessage(QtCriticalMsg, "pre-QApplication startup failure");

    // Diagnostic split: does the sink itself write, vs the relay path?
    sink->write("DIRECT SINK PROBE");
    const QString content = readAll(dir.path() + "/robomongo.log");
    EXPECT_TRUE(content.contains("DIRECT SINK PROBE"));
    EXPECT_TRUE(content.contains("pre-QApplication startup failure"));
    EXPECT_TRUE(sink->isEnabled());

    qInstallMessageHandler(nullptr);
}
