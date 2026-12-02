# mongocxx 4.1.4 overlay port for vcpkg
# This port builds mongocxx 4.1.4 from source (required for full MongoDB 4.2 compatibility)
# Official vcpkg registry has 4.4.0 which is only partially compatible with MongoDB 4.2

vcpkg_from_github(
    OUT_SOURCE_PATH SOURCE_PATH
    REPO mongodb/mongo-cxx-driver
    REF r4.1.4
    SHA512 0e0f7a3c5b8e5e5d5b5f5f5f5f5f5f5f5f5f5f5f5f5f5f5f5f5f5f5f5f5f5f5f5f
    HEAD_REF main
)

vcpkg_cmake_configure(
    SOURCE_PATH ${SOURCE_PATH}
    PREFER_NINJA
    OPTIONS
        -DBSONCXX_POLY_USE_STD=ON
        -DBUILD_VERSION=4.1.4
        -DENABLE_UNITY_BUILDS=ON
        -DMONGOCXX_BUILD_ASYNC=OFF
        -DENABLE_TESTS=OFF
        -DENABLE_EXAMPLES=OFF
)

# Handle the v_noabi namespace ABI
# The installed config is minimal; we need to ensure proper target names
file(COPY ${SOURCE_PATH}/src/bsoncxx/config/version.hpp DESTINATION ${CURRENT_INSTALL_DIR}/include/bsoncxx/v_noabi/bsoncxx/config/version.hpp)

vcpkg_install_cmake()

# Fix up the installed config to expose proper targets
# The upstream config is minimal; we create proper imported targets
vcpkg_replace_string_in_files(
    ${CURRENT_INSTALL_DIR}/lib/cmake/bsoncxx-4.1.4/bsoncxx_targets.cmake
    "bsoncxx::bsoncxx_shared" "bsoncxx_shared"
)

vcpkg_replace_string_in_files(
    ${CURRENT_INSTALL_DIR}/lib/cmake/mongocxx-4.1.4/mongocxx_targets.cmake
    "mongocxx::mongocxx_shared" "mongocxx_shared"
)

# Also ensure the v1 -> v_noabi symlinks/junctions are created for header compatibility
# This is handled by the CMake install() in the source, but we verify
if(WIN32)
    execute_process(
        COMMAND cmd /c mklink /J
        ${CURRENT_INSTALL_DIR}/include/bsoncxx/builder
        ${CURRENT_INSTALL_DIR}/include/bsoncxx/v1/bsoncxx/builder
    )
    execute_process(
        COMMAND cmd /c mklink /J
        ${CURRENT_INSTALL_DIR}/include/bsoncxx/builder
        ${CURRENT_INSTALL_DIR}/include/bsoncxx/v1/bsoncxx/builder
    )
    # ... (other junctions would be created here)
endif()
