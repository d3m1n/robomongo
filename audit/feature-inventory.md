# Feature Inventory — Robo 3T (d3m1n/robomongo fork)

**Date:** 2026-12-02  
**Source:** Source code audit, UI code inspection, docs, CHANGELOG  
**Status:** Complete inventory of user-visible features in v1.4.4

---

## Feature Categories

### 1. Connection Management

| Feature | UI Entry Point | Implementation | Server Commands/APIs | Tests | Regression Importance |
|---------|----------------|----------------|----------------------|-------|----------------------|
| Connection profiles (save/load/delete) | Connections dialog (`ConnectionsDialog`) | `ConnectionSettings`, `SettingsManager` | N/A (local) | None | **Critical** — user data |
| Basic connection (host:port) | Connection dialog → Basic tab | `MongoClient::connect()` | `ismaster`, `buildInfo` | None | **Critical** |
| Replica set connection | Connection dialog → Replica Set tab | `MongoClient::connect()` with `DBClientReplicaSet` | `ismaster`, `replSetGetStatus` | None | **Critical** |
| SRV connection string | Connection dialog → Basic tab (URI) | URI parsing in `ConnectionSettings` | DNS SRV + `ismaster` | None | **High** |
| Authentication (SCRAM-SHA-1) | Connection dialog → Auth tab | `MongoClient::authenticate()` | `saslStart`/`saslContinue` | None | **Critical** |
| Authentication (SCRAM-SHA-256) | Connection dialog → Auth tab | `MongoClient::authenticate()` | `saslStart`/`saslContinue` | None | **Critical** |
| Authentication (MONGODB-CR) | Connection dialog → Auth tab | Legacy driver | `authenticate` (deprecated) | None | **Medium** (deprecated) |
| Authentication (X.509) | Connection dialog → SSL tab | SSL config + driver | TLS client cert | None | **High** |
| TLS/SSL (PEM file) | Connection dialog → SSL tab | `MongoWorker::configureSSL()` | TLS handshake | None | **Critical** |
| TLS/SSL (CA file) | Connection dialog → SSL tab | `MongoWorker::configureSSL()` | TLS handshake | None | **Critical** |
| TLS/SSL (allow invalid certs/hostnames) | Connection dialog → SSL tab | `sslGlobalParams` flags | TLS handshake | None | **High** (security) |
| SSH tunnel (password auth) | Connection dialog → SSH tab | `SshTunnelWorker` (libssh2) | SSH TCP forward | None | **High** |
| SSH tunnel (public key auth) | Connection dialog → SSH tab | `SshTunnelWorker` (libssh2) | SSH TCP forward | None | **High** |
| Read preference | Connection dialog → Replica Set tab | `ReplicaSetSettings` | `readPreference` on queries | None | **Medium** |
| Connection timeout | Connection dialog → Advanced tab | `MongoClient` connect options | Socket timeout | None | **Medium** |
| Connection test button | Connection dialog | `MongoClient::testConnection()` | `ismaster` | None | **High** |
| Connection import/export | Connections dialog → Import/Export | JSON file I/O | N/A | None | **Medium** |

### 2. Database Explorer

| Feature | UI Entry Point | Implementation | Server Commands/APIs | Tests | Regression Importance |
|---------|----------------|----------------|----------------------|-------|----------------------|
| Database list | Explorer tree (left dock) | `ExplorerWidget::loadDatabases()` | `listDatabases` | None | **Critical** |
| Collection list | Explorer tree (expand DB) | `ExplorerDatabaseTreeItem::loadChildren()` | `listCollections` | None | **Critical** |
| View list | Explorer tree | Same as collections | `listCollections` (type=view) | None | **Medium** |
| Index list | Explorer tree (Indexes folder) | `ExplorerCollectionIndexesDir` | `listIndexes` | None | **High** |
| Collection stats | Right-click collection → Stats | `CollectionStatsTreeWidget` | `collStats` | None | **Medium** |
| Database stats | Right-click database → Stats | Not directly visible | `dbStats` | None | **Low** |
| Create database | Right-click connection → Create Database | `CreateDatabaseDialog` | `create` (implicit) | None | **High** |
| Drop database | Right-click database → Drop | `MongoClient::dropDatabase()` | `dropDatabase` | None | **Critical** (destructive) |
| Create collection | Right-click database → Create Collection | `CreateCollectionDialog` | `create` | None | **High** |
| Drop collection | Right-click collection → Drop | `MongoClient::dropCollection()` | `drop` | None | **Critical** (destructive) |
| Rename collection | Not found | — | `renameCollection` | None | **Low** |
| Create index | Right-click Indexes → Add Index | `AddEditIndexDialog` | `createIndexes` | None | **High** |
| Drop index | Right-click index → Drop | `MongoClient::dropIndex()` | `dropIndexes` | None | **High** |
| Index options (unique, sparse, TTL, partial) | Add/Edit Index dialog | `AddEditIndexDialog` fields | `createIndexes` options | None | **High** |
| Replica set status | Explorer tree (RS folder) | `ExplorerReplicaSetTreeItem` | `replSetGetStatus` | None | **High** |
| Sharding metadata | Not visible in explorer | — | `config.shards`, `config.collections` | None | **Low** |

### 3. Document Management

| Feature | UI Entry Point | Implementation | Server Commands/APIs | Tests | Regression Importance |
|---------|----------------|----------------|----------------------|-------|----------------------|
| Document list (table view) | Work area → Documents tab | `BsonTableModel/View` | `find` (with skip/limit/sort) | None | **Critical** |
| Document list (tree view) | Work area → Documents tab | `BsonTreeModel/View` | `find` | None | **Critical** |
| Pagination | Paging widget (bottom) | `PagingWidget` + `QueryWidget` | `find` with `skip`/`limit` | None | **High** |
| Sort | Column header click (table) | `QueryWidget::onHeaderClicked()` | `find` with `sort` | None | **High** |
| Filter/query bar | Query bar above results | `QueryWidget::filterText` | `find` with `filter` | None | **Critical** |
| Projection | Not directly visible | — | `find` with `projection` | None | **Medium** |
| Insert document | Toolbar + → Insert Document | `DocumentTextEditor` (JSON) | `insertOne` | None | **Critical** |
| Edit document | Double-click document row | `DocumentTextEditor` (JSON) | `replaceOne` / `updateOne` | None | **Critical** |
| Delete document | Right-click → Delete | `MongoClient::removeDocument()` | `deleteOne` | None | **Critical** (destructive) |
| Duplicate document | Not found | — | `insertOne` (copy) | None | **Medium** |
| Document validation | On save (JSON parse) | `DocumentTextEditor::validate()` | N/A (client-side) | None | **High** |
| BSON type editing | JSON editor with Extended JSON | `BsonUtils::fromJson()` | N/A | None | **High** |

### 4. Query & Aggregation

| Feature | UI Entry Point | Implementation | Server Commands/APIs | Tests | Regression Importance |
|---------|----------------|----------------|----------------------|-------|----------------------|
| Query tab | New Query toolbar button | `QueryWidget`, `ScriptWidget` | `find` / `aggregate` | None | **Critical** |
| Query editor (JSON) | Query tab | `PlainJavaScriptEditor` (QScintilla) | N/A | None | **Critical** |
| Query execution (F5) | F5 / Execute button | `QueryWidget::execute()` | `find` / `aggregate` | None | **Critical** |
| Query history | History dropdown / panel | `QueryWidget::history` | N/A (local) | None | **High** |
| Aggregation pipeline | Query tab (pipeline mode) | `ScriptWidget` / shell tab | `aggregate` | None | **High** |
| Explain plan | Query tab → Explain button | `MongoEvents::explainQuery()` | `explain` | None | **High** |
| Query profiling | Not visible | — | `system.profile` | None | **Low** |
| Result export | Right-click results → Export | `ExportDialog` | `find` + local format | None | **High** |
| Result copy | Right-click → Copy | `BsonTableModel` clipboard | N/A | None | **Medium** |

### 5. Shell (Legacy Mongo Shell)

| Feature | UI Entry Point | Implementation | Server Commands/APIs | Tests | Regression Importance |
|---------|----------------|----------------|----------------------|-------|----------------------|
| Shell tab | New Shell toolbar button | `WorkAreaTabWidget` + `ScriptWidget` | `mongo::ScriptEngine` (MozJS) | None | **Critical** |
| JavaScript execution | Shell tab → F5 | `MongoShell::execute()` → `ScriptEngine` | Arbitrary JS + shell helpers | None | **Critical** |
| Shell output/results | Shell tab output pane | `OutputWidget` | `print()` / `printjson()` capture | None | **Critical** |
| Shell history | Up/Down arrows in editor | `ScriptWidget::history` | N/A (local) | None | **High** |
| Multi-line editing | Shell editor | `PlainJavaScriptEditor` | N/A | None | **High** |
| Syntax highlighting | Shell editor | `JSLexer` (QScintilla) | N/A | None | **Medium** |
| Auto-completion | Not implemented | — | — | None | **Medium** (gap) |
| Shell helpers (db, rs, sh) | Global in shell | `MongoShell` initialization | Shell helper functions | None | **High** |
| Shell timeout | Options → Shell Timeout | `ChangeShellTimeoutDialog` | ScriptEngine timeout | None | **Medium** |
| Cancel execution | Stop toolbar button | `MongoWorker::cancel()` | Thread interrupt | None | **High** |
| Multiple shell tabs | New Shell button (multiple) | `WorkAreaTabWidget` tabs | Separate `ScriptEngine` per tab? | None | **High** |
| Startup script (.mongorc) | Not found | — | — | None | **Medium** (gap) |

### 6. User & Role Management

| Feature | UI Entry Point | Implementation | Server Commands/APIs | Tests | Regression Importance |
|---------|----------------|----------------|----------------------|-------|----------------------|
| List users | Explorer → Users folder | `ExplorerUserTreeItem` | `usersInfo` | None | **High** |
| Create user | Right-click Users → Create User | `CreateUserDialog` | `createUser` | None | **High** |
| Edit user | Double-click user | `CreateUserDialog` (edit mode) | `updateUser` | None | **High** |
| Drop user | Right-click user → Drop | `MongoClient::dropUser()` | `dropUser` | None | **Critical** (destructive) |
| Role management | Create/Edit user dialog | Role selector | `grantRolesToUser`/`revokeRolesFromUser` | None | **High** |
| Custom roles | Not visible | — | `createRole`/`updateRole` | None | **Low** |

### 7. Import / Export

| Feature | UI Entry Point | Implementation | Server Commands/APIs | Tests | Regression Importance |
|---------|----------------|----------------|----------------------|-------|----------------------|
| Export collection | Right-click collection → Export | `ExportDialog` | `find` (cursor) | None | **High** |
| Export formats | Export dialog | JSON (Extended), CSV | N/A (local format) | None | **High** |
| Export query results | Right-click results → Export | `ExportDialog` | `find`/`aggregate` | None | **High** |
| Import | Not found in UI | — | `insertMany` | None | **Medium** (gap) |
| mongodump/mongorestore | Not integrated | — | External tools | None | **Low** |

### 8. Application Settings & UX

| Feature | UI Entry Point | Implementation | Tests | Regression Importance |
|---------|----------------|----------------|-------|----------------------|
| Preferences dialog | Options → Preferences | `PreferencesDialog` | None | **High** |
| Theme (Light/Dark/System) | Preferences → Appearance | `AppStyle` | None | **Medium** |
| Font/editor settings | Preferences → Editor | `PreferencesDialog` | None | **Medium** |
| Connection timeout defaults | Preferences → Connection | `SettingsManager` | None | **Medium** |
| Shell timeout default | Preferences → Shell | `SettingsManager` | None | **Medium** |
| Welcome tab | Startup / View → Welcome | `WelcomeTab` (WebEngine) | None | **Low** |
| Check for updates | Help → Check for Updates | `MainWindow::checkUpdates()` | None | **Low** |
| About dialog | Help → About | `AboutDialog` | None | **Low** |
| EULA dialog | First launch | `EulaDialog` | None | **Low** |
| System tray (Windows) | Minimize to tray | `MainWindow::setupSystemTray()` | None | **Medium** |
| Keyboard shortcuts | Hardcoded | `KeyboardManager` | None | **Medium** |
| Logs dock | View → Logs | `LogWidget` + `Logger` | None | **Medium** |

### 9. Platform-Specific

| Feature | Platform | Implementation | Notes |
|---------|----------|----------------|-------|
| NSIS installer | Windows | `install/windows/`, `RobomongoPackage.cmake` | Creates Start Menu, Desktop shortcuts |
| Portable ZIP | Windows | CPack `TGZ`/`ZIP` generator | No installer, runs from folder |
| App bundle (.app) | macOS | `install/macosx/`, `CMakeLists.txt` MACOSX_BUNDLE | Info.plist, icons, codesign ready |
| DMG | macOS | CPack `DragNDrop` generator | Custom DS_Store layout |
| TGZ tarball | Linux | CPack `TGZ` generator | No DEB/RPM |
| Qt WebEngine (Welcome) | Windows, macOS | `Qt5WebEngineWidgets` | **Disabled on Linux** |

---

## Feature Status Summary

| Category | Total Features | Implemented | Tested | Critical Gaps |
|----------|----------------|-------------|--------|---------------|
| Connection Management | 17 | 17 | 0 | All untested |
| Database Explorer | 15 | 15 | 0 | Sharding metadata |
| Document Management | 10 | 9 | 0 | Rename, duplicate |
| Query & Aggregation | 9 | 9 | 0 | Profiling |
| Shell (Legacy) | 10 | 9 | 0 | Autocomplete, .mongorc |
| User & Role Management | 6 | 5 | 0 | Custom roles |
| Import/Export | 5 | 3 | 0 | Import, mongodump |
| Application Settings | 11 | 11 | 0 | — |
| Platform Packaging | 5 | 5 | 0 | Linux DEB/RPM |

**Overall:** ~92 features inventoried, **0 automated tests**, all require integration validation against MongoDB 4.2+.

---

## Features Requiring Explicit Modernization Decisions

| Feature | Current Implementation | Modernization Challenge | Decision Needed |
|---------|------------------------|------------------------|-----------------|
| Legacy shell (MozJS) | In-process `mongo::ScriptEngine` | Replace with mongosh IPC | Phase 4 — ADR required |
| BSON/JSON conversion | `shell/bson/json.cpp` + `BsonUtils` using `mongo::fromjson` | Replace with bsoncxx + EJSON | Phase 3 — ADR required |
| MongoDB driver | Legacy internal driver (object files) | Replace with mongocxx | Phase 3 — ADR required |
| SSH tunnel | libssh2 direct | Keep libssh2 or use system SSH? | Phase 3 — evaluate |
| TLS config | Global `sslGlobalParams` | Per-connection via mongocxx | Phase 3 — ADR required |
| Credential storage | SimpleCrypt (XOR) | Windows DPAPI / libsodium | Phase 2 — ADR required |
| Settings migration | JSON version "2.0" | Preserve + extend for new fields | Phase 2 |
| WebEngine Welcome tab | Remote HTML load | Local fallback + cert pin | Phase 5 |
| Update checker | Unsigned HTTP | Signed metadata | Phase 5 |
| Linux packaging | TGZ only | AppImage/Flatpak/DEB? | Phase 5 (out of scope v1) |

---

## Regression Importance Legend

- **Critical:** Data loss, security breach, core workflow broken, legal/compliance
- **High:** Major feature broken, user-visible regression, destructive operations
- **Medium:** Feature degraded, workaround exists, non-destructive
- **Low:** Nice-to-have, minor UX, not user-visible