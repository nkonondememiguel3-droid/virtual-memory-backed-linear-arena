cmake_minimum_required(VERSION 3.20)
project(vmbla LANGUAGES C) # virtual-memory-backed-linear-arena

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON) 
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# simple interface library for adding compiler warnings.
add_library(vmbla_warnings INTERFACE)
target_compile_options(vmbla_warnings INTERFACE
    $<$<C_COMPILER_ID:MSVC>:/W4 /permissive->
    $<$<OR:$<C_COMPILER_ID:GNU>,$<C_COMPILER_ID:Clang>,$<C_COMPILER_ID:AppleClang>>:
        -Wall
        -Wextra
        -Wpedantic
        -Wshadow
        -Wconversion
        -Wsign-conversion
        -Wdouble-promotion
        -Wformat=2
    >
)

set(SOURCE_FILES 
    vmbla.c 
)
add_library(${PROJECT_NAME} STATIC ${SOURCE_FILES})
target_include_directories(${PROJECT_NAME} PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_compile_features(${PROJECT_NAME} PUBLIC c_std_99)
target_link_libraries(${PROJECT_NAME} PRIVATE vmbla_warnings)

add_executable(test-vmbla main.c)
target_link_libraries(test-vmbla PRIVATE ${PROJECT_NAME} vmbla_warnings)
# lets the test program find the repo files no matter where it is run from.
target_compile_definitions(test-vmbla PRIVATE VMBLA_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
