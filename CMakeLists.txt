cmake_minimum_required(VERSION 3.10)

project(LogLibrary)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(SOURCES
    src/logger.cpp
    src/test.cpp
    src/thread_pool.cpp
)

add_executable(${CMAKE_PROJECT_NAME} ${SOURCES})

find_package(Threads REQUIRED)
target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE Threads::Threads)

target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE ${PROJECT_SOURCE_DIR}/include)

target_compile_options(${CMAKE_PROJECT_NAME} PRIVATE -Wall -Wextra)
