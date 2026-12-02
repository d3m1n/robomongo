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
set(SOURCES_TEST
    ${ROBO_SRC_DIR}/utils/RoboCrypt_test.cpp
    ${ROBO_SRC_DIR}/core/HexUtils_test.cpp
    ${ROBO_SRC_DIR}/core/bson_compat/bson_compat.cpp
    ${ROBO_SRC_DIR}/core/adapters/DpapiCredentialStore.cpp
)

### --- Setup robo_unit_tests exec.
add_executable(robo_unit_tests ${SOURCES_TEST})
target_include_directories(robo_unit_tests PRIVATE 
    ${CMAKE_HOME_DIRECTORY}/src
    ${ROBO_SRC_DIR}/core/bson_compat
    ${ROBO_SRC_DIR}/core/adapters)

target_link_libraries(robo_unit_tests
    PRIVATE
        GTest::gtest
        GTest::gtest_main
        GTest::gmock
        Qt5::Core
        Qt5::Network
        robomongo_adapters
        qscintilla
        Threads::Threads
)

### --- Register tests with CTest
include(GoogleTest)
gtest_discover_tests(robo_unit_tests)
