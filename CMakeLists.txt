cmake_minimum_required(VERSION 3.21)
project(QuirewiseLayout VERSION 0.1.0 LANGUAGES C)

# Quirewise Layout: vertical metrics resolution (first extraction slice).
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)
include(CTest)

option(QUIREWISE_LAYOUT_BUILD_SHARED "Build quirewise_layout as a shared library" OFF)
option(QUIREWISE_LAYOUT_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)
option(QUIREWISE_LAYOUT_BUILD_EXAMPLES "Build example programs" OFF)
if(QUIREWISE_LAYOUT_BUILD_SHARED)
    set(QWL_LIBRARY_TYPE SHARED)
else()
    set(QWL_LIBRARY_TYPE STATIC)
endif()

add_library(quirewise_layout ${QWL_LIBRARY_TYPE} src/vertical.c src/vertical_place.c src/horizontal.c src/line_layout.c)
add_library(Quirewise::Layout ALIAS quirewise_layout)
set_target_properties(quirewise_layout PROPERTIES
    EXPORT_NAME Layout
    OUTPUT_NAME quirewise_layout
    POSITION_INDEPENDENT_CODE ON
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF)
target_include_directories(quirewise_layout
    PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
        "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>")
if(QUIREWISE_LAYOUT_BUILD_SHARED)
    target_compile_definitions(quirewise_layout
        PRIVATE QUIREWISE_LAYOUT_EXPORTS
        PUBLIC QUIREWISE_LAYOUT_SHARED)
    if(NOT WIN32)
        set_target_properties(quirewise_layout PROPERTIES
            C_VISIBILITY_PRESET hidden
            VISIBILITY_INLINES_HIDDEN ON)
    endif()
endif()
if(NOT WIN32 AND NOT MSVC)
    target_link_libraries(quirewise_layout PUBLIC m)
endif()

function(qwl_apply_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4)
        if(QUIREWISE_LAYOUT_WARNINGS_AS_ERRORS)
            target_compile_options(${target} PRIVATE /WX)
        endif()
    else()
        target_compile_options(${target} PRIVATE
            -Wall -Wextra -Wpedantic -Wshadow
            -Wstrict-prototypes -Wmissing-prototypes)
        if(QUIREWISE_LAYOUT_WARNINGS_AS_ERRORS)
            target_compile_options(${target} PRIVATE -Werror)
        endif()
    endif()
endfunction()
qwl_apply_warnings(quirewise_layout)

install(TARGETS quirewise_layout EXPORT QuirewiseLayoutTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(FILES include/quirewise/layout/layout.h
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/quirewise/layout)
install(EXPORT QuirewiseLayoutTargets
    NAMESPACE Quirewise::
    FILE QuirewiseLayoutTargets.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/QuirewiseLayout)
configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/QuirewiseLayoutConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/QuirewiseLayoutConfig.cmake"
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/QuirewiseLayout)
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/QuirewiseLayoutConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion)
install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/QuirewiseLayoutConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/QuirewiseLayoutConfigVersion.cmake"
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/QuirewiseLayout)
install(FILES README.md CHANGELOG.md VERSION LICENSE DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/doc/quirewise-layout)
install(DIRECTORY docs/ DESTINATION ${CMAKE_INSTALL_DATAROOTDIR}/doc/quirewise-layout)

if(BUILD_TESTING)
    function(qwl_test name source)
        add_executable(${name} ${source})
        target_link_libraries(${name} PRIVATE Quirewise::Layout)
        qwl_apply_warnings(${name})
        add_test(NAME ${name} COMMAND ${name})
    endfunction()
    qwl_test(quirewise_layout_test tests/layout_test.c)
qwl_test(quirewise_vertical_place_test tests/vertical_place_test.c)
qwl_test(quirewise_horizontal_place_test tests/horizontal_test.c)
qwl_test(quirewise_layout_line_test tests/line_layout_test.c)
qwl_test(quirewise_layout_flow_test tests/flow_layout_test.c)
qwl_test(quirewise_layout_paragraph_test tests/paragraph_layout_test.c)
qwl_test(quirewise_layout_document_flow_test tests/document_flow_test.c)
    include(CheckLanguage)
    check_language(CXX)
    if(CMAKE_CXX_COMPILER)
        enable_language(CXX)
        add_executable(quirewise_layout_cpp_test tests/cpp_test.cpp)
        target_compile_features(quirewise_layout_cpp_test PRIVATE cxx_std_11)
        target_link_libraries(quirewise_layout_cpp_test PRIVATE Quirewise::Layout)
        add_test(NAME quirewise_layout_cpp_test COMMAND quirewise_layout_cpp_test)
        if(CMAKE_BUILD_TYPE)
            set(QWL_CTEST_BUILD_TYPE "${CMAKE_BUILD_TYPE}")
        else()
            set(QWL_CTEST_BUILD_TYPE "Debug")
        endif()
        add_test(NAME quirewise_layout_install_consumer
            COMMAND ${CMAKE_COMMAND}
                "-DQUIREWISE_LAYOUT_SOURCE_DIR=${CMAKE_CURRENT_SOURCE_DIR}"
                "-DQUIREWISE_LAYOUT_BINARY_DIR=${CMAKE_CURRENT_BINARY_DIR}"
                "-DQUIREWISE_LAYOUT_BUILD_TYPE=${QWL_CTEST_BUILD_TYPE}"
                "-DQUIREWISE_LAYOUT_GENERATOR=${CMAKE_GENERATOR}"
                "-DQUIREWISE_LAYOUT_C_COMPILER=${CMAKE_C_COMPILER}"
                "-DQUIREWISE_LAYOUT_CXX_COMPILER=${CMAKE_CXX_COMPILER}"
                "-DQUIREWISE_LAYOUT_EXPECT_SHARED=${QUIREWISE_LAYOUT_BUILD_SHARED}"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/install_consumer.cmake")
        set_tests_properties(quirewise_layout_install_consumer PROPERTIES RUN_SERIAL TRUE)
    endif()
endif()

if(QUIREWISE_LAYOUT_BUILD_EXAMPLES)
    add_executable(quirewise_layout_quickstart examples/quickstart.c)
    target_link_libraries(quirewise_layout_quickstart PRIVATE Quirewise::Layout)
    qwl_apply_warnings(quirewise_layout_quickstart)
endif()
