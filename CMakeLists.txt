# CMakeLists.txt
# Summary: Cross-platform build for kaiman with source dependencies.
#
# Author:  KaisarCode
# Website: https://kaisarcode.com
# License: https://www.gnu.org/licenses/lgpl-3.0.html

cmake_minimum_required(VERSION 3.14)
project(kaiman C)
set(CMAKE_C_STANDARD 11)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/manifest.json" KC_VERSION_LINE
    REGEX "^[ \t]*\"version\"[ \t]*:")
string(REGEX REPLACE
    ".*\"version\"[ \t]*:[ \t]*\"([^\"]+)\".*" "\\1"
    KC_VERSION "${KC_VERSION_LINE}")
if(NOT KC_VERSION MATCHES "^[0-9]+\\.[0-9]+\\.[0-9]+(-[0-9A-Za-z.-]+)?(\\+[0-9A-Za-z.-]+)?$")
    message(FATAL_ERROR "Invalid semantic version in manifest.json")
endif()
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/manifest.json")

if(NOT KC_TARGET)
    message(FATAL_ERROR "KC_TARGET is required")
endif()
set(KC_OUTPUT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/bin/${KC_TARGET}")
file(MAKE_DIRECTORY "${KC_OUTPUT_DIR}/sdk")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${KC_OUTPUT_DIR}")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${KC_OUTPUT_DIR}")
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${KC_OUTPUT_DIR}")

include("${CMAKE_CURRENT_SOURCE_DIR}/.build/dependencies.cmake")

if(KC_GUI AND WIN32)
    set(KC_WEBVIEW2_LOADER
        "${CMAKE_CURRENT_SOURCE_DIR}/${DEP_PATH_libwvw}/lib/webview2/WebView2Loader.dll")
    configure_file("${KC_WEBVIEW2_LOADER}"
        "${KC_OUTPUT_DIR}/WebView2Loader.dll" COPYONLY)
endif()

set(KC_CORE_DEPENDENCIES http netl tls)
set(KC_DEPENDENCIES ${KC_CORE_DEPENDENCIES})
set(KC_GUI_SOURCES)
set(KC_GUI_LINK_LIBS)
if(KC_GUI)
    list(APPEND KC_DEPENDENCIES wvw tray)
    if(WIN32 OR CMAKE_SYSTEM_NAME STREQUAL "Linux")
        list(APPEND KC_DEPENDENCIES menu)
        set(KC_INSTALLER ON)
    endif()
    list(APPEND KC_GUI_SOURCES src/gui.c src/assets.c)
    if(WIN32)
        list(APPEND KC_GUI_LINK_LIBS ole32 uuid user32 gdi32 shell32 advapi32)
    elseif(APPLE)
        list(APPEND KC_GUI_LINK_LIBS "-framework WebKit"
            "-framework Cocoa" "-framework Foundation"
            "-framework CoreFoundation")
    else()
        find_package(PkgConfig REQUIRED)
        pkg_check_modules(KC_WVW REQUIRED IMPORTED_TARGET
            gtk+-3.0 webkit2gtk-4.1)
        list(APPEND KC_GUI_LINK_LIBS PkgConfig::KC_WVW)
    endif()
endif()
set(KC_CORE_LIBS)
set(KC_SDK_LIBS)
set(KC_SDK_SUFFIX "${CMAKE_SHARED_LIBRARY_SUFFIX}")
set(KC_GUI_LIBS)
set(KC_DEP_INCLUDES)
foreach(dependency IN LISTS KC_DEPENDENCIES)
    set(root "${CMAKE_CURRENT_SOURCE_DIR}/${DEP_PATH_lib${dependency}}")
    set(header "${root}/src/lib${dependency}.h")
    set(library "${CMAKE_CURRENT_SOURCE_DIR}/.build/deps/${KC_TARGET}/lib${dependency}.a")
    if(NOT EXISTS "${header}" OR NOT EXISTS "${library}")
        message(FATAL_ERROR "Missing dependency for ${KC_TARGET}: ${dependency}")
    endif()
    list(APPEND KC_DEP_INCLUDES "${root}/src")
    add_library(kc_${dependency}_static STATIC IMPORTED)
    set_target_properties(kc_${dependency}_static PROPERTIES IMPORTED_LOCATION "${library}")
    if(dependency IN_LIST KC_CORE_DEPENDENCIES)
        list(APPEND KC_CORE_LIBS kc_${dependency}_static)
        set(shared "${root}/bin/${KC_TARGET}/lib${dependency}${KC_SDK_SUFFIX}")
        configure_file("${shared}"
            "${KC_OUTPUT_DIR}/sdk/lib${dependency}${KC_SDK_SUFFIX}" COPYONLY)
        add_library(kc_${dependency}_shared SHARED IMPORTED)
        set_target_properties(kc_${dependency}_shared PROPERTIES IMPORTED_LOCATION "${shared}")
        if(WIN32)
            set_target_properties(kc_${dependency}_shared PROPERTIES IMPORTED_IMPLIB
                "${root}/bin/${KC_TARGET}/lib${dependency}.dll.a")
        endif()
        list(APPEND KC_SDK_LIBS kc_${dependency}_shared)
    elseif(NOT dependency STREQUAL "menu")
        list(APPEND KC_GUI_LIBS kc_${dependency}_static)
    endif()
endforeach()
include_directories(src ${KC_DEP_INCLUDES})
separate_arguments(KC_LINK_FLAGS NATIVE_COMMAND "${KC_SHARED_FLAGS}")
if(WIN32)
    set(KC_LINK_FLAGS)
endif()
separate_arguments(KC_SYSTEM_LINKS NATIVE_COMMAND "${KC_SYSTEM_LIBS}")

set(KC_SOURCES
    src/libkaiman.c
    src/json.c
    src/util.c
    src/upstream.c
    src/keyring.c
    src/child.c
)

add_library(kaiman_static STATIC ${KC_SOURCES})
set_target_properties(kaiman_static PROPERTIES OUTPUT_NAME "kaiman")
target_compile_options(kaiman_static PRIVATE -O2 -Wall -Wextra -Werror)
target_compile_definitions(kaiman_static PRIVATE "KC_KAIMAN_VERSION=\"${KC_VERSION}\"")

add_library(kaiman_shared SHARED ${KC_SOURCES})
set_target_properties(kaiman_shared PROPERTIES
    OUTPUT_NAME "kaiman" WINDOWS_EXPORT_ALL_SYMBOLS ON)
target_compile_options(kaiman_shared PRIVATE -O2 -Wall -Wextra -Werror)
target_compile_definitions(kaiman_shared PRIVATE "KC_KAIMAN_VERSION=\"${KC_VERSION}\"")
target_link_options(kaiman_shared PRIVATE ${KC_LINK_FLAGS})
set_target_properties(kaiman_shared PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY "${KC_OUTPUT_DIR}/sdk"
    RUNTIME_OUTPUT_DIRECTORY "${KC_OUTPUT_DIR}/sdk"
    ARCHIVE_OUTPUT_DIRECTORY "${KC_OUTPUT_DIR}/sdk")
set_target_properties(kaiman_shared PROPERTIES SKIP_BUILD_RPATH TRUE)
if(APPLE)
    target_link_options(kaiman_shared PRIVATE "-Wl,-rpath,@loader_path")
elseif(NOT WIN32)
    target_link_options(kaiman_shared PRIVATE "-Wl,-rpath,$ORIGIN")
endif()
target_link_libraries(kaiman_shared PRIVATE ${KC_SDK_LIBS} ${KC_SYSTEM_LINKS})

add_executable(kaiman_cli src/kaiman.c src/deploy.c ${KC_GUI_SOURCES})
set_target_properties(kaiman_cli PROPERTIES OUTPUT_NAME "kaiman"
    MACOSX_BUNDLE_SHORT_VERSION_STRING "${KC_VERSION}"
    MACOSX_BUNDLE_BUNDLE_VERSION "${KC_VERSION}")
target_compile_options(kaiman_cli PRIVATE -O2 -Wall -Wextra -Werror)
target_compile_definitions(kaiman_cli PRIVATE
    "KC_KAIMAN_VERSION=\"${KC_VERSION}\"")
if(KC_GUI)
    target_compile_definitions(kaiman_cli PRIVATE KC_KAIMAN_GUI=1)
endif()
if(KC_INSTALLER)
    list(APPEND KC_GUI_LIBS kc_menu_static)
endif()
target_link_libraries(kaiman_cli PRIVATE kaiman_static ${KC_GUI_LIBS}
    ${KC_CORE_LIBS} ${KC_GUI_LINK_LIBS} ${KC_SYSTEM_LINKS})
if(WIN32)
    target_link_options(kaiman_cli PRIVATE -static-libgcc)
endif()
if(KC_GUI)
    include(cmake/gui-assets.cmake)
    target_include_directories(kaiman_cli PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
endif()

if(KC_INSTALLER)
    target_sources(kaiman_cli PRIVATE src/install.c src/update.c)
    target_compile_definitions(kaiman_cli PRIVATE KC_KAIMAN_UPDATE=1)
    foreach(command IN ITEMS install uninstall)
        add_executable(kaiman_${command}_launcher src/launcher.c)
        set_target_properties(kaiman_${command}_launcher PROPERTIES
            OUTPUT_NAME "${command}er")
        target_compile_options(kaiman_${command}_launcher PRIVATE
            -O2 -Wall -Wextra -Werror)
        if(WIN32)
            set_target_properties(kaiman_${command}_launcher PROPERTIES
                WIN32_EXECUTABLE TRUE)
            target_compile_definitions(kaiman_${command}_launcher PRIVATE
                "KC_KAIMAN_LAUNCH_WIDE_COMMAND=L\"${command}\"")
            target_link_libraries(kaiman_${command}_launcher PRIVATE user32)
        else()
            target_compile_definitions(kaiman_${command}_launcher PRIVATE
                "_POSIX_C_SOURCE=200809L" "KC_KAIMAN_LAUNCH_COMMAND=\"${command}\"")
        endif()
    endforeach()
endif()
