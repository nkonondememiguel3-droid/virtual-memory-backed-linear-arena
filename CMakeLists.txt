cmake_minimum_required(VERSION 3.20)
project(vmbla LANGUAGES C) # virtual-memory-backed-linear-arena

if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    set(VMBLA_IS_TOP_LEVEL ON)
else()
    set(VMBLA_IS_TOP_LEVEL OFF)
endif()
option(VMBLA_BUILD_TESTS "Build and register the vmbla test program" ${VMBLA_IS_TOP_LEVEL})

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
# set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(VMBLA_WARNINGS
    "$<$<C_COMPILER_ID:MSVC>:/W4>"
    "$<$<C_COMPILER_ID:GNU,Clang,AppleClang>:-Wall;-Wextra;-Wpedantic;-Wshadow;-Wconversion;-Wsign-conversion;-Wdouble-promotion;-Wformat=2>"
)

add_library(${PROJECT_NAME} STATIC vmbla.c arrayStack.c)
target_include_directories(${PROJECT_NAME} PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_options(${PROJECT_NAME} PRIVATE ${VMBLA_WARNINGS})

if(VMBLA_BUILD_TESTS)
    enable_testing()
    add_subdirectory(externals/c-unity-test-framework)

    function(vmbla_add_test test_name source_file)
        add_executable(${test_name} ${source_file})
        target_link_libraries(${test_name} PRIVATE ${PROJECT_NAME} c-unity-test-framework)
        target_compile_options(${test_name} PRIVATE ${VMBLA_WARNINGS})
        add_test(NAME ${test_name} COMMAND ${test_name})
    endfunction()

    # vmbla_add_test(test-vmbla tests/main-test.c)
    # vmbla_add_test(test-hello tests/hello-test.c)
    vmbla_add_test(test-arrayStack tests/arrayStack-test.c)
endif()

