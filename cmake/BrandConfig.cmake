# BrandConfig.cmake
# Centralized branding configuration for easy future renaming

# Product display name (shown in UI, window titles, etc.)
set(PRODUCT_DISPLAY_NAME "Robo 3T" CACHE STRING "Application display name")

# Executable name (binary name on disk)
set(PRODUCT_EXECUTABLE_NAME "robo3t" CACHE STRING "Binary/executable name")

# Application ID (used for settings directory, registry keys, AppUserModelId)
set(PRODUCT_APP_ID "com.robomongo.robo3t" CACHE STRING "Application ID / settings namespace")

# Installer display name (NSIS, etc.)
set(PRODUCT_INSTALLER_NAME "Robo 3T" CACHE STRING "Installer display name")

# Publisher name (code signing, installer metadata)
set(PRODUCT_PUBLISHER "Robo 3T Contributors" CACHE STRING "Code signing publisher name")

# Website URL
set(PRODUCT_URL "https://github.com/d3m1n/robomongo" CACHE STRING "Product website URL")

# Update check URL
set(PRODUCT_UPDATE_URL "https://updates.robomongo.org" CACHE STRING "Update check URL")

# Icon resource path (relative to resources)
set(PRODUCT_ICON_RESOURCE ":/icons/robomongo.ico" CACHE STRING "Application icon resource path")

# Qt version note: Using Qt 5.15 LTS (vcpkg) for now; Qt 6.5+ LTS planned for future
# This file will be updated when Qt 6 migration is complete

# Settings directory format: %APPDATA%/${PRODUCT_APP_ID}/${PROJECT_VERSION_SHORT}/
# e.g., %APPDATA%/com.robomongo.robo3t/2.0/

# Derived values (don't edit)
set(PROJECT_VERSION_SHORT "${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}")
set(PROJECT_NAME_LOWERCASE "robo3t")

# These are injected via target_compile_definitions in src/robomongo/CMakeLists.txt