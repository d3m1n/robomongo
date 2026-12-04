# PAUSE-STATE.md — Robo 3T Modernization Project

**Дата:** 2026-12-04 (03:30)
**Ветка:** `checkpoint/modernization-phase-2`
**Статус:** Phase 2 — Foundation: `robo3t.exe` собран (2.4 MB, 0 ошибок); **MongoAdapter интегрирован в MongoWorker и валидирован на реальных серверах 4.2/8.0/9.0**

---

## Состояние сборки (обновлено 2026-12-04 03:30)

| Компонент | Статус |
|---|---|
| CMake configure | ✅ **УСПЕШНО** |
| `robomongo_adapters.lib` | ✅ **СОБРАН** (4.1 MB; включает `MongoAdapter.obj`) |
| `ssh.lib` / `qscintilla.lib` / `qjson.lib` | ✅ собраны |
| vcpkg-зависимости | ✅ все установлены |
| `robo3t.exe` | ✅ **СОБРАН**: `BUILD_EXIT=0`, 2 523 136 байт, 0 ошибок — `build-robo3t-20261204l.log` |
| MongoAdapter bridge | ✅ `MongoWorker` использует adapter для `listDatabases`, `listCollections`, `listIndexes`, server-info и insert/remove (fallback на легаси); smoke-тест **ALL PASS на MongoDB 4.2 / 5.0 / 6.0 / 7.0 / 8.0 / 9.0** (изолированные контейнеры rmg-smoke-42/50/60/70/80/90) |

**Лог сборки:** `build-scripts/build-robo3t-20261204e.log`

---

## Исправленные корневые причины (история)

### 1. ~~`bson_compat.h:199` — `error C2027: use of undefined type 'mongo::BSONElement'`~~ ✅
Инлайновые тела `BSONObj::operator[]`, `getField`, `firstElement`, `hasField`, `getStringField`, `getObjectField`, `getBoolField`, `getIntField`, `getLongField`, `getNumberField`, `toString` перенесены в out-of-line определения после полного определения `BSONElement`.

### 2. ~~`main.cpp:54` — `error C2672: 'mongo::ServiceContext::setTransportLayer'`~~ ✅
В `bson_compat/mongo/db/service_context.h`:
- `setTransportLayer` принимает `std::unique_ptr<T>`
- Добавлен non-template `getTransportLayer()` для `auto tlPtr = getTransportLayer()`
- `uassertStatusOK(Status)` non-template overload в `assert_util.h`

---

## Исправленные ошибки (сессия 2026-12-04, компиляция → 0)

Полный список — в `agent-docs/EXECUTION-LOG.md` (раздел «Phase 2 build unblock»). Ключевое:
- `BSONElement.type()` теперь возвращает **легаси `BSONType`** (через `toBSONType()`), плюс весь набор легаси-аксессоров (`valuestr/valuestrsize`, `_numberInt/_numberLong/_numberDouble/_numberDecimal`, `Int/safeNumberLong`, `binDataType/binData`, `__oid`, `timestamp*`, `regexFlags`, `codeWScopeObject`, `toString(bool)`).
- Легаси-алиасы в `BSONType`: `jstOID/jstNULL/RegEx/bsonTimestamp`; в `BinDataType`: `bdtUUID=3`, `newUUID=4` + константы `mongo::bdtUUID/mongo::newUUID`.
- `Date_t` — класс с `toMillisSinceEpoch()/toString()`; `Timestamp` → `TimestampData` (конфликт с `BSONType::Timestamp`).
- `StringBuilder`, `pcrecpp::RE` на `std::regex` (с переводом `\1`→`$1`), реальный `base64::encode(ostream&,data,len)`, `str::escape`, `LogSeverity::toStringData()`, `HostAndPort::operator<<`.
- Глобалы шима (`sslGlobalParams`, `serverGlobalParams`, `shellGlobalParams`) получили определения в `bson_compat.cpp` / `shell_utils.cpp`.
- **Линк-фиксы**: цель `robomongo_ssh` → `ssh` (2 места в `src/robomongo/CMakeLists.txt`); `ws2_32` добавлен к цели `ssh`.

---

## Оставшиеся шаги (текущая сессия)

| Шаг | Статус |
|---|---|
| Линковка `robo3t.exe` | ✅ **Успешна** (2.5 MB, 0 ошибок; см. «Линк-фиксы») |
| MongoAdapter: compile + bridge + listDatabases | ✅ (commit `8f3410b9`; smoke ALL PASS 4.2/8.0/9.0) |
| MongoAdapter: listCollections | ✅ (commit `10cb630c`) |
| MongoAdapter: EstablishConnection server info | ✅ (commit `8bbd9550`) |
| MongoAdapter: SSH-tunnelled single servers | ✅ (commit `89592a3e`) |
| MongoAdapter: listIndexes | ✅ (commit `a4b04d78`) |
| MongoAdapter: insert/remove document requests | ✅ (commit `f4edb545`) |
| **MongoAdapter integration: COMPLETE** | ✅ **All slices 1-5 done** (smoke ALL PASS 4.2/5.0/6.0/7.0/8.0/9.0) |
| ShellAdapter: compile/link | ✅ (in `robomongo_adapters.lib`) |
| ShellAdapter: bridge protocol verified | ✅ (NDJSON frames, real mongosh 2.4.2) |
| ShellAdapter: QProcess lifecycle fix | ❌ **Paused** — bridge exits after `SYS ready` frame (race in QProcess lifecycle) |
| ShellAdapter: QProcess lifecycle fix | ⏳ **Next** — fix QProcess lifecycle / bridge readiness wait |
| ShellAdapter: listIndexes / execute / insert / remove | ⏳ **Next** after QProcess fix |
| Интеграционная матрица MongoDB 5.0/6.0/7.0 (тот же smoke-скрипт) | ✅ **Complete** — ALL PASS 4.2/5.0/6.0/7.0/8.0/9.0 |
| ShellAdapter интеграция в MongoShell | После adapter slices |

---

## Команды возобновления

```powershell
cd D:\MyProjects\robomongo

# 1. Сконфигурировать (проходит)
cmake -S . -B D:\dev\robomongo-build -G "Visual Studio 17 2022" -A x64 `
      -DCMAKE_TOOLCHAIN_FILE=D:/dev/vcpkg/scripts/buildsystems/vcpkg.cmake

# 2. Собрать GUI
cmake --build D:\dev\robomongo-build --config Release --target robo3t 2>&1 | `
      Out-File build-scripts\build-robo3t.log -Encoding utf8
```

---

## Дорожная карта после успешной линковки

1. ~~Успешная сборка `robo3t.exe`~~ ✅ **ГОТОВО** (2026-12-04 01:25).
2. **Подключить `MongoAdapter` (IMongoAdapter)** в `MongoWorker`/`MongoClient` вместо легаси-`DBClientBase`.
3. **Подключить `ShellAdapter` (IShellAdapter)** в `MongoShell`.
4. **Перевести хранилище кредов** на `DpapiCredentialStore`.
5. **Прогнать интеграционную матрицу** MongoDB 4.2→9.0 (контейнеры уже подняты).
6. **CI/CD (GitHub Actions)** → NSIS/ZIP-пакетирование → Draft Release.

---

## ADR

- **ADR-0001**: Замена легаси MongoDB-форка на mongocxx + mongosh — **Accepted**
- **ADR-0002**: Legacy `mongo::` BSON через wrapper-шим — **Proposed** (implementation complete; compiles and links clean)
- **MongoAdapter bridge**: mongocxx-адаптер встроен в `robomongo_adapters.lib`; `MongoWorker` использует его для `listDatabases`, `listCollections`, `listIndexes`, server-info и insert/remove (fallback на легаси; SSH-туннели для одиночных серверов поддерживаются, реплика-сеты — легаси до поддержки топологии); валидирован smoke-тестом на реальных серверах 4.2/5.0/6.0/7.0/8.0/9.0 — инкрементальная интеграция без замены всех операций сразу

---

## Git

```
70599c22 fix(tooling): remove duplicate plugin registration for opencode2-autocontinue
d10af8f3 bson_compat v5: complete legacy BSONElement API surface; compile errors -> 0
c6fdf808 build: robo3t.exe links clean (Release x64, 2.4 MB, 0 errors)
8f3410b9 adapters: compile MongoAdapter into robomongo_adapters + MongoWorker bridge
10cb630c adapters: slice 2 — LoadCollectionNames via MongoAdapter; smoke extended
8bbd9550 adapters: slice 2b — EstablishConnection server info via MongoAdapter
89592a3e adapters: slice 3 — adapter serves SSH-tunnelled single servers
a4b04d78 adapters: slice 4 — LoadCollectionIndexesRequest via MongoAdapter
f4edb545 adapters: slice 5 — insert/remove document requests via MongoAdapter
```