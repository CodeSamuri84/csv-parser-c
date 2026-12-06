cmake_minimum_required(VERSION 3.25)

project(csv
    VERSION 1.0.0
    DESCRIPTION "A small, dependency-free CSV reader and writer for C"
    LANGUAGES C
)

option(CSV_BUILD_EXAMPLES "Build the example program" ${PROJECT_IS_TOP_LEVEL})
option(CSV_BUILD_TESTS    "Build the tests"           ${PROJECT_IS_TOP_LEVEL})
option(CSV_INSTALL        "Generate install rules"    ${PROJECT_IS_TOP_LEVEL})

if (PROJECT_IS_TOP_LEVEL)
    set(CMAKE_EXPORT_COMPILE_COMMANDS ON)   # used by clangd (see .clangd)
endif()

# ---------------------------------------------------------------- library
add_library(csv
    src/csv_reader.c
    src/csv_writer.c
    src/csv_parser.c
    src/csv_util.c
)
add_library(csv::csv ALIAS csv)

target_include_directories(csv
    PUBLIC  ${CMAKE_CURRENT_SOURCE_DIR}/include
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src
)

set_target_properties(csv PROPERTIES
    C_STANDARD          17
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS        OFF
)

if (CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(csv PRIVATE -Wall -Wextra -Wpedantic)
elseif (MSVC)
    target_compile_options(csv PRIVATE /W4)
    target_compile_definitions(csv PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()

# ---------------------------------------------------------------- example
if (CSV_BUILD_EXAMPLES)
    add_executable(csv_example examples/main.c)
    target_link_libraries(csv_example PRIVATE csv)
    set_target_properties(csv_example PROPERTIES
        C_STANDARD 17 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
    if (MSVC)
        target_compile_definitions(csv_example PRIVATE _CRT_SECURE_NO_WARNINGS)
    endif()
endif()

# ---------------------------------------------------------------- tests
if (CSV_BUILD_TESTS)
    enable_testing()
    add_executable(csv_tests tests/test_csv.c)
    target_link_libraries(csv_tests PRIVATE csv)
    set_target_properties(csv_tests PROPERTIES
        C_STANDARD 17 C_STANDARD_REQUIRED ON C_EXTENSIONS OFF)
    if (MSVC)
        target_compile_definitions(csv_tests PRIVATE _CRT_SECURE_NO_WARNINGS)
    endif()
    add_test(NAME csv_tests COMMAND csv_tests)
endif()

# ---------------------------------------------------------------- install
if (CSV_INSTALL)
    include(GNUInstallDirs)
    install(TARGETS csv
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    )
    install(FILES include/csv.h DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
endif()
