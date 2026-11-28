cmake_minimum_required(VERSION 3.21)
project(IntegrationLab LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Статична бібліотека
add_library(IntegrationLib STATIC
    src/Integration.cpp
    src/IntegrationTask.cpp
)
target_include_directories(IntegrationLib
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# Демонстраційна програма
add_executable(IntegrationDemo demo/main.cpp)
target_link_libraries(IntegrationDemo PRIVATE IntegrationLib)

# Демонстрація антипатернів
add_executable(AntipatternDemo antipattern/main.cpp)

#GoogleTest
find_package(GTest CONFIG REQUIRED)
enable_testing()

add_executable(IntegrationTests tests/IntegrationTests.cpp)
target_link_libraries(IntegrationTests PRIVATE IntegrationLib GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(IntegrationTests)