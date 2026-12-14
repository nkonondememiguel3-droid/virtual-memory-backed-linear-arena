cmake_minimum_required(VERSION 3.20)
project(vmbla VERSION 0.1.0 LANGUAGES C) # virtual-memory-backed-linear-arena

# tests and install rules default to ON only when vmbla is the main project,
# not when it is pulled in with add_subdirectory or FetchContent.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(VMBLA_IS_TOP_LEVEL ON)
else()
    set(VMBLA_IS_TOP_LEVEL OFF)
endif()

option(VMBLA_BUILD_TESTS "Build and register the vmbla test program" ${VMBLA_IS_TOP_LEVEL})
option(VMBLA_INSTALL "Generate install rules and the find_package config" ${VMBLA_IS_TOP_LEVEL})
option(VMBLA_DEBUG "Fill memory released by arena_restore with 0xDD" OFF)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(GNUInstallDirs)

# compiler warnings, applied as PRIVATE options so they never end up in the exported package.
set(VMBLA_WARNINGS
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

add_library(${PROJECT_NAME} STATIC vmbla.c)
add_library(vmbla::vmbla ALIAS ${PROJECT_NAME}) # same name in-tree and after find_package.
target_include_directories(${PROJECT_NAME} PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)
target_compile_features(${PROJECT_NAME} PUBLIC c_std_99)
target_compile_options(${PROJECT_NAME} PRIVATE ${VMBLA_WARNINGS})
if(VMBLA_DEBUG)
    target_compile_definitions(${PROJECT_NAME} PRIVATE VMBLA_DEBUG)
endif()

if(VMBLA_BUILD_TESTS)
    enable_testing()
    add_executable(test-vmbla main.c)
    target_link_libraries(test-vmbla PRIVATE ${PROJECT_NAME})
    target_compile_options(test-vmbla PRIVATE ${VMBLA_WARNINGS})
    # lets the test program find the repo files no matter where it is run from.
    target_compile_definitions(test-vmbla PRIVATE VMBLA_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME vmbla COMMAND test-vmbla)
endif()

if(VMBLA_INSTALL)
    include(CMakePackageConfigHelpers)
    set(VMBLA_CMAKE_DIR ${CMAKE_INSTALL_LIBDIR}/cmake/vmbla)

    install(TARGETS ${PROJECT_NAME} EXPORT vmblaTargets
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
        INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
    )
    install(FILES include/vmbla.h DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
    install(EXPORT vmblaTargets NAMESPACE vmbla:: DESTINATION ${VMBLA_CMAKE_DIR})

    configure_package_config_file(cmake/vmblaConfig.cmake.in
        ${CMAKE_CURRENT_BINARY_DIR}/vmblaConfig.cmake
        INSTALL_DESTINATION ${VMBLA_CMAKE_DIR}
    )
    # 0.x: only versions with the same major.minor are treated as compatible.
    write_basic_package_version_file(${CMAKE_CURRENT_BINARY_DIR}/vmblaConfigVersion.cmake
        VERSION ${PROJECT_VERSION}
        COMPATIBILITY SameMinorVersion
    )
    install(FILES
        ${CMAKE_CURRENT_BINARY_DIR}/vmblaConfig.cmake
        ${CMAKE_CURRENT_BINARY_DIR}/vmblaConfigVersion.cmake
        DESTINATION ${VMBLA_CMAKE_DIR}
    )

    # also allow find_package straight from this build tree, without installing.
    export(EXPORT vmblaTargets NAMESPACE vmbla:: FILE ${CMAKE_CURRENT_BINARY_DIR}/vmblaTargets.cmake)
endif()
