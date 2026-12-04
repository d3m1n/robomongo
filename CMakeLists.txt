cmake_minimum_required(VERSION 3.20)
project(RobomongoModern VERSION 2.0.0 LANGUAGES CXX C)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/cmake")

# ============================================================================
# Branding configuration (for future rename)
# ============================================================================
include(cmake/BrandConfig.cmake)

# Current year for copyright strings (exe resources, bundle metadata,
# compile definitions) - computed once, globally (previously only computed
# inside the APPLE branch, leaving an empty year elsewhere).
string(TIMESTAMP CURRENT_YEAR "%Y")

# ============================================================================
# CMake policies and standards
# ============================================================================
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# MSVC warning level
if(MSVC)
    add_compile_options(/W4 /permissive- /guard:cf /DYNAMICBASE /NXCOMPAT)
    # Suppress specific warnings from third-party headers and legacy Robo 3T code
    add_compile_options(/wd4251 /wd4275 /wd4668 /wd5026 /wd5027 /wd5039 /wd5045)
    add_compile_options(/wd4996 /wd4267 /wd4100 /wd4456 /wd4244 /wd4245 /wd4189 /wd4800)
    # Prevent windows.h min/max macros from breaking std::numeric_limits etc.
    add_compile_definitions(NOMINMAX WIN32_LEAN_AND_MEAN)
endif()

# ============================================================================
# Platform detection (from RobomongoDefaults)
# ============================================================================
if(CMAKE_SYSTEM_NAME MATCHES "Darwin")
    set(SYSTEM_MACOSX TRUE)
elseif(CMAKE_SYSTEM_NAME MATCHES "Windows")
    set(SYSTEM_WINDOWS TRUE)
elseif(CMAKE_SYSTEM_NAME MATCHES "Linux")
    set(SYSTEM_LINUX TRUE)
elseif(CMAKE_SYSTEM_NAME MATCHES "FreeBSD")
    set(SYSTEM_FREEBSD TRUE)
    set(SYSTEM_BSD TRUE)
elseif(CMAKE_SYSTEM_NAME MATCHES "OpenBSD")
    set(SYSTEM_OPENBSD TRUE)
    set(SYSTEM_BSD TRUE)
elseif(CMAKE_SYSTEM_NAME MATCHES "NetBSD")
    set(SYSTEM_NETBSD TRUE)
    set(SYSTEM_BSD TRUE)
endif()

# Build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

# ============================================================================
# vcpkg-based dependencies (modern stack)
# ============================================================================
# The vcpkg toolchain file provides find_package for:
#   - qt5-base, qt5-svg, qt5-tools (Qt 5.15 LTS)
#   - bsoncxx, mongocxx (mongo-cxx-driver 4.4.0)
#   - openssl, libssh2, nlohmann_json, fmt, gtest

# Qt5 (using 5.15 LTS via vcpkg)
find_package(Qt5Core REQUIRED)
find_package(Qt5Gui REQUIRED)
find_package(Qt5Widgets REQUIRED)
find_package(Qt5PrintSupport REQUIRED)
find_package(Qt5Network REQUIRED)
find_package(Qt5Xml REQUIRED)
find_package(Qt5Svg REQUIRED)

# MongoDB modern driver (mongocxx 4.4.0 via vcpkg)
find_package(bsoncxx CONFIG REQUIRED)
find_package(mongocxx CONFIG REQUIRED)

# OpenSSL 3.x
find_package(OpenSSL REQUIRED)

# libssh2
find_package(libssh2 REQUIRED)

# JSON, formatting, testing
find_package(nlohmann_json REQUIRED)
find_package(fmt REQUIRED)
find_package(GTest REQUIRED)

# QScintilla (editor component) - embedded 2.8.4 sources built against Qt5
# (the vcpkg qscintilla port links against Qt6 qtbase, incompatible with Qt5 app)
add_subdirectory(src/third-party/qscintilla-2.8.4)

# QJson (legacy JSON parser used by SettingsManager - to be replaced with nlohmann-json)
add_subdirectory(src/third-party/qjson-0.8.1)

# ============================================================================
# Legacy third-party (to be removed in Phase 3)
# ============================================================================
# SSH tunnel implementation (to be replaced by adapter)
add_subdirectory(src/robomongo/ssh)

# ============================================================================
# Core libraries
# ============================================================================
add_subdirectory(src/robomongo/core/adapters)

# ============================================================================
# Main application
# ============================================================================
add_subdirectory(src/robomongo)

# ============================================================================
# Tests
# ============================================================================
enable_testing()
add_subdirectory(src/robomongo-unit-tests)

# ============================================================================
# Configuration summary
# ============================================================================
include(RobomongoConfigurationSummary)