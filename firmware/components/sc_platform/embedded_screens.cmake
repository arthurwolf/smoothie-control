# The screen compiler runs on the build host. Keep it out of the ESP-IDF
# toolchain and let the existing job scheduler build its objects independently.
function(sc_host_compiler output root target_key)
    set(core "${root}/native/core")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${core}/CMakeLists.txt")
    file(STRINGS "${core}/CMakeLists.txt" lists
         REGEX "^set\\((SC_COMPILER_SOURCES|SC_GENERATED_REGISTRY_SOURCES) ")
    list(LENGTH lists list_count)
    if(NOT list_count EQUAL 2)
        message(FATAL_ERROR "Missing screen compiler or registry source list in native/core")
    endif()

    set(sources "${root}/tools/screen-compiler/main.cpp")
    foreach(line IN LISTS lists)
        string(REGEX REPLACE "^set\\([A-Z_]+ (.*)\\)$" "\\1" line "${line}")
        separate_arguments(line UNIX_COMMAND "${line}")
        foreach(source IN LISTS line)
            list(APPEND sources "${core}/${source}")
        endforeach()
    endforeach()

    set(objects "")
    set(host_dir "${CMAKE_CURRENT_BINARY_DIR}/host-compiler")
    file(MAKE_DIRECTORY "${host_dir}")
    foreach(source IN LISTS sources)
        file(RELATIVE_PATH relative "${root}" "${source}")
        string(REPLACE "/" "_" name "${relative}")
        set(object "${host_dir}/${name}.o")
        set(definitions "")
        if(source STREQUAL "${root}/tools/screen-compiler/main.cpp")
            set(definitions "-DSC_BOARD_TARGETS=\"${target_key}\"")
        endif()
        add_custom_command(
            OUTPUT "${object}"
            COMMAND /usr/bin/g++ -std=c++17 -O1 -ffp-contract=off "-I${root}/contracts/native/include"
                    "-I${core}/include" "-I${core}/src" ${definitions}
                    -MMD -MF "${object}.d" -MT "${object}" -c "${source}" -o "${object}"
            DEPENDS "${source}" /usr/bin/g++
            DEPFILE "${object}.d"
            COMMENT "Screen compiler: ${relative}"
            VERBATIM)
        list(APPEND objects "${object}")
    endforeach()
    add_custom_command(
        OUTPUT "${output}"
        COMMAND /usr/bin/g++ ${objects} -o "${output}"
        DEPENDS ${objects}
        COMMENT "Linking the host screen compiler"
        VERBATIM)
endfunction()

function(sc_embed_screens component root demo target_key)
    set(options --compress)
    set(compiler "")
    if(target_key)
        set(compiler "${CMAKE_BINARY_DIR}/sc-compile-host")
        sc_host_compiler("${compiler}" "${root}" "${target_key}")
        list(APPEND options --compiler "${compiler}" --target "${target_key}")
    endif()
    # Membership is part of the input: deleting a screen must rebuild the
    # package even if all remaining files are older than the generated header.
    file(GLOB_RECURSE members CONFIGURE_DEPENDS
        "${demo}/*" "${root}/examples/shared-screens/*" "${root}/firmware/content/system/*.yaml")
    set(inventory "${CMAKE_CURRENT_BINARY_DIR}/embedded-members.txt")
    file(CONFIGURE OUTPUT "${inventory}" CONTENT "@target_key@\n@members@\n" @ONLY)
    set(header "${CMAKE_BINARY_DIR}/builtin_demo.generated.hpp")
    set(embed "${root}/firmware/tools/embed_demo.py")
    add_custom_command(
        OUTPUT "${header}"
        COMMAND python3 -B "${embed}" "${demo}" "${header}" ${options}
        DEPENDS "${embed}" "${root}/firmware/tools/content_tree.py" "${root}/themes/material-dark.yaml"
                "${inventory}" ${members} ${compiler}
        COMMENT "Embedding authored screens for the panel"
        VERBATIM)
    target_sources(${component} PRIVATE "${header}")
endfunction()
