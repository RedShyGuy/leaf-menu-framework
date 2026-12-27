# leaf_require_framework(<version>)
# Stops when this framework does not fit to a project that was made with the given version: it has to be the same or a newer
# one with the same first number (below 1.0: with the same first two numbers), because the next one may change the interface.
function(leaf_require_framework version)
    get_property(found GLOBAL PROPERTY LEAF_FRAMEWORK_VERSION)
    if(NOT version MATCHES "^([0-9]+)\\.([0-9]+)(\\.[0-9]+)?$")
        message(FATAL_ERROR "leaf_require_framework(${version}): a version like 1.0.0 is needed")
    endif()
    if(CMAKE_MATCH_1 EQUAL 0)
        math(EXPR next "${CMAKE_MATCH_2} + 1")
        set(next "0.${next}")
    else()
        math(EXPR next "${CMAKE_MATCH_1} + 1")
    endif()
    if(found VERSION_LESS version OR NOT found VERSION_LESS next)
        get_filename_component(folder "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/../.." ABSOLUTE)
        message(FATAL_ERROR "${CMAKE_PROJECT_NAME} needs leaf-menu-framework ${version} (below ${next}), but ${folder} has ${found}")
    endif()
endfunction()

# leaf_add_menu(<name>
#     VERSION <version>
#     SOURCES <.cpp ...>        one of them defines leaf::GetPlugin (leaf/dPlugin.h)
#     [INCLUDES <folders ...>]  a header of the game in one of them is taken instead of the one in framework/game
#     MESSAGES <.json ...>      the texts, made into Script/Str/<file name>.umsbt; @VERSION@ in them is the version
#     [CONFIG <folder>]         <title>/symbols.txt in it: the addresses of the functions of the game that only the project
#                               uses, for every version of the game; <title>/hooks.json: its hooks and changes of code.bin
#     [UPDATE_REPOSITORY <owner/name>  the menu looks for a newer release there (GitHub) and can install it
#      UPDATE_KEY <.pem>]              the public key of the releases; the private one is LEAF_SIGNING_KEY
# )
# Makes ModuleLeafMenu.cro of the framework and the sources for every version of the game (LEAF_TITLES), and
# <name>-<version>.zip with all of them for the SD card in the build folder. With LEAF_SIGNING_KEY it also makes the folder
# "release" with everything that belongs to a release on GitHub: the .zip and the signed files the menu downloads.
# There is one module on the SD card, so only one menu can be installed at a time.
function(leaf_add_menu name)
    cmake_parse_arguments(PARSE_ARGV 1 ARG "" "VERSION;CONFIG;UPDATE_REPOSITORY;UPDATE_KEY" "SOURCES;INCLUDES;MESSAGES")
    if(ARG_UNPARSED_ARGUMENTS OR NOT ARG_VERSION OR NOT ARG_SOURCES OR NOT ARG_MESSAGES)
        message(FATAL_ERROR "leaf_add_menu(${name}): see framework/cmake/LeafMenu.cmake")
    endif()
    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    get_filename_component(framework "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/.." ABSOLUTE)
    set(tools "${framework}/tools")

    # --- the code of the project: the same for every version of the game
    add_library(${name}_objects OBJECT ${ARG_SOURCES})
    target_link_libraries(${name}_objects PRIVATE leaf_api)
    target_include_directories(${name}_objects PRIVATE ${ARG_INCLUDES})
    if(ARG_CONFIG)
        get_filename_component(project_config "${ARG_CONFIG}" ABSOLUTE)
    endif()

    # --- where the menu looks for updates
    if(ARG_UPDATE_REPOSITORY AND NOT ARG_UPDATE_KEY)
        message(FATAL_ERROR "leaf_add_menu(${name}): UPDATE_REPOSITORY needs UPDATE_KEY (README.md)")
    endif()
    set(update_options)
    set(update_key)
    if(ARG_UPDATE_REPOSITORY)
        get_filename_component(update_key "${ARG_UPDATE_KEY}" ABSOLUTE)
        set(update_options --repository "${ARG_UPDATE_REPOSITORY}" --key "${update_key}")
    endif()
    set(update_source "${CMAKE_CURRENT_BINARY_DIR}/${name}_update.cpp")
    add_custom_command(OUTPUT "${update_source}"
        COMMAND "${Python3_EXECUTABLE}" "${tools}/update.py" source --project-version "${ARG_VERSION}" ${update_options}
                --output "${update_source}"
        DEPENDS ${update_key} "${tools}/update.py" VERBATIM)
    set_source_files_properties("${update_source}" PROPERTIES INCLUDE_DIRECTORIES "${framework}/module/include")
    target_sources(${name}_objects PRIVATE "${update_source}")

    # --- the layouts: the same for every version too
    set(layout_folder "${CMAKE_CURRENT_BINARY_DIR}/layouts/${name}")
    file(MAKE_DIRECTORY "${layout_folder}")
    set(layouts)
    file(GLOB sources CONFIGURE_DEPENDS "${framework}/assets/Layout/*.json")
    file(GLOB parts CONFIGURE_DEPENDS "${framework}/assets/Layout/parts/*.json")
    foreach(source IN LISTS sources)
        get_filename_component(file_name "${source}" NAME_WE)
        set(output "${layout_folder}/${file_name}.arc")
        add_custom_command(OUTPUT "${output}"
            COMMAND "${Python3_EXECUTABLE}" "${tools}/assets.py" layout --input "${source}" --output "${output}"
            DEPENDS "${source}" ${parts} "${tools}/assets.py" VERBATIM)
        list(APPEND layouts "${output}")
    endforeach()

    set(files)
    foreach(title IN LISTS LEAF_TITLES)
        leaf_add_title()
    endforeach()

    # --- the .zip
    set(suffix "")
    if(LEAF_DIAGNOSE)
        set(suffix "-diagnose")
    endif()
    set(zip "${CMAKE_BINARY_DIR}/${name}-${ARG_VERSION}${suffix}.zip")
    add_custom_command(OUTPUT "${zip}"
        COMMAND "${CMAKE_COMMAND}" -E tar cf "${zip}" --format=zip luma
        WORKING_DIRECTORY "${CMAKE_BINARY_DIR}/sd/${name}"
        DEPENDS ${files} VERBATIM)
    set(outputs "${zip}")
    if(ARG_UPDATE_REPOSITORY AND LEAF_SIGNING_KEY)
        leaf_add_release()
    endif()
    add_custom_target(${name} ALL DEPENDS ${outputs})
endfunction()

# The files of a release on GitHub, in the folder "release", added to "outputs". Only a part of leaf_add_menu, with its
# variables.
macro(leaf_add_release)
    set(release "${CMAKE_BINARY_DIR}/release")
    file(MAKE_DIRECTORY "${release}")
    set(output "${release}/${name}-${ARG_VERSION}${suffix}.zip")
    add_custom_command(OUTPUT "${output}"
        COMMAND "${CMAKE_COMMAND}" -E copy "${zip}" "${output}" DEPENDS "${zip}" VERBATIM)
    list(APPEND outputs "${output}")
    foreach(title IN LISTS LEAF_TITLES)
        set(title_files ${files})
        list(FILTER title_files INCLUDE REGEX "/luma/titles/${title}/")
        # (the menu asks for this name: ReadPack in dUpdate.cpp)
        set(output "${release}/update-${title}.bin")
        add_custom_command(OUTPUT "${output}"
            COMMAND "${Python3_EXECUTABLE}" "${tools}/update.py" pack --project-version "${ARG_VERSION}" --key "${update_key}"
                    --signing-key "${LEAF_SIGNING_KEY}" --folder "${CMAKE_BINARY_DIR}/sd/${name}/luma/titles/${title}"
                    --output "${output}" ${title_files}
            DEPENDS ${title_files} "${update_key}" "${LEAF_SIGNING_KEY}" "${tools}/update.py" VERBATIM)
        list(APPEND outputs "${output}")
    endforeach()
endmacro()

# One version of the game (title): its files in luma/titles/<title>, added to "files". Only a part of leaf_add_menu, with its
# variables.
macro(leaf_add_title)
    set(config "${framework}/config/${title}")
    set(sd "${CMAKE_BINARY_DIR}/sd/${name}/luma/titles/${title}")
    file(MAKE_DIRECTORY "${sd}/romfs/Script/Str" "${sd}/romfs/Layout/leaf")
    set(symbols "${config}/symbols.txt")
    if(ARG_CONFIG)
        list(APPEND symbols "${project_config}/${title}/symbols.txt")
    endif()
    list(TRANSFORM symbols PREPEND "--symbols=" OUTPUT_VARIABLE symbol_options)
    set(hooks)
    if(ARG_CONFIG AND EXISTS "${project_config}/${title}/hooks.json")
        set(hooks "${project_config}/${title}/hooks.json")
    endif()
    list(TRANSFORM hooks PREPEND "--hooks=" OUTPUT_VARIABLE hook_option)

    # --- ModuleLeafMenu.cro: only the addresses in it differ
    set(objects "$<TARGET_OBJECTS:framework_objects>" "$<TARGET_OBJECTS:${name}_objects>")
    set(imports "${CMAKE_CURRENT_BINARY_DIR}/${name}_${title}.s")
    add_custom_command(OUTPUT "${imports}"
        COMMAND "${Python3_EXECUTABLE}" "${tools}/module.py" imports --version "${config}/version.json" ${symbol_options} ${hook_option}
                --format module --output "${imports}" ${objects}
        DEPENDS framework_objects ${name}_objects ${objects} ${symbols} ${hooks} "${config}/version.json" "${tools}/module.py"
        COMMAND_EXPAND_LISTS VERBATIM)
    set(script "${framework}/module/ld/module.ld")
    set(module ${name}_module_${title})
    add_executable(${module} ${objects} "${imports}")
    set_target_properties(${module} PROPERTIES SUFFIX .elf LINKER_LANGUAGE CXX LINK_DEPENDS "${script}")
    target_link_libraries(${module} PRIVATE game_abi gcc)
    target_link_options(${module} PRIVATE -nostdlib -nostartfiles -T "${script}" -Wl,--emit-relocs
        -Wl,--gc-sections -Wl,-u,nnroOnLoad_ -Wl,-u,nnroOnExit_ -Wl,-u,nnroOnUnresolved_)
    set(cro "${sd}/romfs/ModuleLeafMenu.cro")
    # (OWN_MEMORY_SIZE in dModuleLoader.cpp)
    add_custom_command(OUTPUT "${cro}"
        COMMAND "${Python3_EXECUTABLE}" "${tools}/module.py" cro --version "${config}/version.json" --name ModuleLeafMenu
                --max-size 0x40000 --input "$<TARGET_FILE:${module}>" --output "${cro}"
        DEPENDS ${module} "${config}/version.json" "${tools}/module.py" VERBATIM)
    list(APPEND files "${cro}")

    # --- code.ips
    set(ips "${sd}/code.ips")
    add_custom_command(OUTPUT "${ips}"
        COMMAND "${Python3_EXECUTABLE}" "${tools}/module.py" ips --input "$<TARGET_FILE:patch_${title}>"
                --version "${config}/version.json" ${hook_option} --output "${ips}"
        DEPENDS patch_${title} ${hooks} "${config}/version.json" "${tools}/module.py" VERBATIM)
    list(APPEND files "${ips}")

    # --- the texts, in the languages of the version
    file(GLOB sources CONFIGURE_DEPENDS "${framework}/assets/Str/*.json")
    foreach(source IN LISTS sources ARG_MESSAGES)
        get_filename_component(source "${source}" ABSOLUTE)
        get_filename_component(file_name "${source}" NAME_WE)
        set(output "${sd}/romfs/Script/Str/${file_name}.umsbt")
        add_custom_command(OUTPUT "${output}"
            COMMAND "${Python3_EXECUTABLE}" "${tools}/assets.py" messages --version "${config}/version.json" --input "${source}"
                    --output "${output}" --define "VERSION=${ARG_VERSION}"
            DEPENDS "${source}" "${config}/version.json" "${tools}/assets.py" VERBATIM)
        list(APPEND files "${output}")
    endforeach()

    foreach(layout IN LISTS layouts)
        get_filename_component(file_name "${layout}" NAME)
        set(output "${sd}/romfs/Layout/leaf/${file_name}")
        add_custom_command(OUTPUT "${output}"
            COMMAND "${CMAKE_COMMAND}" -E copy "${layout}" "${output}" DEPENDS "${layout}" VERBATIM)
        list(APPEND files "${output}")
    endforeach()
endmacro()
