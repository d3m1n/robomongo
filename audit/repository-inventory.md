# Repository Inventory — Robo 3T (d3m1n/robomongo fork)

**Repository root:** `D:\MyProjects\robomongo`  
**Remote origin:** `git@github.com:d3m1n/robomongo.git`  
**Default branch:** `master`  
**Latest commit (master):** `4ad11c66` – "Updated with an issues redirect" (2021-era based on history)  
**Tags:** `bd9a2e82` (Release 1.4.4)  
**Submodules:** None  
**Git LFS:** Not used (`.gitattributes` only sets text/binary handling)  
**Uncommitted changes:** Modified `README.md` (replaced with agent documentation pack)

---

## Top-Level Directory Structure

| Directory | Purpose |
|-----------|---------|
| `agent-docs/` | Autonomous modernization specification (this project) |
| `audit/` | Phase 0 outputs (this file) |
| `bin/` | Build helper scripts (`.sh`/`.bat` wrappers for cmake, build, test, pack, clean, install) |
| `cmake/` | CMake modules: `FindMongoDB.cmake`, `FindOpenSSL.cmake`, packaging, install, Qt helpers, platform detection |
| `docs/` | Legacy build documentation (Windows/macOS/Linux), `BuildingMongoDB.md` |
| `install/` | Platform-specific packaging assets (NSIS scripts, icons, Info.plist, qt.conf) |
| `schematics/` | Hardware/PCB unrelated (legacy?) |
| `src/` | All C++/Qt source code |
| `static_analysis/` | Historical static analysis reports (MSVC, clang-tidy, scan-build, cppcheck) |

---

## Source Layout (`src/`)

```
src/
├── robomongo/                    # Main application
│   ├── app/                      # main.cpp, main_test.cpp
│   ├── core/                     # Domain, events, mongodb, settings, engine, utils
│   │   ├── domain/               # MongoDocument, MongoCollection, MongoDatabase, MongoServer, MongoShell, App, MongoNamespace, MongoFunction, ScriptInfo, CursorPosition, MongoQueryInfo, MongoCollectionInfo, Notifier
│   │   ├── engine/               # ScriptEngine (MozJS wrapper)
│   │   ├── events/               # EventBus, EventBusDispatcher, EventBusSubscriber, EventWrapper, EventError, Event, MongoEvents, MongoEventsInfo
│   │   ├── mongodb/              # MongoClient, MongoWorker, ReplicaSet, SshTunnelWorker
│   │   ├── settings/             # SettingsManager, ConnectionSettings, CredentialSettings, SshSettings, SslSettings, ReplicaSetSettings
│   │   └── utils/                # Logger, QtUtils, StdUtils, BsonUtils, HexUtils, KeyboardManager, RoboCrypt, SimpleCrypt, StringOperations, EventBus
│   ├── gui/                      # All UI code
│   │   ├── dialogs/              # ConnectionDialog, ConnectionsDialog, PreferencesDialog, AboutDialog, EulaDialog, ExportDialog, Create*Dialog, SSLTab, AuthTab, SSHTunnelTab, AdvancedTab, BasicTab, DocumentTextEditor, FunctionTextEditor
│   │   ├── editors/              # PlainJavaScriptEditor, JSLexer, FindFrame
│   │   ├── utils/                # ComboBoxUtils, DialogUtils
│   │   ├── widgets/
│   │   │   ├── explorer/         # ExplorerWidget, ExplorerTreeWidget, Explorer*TreeItem
│   │   │   └── workarea/         # WorkAreaTabWidget, QueryWidget, ScriptWidget, WelcomeTab, BsonTableModel/View, BsonTreeModel/View, OutputWidget, PagingWidget, ProgressBarPopup, CollectionStatsTreeItem, IndicatorLabel, WorkAreaTabBar
│   │   ├── MainWindow.cpp        # Central window, menus, toolbars, system tray, welcome tab (WebEngine), update checker
│   │   ├── AppStyle.cpp          # Theme/style management
│   │   └── GuiRegistry.cpp       # Icon/font singleton
│   ├── resources/                # Qt resource files (robomongo.qrc, gui.qrc)
│   ├── shell/                    # Legacy shell integration
│   │   ├── bson/                 # json.cpp/.h (BSON<->JSON using mongo::fromjson)
│   │   ├── db/                   # ptimeutil.cpp/.h
│   │   └── shell/                # dbshell.cpp (legacy mongo shell entry)
│   ├── ssh/                      # SSH tunnel wrapper (libssh2)
│   ├── utils/                    # common.cpp (helper)
│   └── .clang-format
├── robomongo-unit-tests/         # 3 GoogleTest files (RoboCrypt, StringOperations, HexUtils)
└── third-party/                  # Vendored full source trees
    ├── googletest-1.8.1/
    ├── libssh2-1.7.0/ (Linux) & libssh2-1.9.0/ (Win/macOS)
    ├── qjson-0.8.1/
    ├── qscintilla-2.8.4/
    ├── esprima-2.7.3/
    └── README.md
```

---

## Build System

- **CMake minimum:** 3.8.0
- **Project version:** 1.4.4 (from `CMakeLists.txt:8-12`)
- **C++ standard:** 17 (`CMAKE_CXX_STANDARD 17`)
- **Qt detection:** `find_package(Qt5Core/Gui/Widgets/PrintSupport/Network/Xml REQUIRED)`, `Qt5WebEngineWidgets` (non-Linux)
- **MongoDB integration:** `FindMongoDB.cmake` – expects external `robomongo-shell` build tree, reads `cmake/mongodb/<platform>-<buildtype>.objects` for object-file linking
- **OpenSSL:** `FindOpenSSL.cmake` – expects OpenSSL in `ROBOMONGO_CMAKE_PREFIX_PATH`
- **libssh2:** Built from vendored source (`add_subdirectory`)
- **Packaging:** CPack with NSIS (Windows), TGZ (Linux), DragNDrop/DMG (macOS)

---

## Key Third-Party Dependencies (vendored)

| Library | Version | License | Notes |
|---------|---------|---------|-------|
| googletest | 1.8.1 | BSD-3-Clause | Unit tests |
| libssh2 | 1.9.0 (Win/macOS), 1.7.0 (Linux) | BSD-3-Clause | SSH tunnels |
| qjson | 0.8.1 | LGPL-2.1 | JSON config (static linking used) |
| qscintilla | 2.8.4 | GPL-3.0 with Qt exception | Script editor |
| esprima | 2.7.3 | BSD-2-Clause | JS parsing (legacy shell) |

---

## Licensing

- **Project:** `LICENSE` = GNU GPL v3 (full text)
- **COPYRIGHT:** "Robo 3T ... released under the terms of the GNU General Public License, version 3"
- **Upstream MongoDB shell fork:** SSPL-1.0 (Server Side Public License) – **critical redistribution consideration**

---

## Historical CI

- `.travis.yml`: Linux-only, `xenial`, `sudo: require`, only runs `bin/clean` + `bin/configure`; **build/test steps commented out**
- No Windows/macOS CI in-tree