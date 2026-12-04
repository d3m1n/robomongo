#Adapters library
cmake_minimum_required(VERSION 3.17)

# Enable Qt meta-object compiler for this target
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

set(ADAPTER_SOURCES
    Result.h
    IMongoAdapter.h
    MongoAdapter.h
    MongoAdapter.cpp
    IShellAdapter.h
    ICredentialStore.h
    DpapiCredentialStore.h
    DpapiCredentialStore.cpp
    ShellAdapter.h
    ShellAdapter.cpp
    UriParser.h
    UriParser.cpp
)

# Find nlohmann_json for DpapiCredentialStore JSON serialization
find_package(nlohmann_json REQUIRED)
find_package(Qt5Core REQUIRED)

# Create adapters library
add_library(robomongo_adapters STATIC ${ADAPTER_SOURCES})

target_include_directories(robomongo_adapters
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_SOURCE_DIR}/src/robomongo  # For MongoShellResult.h access
)

target_link_libraries(robomongo_adapters PUBLIC
    nlohmann_json::nlohmann_json
    Qt5::Core
    Qt5::Network
    mongo::bsoncxx_shared
    mongo::mongocxx_shared
)

# Windows-specific: link against Crypt32 for DPAPI
if(WIN32)
    target_link_libraries(robomongo_adapters PRIVATE Crypt32.lib)
endif()

# Install headers
install(FILES
    IMongoAdapter.h
    MongoAdapter.h
    IShellAdapter.h
    ICredentialStore.h
    DpapiCredentialStore.h
    DESTINATION include/robomongo/adapters
)

# Install library
install(TARGETS robomongo_adapters
    ARCHIVE DESTINATION lib
    LIBRARY DESTINATION bin
    RUNTIME DESTINATION bin
)

# Copy mongosh bridge script to the adapter build directory for ShellAdapter
add_custom_command(
    TARGET robomongo_adapters POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:robomongo_adapters>/bridge
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_SOURCE_DIR}/poc/mongosh-ipc/bridge/bridge.js
        $<TARGET_FILE_DIR:robomongo_adapters>/bridge/bridge.js
    COMMENT "Copy mongosh IPC bridge script to adapter lib dir"
)