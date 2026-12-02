cmake_minimum_required(VERSION 3.20)
project(RobomongoModern VERSION 2.0.0 LANGUAGES CXX)

# ============================================================================
# Branding configuration (for future rename)
# ============================================================================
include(cmake/BrandConfig.cmake)

# ============================================================================
# CMake policies and standards
# ============================================================================
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# MSVC warning level
if(MSVC)
    add_compile_options(/W4 /WX /permissive- /guard:cf /DYNAMICBASE /NXCOMPAT)
    # Suppress specific warnings from third-party headers
    add_compile_options(/wd4251 /wd4275 /wd4668 /wd5026 /wd5027 /wd5039 /wd5045)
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

# QScintilla (editor component) - via vcpkg
find_package(QScintilla REQUIRED)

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