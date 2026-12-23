# Copyright Contributors to the Open Shading Language project.
# SPDX-License-Identifier: BSD-3-Clause

cmake_minimum_required(VERSION 3.23)

project(BSDL VERSION 0.1.0 LANGUAGES CXX)

option(BSDL_BUILD_TOOLS "Build bsdltool and its associated tests" ON)
option(BSDL_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" ON)
if(BSDL_WARNINGS_AS_ERRORS)
    if(MSVC)
        add_compile_options(/WX)
    else()
        # -Wno-error=cpp keeps intentional #warning directives from failing the build
        # while still treating code-quality diagnostics as errors.
        add_compile_options(-Werror -Wno-error=cpp)
    endif()
endif()

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/compile_commands.json")
    file(CREATE_LINK
        "${CMAKE_CURRENT_BINARY_DIR}/compile_commands.json"
        "${CMAKE_CURRENT_SOURCE_DIR}/compile_commands.json"
        SYMBOLIC
    )
endif()

include(GNUInstallDirs)
include(CTest)
include(CMakePackageConfigHelpers)

find_package(Imath CONFIG REQUIRED)

add_subdirectory(core)
if(BSDL_BUILD_TOOLS)
    find_package(ZLIB REQUIRED)
    add_subdirectory(bsdltool)
endif()

configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/BSDLConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/BSDLConfig.cmake"
    INSTALL_DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/BSDL"
)
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/BSDLConfigVersion.cmake"
    VERSION "${PROJECT_VERSION}"
    COMPATIBILITY SameMajorVersion
)
install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/BSDLConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/BSDLConfigVersion.cmake"
    DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/BSDL"
)

if(BUILD_TESTING)
    add_subdirectory(testsuite)
endif()
