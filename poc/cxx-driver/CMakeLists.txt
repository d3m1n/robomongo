cmake_minimum_required(VERSION 3.17)
project(cxx_driver_slice LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# mongocxx and bsoncxx installed to D:/dev/cxx-install
# Headers are at D:/dev/cxx-install/include/bsoncxx/v_noabi/bsoncxx/...
# Libraries at D:/dev/cxx-install/lib
# DLLs at D:/dev/cxx-install/bin

# The installed config is minimal. Use the exact library names found in
# D:/dev/cxx-install/lib and D:/dev/cxx-install/bin
find_library(BSONCXX_LIB NAMES bsoncxx-v_noabi-rhs-md PATHS D:/dev/cxx-install/lib REQUIRED)
find_library(MONGOCXX_LIB NAMES mongocxx-v_noabi-rhs-md PATHS D:/dev/cxx-install/lib REQUIRED)

# Link directly with the found library files - simpler than imported targets
add_executable(cxx-slice main.cpp)

target_link_libraries(cxx-slice PRIVATE ${BSONCXX_LIB} ${MONGOCXX_LIB})

target_include_directories(cxx-slice PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    D:/dev/cxx-install/include
)

# Copy DLLs next to the executable for easy running (post-build on Windows)
if(WIN32)
    add_custom_command(TARGET cxx-slice POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "D:/dev/cxx-install/bin/bsoncxx-v_noabi-rhs-md.dll"
            "D:/dev/cxx-install/bin/mongocxx-v_noabi-rhs-md.dll"
            $<TARGET_FILE_DIR:cxx-slice>
    )
endif()
