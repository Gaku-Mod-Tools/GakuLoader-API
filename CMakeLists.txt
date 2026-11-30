cmake_minimum_required(VERSION 3.20)

project(GakuLoaderAPI
    VERSION 0.1.0
    DESCRIPTION "Public C ABI and Developer Preview contracts for GakuLoader"
    LANGUAGES C CXX
)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

add_library(GakuLoaderAPI INTERFACE)
add_library(GakuLoader::API ALIAS GakuLoaderAPI)

target_include_directories(GakuLoaderAPI
    INTERFACE
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

target_compile_features(GakuLoaderAPI INTERFACE c_std_11)

option(GAKULOADER_API_BUILD_TESTS "Build GakuLoader-API ABI layout and C++ compatibility tests" OFF)

if(GAKULOADER_API_BUILD_TESTS)
    enable_testing()

    add_executable(c_abi_layout_test tests/c_abi_layout_test.c)
    target_link_libraries(c_abi_layout_test PRIVATE GakuLoader::API)
    set_target_properties(c_abi_layout_test PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED ON
        C_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(c_abi_layout_test PRIVATE /utf-8 /W4 /WX)
    else()
        target_compile_options(c_abi_layout_test PRIVATE -Wall -Wextra -Werror)
    endif()
    add_test(NAME c_abi_layout_test COMMAND c_abi_layout_test)

    add_executable(cpp_compat_test tests/cpp_compat_test.cpp)
    target_link_libraries(cpp_compat_test PRIVATE GakuLoader::API)
    set_target_properties(cpp_compat_test PROPERTIES
        CXX_STANDARD 20
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS OFF
    )
    if(MSVC)
        target_compile_options(cpp_compat_test PRIVATE /utf-8 /W4 /WX)
    else()
        target_compile_options(cpp_compat_test PRIVATE -Wall -Wextra -Werror)
    endif()
    add_test(NAME cpp_compat_test COMMAND cpp_compat_test)
endif()

install(TARGETS GakuLoaderAPI
    EXPORT GakuLoaderAPITargets
)

install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/include/"
    DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
    FILES_MATCHING
    PATTERN "*.h"
    PATTERN "*.hpp"
)

install(EXPORT GakuLoaderAPITargets
    FILE GakuLoaderAPITargets.cmake
    NAMESPACE GakuLoader::
    DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/GakuLoaderAPI"
)

configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/GakuLoaderAPIConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/GakuLoaderAPIConfig.cmake"
    INSTALL_DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/GakuLoaderAPI"
)

write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/GakuLoaderAPIConfigVersion.cmake"
    VERSION "${PROJECT_VERSION}"
    COMPATIBILITY SameMinorVersion
)

install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/GakuLoaderAPIConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/GakuLoaderAPIConfigVersion.cmake"
    DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/GakuLoaderAPI"
)
