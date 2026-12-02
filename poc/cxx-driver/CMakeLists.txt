cmake_minimum_required(VERSION 3.17)
project(cxx_driver_slice LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# The vcpkg toolchain file provides find_package for mongo-cxx-driver (4.4.0)
# Target names: mongo::bsoncxx_shared, mongo::mongocxx_shared
# (these are the targets provided by the vcpkg mongo-cxx-driver 4.4.0 package)

find_package(bsoncxx CONFIG REQUIRED)
find_package(mongocxx CONFIG REQUIRED)

add_executable(cxx-slice main.cpp)

target_link_libraries(cxx-slice PRIVATE
    mongo::bsoncxx_shared
    mongo::mongocxx_shared
)

target_include_directories(cxx-slice PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

# Copy DLLs next to the executable for easy running (post-build on Windows)
if(WIN32)
    add_custom_command(TARGET cxx-slice POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:mongo::bsoncxx_shared>
            $<TARGET_FILE:mongo::mongocxx_shared>
            $<TARGET_FILE_DIR:cxx-slice>
    )
endif()