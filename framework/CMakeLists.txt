# The framework: the loader in code.bin, the module with the menu, and the function leaf_add_menu that makes a mod of it
# and of the code of a project (README.md).
cmake_minimum_required(VERSION 3.21)
# the version of the framework (git tag v<version>). A project asks for the one it needs with leaf_require_framework.
project(leaf-menu-framework VERSION 1.1.0 LANGUAGES C CXX ASM)
set_property(GLOBAL PROPERTY LEAF_FRAMEWORK_VERSION ${PROJECT_VERSION})

file(GLOB titles RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}/config" CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/config/*")
set(LEAF_TITLES "${titles}" CACHE STRING "Title IDs of the versions of the game to build for (folders in config)")
set(LEAF_SIGNING_KEY "" CACHE FILEPATH "Private key (.pem) for the files of a release (leaf_add_menu with UPDATE_REPOSITORY)")
option(LEAF_DIAGNOSE "Stop the game with a crash dump when a step of the mod fails (common/include/dDiagnose.h)" OFF)

find_package(Python3 REQUIRED COMPONENTS Interpreter)
set(CODE_TOOL "${CMAKE_CURRENT_SOURCE_DIR}/tools/module.py")

# --- the ABI and the headers of the game: for all code
add_library(game_abi INTERFACE)
target_compile_features(game_abi INTERFACE cxx_std_17)
target_compile_options(game_abi INTERFACE
    -march=armv6k -mtune=mpcore -mfloat-abi=hard -mfpu=vfp -mtp=soft)
target_compile_options(game_abi INTERFACE "$<$<COMPILE_LANGUAGE:CXX>:SHELL:\
-Os -Wall -ffunction-sections -fdata-sections -fshort-enums -fshort-wchar -fno-exceptions -fno-rtti \
-fno-threadsafe-statics -fno-sized-deallocation -fcheck-new -fno-asynchronous-unwind-tables>")
target_include_directories(game_abi SYSTEM INTERFACE game)

# --- what a project sees of the framework
add_library(leaf_api INTERFACE)
target_link_libraries(leaf_api INTERFACE game_abi)
target_include_directories(leaf_api INTERFACE api/include)

# --- the framework itself
add_library(framework_common INTERFACE)
target_link_libraries(framework_common INTERFACE game_abi)
target_include_directories(framework_common INTERFACE common/include)
target_compile_definitions(framework_common INTERFACE $<$<BOOL:${LEAF_DIAGNOSE}>:LEAF_DIAGNOSE>)

file(GLOB_RECURSE MODULE_SOURCES CONFIGURE_DEPENDS module/src/*.cpp)
# (BearSSL: the encryption of the updates; only a menu with updates gets it)
file(GLOB BEARSSL_SOURCES CONFIGURE_DEPENDS bearssl/src/*.c)
set_source_files_properties(${BEARSSL_SOURCES} PROPERTIES COMPILE_OPTIONS
    "-Os;-ffunction-sections;-fdata-sections;-fshort-enums;-fshort-wchar;-fno-asynchronous-unwind-tables")
add_library(framework_objects OBJECT ${MODULE_SOURCES} ${BEARSSL_SOURCES})
target_include_directories(framework_objects SYSTEM PRIVATE bearssl/inc)
target_include_directories(framework_objects PRIVATE $<$<COMPILE_LANGUAGE:C>:${CMAKE_CURRENT_SOURCE_DIR}/bearssl/src>)
target_link_libraries(framework_objects PRIVATE leaf_api framework_common)
target_include_directories(framework_objects PRIVATE module/include)

# --- the loader in code.bin
add_library(patch_objects OBJECT patch/src/dModuleLoader.cpp)
target_link_libraries(patch_objects PRIVATE framework_common)
set(PATCH_SCRIPT "${CMAKE_CURRENT_SOURCE_DIR}/patch/ld/patch.ld")
foreach(title IN LISTS LEAF_TITLES)
    # (its place and the addresses of the game functions; the code is the same for every version)
    set(config "${CMAKE_CURRENT_SOURCE_DIR}/config/${title}")
    set(imports "${CMAKE_CURRENT_BINARY_DIR}/patch_${title}.ld")
    add_custom_command(OUTPUT "${imports}"
        COMMAND "${Python3_EXECUTABLE}" "${CODE_TOOL}" imports --version "${config}/version.json"
                --symbols "${config}/symbols.txt" --format loader --output "${imports}"
                "$<TARGET_OBJECTS:patch_objects>"
        DEPENDS patch_objects "$<TARGET_OBJECTS:patch_objects>" "${config}/version.json" "${config}/symbols.txt" "${CODE_TOOL}"
        COMMAND_EXPAND_LISTS VERBATIM)
    add_custom_target(patch_${title}_imports DEPENDS "${imports}")
    add_executable(patch_${title} "$<TARGET_OBJECTS:patch_objects>")
    add_dependencies(patch_${title} patch_${title}_imports)
    set_target_properties(patch_${title} PROPERTIES SUFFIX .elf LINKER_LANGUAGE CXX LINK_DEPENDS "${PATCH_SCRIPT};${imports}")
    target_link_options(patch_${title} PRIVATE -nostdlib -nostartfiles "-T${imports}" "-T${PATCH_SCRIPT}"
        -Wl,-e,LeafMenuLoader)
endforeach()

include(cmake/LeafMenu.cmake)
