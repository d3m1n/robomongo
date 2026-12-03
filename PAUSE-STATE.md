# PAUSE-STATE.md — Robo 3T Modernization Project

**Дата:** 2026-12-04
**Ветка:** `checkpoint/modernization-phase-2`
**Статус:** Phase 2 — Foundation (сборка GUI на этапе линковки; компиляция чистая)

---

## Состояние сборки (обновлено 2026-12-04)

| Компонент | Статус |
|---|---|
| CMake configure | ✅ **УСПЕШНО** (configure-20261204.log) |
| `robomongo_adapters.lib` | ✅ **СОБРАН** (3.4 MB) |
| `ssh.lib` | ✅ собран (+ `ws2_32` в линк) |
| `qscintilla.lib` | ✅ собран |
| `qjson.lib` | ✅ собран |
| vcpkg-зависимости (mongocxx 4.4.0, bsoncxx, OpenSSL 3.6.5, Qt5.15.19, boost, libssh2, gtest, fmt, nlohmann-json) | ✅ все установлены |
| `robo3t.exe` компиляция | ✅ **0 ошибок C** (было ~180 уникальных / 852 строки; см. build-robo3t-20261204c.log) |
| `robo3t.exe` линковка | ⚠️ LNK2019/LNK1120 (23 неразрешённых) — исправления внесены, пересборка идёт |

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
| Пересборка `robo3t` (линковка) | В процессе (`20261204e`) |
| Коммит прогресса | После успешной линковки |
| Подключение `MongoAdapter` в `MongoWorker`/`MongoClient` | Следующая задача Phase 2 |
| Подключение `ShellAdapter` в `MongoShell` | Следующая задача Phase 2 |
| Перевод кредов на `DpapiCredentialStore` | После адаптеров |
| Интеграционная матрица MongoDB 4.2→9.0 | После адаптеров |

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

1. **Успешная сборка `robo3t.exe`** (Release x64) — осталось довести линковку.
2. **Подключить `MongoAdapter` (IMongoAdapter)** в `MongoWorker`/`MongoClient` вместо легаси-`DBClientBase`.
3. **Подключить `ShellAdapter` (IShellAdapter)** в `MongoShell`.
4. **Перевести хранилище кредов** на `DpapiCredentialStore`.
5. **Прогнать интеграционную матрицу** MongoDB 4.2→9.0 (контейнеры уже подняты).
6. **CI/CD (GitHub Actions)** → NSIS/ZIP-пакетирование → Draft Release.

---

## ADR

- **ADR-0001**: Замена легаси MongoDB-форка на mongocxx + mongosh — **Accepted**
- **ADR-0002**: Legacy `mongo::` BSON через wrapper-шим — **Proposed** (implementation complete, compiles clean)

---

## Git

```
70599c22 fix(tooling): remove duplicate plugin registration for opencode2-autocontinue
11ad5d59 docs: record plugin fix in NEXT-ACTIONS and IMPLEMENTATION-STATUS
(следующий коммит) bson_compat v5: legacy BSONElement API surface, ...
```

---

**Готово к продолжению.** Компиляция чистая; идёт доводка линковки `robo3t.exe`.