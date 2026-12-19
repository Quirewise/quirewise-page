cmake_minimum_required(VERSION 3.21)
project(QuirewisePage VERSION 0.9.0 LANGUAGES C)

# Page provider. The v0.3 page/pdg/comic readers are absorbed into src/v03 and
# compiled under the qwpage_* namespace; archive/image/compression/crypto calls
# route to the absorbed packages.

option(QUIREWISE_BUILD_SHARED "Build Quirewise libraries as shared libraries" OFF)
if(QUIREWISE_BUILD_SHARED)
    set(QW_LIBRARY_TYPE SHARED)
else()
    set(QW_LIBRARY_TYPE STATIC)
endif()

include(CTest)
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

if(NOT TARGET Quirewise::Core)
    if(QUIREWISE_CORE_SOURCE_DIR)
        add_subdirectory("${QUIREWISE_CORE_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/quirewise-core")
    else()
        find_package(QuirewiseCore CONFIG REQUIRED)
    endif()
endif()
if(NOT TARGET Quirewise::Types)
    if(QUIREWISE_TYPES_SOURCE_DIR)
        add_subdirectory("${QUIREWISE_TYPES_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/quirewise-types")
    else()
        find_package(QuirewiseTypes CONFIG REQUIRED)
    endif()
endif()
if(NOT TARGET Quirewise::Deflate)
    if(QUIREWISE_DEFLATE_SOURCE_DIR)
        add_subdirectory("${QUIREWISE_DEFLATE_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/quirewise-deflate")
    else()
        find_package(QuirewiseDeflate CONFIG REQUIRED)
    endif()
endif()
if(NOT TARGET Quirewise::Crypto)
    if(QUIREWISE_CRYPTO_SOURCE_DIR)
        add_subdirectory("${QUIREWISE_CRYPTO_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/quirewise-crypto")
    else()
        find_package(QuirewiseCrypto CONFIG REQUIRED)
    endif()
endif()
if(NOT TARGET Quirewise::Archive)
    if(QUIREWISE_ARCHIVE_SOURCE_DIR)
        add_subdirectory("${QUIREWISE_ARCHIVE_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/quirewise-archive")
    else()
        find_package(QuirewiseArchive CONFIG REQUIRED)
    endif()
endif()
if(NOT TARGET Quirewise::Image)
    if(QUIREWISE_IMAGE_SOURCE_DIR)
        add_subdirectory("${QUIREWISE_IMAGE_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/quirewise-image")
    else()
        find_package(QuirewiseImage CONFIG REQUIRED)
    endif()
endif()

file(GLOB_RECURSE QW_PAGE_ABSORBED CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/v03/page/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/v03/comic/*.c")

add_library(quirewise_page ${QW_LIBRARY_TYPE}
    src/page_provider.c
    src/page_reader.c
    src/page_image.c
    src/page_crypto.c
    src/comic_provider.c
    src/comic_reader.c
    ${QW_PAGE_ABSORBED})
add_library(Quirewise::Page ALIAS quirewise_page)
set_target_properties(quirewise_page PROPERTIES
    EXPORT_NAME Page
    POSITION_INDEPENDENT_CODE ON
    C_STANDARD 11
    C_STANDARD_REQUIRED ON)
target_compile_features(quirewise_page PUBLIC c_std_11)
target_include_directories(quirewise_page
    PUBLIC
        "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
        "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>"
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/v03/page/src"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/v03/page/src/core"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/v03/page/src/formats/archive"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/v03/page/src/formats/caj"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/v03/page/src/formats/ceb"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/v03/page/src/formats/djvu"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/v03/page/src/formats/uvz"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/v03/comic/src"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/v03/comic/src/core"
        "${CMAKE_CURRENT_SOURCE_DIR}/src/v03/comic/src/formats/comic")
target_link_libraries(quirewise_page
    PUBLIC Quirewise::Core
    PUBLIC Quirewise::Types
    PRIVATE Quirewise::Deflate Quirewise::Crypto
    PRIVATE Quirewise::Archive
    PRIVATE Quirewise::Image)


install(TARGETS quirewise_page EXPORT QuirewisePageTargets
    ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}"
    LIBRARY DESTINATION "${CMAKE_INSTALL_LIBDIR}"
    RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
install(FILES
    include/quirewise/page/page.h
    include/quirewise/page/document.h
    include/quirewise/page/image.h
    include/quirewise/page/crypto.h
    include/quirewise/page/djvu.h
    DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/quirewise/page")
install(FILES
    include/quirewise/comic/comic.h
    DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/quirewise/comic")
install(EXPORT QuirewisePageTargets
    FILE QuirewisePageTargets.cmake
    NAMESPACE Quirewise::
    DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/QuirewisePage")
configure_package_config_file(
    cmake/QuirewisePageConfig.cmake.in
    "${CMAKE_CURRENT_BINARY_DIR}/QuirewisePageConfig.cmake"
    INSTALL_DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/QuirewisePage")
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/QuirewisePageConfigVersion.cmake"
    VERSION "${PROJECT_VERSION}"
    COMPATIBILITY SameMajorVersion)
install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/QuirewisePageConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/QuirewisePageConfigVersion.cmake"
    DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/QuirewisePage")

if(QUIREWISE_BUILD_SHARED AND WIN32)
    set_target_properties(quirewise_page PROPERTIES WINDOWS_EXPORT_ALL_SYMBOLS ON)
endif()

if(MSVC)
    target_compile_options(quirewise_page PRIVATE /W4)
else()
    target_compile_options(quirewise_page PRIVATE -Wall -Wextra -Wpedantic
        -Wshadow -Wstrict-prototypes -Wmissing-prototypes)
endif()

if(BUILD_TESTING)
    function(qw_page_test name source)
        add_executable(${name} ${source})
        target_compile_features(${name} PRIVATE c_std_11)
        target_include_directories(${name} PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}/src"
            "${CMAKE_CURRENT_SOURCE_DIR}/src/v03/page/src"
            "${CMAKE_CURRENT_SOURCE_DIR}/src/v03/page/src/core"
            "${CMAKE_CURRENT_SOURCE_DIR}/src/v03/page/src/formats/archive"
            "${CMAKE_CURRENT_SOURCE_DIR}/src/v03/page/src/formats/caj"
            "${CMAKE_CURRENT_SOURCE_DIR}/src/v03/page/src/formats/ceb"
            "${CMAKE_CURRENT_SOURCE_DIR}/src/v03/page/src/formats/djvu"
            "${CMAKE_CURRENT_SOURCE_DIR}/src/v03/page/src/formats/uvz"
            "${CMAKE_CURRENT_SOURCE_DIR}/src/v03/comic/src"
            "${CMAKE_CURRENT_SOURCE_DIR}/src/v03/comic/src/core"
            "${CMAKE_CURRENT_SOURCE_DIR}/src/v03/comic/src/formats/comic")
        target_compile_definitions(${name} PRIVATE
            QUIREWISE_PAGE_DJVU_FIXTURES="${CMAKE_CURRENT_SOURCE_DIR}/tests/data/djvu")
        target_link_libraries(${name} PRIVATE Quirewise::Page)
        add_test(NAME ${name} COMMAND ${name})
    endfunction()

    add_executable(quirewise_page_test tests/page_test.c)
    target_compile_features(quirewise_page_test PRIVATE c_std_11)
    target_link_libraries(quirewise_page_test PRIVATE Quirewise::Page)
    target_compile_definitions(quirewise_page_test PRIVATE
        QW_PAGE_DJVU_FIXTURE="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/bitonal.djvu"
        QW_PAGE_UVZ_FIXTURE="${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/sample.uvz")
    add_test(NAME quirewise_page COMMAND quirewise_page_test)

    qw_page_test(quirewise_page_fuzz_smoke tests/page_fuzz_smoke.c)
    qw_page_test(quirewise_page_djvu_decode_test tests/djvu_decode_test.c)
    qw_page_test(quirewise_page_djvu_iff_test tests/djvu_iff_test.c)
    qw_page_test(quirewise_page_djvu_bzz_test tests/djvu_bzz_test.c)
    qw_page_test(quirewise_page_djvu_jb2_test tests/djvu_jb2_test.c)
    qw_page_test(quirewise_page_djvu_iw44_test tests/djvu_iw44_test.c)
    qw_page_test(quirewise_page_uvz_parser_test tests/uvz_parser_test.c)
    qw_page_test(quirewise_page_ceb_validation_test tests/ceb_validation_test.c)
endif()
