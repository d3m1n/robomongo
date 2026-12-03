# PAUSE-STATE.md — Robo 3T Modernization Project

**Дата:** 2026-12-03
**Ветка:** `checkpoint/modernization-phase-2`
**Статус:** Phase 2 — Foundation (на паузе; сборка GUI почти готова)

---

## Состояние сборки (на момент паузы)

| Компонент | Статус |
|---|---|
| CMake configure | ✅ **УСПЕШНО** |
| `robomongo_adapters.lib` | ✅ **СОБРАН** (3.4 MB) |
| `ssh.lib` | ✅ собран |
| `qscintilla.lib` | ✅ собран |
| `qjson.lib` | ✅ собран |
| vcpkg-зависимости (mongocxx 4.4.0, bsoncxx, OpenSSL 3.6.5, Qt5.15.19, boost, libssh2, gtest, fmt, nlohmann-json) | ✅ все установлены |
| `robo3t.exe` | ⚠️ **~20 ошибок компиляции** (с 1078 — каскад исправлен) |

**Лог сборки:** `build-scripts/build-robo3t.log`

---

## Исправленные корневые причины (2 шт. — ГОТОВО)

### 1. ~~`bson_compat.h:199` — `error C2027: use of undefined type 'mongo::BSONElement'`~~ ✅
Инлайновые тела `BSONObj::operator[]`, `getField`, `firstElement`, `hasField`, `getStringField`, `getObjectField`, `getBoolField`, `getIntField`, `getLongField`, `getNumberField`, `toString` перенесены в out-of-line определения после полного определения `BSONElement`.

### 2. ~~`main.cpp:54` — `error C2672: 'mongo::ServiceContext::setTransportLayer'`~~ ✅
В `bson_compat/mongo/db/service_context.h`:
- `setTransportLayer` принимает `std::unique_ptr<T>`
- Добавлен non-template `getTransportLayer()` для `auto tlPtr = getTransportLayer()`
- `uassertStatusOK(Status)` non-template overload в `assert_util.h`

---

## Исправленные каскадные ошибки (сессия 2026-12-03)

| Ошибка | Файл | Исправление |
|---|---|---|
| `BSONElement::_asCode` missing | `bson_compat.h` | Добавлен метод `_asCode() → code()` |
| `BSONCode` type missing | `bson_compat.h` | Добавлен класс `BSONCode` + `BSONObjBuilder::append(key, BSONCode)` |
| `md5.hpp` missing | `mongo/util/md5.hpp` | Полная реализация C-style MD5 API |
| `std::stringstream` missing | `MongoServer.cpp` | Добавлен `#include <sstream>` |
| `uassertStatusOK` template deduction | `assert_util.h` | Non-template overload для `mongo::Status` |

---

## Оставшиеся ошибки (~20 шт., на момент паузы)

| Файл/Ошибка | Причина | План исправления |
|---|---|---|
| `MongoServer.cpp:440` `operator<<` для `std::stringstream` | `ss` объявлен как `std::basic_ostream`, нужно `std::ostringstream` | Заменить тип переменной |
| `MongoCollection.cpp` / `MongoDocument.cpp` / `MongoQueryInfo.cpp` | Остаточные используют старый MD5 API | Адаптировать под `md5_compute` + `digestToString` |
| Возможные `BSONObjBuilder::append` для `BSONElement` с пустым fieldName | Legacy single-arg append | Проверить/дописать перегрузку |

---

## Что уже сделано (сессия 2026-12-03, итого)

1. **vcpkg-стек полностью собран** (≈1.1 ч): qt5-base 5.15.19, qt5-svg, mongocxx 4.4.0 + bsoncxx, OpenSSL 3.6.5, libssh2 1.11.1, boost, gtest 1.18.0, fmt 12.2.1, nlohmann-json 3.12.0, qscintilla, qjson.
2. **Современный CMake**: vcpkg-toolchain, корректные imported-таргеты (`mongo::bsoncxx_shared`, `mongo::mongocxx_shared`, `libssh2::libssh2_shared`).
3. **`robomongo_adapters.lib` собирается чисто**: `DpapiCredentialStore` (DPAPI + миграция с SimpleCrypt) + `ShellAdapter` (mongosh NDJSON IPC).
4. **BSON-шим v2** (`core/bson_compat/`): `BSONObj` — класс-обёртка над `bsoncxx::document::view` (shared_ptr для owned), `BSONElement` — обёртка над `bsoncxx::document::element` с корректным API v4.4.0 (`get_string`, `get_regex().regex`, `get_code().code`, `get_date().value.count()`), `BinDataType` — **scoped enum** (устранён конфликт имён с `BSONType::BinData`), `JsonStringFormat` (Legacy/TenGen/Strict/Relaxed), `newUUID`, `Date_t`, `BSONCode`.
5. **Стаб-заголовки созданы**: `mongo/base/status.h`, `mongo/util/assert_util.h`, `mongo/base/parse_number.h`, `mongo/platform/decimal128.h`, `mongo/platform/strtoll.h`, `mongo/client/global_conn_pool.h`, `mongo/client/replica_set_monitor.h`, `pcrecpp.h`, `mongo/util/md5.hpp`.
6. **NOMINMAX + WIN32_LEAN_AND_MEAN** глобально — устранён конфликт макросов Windows с `std::numeric_limits::max()` в bsoncxx.
7. **Легаси-Find-модули** (`FindOpenSSL.cmake`, `FindMongoDB.cmake`) перемещены в `cmake/legacy/`.
8. **Плагин `opencode2-autocontinue`** настроен и активен для проекта (автозапуск агента).
9. **ADR-0002** оформлен; `IMPLEMENTATION-STATUS.md` актуализирован.

---

## Команды возобновления

```powershell
cd D:\MyProjects\robomongo

# 1. Сконфигурировать (проходит)
cmake -S . -B D:\dev\robomongo-build -G "Visual Studio 17 2022" -A x64 `
      -DCMAKE_TOOLCHAIN_FILE=D:/dev/vcpkg/scripts/buildsystems/vcpkg.cmake `
      -DCMAKE_BUILD_TYPE=Release

# 2. Собрать адаптеры (работает)
cmake --build D:\dev\robomongo-build --config Release --target robomongo_adapters

# 3. Собрать GUI — осталось ~20 ошибок
cmake --build D:\dev\robomongo-build --config Release --target robo3t 2>&1 | `
      Out-File build-scripts\build-robo3t.log -Encoding utf8
```

---

## Дорожная карта после снятия с паузы

1. **Исправить оставшиеся ~20 ошибок** (см. таблицу выше) → пересобрать.
2. **Добиться успешной сборки `robo3t.exe`** (Release x64).
3. **Подключить `MongoAdapter` (IMongoAdapter)** в `MongoWorker`/`MongoClient` вместо легаси-`DBClientBase`.
4. **Подключить `ShellAdapter` (IShellAdapter)** в `MongoShell`.
5. **Перевести хранилище кредов** на `DpapiCredentialStore`.
6. **Прогнать интеграционную матрицу** MongoDB 4.2→9.0 (контейнеры уже подняты).
7. **CI/CD (GitHub Actions)** → NSIS/ZIP-пакетирование → Draft Release.

---

## ADR

- **ADR-0001**: Замена легаси MongoDB-форка на mongocxx + mongosh — **Accepted**
- **ADR-0002**: Legacy `mongo::` BSON через wrapper-шим — **Proposed** (implementation near complete)

---

## Git

```
checkpoint: bson shim v2 (BSONObj wrapper, BinDataType scoped enum, ...)
bson_compat: shim progress - BSONObj wrapper class, BSONElement, ...
bson_compat: correct BSONType enum to legacy values for BsonUtils templates
docs: update PAUSE-STATE; remove stray status.txt
checkpoint: modern vcpkg stack builds; adapters library compiles; ...
fix: BSONElement incomplete type, ServiceContext signatures, MD5 shim
```

---

**Готово к продолжению.** Осталось ~20 ошибок компиляции — всё механическое, архитектура готова.