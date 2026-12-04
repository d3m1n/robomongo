#include <QApplication>
#include <QDesktopWidget>

#include <locale.h>

#ifdef Q_OS_WIN
#include <windows.h>
#include <cstdio>
#endif

// Header "mongo/util/net/sock" is needed for mongo::enableIPv6()
// Header "mongo/platform/basic" is required by "sock.h" under Windows
#include <mongo/platform/basic.h>
#include <mongo/util/net/socket_utils.h>
#include <mongo/base/initializer.h>
#include <mongo/util/net/ssl_options.h>
#include <mongo/db/service_context.h>
#include <mongo/transport/transport_layer_asio.h>
#include <mongo/shell/shell_options.h>
#include <mongo/db/storage/storage_engine_init.h>

#include "robomongo/core/AppRegistry.h"
#include "robomongo/core/settings/SettingsManager.h"
#include "robomongo/core/utils/Logger.h"
#include "robomongo/gui/MainWindow.h"
#include "robomongo/gui/AppStyle.h"
#include "robomongo/gui/dialogs/EulaDialog.h"
#include "robomongo/ssh/ssh.h"
#include "robomongo/utils/RoboCrypt.h"

namespace
{
#ifdef Q_OS_WIN
    // Best-effort console attachment: when launched from an existing terminal,
    // AttachConsole makes printf/stderr/std::cout (SSH log core, debugLog)
    // visible there. Never creates a window for normal GUI launches and never
    // fails startup.
    void attachParentConsole()
    {
        if (!AttachConsole(ATTACH_PARENT_PROCESS))
            return;

        // Redirect the C runtime streams to the attached console. Errors are
        // deliberately ignored: diagnostics must not break startup.
        if (freopen("CONOUT$", "w", stdout) == nullptr)
            return;
        freopen("CONOUT$", "w", stderr);
        SetConsoleOutputCP(CP_UTF8);
    }
#endif

    // Minimal scan for "--debug" (Qt owns the remaining argv handling).
    bool hasDebugArgument(int argc, char *argv[])
    {
        for (int i = 1; i < argc; ++i) {
            if (qstrcmp(argv[i], "--debug") == 0)
                return true;
        }
        return false;
    }
}

int main(int argc, char *argv[], char** envp)
{
#ifdef Q_OS_WIN
    attachParentConsole();
#endif

    // Install the persistent logging backend + Qt message relay as early as
    // possible: everything below (and any later qWarning/qCritical) is then
    // written to %TEMP%/robomongo.log and OutputDebugString, even if the GUI
    // is never created. The relay is QtCore-only and safe before QApplication
    // (see docs/Logging-Implementation-Progress.md, initialization audit).
    Robomongo::Logger::instance().installQtMessageRelay();
    const bool debugSession = hasDebugArgument(argc, argv);
    Robomongo::LOG_MSG(QString("Robo 3T starting (version %1)%2")
        .arg(PROJECT_VERSION)
        .arg(debugSession ? " [--debug session]" : ""), mongo::logger::LogSeverity::Info());

    if (rbm_ssh_init()) {
        Robomongo::LOG_MSG("SSH subsystem initialization failed", mongo::logger::LogSeverity::Error());
        return 1;
    }
    Robomongo::LOG_MSG("SSH subsystem initialized", mongo::logger::LogSeverity::Info());
    // Please check, do we really need envp for other OSes?
#ifdef Q_OS_WIN
    envp = NULL;
#endif

    // Startup failures below used to terminate silently (uncaught exceptions or
    // uassert aborts). Every step is now wrapped so the persistent log carries
    // the failure before the process exits with a non-zero code.
    try {
        // Support for IPv6 is disabled by default. Enable it.
        mongo::enableIPv6(true);

        // Perform SSL-enabled mongo initialization
        mongo::sslGlobalParams.sslMode.store(mongo::SSLParams::SSLMode_allowSSL);

        // Initialization routine for MongoDB shell
        mongo::runGlobalInitializersOrDie(argc, argv, envp);
        mongo::setGlobalServiceContext(mongo::ServiceContext::make());
        // Todo from mongo repo: This should use a TransportLayerManager or TransportLayerFactory
        auto serviceContext = mongo::getGlobalServiceContext();
        mongo::transport::TransportLayerASIO::Options opts;
        // When true, it breaks connection to localhost, github #1757
        opts.enableIPv6 = mongo::shellGlobalParams.enableIPv6;
        opts.mode = mongo::transport::TransportLayerASIO::Options::kEgress;
        serviceContext->setTransportLayer(
            std::make_unique<mongo::transport::TransportLayerASIO>(opts, nullptr)
        );
        // Typed getter (the non-template overload caused a startup AV; see
        // service_context.h) - setup()/start() are safe no-op stubs here.
        auto tlPtr = serviceContext->getTransportLayer<mongo::transport::TransportLayerASIO>();
        uassertStatusOK(tlPtr->setup());
        uassertStatusOK(tlPtr->start());
        Robomongo::LOG_MSG("MongoDB transport layer started", mongo::logger::LogSeverity::Info());
    } catch (const std::exception &ex) {
        Robomongo::LOG_MSG(QString("Startup failed during MongoDB/transport initialization: %1")
            .arg(ex.what()), mongo::logger::LogSeverity::Error());
        rbm_ssh_cleanup();
        return 1;
    } catch (...) {
        Robomongo::LOG_MSG("Startup failed during MongoDB/transport initialization (unknown error)",
            mongo::logger::LogSeverity::Error());
        rbm_ssh_cleanup();
        return 1;
    }

    // Cross Platform High DPI support - Qt 5.7
    QApplication::setAttribute(Qt::AA_EnableHighDpiScaling);

    // Initialize Qt application
    QApplication app(argc, argv);

    // On Unix/Linux Qt is configured to use the system locale settings by default.
    // This can cause a conflict when using POSIX functions, for instance, when
    // converting between data types such as floats and strings, since the notation
    // may differ between locales. To get around this problem, call the POSIX
    // function setlocale(LC_NUMERIC, "C") right after initializing QApplication or
    // QCoreApplication to reset the locale that is used for number formatting to "C"-locale.
    // (http://doc.qt.io/qt-5/qcoreapplication.html#locale-settings)
    setlocale(LC_NUMERIC, "C");

#ifdef Q_OS_MAC
    app.setAttribute(Qt::AA_UseHighDpiPixmaps);
#endif

    auto const& settings { Robomongo::AppRegistry::instance().settingsManager() };
    if (debugSession) {
        // Session-only override: never persisted (see SettingsManager).
        settings->setDebugModeForSession(true);
        Robomongo::LOG_MSG("Debug mode enabled for this session (--debug)", mongo::logger::LogSeverity::Info());
    }

    try {
        // EULA License Agreement
        if (!settings->acceptedEulaVersions().contains(PROJECT_VERSION)) {
            bool const showFormPage { settings->programExitedNormally() && !settings->disableHttpsFeatures() };
            Robomongo::EulaDialog eulaDialog(showFormPage);
            settings->setProgramExitedNormally(false);
            settings->save();
            int const result = eulaDialog.exec();
            settings->setProgramExitedNormally(true);
            settings->save();
            if (QDialog::Rejected == result) {
                rbm_ssh_cleanup();
                return 1;
            }
            // EULA accepted
            settings->addAcceptedEulaVersion(PROJECT_VERSION);
            settings->save();
        }

        // Init GUI style
        Robomongo::AppStyleUtils::initStyle();

        // To be set true at normal program exit
        settings->setProgramExitedNormally(false);
        settings->save();

        // Application main window
        Robomongo::MainWindow mainWindow;
        mainWindow.show();

        for(auto const& msgAndSeverity : Robomongo::RoboCrypt::roboCryptLogs())
            Robomongo::LOG_MSG(msgAndSeverity.first, msgAndSeverity.second);

        if (debugSession)
            mainWindow.showLogsPanel();

        Robomongo::LOG_MSG("Startup complete", mongo::logger::LogSeverity::Info());

        int rc = app.exec();
        rbm_ssh_cleanup();
        return rc;
    } catch (const std::exception &ex) {
        Robomongo::LOG_MSG(QString("Startup failed: %1").arg(ex.what()), mongo::logger::LogSeverity::Error());
        rbm_ssh_cleanup();
        return 1;
    } catch (...) {
        Robomongo::LOG_MSG("Startup failed (unknown error)", mongo::logger::LogSeverity::Error());
        rbm_ssh_cleanup();
        return 1;
    }
}
