set(LIB_SOURCE unity.c)
add_library(c-unity-test-framework ${LIB_SOURCE})

set_target_properties(c-unity-test-framework PROPERTIES
    CMAKE_C_STANDARD 99
    CMAKE_C_STANDARD_REQUIRED ON
    CMAKE_C_EXTENSIONS  OFF
)

target_include_directories(c-unity-test-framework PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
