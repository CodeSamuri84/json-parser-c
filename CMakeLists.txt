cmake_minimum_required(VERSION 3.16)

project(json-parser-c VERSION 1.0.0 LANGUAGES C)

include(GNUInstallDirs)
include(CTest)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(JSON_PARSER_C_BUILD_EXAMPLES "Build example programs" ON)
option(JSON_PARSER_C_BUILD_TESTS "Build tests" ON)

add_library(json_parser
    src/json_value.c
    src/json_lexer.c
    src/json_parser.c
    src/json_serialize.c
)
add_library(json-parser-c::json_parser ALIAS json_parser)

target_include_directories(json_parser
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src
)
if(NOT MSVC)
    target_link_libraries(json_parser PUBLIC m)
    target_compile_options(json_parser PRIVATE -Wall -Wextra -Wpedantic)
endif()
set_target_properties(json_parser PROPERTIES
    VERSION ${PROJECT_VERSION}
    SOVERSION 1
)

if(JSON_PARSER_C_BUILD_EXAMPLES)
    foreach(example basic_build objects arrays parse_file modify serialize)
        add_executable(example_${example} examples/${example}.c)
        target_link_libraries(example_${example} PRIVATE json_parser)
    endforeach()
endif()

if(JSON_PARSER_C_BUILD_TESTS AND BUILD_TESTING)
    add_executable(json_parser_tests tests/test_parser.c)
    target_link_libraries(json_parser_tests PRIVATE json_parser)
    if(MSVC)
        target_compile_options(json_parser_tests PRIVATE /UNDEBUG)
    else()
        target_compile_options(json_parser_tests PRIVATE -UNDEBUG)
    endif()
    add_test(NAME json_parser_tests COMMAND json_parser_tests)
endif()

install(TARGETS json_parser
    EXPORT json_parser_cTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
install(FILES include/json.h DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(EXPORT json_parser_cTargets
    FILE json_parser_cTargets.cmake
    NAMESPACE json-parser-c::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/json-parser-c
)
