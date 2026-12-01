# Unit tests for ZeroGM services and model code. No LVGL or SDL needed.

FetchContent_Declare(
    doctest
    GIT_REPOSITORY https://github.com/doctest/doctest.git
    GIT_TAG        v2.4.11
    GIT_SHALLOW    TRUE
)
FetchContent_GetProperties(doctest)
if(NOT doctest_POPULATED)
    if(POLICY CMP0169)
        cmake_policy(PUSH)
        cmake_policy(SET CMP0169 OLD)
    endif()
    # Only the single header is needed; skip doctest's own CMake project.
    FetchContent_Populate(doctest)
    if(POLICY CMP0169)
        cmake_policy(POP)
    endif()
endif()

file(GLOB TEST_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    # Cardputer Zero keyboard map (pure code, Linux key codes).
    list(APPEND TEST_SOURCES "${PROJECT_SOURCE_DIR}/src/platform/keymap/cp0_keymap.cpp")
else()
    list(FILTER TEST_SOURCES EXCLUDE REGEX "keymap_test\\.cpp$")
endif()

add_executable(zerogm_tests ${TEST_SOURCES})

target_include_directories(zerogm_tests PRIVATE "${doctest_SOURCE_DIR}" "${PROJECT_SOURCE_DIR}/src/platform/keymap")

target_link_libraries(zerogm_tests
    PRIVATE
        ${PROJECT_NAME}_services
        ${PROJECT_NAME}_model
)

target_compile_definitions(zerogm_tests
    PRIVATE
        ZEROGM_SOURCE_DATA_DIR="${PROJECT_SOURCE_DIR}/assets/data"
)

add_test(NAME zerogm_tests COMMAND zerogm_tests)
