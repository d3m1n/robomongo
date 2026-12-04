# src/robomongo/CMakeLists.txt
# Modernized Robo 3T build configuration

# Automatically generate code for Qt moc, uic and rcc files
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# ============================================================================
# Branding definitions are provided by cmake/BrandConfig.cmake, included at
# the top level before this directory is added. Do not re-include it here.
# ============================================================================

# ============================================================================
# Sources - organized by architectural layer
# ============================================================================

# Domain layer (pure business logic, no Qt)
set(DOMAIN_SOURCES
    core/domain/MongoNamespace.cpp
    core/domain/MongoFunction.cpp
    core/domain/MongoUtils.cpp
    core/domain/MongoCollection.cpp
    core/domain/MongoCollectionInfo.cpp
    core/domain/MongoQueryInfo.cpp
    core/domain/CursorPosition.cpp
    core/domain/ScriptInfo.cpp
    core/domain/MongoDocument.cpp
    core/domain/MongoServer.cpp
    core/domain/MongoDatabase.cpp
    core/domain/App.cpp
    core/domain/Notifier.cpp
    core/domain/MongoNamespace.cpp
)

# Settings layer
set(SETTINGS_SOURCES
    core/settings/ConnectionSettings.cpp
    core/settings/CredentialSettings.cpp
    core/settings/SettingsManager.cpp
    core/settings/SshSettings.cpp
    core/settings/SslSettings.cpp
    core/settings/ReplicaSetSettings.cpp
)

# Core infrastructure
set(CORE_SOURCES
    core/utils/QtUtils.cpp
    core/utils/StdUtils.cpp
    core/utils/Logger.cpp
    core/utils/LogSink.cpp
    core/utils/BsonUtils.cpp
    core/bson_compat/bson_compat.cpp
    core/bson_compat/scripting_engine_shim.cpp
    core/bson_compat/shell_utils.cpp
    utils/StringOperations.cpp
    utils/common.cpp
    core/HexUtils.cpp
    core/Event.cpp
    core/Enums.cpp
    core/EventError.cpp
    core/EventBusSubscriber.cpp
    core/EventBusDispatcher.cpp
    core/EventWrapper.cpp
    core/EventBus.cpp
    core/KeyboardManager.cpp
    core/AppRegistry.cpp
    core/events/MongoEventsInfo.cpp
    core/events/MongoEvents.cpp
)

# GUI layer
set(GUI_SOURCES
    gui/AppStyle.cpp
    gui/GuiRegistry.cpp
    gui/MainWindow.cpp
    gui/widgets/LogWidget.cpp
    gui/utils/ComboBoxUtils.cpp
    gui/utils/DialogUtils.cpp
    gui/editors/PlainJavaScriptEditor.cpp
    gui/editors/JSLexer.cpp
    gui/editors/FindFrame.cpp
    gui/widgets/workarea/IndicatorLabel.cpp
    gui/widgets/workarea/WorkAreaTabBar.cpp
    gui/widgets/workarea/WorkAreaTabWidget.cpp
    gui/widgets/workarea/WelcomeTab.cpp
    gui/widgets/workarea/OutputItemContentWidget.cpp
    gui/widgets/workarea/OutputItemHeaderWidget.cpp
    gui/widgets/workarea/OutputWidget.cpp
    gui/widgets/workarea/PagingWidget.cpp
    gui/widgets/workarea/ProgressBarPopup.cpp
    gui/widgets/workarea/QueryWidget.cpp
    gui/widgets/workarea/ScriptWidget.cpp
    gui/widgets/workarea/BsonTableModel.cpp
    gui/widgets/workarea/BsonTableView.cpp
    gui/widgets/workarea/BsonTreeItem.cpp
    gui/widgets/workarea/BsonTreeModel.cpp
    gui/widgets/workarea/BsonTreeView.cpp
    gui/widgets/workarea/CollectionStatsTreeItem.cpp
    gui/widgets/workarea/CollectionStatsTreeWidget.cpp
    gui/widgets/workarea/JsonPrepareThread.cpp
    gui/widgets/explorer/ExplorerWidget.cpp
    gui/widgets/explorer/ExplorerTreeWidget.cpp
    gui/widgets/explorer/ExplorerTreeItem.cpp
    gui/widgets/explorer/ExplorerServerTreeItem.cpp
    gui/widgets/explorer/ExplorerDatabaseTreeItem.cpp
    gui/widgets/explorer/ExplorerDatabaseCategoryTreeItem.cpp
    gui/widgets/explorer/ExplorerCollectionTreeItem.cpp
    gui/widgets/explorer/ExplorerCollectionIndexesDir.cpp
    gui/widgets/explorer/ExplorerCollectionIndexItem.cpp
    gui/widgets/explorer/ExplorerReplicaSetFolderItem.cpp
    gui/widgets/explorer/ExplorerReplicaSetTreeItem.cpp
    gui/widgets/explorer/ExplorerUserTreeItem.cpp
    gui/widgets/explorer/ExplorerFunctionTreeItem.cpp
    gui/widgets/explorer/AddEditIndexDialog.cpp
    gui/dialogs/AboutDialog.cpp
    gui/dialogs/EulaDialog.cpp
    gui/dialogs/ConnectionDialog.cpp
    gui/dialogs/ConnectionBasicTab.cpp
    gui/dialogs/ConnectionAuthTab.cpp
    gui/dialogs/ConnectionAdvancedTab.cpp
    gui/dialogs/SSHTunnelTab.cpp
    gui/dialogs/SSLTab.cpp
    gui/dialogs/ConnectionDiagnosticDialog.cpp
    gui/dialogs/PreferencesDialog.cpp
    gui/dialogs/ConnectionsDialog.cpp
    gui/dialogs/ExportDialog.cpp
    gui/dialogs/CreateDatabaseDialog.cpp
    gui/dialogs/CreateCollectionDialog.cpp
    gui/dialogs/CreateUserDialog.cpp
    gui/dialogs/CopyCollectionDialog.cpp
    gui/dialogs/ChangeShellTimeoutDialog.cpp
    gui/dialogs/DocumentTextEditor.cpp
    gui/dialogs/FunctionTextEditor.cpp
)

# Resources
set(RESOURCES
    resources/robo.qrc
    gui/resources/gui.qrc
)

# ============================================================================
# Legacy sources (to be replaced in Phase 3/4)
# ============================================================================
set(LEGACY_SOURCES
    # These will be removed when adapters are fully integrated
    core/engine/ScriptEngine.cpp
    core/mongodb/MongoClient.cpp
    core/mongodb/MongoWorker.cpp
    core/mongodb/ReplicaSet.cpp
    core/mongodb/SshTunnelWorker.cpp
    core/domain/MongoShell.cpp
    shell/bson/json.cpp
    shell/db/ptimeutil.cpp
    utils/SimpleCrypt.cpp
    utils/RoboCrypt.cpp
    gui/dialogs/SSHTunnelTab.cpp
    gui/dialogs/SSLTab.cpp
    gui/widgets/workarea/ScriptWidget.cpp
    gui/widgets/workarea/QueryWidget.cpp
)

# ============================================================================
# Modern adapter sources
# ============================================================================
set(MODERN_SOURCES
    core/adapters/MongoAdapter.cpp
    core/adapters/DpapiCredentialStore.cpp
    core/adapters/ShellAdapter.cpp
)

# ============================================================================
# All sources
# ============================================================================
set(SOURCES
    ${DOMAIN_SOURCES}
    ${SETTINGS_SOURCES}
    ${CORE_SOURCES}
    ${GUI_SOURCES}
    ${LEGACY_SOURCES}
    ${RESOURCES}
)

# ============================================================================
# Robomongo target
# ============================================================================
add_executable(${PRODUCT_EXECUTABLE_NAME} MACOSX_BUNDLE WIN32 app/main.cpp ${SOURCES})

# Qt5 modules (5.15 LTS via vcpkg)
# QtWebEngine is optional - only available if ATL is installed
if (TARGET Qt5::WebEngineWidgets)
    set(HAVE_WEBENGINE 1)
    set(WebEngineWidgets Qt5::WebEngineWidgets)
else()
    set(HAVE_WEBENGINE 0)
    set(WebEngineWidgets)
endif()

if (HAVE_WEBENGINE)
    target_compile_definitions(${PRODUCT_EXECUTABLE_NAME} PRIVATE HAVE_WEBENGINE=1)
endif()

target_link_libraries(${PRODUCT_EXECUTABLE_NAME}
    PRIVATE
        robomongo_adapters          # Modern adapters library
        ssh                         # SSH tunnel helper (legacy, to be replaced)
        mongo::mongocxx_shared      # Modern MongoDB driver
        mongo::bsoncxx_shared       # BSON library
        OpenSSL::SSL
        OpenSSL::Crypto
        libssh2::libssh2_shared      # SSH (to be replaced by adapter)
        fmt::fmt
        nlohmann_json::nlohmann_json
        qscintilla
        Threads::Threads
)

# Platform-specific settings
if(SYSTEM_WINDOWS)
    # Windows resource file
    set(windows_icon "${CMAKE_SOURCE_DIR}/install/windows/robomongo.ico")
    configure_file(
        "${CMAKE_SOURCE_DIR}/install/windows/winres.rc.in"
        "${CMAKE_BINARY_DIR}/winres.rc")
    target_sources(${PRODUCT_EXECUTABLE_NAME} PRIVATE "${CMAKE_BINARY_DIR}/winres.rc")

    set_target_properties(${PRODUCT_EXECUTABLE_NAME} PROPERTIES
        OUTPUT_NAME "${PRODUCT_EXECUTABLE_NAME}"
        COMPILE_FLAGS "/wd4477 /wd4291 /wd4251 /wd4275"
        LINK_FLAGS_DEBUG "/SUBSYSTEM:CONSOLE"
    )

    target_link_libraries(${PRODUCT_EXECUTABLE_NAME} PRIVATE Qt5::WinMain)

elseif(APPLE)
    string(TIMESTAMP CURRENT_YEAR "%Y")
    set_target_properties(${PRODUCT_EXECUTABLE_NAME} PROPERTIES
        INSTALL_RPATH "@executable_path/../Frameworks"
        OUTPUT_NAME "${PRODUCT_DISPLAY_NAME}"
        MACOSX_BUNDLE_INFO_PLIST "${CMAKE_SOURCE_DIR}/install/macosx/Info.plist.in"
        MACOSX_BUNDLE_BUNDLE_NAME "${PRODUCT_DISPLAY_NAME}"
        MACOSX_BUNDLE_GUI_IDENTIFIER "${PRODUCT_APP_ID}"
        MACOSX_BUNDLE_INFO_STRING "${PRODUCT_DISPLAY_NAME} ${PROJECT_VERSION}. Copyright ${PRODUCT_PUBLISHER}, 2014 - ${CURRENT_YEAR}"
        MACOSX_BUNDLE_SHORT_VERSION "${PROJECT_VERSION}"
        MACOSX_BUNDLE_LONG_VERSION "${PROJECT_VERSION}"
        MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
        MACOSX_BUNDLE_COPYRIGHT "Copyright ${PRODUCT_PUBLISHER}, 2014 - ${CURRENT_YEAR}"
        MACOSX_BUNDLE_ICON_FILE "robomongo")

elseif(SYSTEM_LINUX)
    set_target_properties(${PRODUCT_EXECUTABLE_NAME} PROPERTIES
        INSTALL_RPATH "\$ORIGIN/../lib"
        OUTPUT_NAME "${PRODUCT_EXECUTABLE_NAME}")
endif()

# Copy mongosh bridge script to the robo3t executable directory for ShellAdapter
add_custom_command(
    TARGET ${PRODUCT_EXECUTABLE_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:${PRODUCT_EXECUTABLE_NAME}>/bridge
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_SOURCE_DIR}/poc/mongosh-ipc/bridge/bridge.js
        $<TARGET_FILE_DIR:${PRODUCT_EXECUTABLE_NAME}>/bridge/bridge.js
    COMMENT "Copy mongosh IPC bridge script to robo3t exe dir"
)

# ============================================================================
# Compile definitions (injected branding)
# ============================================================================
target_compile_definitions(${PRODUCT_EXECUTABLE_NAME} PRIVATE
    BUILDING_ROBO
    PROJECT_NAME="${PROJECT_NAME}"
    PROJECT_NAME_TITLE="${PRODUCT_DISPLAY_NAME}"
    PROJECT_COPYRIGHT="Copyright ${PRODUCT_PUBLISHER}, 2014 - ${CURRENT_YEAR}"
    PROJECT_DOMAIN="robomongo.org"
    PROJECT_COMPANYNAME="${PRODUCT_PUBLISHER}"
    PROJECT_COMPANYNAME_DOMAIN="robomongo.org"
    PROJECT_GITHUB_FORK="${PRODUCT_URL}"
    PROJECT_GITHUB_ISSUES="${PRODUCT_URL}/issues"
    PROJECT_VERSION="${PROJECT_VERSION}"
    PROJECT_VERSION_SHORT="${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}"
    BUILD_NUMBER="${BUILD_NUMBER}"
    PROJECT_NAME_LOWERCASE="robo3t"
    PROJECT_QT_VERSION="${Qt5Core_VERSION}"
    MONGODB_VERSION="4.2+"  # Minimum supported
    OPENSSL_VERSION="${OPENSSL_VERSION}"
    LIBSSH2_VERSION="${LIBSSH2_VERSION}"
    QJSON_VERSION=""
    QSCINTILLA_VERSION_STR="${QSCINTILLA_VERSION}"
    GOOGLE_TEST_VERSION="${GOOGLE_TEST_VERSION}"
    ESPRIMA_VERSION=""
    PRODUCT_DISPLAY_NAME="${PRODUCT_DISPLAY_NAME}"
    PRODUCT_EXECUTABLE_NAME="${PRODUCT_EXECUTABLE_NAME}"
    PRODUCT_APP_ID="${PRODUCT_APP_ID}"
    PRODUCT_INSTALLER_NAME="${PRODUCT_INSTALLER_NAME}"
    PRODUCT_PUBLISHER="${PRODUCT_PUBLISHER}"
    PRODUCT_URL="${PRODUCT_URL}"
    PRODUCT_UPDATE_URL="${PRODUCT_UPDATE_URL}"
    PRODUCT_ICON_RESOURCE="${PRODUCT_ICON_RESOURCE}"
)

# Windows-specific
if(SYSTEM_WINDOWS)
    set_target_properties(${PRODUCT_EXECUTABLE_NAME} PROPERTIES
        OUTPUT_NAME "${PRODUCT_EXECUTABLE_NAME}"
        COMPILE_FLAGS "/wd4477 /wd4291 /wd4251 /wd4275 /wd4800"
        LINK_FLAGS_DEBUG "/SUBSYSTEM:CONSOLE"
    )
    target_link_libraries(${PRODUCT_EXECUTABLE_NAME} PRIVATE Qt5::WinMain)
    target_sources(${PRODUCT_EXECUTABLE_NAME} PRIVATE "${CMAKE_BINARY_DIR}/winres.rc")
endif()

if(APPLE)
    string(TIMESTAMP CURRENT_YEAR "%Y")
    set_target_properties(${PRODUCT_EXECUTABLE_NAME} PROPERTIES
        INSTALL_RPATH "@executable_path/../Frameworks"
        OUTPUT_NAME "${PRODUCT_DISPLAY_NAME}"
        MACOSX_BUNDLE_INFO_PLIST "${CMAKE_SOURCE_DIR}/install/macosx/Info.plist.in"
        MACOSX_BUNDLE_INFO_STRING "${PRODUCT_DISPLAY_NAME} ${PROJECT_VERSION}. Copyright ${PRODUCT_PUBLISHER}, 2014 - ${CURRENT_YEAR}"
        MACOSX_BUNDLE_SHORT_VERSION "${PROJECT_VERSION}"
        MACOSX_BUNDLE_LONG_VERSION "${PROJECT_VERSION}"
        MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
        MACOSX_BUNDLE_COPYRIGHT "Copyright ${PRODUCT_PUBLISHER}, 2014 - ${CURRENT_YEAR}"
        MACOSX_BUNDLE_ICON_FILE "robomongo")
endif()

if(SYSTEM_LINUX)
    set_target_properties(${PRODUCT_EXECUTABLE_NAME} PROPERTIES
        INSTALL_RPATH "\$ORIGIN/../lib"
        OUTPUT_NAME "${PRODUCT_EXECUTABLE_NAME}")
endif()

# ============================================================================
# Include directories
# ============================================================================
target_include_directories(${PRODUCT_EXECUTABLE_NAME} PRIVATE
    ${CMAKE_HOME_DIRECTORY}/src
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/core
    ${CMAKE_CURRENT_SOURCE_DIR}/core/bson_compat
    ${CMAKE_CURRENT_SOURCE_DIR}/gui
    ${CMAKE_SOURCE_DIR}/src/robomongo/core/adapters
)

# ============================================================================
# Link libraries
# ============================================================================
target_link_libraries(${PRODUCT_EXECUTABLE_NAME} PRIVATE
    Qt5::Widgets
    Qt5::Network
    Qt5::Xml
    Qt5::Svg
    ${WebEngineWidgets}
    robomongo_adapters
    ssh
    mongo::mongocxx_shared
    mongo::bsoncxx_shared
    OpenSSL::SSL
    OpenSSL::Crypto
    libssh2::libssh2_shared
    qjson
    fmt::fmt
    nlohmann_json::nlohmann_json
    Threads::Threads
)

# Windows-specific
if(SYSTEM_WINDOWS)
    target_link_libraries(${PRODUCT_EXECUTABLE_NAME} PRIVATE Qt5::WinMain)
    target_sources(${PRODUCT_EXECUTABLE_NAME} PRIVATE "${CMAKE_BINARY_DIR}/winres.rc")
    set_target_properties(${PRODUCT_EXECUTABLE_NAME} PROPERTIES
        OUTPUT_NAME "${PRODUCT_EXECUTABLE_NAME}"
        COMPILE_FLAGS "/wd4477 /wd4291 /wd4251 /wd4275 /wd4800 /wd4702 /wd4820"
        LINK_FLAGS_DEBUG "/SUBSYSTEM:CONSOLE"
    )
endif()

# macOS bundle
if(APPLE)
    string(TIMESTAMP CURRENT_YEAR "%Y")
    set_target_properties(${PRODUCT_EXECUTABLE_NAME} PROPERTIES
        INSTALL_RPATH "@executable_path/../Frameworks"
        OUTPUT_NAME "${PRODUCT_DISPLAY_NAME}"
        MACOSX_BUNDLE_INFO_PLIST "${CMAKE_SOURCE_DIR}/install/macosx/Info.plist.in"
        MACOSX_BUNDLE_BUNDLE_NAME "${PRODUCT_DISPLAY_NAME}"
        MACOSX_BUNDLE_GUI_IDENTIFIER "${PRODUCT_APP_ID}"
        MACOSX_BUNDLE_INFO_STRING "${PRODUCT_DISPLAY_NAME} ${PROJECT_VERSION}. Copyright ${PRODUCT_PUBLISHER}, 2014 - ${CURRENT_YEAR}"
        MACOSX_BUNDLE_SHORT_VERSION "${PROJECT_VERSION}"
        MACOSX_BUNDLE_LONG_VERSION "${PROJECT_VERSION}"
        MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
        MACOSX_BUNDLE_COPYRIGHT "Copyright ${PRODUCT_PUBLISHER}, 2014 - ${CURRENT_YEAR}"
        MACOSX_BUNDLE_ICON_FILE "robomongo")
endif()

if(SYSTEM_LINUX)
    set_target_properties(${PRODUCT_EXECUTABLE_NAME} PROPERTIES
        INSTALL_RPATH "\$ORIGIN/../lib"
        OUTPUT_NAME "${PRODUCT_EXECUTABLE_NAME}")
endif()

# ============================================================================
# Install
# ============================================================================
include(RobomongoInstallQt)
include(RobomongoInstall)

# ============================================================================
# Legacy test targets - removed (replaced by src/robomongo-unit-tests)
# ============================================================================

# ============================================================================
# Build number (git hash)
# ============================================================================
find_package(Git)
if(GIT_FOUND)
    execute_process(
        COMMAND ${GIT_EXECUTABLE} rev-parse --short HEAD
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        OUTPUT_VARIABLE BUILD_NUMBER
        OUTPUT_STRIP_TRAILING_WHITESPACE
    )
else()
    message(FATAL_ERROR "Unable to find Git")
    set(BUILD_NUMBER 0)
endif()

if(BUILD_NUMBER STREQUAL "")
    message(FATAL_ERROR "Failed to get BUILD_NUMBER")
endif()

set(BUILD_NUMBER ${BUILD_NUMBER} CACHE INTERNAL "")

# ============================================================================
# CPack packaging configuration
# ============================================================================
# NOTE: only real CPack variables are set here. Earlier revisions used
# invented CPACK_* names (CPACK_NSIS_SCRIPT with an .iss InnoSetup file,
# CPACK_ZIP_*, CPACK_NSIS_EXTRA_ARGS, ...) which CPack silently ignores, and
# CPACK_PACKAGING_INSTALL_PREFIX "C:\\" whose trailing backslash escaped the
# closing quote when CPack re-serialized CPackConfig.cmake, making the config
# unparseable ("Problem reading CPack config file") - CPack never produced a
# package with that configuration. See agent-docs/EXECUTION-LOG.md.
set(CPACK_PROJECT_NAME ${PRODUCT_DISPLAY_NAME})
set(CPACK_PROJECT_VERSION ${PROJECT_VERSION})

# Package identity - all derived from cmake/BrandConfig.cmake so a future
# product rename touches only that file. CPACK_PACKAGE_NAME must be
# file-name-safe (no spaces): artifact names become
# <name>-<version>-<system>.zip/.exe. NSIS installs under
# $PROGRAMFILES64\Robo 3T <major.minor> (CPACK_PACKAGE_INSTALL_DIRECTORY).
string(REGEX REPLACE " " "" _BRAND_FILE_SAFE "${PRODUCT_DISPLAY_NAME}")
set(CPACK_PACKAGE_NAME "${_BRAND_FILE_SAFE}")
set(CPACK_PACKAGE_VENDOR "${PRODUCT_PUBLISHER}")
set(CPACK_PACKAGE_INSTALL_DIRECTORY "${PRODUCT_DISPLAY_NAME} ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}")
set(CPACK_PACKAGE_INSTALL_REGISTRY_KEY "${CPACK_PACKAGE_INSTALL_DIRECTORY}")
set(CPACK_NSIS_CONTACT "${PRODUCT_URL}")

set(CPACK_GENERATOR "NSIS;ZIP")
set(CPACK_NSIS_DISPLAY_NAME "${PRODUCT_INSTALLER_NAME}")
set(CPACK_NSIS_URL_INFO_ABOUT "${PRODUCT_URL}")

# Installer branding (applied when the product icon is available)
if(EXISTS "${CMAKE_SOURCE_DIR}/install/windows/${PRODUCT_EXECUTABLE_NAME}.ico")
    set(CPACK_NSIS_INSTALLED_PRODUCT_NAME "${PRODUCT_INSTALLER_NAME}")
    set(CPACK_NSIS_UNINSTALLED_PRODUCT_NAME "${PRODUCT_INSTALLER_NAME}")
endif()

# Release name and version
set(CPACK_RELEASE_NAME "${PRODUCT_DISPLAY_NAME} ${PROJECT_VERSION}")
set(CPACK_PACKAGE_VERSION_MAJOR ${PROJECT_VERSION_MAJOR})
set(CPACK_PACKAGE_VERSION_MINOR ${PROJECT_VERSION_MINOR})
set(CPACK_PACKAGE_VERSION_PATCH ${PROJECT_VERSION_PATCH})

# Portable ZIP uses the default relative install prefix (no
# CPACK_PACKAGING_INSTALL_PREFIX override). NSIS installs under
# $PROGRAMFILES64\<CPACK_PACKAGE_INSTALL_DIRECTORY> (CPack defaults;
# renaming the install directory is tracked by task 22, branding).

include(InstallRequiredSystemLibraries)
include(CPack)