cmake_minimum_required(VERSION 3.20)
project(vmbla LANGUAGES C) # virtual-memory-backed-linear-arena

option(VMBLA_BUILD_TESTS "Build and register the vmbla test program" ON)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(VMBLA_WARNINGS
    $<$<C_COMPILER_ID:MSVC>:/W4 /permissive->
    $<$<OR:$<C_COMPILER_ID:GNU>,$<C_COMPILER_ID:Clang>,$<C_COMPILER_ID:AppleClang>>:
    -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion -Wdouble-promotion -Wformat=2
    >
)

add_library(${PROJECT_NAME} STATIC vmbla.c arrayStack.c)
target_include_directories(${PROJECT_NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_options(${PROJECT_NAME} PRIVATE ${VMBLA_WARNINGS})

if(VMBLA_BUILD_TESTS)
    add_subdirectory(externals/c-unity-test-framework)

    function(vmbla_add_test test_name source_file)
        add_executable(${test_name} ${source_file})
        target_link_libraries(${test_name} PRIVATE ${PROJECT_NAME} c-unity-test-framework)
        target_compile_options(${test_name} PRIVATE ${VMBLA_WARNINGS})
        add_test(NAME ${test_name} COMMAND ${test_name})
    endfunction()

    vmbla_add_test(test-vmbla tests/main-test.c)
    # vmbla_add_test(test-hello tests/hello-test.c)
    vmbla_add_test(test-list tests/arrayStack-test.c)

endif()

