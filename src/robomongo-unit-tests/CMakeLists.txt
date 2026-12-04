#########################################
###   Unit Testing with Google Test   ###
#########################################

### --- Important Note
if (SYSTEM_LINUX)        
    message("\n *Note: Currently unit testing is disabled for Linux " 
                "due to MongoDB linking problems")
    return()
endif()

### --- Setup test source files
# New test & source file pairs MUST have the following format: 
#  Test file:   /path/Foo_test.cpp
#  Source file: /path/Foo.cpp or /path/Foo.h
set(ROBO_SRC_DIR ${CMAKE_HOME_DIRECTORY}/src/robomongo)

### --- Setup robo_unit_tests exec.
# Test translation units must be part of the executable so their static
# initializers (TEST() registration) run. Put them directly in the executable.
# The impl lib holds non-test implementation files to avoid duplication.
add_library(robo_unit_tests_impl STATIC
    ${ROBO_SRC_DIR}/utils/RoboCrypt.cpp
    ${ROBO_SRC_DIR}/utils/SimpleCrypt.cpp
    ${ROBO_SRC_DIR}/core/HexUtils.cpp
    ${ROBO_SRC_DIR}/core/utils/LogSink.cpp
    ${ROBO_SRC_DIR}/core/bson_compat/bson_compat.cpp
    ${ROBO_SRC_DIR}/core/adapters/DpapiCredentialStore.cpp
)
add_executable(robo_unit_tests
    ${ROBO_SRC_DIR}/utils/RoboCrypt_test.cpp
    ${ROBO_SRC_DIR}/core/HexUtils_test.cpp
    ${ROBO_SRC_DIR}/core/bson_compat/bson_compat_test.cpp
    ${ROBO_SRC_DIR}/core/adapters/MongoAdapter_test.cpp
    ${ROBO_SRC_DIR}/core/utils/LogSink_test.cpp
)
target_link_libraries(robo_unit_tests PRIVATE robo_unit_tests_impl)

target_include_directories(robo_unit_tests PRIVATE 
    ${CMAKE_HOME_DIRECTORY}/src
    ${ROBO_SRC_DIR}/core/bson_compat
    ${ROBO_SRC_DIR}/core/adapters)
target_include_directories(robo_unit_tests_impl PRIVATE 
    ${CMAKE_HOME_DIRECTORY}/src
    ${ROBO_SRC_DIR}/core/bson_compat
    ${ROBO_SRC_DIR}/core/adapters)

# Implementation lib needs gtest/mongocxx includes
target_link_libraries(robo_unit_tests_impl PRIVATE
    GTest::gtest
    Qt5::Core
    Qt5::Widgets
    mongo::bsoncxx_shared
    mongo::mongocxx_shared)

target_link_libraries(robo_unit_tests
    PRIVATE
        GTest::gtest
        GTest::gmock
        Qt5::Core
        Qt5::Network
        robomongo_adapters
        qscintilla
        Threads::Threads
)
# Provide our own main to avoid GTEST_LINKED_AS_SHARED_LIBRARY propagation from gtest_main.dll
target_sources(robo_unit_tests PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/main.cpp
)

### --- Register tests with CTest
include(GoogleTest)
gtest_discover_tests(robo_unit_tests)