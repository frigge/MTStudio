function(add_slang_shader filepath)
    set(target_env spirv_1_5)
    set(profile glsl_460)
    #metal does not support vulkan1.1 (as of 12.06.21)
    if (APPLE)
        set(target_env spirv_1_0)
    endif()

    #add to the list of shader files in case the parent scope actually creates a library
    #then this will attach the following stuff to the compile chain
    list(APPEND shader_files ${filepath})
    set(shader_files ${shader_files} PARENT_SCOPE)
    get_filename_component(filename ${filepath} NAME)

    get_filename_component(ext ${filename} EXT)
    string(REGEX REPLACE ${ext} "" filename_base ${filename})

    cmake_parse_arguments(SHADER "" "OUTPUT;ENTRY" "DEFINES;INCLUDES" ${ARGN})

    foreach(define ${SHADER_DEFINES})
        list(APPEND defines -D${define})
    endforeach()

    list(APPEND include_path "-I${CMAKE_SOURCE_DIR}/src/shaders/")
    list(APPEND include_path "-I${CMAKE_SOURCE_DIR}/projects/")
    foreach(shader_include ${SHADER_INCLUDES})
        list(APPEND include_path "-I${CMAKE_CURRENT_SOURCE_DIR}/${shader_include}")
    endforeach()

    set(OUTPUT_FILENAME ${filename}.spv)
    if (SHADER_OUTPUT)
        set(OUTPUT_FILENAME ${SHADER_OUTPUT}${ext}.spv)
    endif()
    if (SHADER_ENTRY)
    else()
        set(SHADER_ENTRY "main")
    endif()

    set (OUTPUT ${CMAKE_BINARY_DIR}/shaders/${OUTPUT_FILENAME})

    set(depfile_target ${OUTPUT_FILENAME}.d)
    file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/CMakeFiles/CMakeScratch)
    set(depfile ${CMAKE_BINARY_DIR}/CMakeFiles/CMakeScratch/${depfile_target})

    if ("${CMAKE_BUILD_TYPE}" STREQUAL "Debug")
        set(SHADER_COMPILER_FLAGS "-g" "-O0")
    else ()
        set(SHADER_COMPILER_FLAGS "-O")
    endif()

    #create makefile dependencies
    add_custom_command(
        COMMAND
        slangc
        ${filepath}
        ${defines}
        ${include_path} -depfile ${depfile}
        -entry ${SHADER_ENTRY}
        OUTPUT ${depfile}
        MAIN_DEPENDENCY ${filepath})

    #right now only unix makefiles reliably support dependency files
    #(supposedly Ninja as well but i could not confirm this)
    if (${CMAKE_GENERATOR} STREQUAL "Unix Makefiles")
        add_custom_command(
            COMMAND
            slangc
            ${filepath}
            ${include_path}
            -capability ${target_env}
            -profile ${profile}
            -entry ${SHADER_ENTRY}
            ${defines}
            ${SHADER_COMPILER_FLAGS}
            -o ${OUTPUT}
            OUTPUT ${OUTPUT}
            MAIN_DEPENDENCY ${filepath}
            DEPFILE ${depfile}
            USES_TERMINAL)
    else()
        execute_process(COMMAND
            slangc
            ${filepath}
            ${include_path}
            -entry ${SHADER_ENTRY}
            --target-env=${target_env}
            -profile ${profile}
            ${defines}
            OUTPUT_VARIABLE dependencies)

        # strip the target specifier with ": "
        string(REGEX REPLACE "^.*: " "" dependencies ${dependencies})
        separate_arguments(dependencies)

        add_custom_command(
            COMMAND
            slangc
            ${filepath}
            ${include_path}
            -capability ${target_env}
            -profile ${profile}
            -entry ${SHADER_ENTRY}
            ${defines}
            ${SHADER_COMPILER_FLAGS}
            -o ${OUTPUT}
            OUTPUT ${OUTPUT}
            MAIN_DEPENDENCY ${filepath}
            DEPENDS ${dependencies}
            USES_TERMINAL)

    endif()
    add_custom_target(${OUTPUT_FILENAME}.spv DEPENDS ${OUTPUT})

    # nodes need to access synced compiled shader files on dome
    if (GOSPEL_ON_DOME)
        set(DOME_SHARE_LOCATION "\\\\CONTROL\\share\\PROJECTS\\mtstudio")
        set(DOME_SHARE_SHADER_LOCATION "${DOME_SHARE_LOCATION}\\$(Platform)\\shaders")
        set(DOME_SHADER_COPY_CMD
            echo ------ Sync ${OUTPUT_FILENAME}.spv}: ------\n
            xcopy \"${OUTPUT}\" \"${DOME_SHARE_SHADER_LOCATION}\\\" /Y /F\n)
        add_custom_command(TARGET ${OUTPUT_FILENAME}.spv POST_BUILD COMMAND ${DOME_SHADER_COPY_CMD})
    endif()

    list(APPEND shader_file_targets ${OUTPUT_FILENAME}.spv)
    set(shader_file_targets ${shader_file_targets} PARENT_SCOPE)
endfunction()
