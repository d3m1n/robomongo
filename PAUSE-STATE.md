# PAUSE-STATE.md — Robo 3T Modernization Project

**Дата:** 2026-12-03
**Ветка:** `checkpoint/modernization-phase-2`
**Статус:** Phase 2 — Foundation (на паузе; сборка GUI не проходит)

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
| `robo3t.exe` | ❌ **1078 ошибок компиляции** — BSON-шим не завершён |

**Лог сборки:** `build-scripts/build-robo3t.log`

---

## Корневые причины ошибок сборки (2 шт., остальное — каскад)

### 1. `bson_compat.h:199` — `error C2027: use of undefined type 'mongo::BSONElement'`
Инлайновые тела `BSONObj::operator[]` и других методов внутри класса `BSONObj`
возвращают `BSONElement` **по значению** и вызывают `getField()`. На момент
компиляции тела `BSONElement` ещё неполный (объявлен позже в файле).
**Исправление:** перенести тела `operator[]`, `getField` и всех методов,
возвращающих `BSONElement`, из тела класса — в out-of-line определения
после полного определения `BSONElement` (уже частично сделано — осталось
двинуть оставшиеся inline-методы вниз).

### 2. `main.cpp:54` — `error C2672: 'mongo::ServiceContext::setTransportLayer'`
В `bson_compat/mongo/db/service_context.h` шим-метод принимает `T*`, а
`main.cpp` передаёт `std::unique_ptr<TransportLayerASIO>`.
**Исправление:** в шиме сменить сигнатуру на
`template <typename T> void setTransportLayer(std::unique_ptr<T> t)`
и аналогично `getTransportLayer()`.

После этих двух правок каскад из ~1000 ошибок должен схлопнуться до
десятков реальных; дальше — итеративно по логу.

---

## Что уже сделано (сессия 2026-12-03)

1. **vcpkg-стек полностью собран** (≈1.1 ч): qt5-base 5.15.19, qt5-svg,
   mongocxx 4.4.0 + bsoncxx, OpenSSL 3.6.5, libssh2 1.11.1, boost,
   gtest 1.18.0, fmt 12.2.1, nlohmann-json 3.12.0, qscintilla, qjson.
2. **Современный CMake**: vcpkg-toolchain, корректные imported-таргеты
   (`mongo::bsoncxx_shared`, `mongo::mongocxx_shared`, `libssh2::libssh2_shared`).
3. **`robomongo_adapters.lib` собирается чисто**: `DpapiCredentialStore`
   (DPAPI + миграция с SimpleCrypt) + `ShellAdapter` (mongosh NDJSON IPC).
4. **BSON-шим v2** (`core/bson_compat/`): `BSONObj` — класс-обёртка над
   `bsoncxx::document::view` (shared_ptr для owned), `BSONElement` — обёртка
   над `bsoncxx::document::element` с корректным API v4.4.0
   (`get_string`, `get_regex().regex`, `get_code().code`,
   `get_date().value.count()`), `BinDataType` — **scoped enum**
   (устранён конфликт имён с `BSONType::BinData`),
   `JsonStringFormat` (Legacy/TenGen/Strict/Relaxed), `newUUID`, `Date_t`.
5. **Стаб-заголовки созданы**: `mongo/base/status.h` (Status + StatusWith),
   `mongo/util/assert_util.h` (uassert/massert/DBException),
   `mongo/base/parse_number.h`, `mongo/platform/decimal128.h`,
   `mongo/platform/strtoll.h`, `mongo/client/global_conn_pool.h`,
   `mongo/client/replica_set_monitor.h`, `pcrecpp.h`.
6. **NOMINMAX + WIN32_LEAN_AND_MEAN** глобально — устранён конфликт
   макросов Windows с `std::numeric_limits::max()` в bsoncxx
   (это была самая верхняя ошибка каскада).
7. **Легаси-Find-модулы** (`FindOpenSSL.cmake`, `FindMongoDB.cmake`)
   перемещены в `cmake/legacy/` — они перехватывали discovery OpenSSL
   у vcpkg и ломали configure.
8. **ADR-0002** оформлен; `IMPLEMENTATION-STATUS.md` актуализирован.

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

# 3. Собрать GUI — сейчас 1078 ошибок; после правок корневых причин — итеративно
cmake --build D:\dev\robomongo-build --config Release --target robo3t 2>&1 | `
      Out-File build-scripts\build-robo3t.log -Encoding utf8
```

---

## Дорожная карта после снятия с паузы

1. Исправить 2 корневые причины (см. выше) → пересобрать → править по логу.
2. Добиться успешной сборки `robo3t.exe` (Release x64).
3. Подключить `MongoAdapter` (IMongoAdapter) в `MongoWorker`/`MongoClient`
   вместо легаси-`DBClientBase`.
4. Подключить `ShellAdapter` (IShellAdapter) в `MongoShell`.
5. Перевести хранилище кредов на `DpapiCredentialStore`.
6. Прогнать интеграционную матрицу MongoDB 4.2→9.0 (контейнеры уже подняты).
7. CI/CD (GitHub Actions) → NSIS/ZIP-пакетирование → Draft Release.

---

## ADR

- **ADR-0001**: Замена легаси MongoDB-форка на mongocxx + mongosh — Accepted
- **ADR-0002**: Legacy `mongo::` BSON через wrapper-шим — Proposed

## Git

```
checkpoint: bson shim v2 (BSONObj wrapper, BinDataType scoped enum, ...)
bson_compat: shim progress - BSONObj wrapper class, BSONElement, ...
bson_compat: correct BSONType enum to legacy values for BsonUtils templates
docs: update PAUSE-STATE; remove stray status.txt
checkpoint: modern vcpkg stack builds; adapters library compiles; ...
```
