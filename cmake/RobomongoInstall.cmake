# Note for maintainers
# --------------------
#
# Do not use absolute paths in DESTINATION arguments for install() command.
# Because the same install code will be executed again by CPack. And CPack will
# change internally CMAKE_INSTALL_PREFIX to point to some temporary folder
# for package content.
#
#


# Temporary change
set(CMAKE_INSTALL_PREFIX "${CMAKE_BINARY_DIR}/install"
    CACHE STRING "Install path prefix, prepended onto install directories"
    FORCE)

if(SYSTEM_LINUX)
    set(bin_dir             bin)
    set(lib_dir             lib)
    set(resources_dir       share)
    set(license_dir         .)

    set(qt_plugins_dir      ${lib_dir})
    set(qt_conf_dir         ${bin_dir})
    set(qt_conf_plugins     "../lib")
elseif(SYSTEM_MACOSX)
    set(bundle_name         "Robo 3T.app")
    set(contents_path       ${bundle_name}/Contents)

    set(bin_dir             ${contents_path}/MacOS)
    set(styles_dir          ${contents_path}/MacOS/styles)
    set(lib_dir             ${contents_path}/Frameworks)
    set(resources_dir       ${contents_path}/Resources)
    set(license_dir         ${resources_dir})

    set(qt_plugins_dir      ${contents_path}/PlugIns/Qt)
    set(qt_conf_dir         ${resources_dir})
    set(qt_conf_plugins     "PlugIns/Qt")
elseif(SYSTEM_WINDOWS)
    set(bin_dir             .)
    set(styles_dir          ${bin_dir}/styles)
    set(lib_dir             .)
    set(resources_dir       ./resources)
    set(license_dir         .)

    set(qt_plugins_dir      ${lib_dir})
    set(qt_conf_dir         ${bin_dir})
    set(qt_conf_plugins     .)
endif()

# Generate qt.conf file
configure_file(
    "${CMAKE_SOURCE_DIR}/install/qt.conf.in"
    "${CMAKE_BINARY_DIR}/qt.conf")

# Install qt.conf file
install(
    FILES       "${CMAKE_BINARY_DIR}/qt.conf"
    DESTINATION "${qt_conf_dir}")

# Install OpenSSL dynamic lib files
if(SYSTEM_WINDOWS)
    # vcpkg OpenSSL 3.x runtime DLLs live in the installed tree's bin dir
    # (e.g. libssl-3-x64.dll / libcrypto-3-x64.dll). Ship the release runtime
    # regardless of build config (standard redistribution practice).
    # NOTE: OpenSSL_VERSION is not set by vcpkg's config-mode find_package,
    # so the check is based on the files actually being present.
    file(GLOB _OPENSSL_RUNTIME_DLLS
        "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/bin/libssl-*.dll"
        "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/bin/libcrypto-*.dll")
    if(_OPENSSL_RUNTIME_DLLS)
        install(
            FILES 
            ${_OPENSSL_RUNTIME_DLLS}
            DESTINATION ${bin_dir})
    else()
        # Legacy OpenSSL 1.1 layout (pre-vcpkg builds)
        install(
            FILES 
            "${OpenSSL_DIR}/libssl-1_1-x64.dll"
            "${OpenSSL_DIR}/libcrypto-1_1-x64.dll"
            DESTINATION ${bin_dir})
    endif()
elseif(SYSTEM_MACOSX)
    install(
        FILES 
        "${OpenSSL_DIR}/libssl.1.1.dylib"
        "${OpenSSL_DIR}/libcrypto.1.1.dylib"
        DESTINATION ${lib_dir}/lib)
elseif(SYSTEM_LINUX)
    install(
        FILES 
        "${OpenSSL_DIR}/libssl.so"
        "${OpenSSL_DIR}/libssl.so.1.0.0"        
        "${OpenSSL_DIR}/libcrypto.so"        
        "${OpenSSL_DIR}/libcrypto.so.1.0.0"
        DESTINATION ${lib_dir})         
endif()

# Install vcpkg runtime DLLs for the application's dependency closure.
#
# The list is the transitive DLL closure of robo3t.exe (verified with
# dumpbin /dependents, 2026-12-04):
#   robo3t.exe -> mongocxx1-v1-rhi-md, bsoncxx1-v1-rhi-md, libssh2
#   mongocxx1-v1-rhi-md -> mongoc2, bson2, bsoncxx1-v1-rhi-md
#   mongoc2 -> bson2, libssl-3-x64, libcrypto-3-x64, libz, utf8proc
#   libssh2 -> libz
#   Qt5Gui -> harfbuzz, libpng16, md4c, libz
#   harfbuzz -> freetype ; freetype -> libz, bz2, libpng16, brotlidec
#   brotlidec -> brotlicommon
# libssl/libcrypto are handled by the OpenSSL rule above; Qt5* by install_qt_lib.
# Keep this list in sync when dependencies change; a missing DLL here means
# robo3t.exe cannot start from the staged/packaged tree.
if(SYSTEM_WINDOWS)
    set(_VCPKG_RUNTIME_DLLS
        mongocxx1-v1-rhi-md.dll
        bsoncxx1-v1-rhi-md.dll
        mongoc2.dll
        bson2.dll
        libssh2.dll
        libz.dll
        utf8proc.dll
        harfbuzz.dll
        libpng16.dll
        md4c.dll
        freetype.dll
        bz2.dll
        brotlidec.dll
        brotlicommon.dll
        double-conversion.dll
        pcre2-16.dll
    )
    set(_VCPKG_RUNTIME_FILES)
    foreach(_dll IN LISTS _VCPKG_RUNTIME_DLLS)
        set(_candidate "${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/bin/${_dll}")
        if(EXISTS "${_candidate}")
            list(APPEND _VCPKG_RUNTIME_FILES "${_candidate}")
        else()
            message(WARNING "vcpkg runtime DLL not found (staged install will not start): ${_candidate}")
        endif()
    endforeach()
    if(_VCPKG_RUNTIME_FILES)
        install(FILES ${_VCPKG_RUNTIME_FILES} DESTINATION ${bin_dir})
    endif()

    # mongosh IPC bridge script (ShellAdapter searches <app>/bridge/bridge.js)
    install(
        FILES "${CMAKE_SOURCE_DIR}/poc/mongosh-ipc/bridge/bridge.js"
        DESTINATION "${bin_dir}/bridge")
endif()

# Install binary
install(
    TARGETS ${PRODUCT_EXECUTABLE_NAME}
    RUNTIME DESTINATION ${bin_dir}
    BUNDLE DESTINATION .)

# Install license, copyright and changelogs files
install(
    FILES
        ${CMAKE_SOURCE_DIR}/LICENSE
        ${CMAKE_SOURCE_DIR}/COPYRIGHT
        ${CMAKE_SOURCE_DIR}/CHANGELOG
        ${CMAKE_SOURCE_DIR}/DESCRIPTION
    DESTINATION ${license_dir})

# Install third-party notices (generated by build-scripts/generate-sbom.ps1
# from the vcpkg manifest-mode install tree; SPDX SBOM stays alongside the
# release artifacts). Guarded like the Qt resources above: regeneration is a
# release step, packaging still works without the file present.
if(EXISTS "${CMAKE_SOURCE_DIR}/release/sbom/THIRD-PARTY-NOTICES.txt")
    install(
        FILES       "${CMAKE_SOURCE_DIR}/release/sbom/THIRD-PARTY-NOTICES.txt"
        DESTINATION ${license_dir})
else()
    message(STATUS "THIRD-PARTY-NOTICES.txt not generated yet - skipped from install (run build-scripts/generate-sbom.ps1)")
endif()

# Install common dependencies
SET(QT_LIBS Core Gui Widgets PrintSupport Network Xml)
if(NOT SYSTEM_LINUX)
    SET(QT_LIBS ${QT_LIBS} WebEngineWidgets WebEngineCore Quick 
                           QuickWidgets WebChannel Qml Positioning)
endif()
install_qt_lib(${QT_LIBS})
install_qt_plugins(QGifPlugin QICOPlugin)
install_icu_libs()
set(QT_STYLES_DIR ${Qt5Core_DIR}/../../../plugins/styles/)
set(QT_BIN_DIR ${Qt5Core_DIR}/../../../bin/)
set(QT_RESOURCES_DIR ${Qt5Core_DIR}/../../../resources/)

if(SYSTEM_LINUX)
    install_qt_lib(XcbQpa DBus)
    install_qt_plugins(
        QXcbIntegrationPlugin)
        
    install(
        FILES
            "/usr/lib/x86_64-linux-gnu/libstdc++.so.6"
            "/usr/lib/x86_64-linux-gnu/libstdc++.so.6.0.28"              
        DESTINATION ${lib_dir})
elseif(SYSTEM_MACOSX)
    install_qt_lib(MacExtras DBus)
    install_qt_plugins(
        QCocoaIntegrationPlugin
        QMinimalIntegrationPlugin
        QOffscreenIntegrationPlugin)

    # Install icon
    install(
        FILES       "${CMAKE_SOURCE_DIR}/install/macosx/robomongo.icns"
        DESTINATION "${resources_dir}")

    # Install styles    
    install(FILES "${QT_STYLES_DIR}/libqmacstyle.dylib" DESTINATION ${styles_dir})
elseif(SYSTEM_WINDOWS)
    install_qt_plugins(
        QWindowsIntegrationPlugin
        QMinimalIntegrationPlugin
        QOffscreenIntegrationPlugin)

    # Qt WebEngine / ANGLE dependencies - only present in legacy Qt SDK
    # builds; absent from the vcpkg qt5-base stack, so install only what exists.
    if(EXISTS "${QT_RESOURCES_DIR}")
        install(DIRECTORY ${QT_RESOURCES_DIR} DESTINATION ${resources_dir})
    else()
        message(STATUS "Qt resources dir not present - skipped from install")
    endif()
    set(_QT_WIN_EXTRA_DLLS "")
    foreach(_qt_dll_name libEGL.dll libGLESv2.dll opengl32sw.dll QtWebEngineProcess.exe)
        if(EXISTS "${QT_BIN_DIR}${_qt_dll_name}")
            list(APPEND _QT_WIN_EXTRA_DLLS "${QT_BIN_DIR}${_qt_dll_name}")
        endif()
    endforeach()
    if(_QT_WIN_EXTRA_DLLS)
        install(FILES ${_QT_WIN_EXTRA_DLLS} DESTINATION ${bin_dir})
    endif()

    # Install Styles
    install(FILES "${QT_STYLES_DIR}/qwindowsvistastyle.dll" DESTINATION ${styles_dir})

    # Install runtime libraries:
    # msvcp120.dll
    # msvcr120.dll
    set(CMAKE_INSTALL_SYSTEM_RUNTIME_DESTINATION .)
    include(InstallRequiredSystemLibraries)
endif()
