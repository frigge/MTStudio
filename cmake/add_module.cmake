include(add_glsl_shader)
include(add_slang_shader)

function(add_module name)
    set(target_name ${name})

    set(includes ${${target_name}_SHADER_INCLUDE_DIRECTORIES})
    separate_arguments(includes)

    foreach(source_file ${ARGN})
        set(define_list ${source_file})
        separate_arguments(define_list)
        list(POP_FRONT define_list source_file)

        list(APPEND define_list INCLUDES)
        foreach(inc ${includes})
            list(APPEND define_list ${inc})
        endforeach()

        get_filename_component(ext ${source_file} EXT)

        if ("${ext}" STREQUAL ".cpp" OR "${ext}" STREQUAL ".cu")
            list(APPEND cpp_files ${source_file})
        elseif(${ext} MATCHES "^.glsl$|^.comp$|^.frag$|^.vert$|^.geom$|^.rgen$|^.rmiss$|^.rahit$|^.rchit$")
            add_glsl_shader(${source_file} ${define_list})
        elseif ("${ext}" STREQUAL ".slang")
            add_slang_shader(${source_file} ${define_list})
        endif()
    endforeach()

    if (cpp_files)
        add_library(${target_name} MODULE ${cpp_files} ${shader_files})
        if (shader_file_targets)
            add_dependencies(${target_name} ${shader_file_targets})
        endif ()
        target_compile_definitions(${target_name} PRIVATE -DMT_MODULE_LIB -DVKR_LIB)

        set_property(TARGET ${target_name} PROPERTY LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/modules)
        set_property(TARGET ${target_name} PROPERTY POSITION_INDEPENDENT_CODE ON)
        set_property(TARGET ${target_name} PROPERTY BUILD_RPATH "../")
        set_property(TARGET ${target_name} PROPERTY CXX_STANDARD 20)
        target_link_libraries(${target_name} PUBLIC mtstudio_core)
        target_include_directories(${target_name} PUBLIC
            ${CMAKE_SOURCE_DIR}/src/
            lib/vkrenderer/src
            lib/imgui/examples
            lib/imgui
            lib/ImGuizmo/
            lib/vkrenderer/libs/include/container
        )

        if (WITH_TRACY)
            target_include_directories(${target_name} PUBLIC
                lib/vkrenderer/libs/tracy/public)
        endif ()

        if (WITH_CUDA)
            set_property(TARGET ${target_name} PROPERTY CUDA_SEPARABLE_COMPILATION ON)
            target_link_libraries(${target_name} PUBLIC ${CUDA_LIBRARIES})
        endif ()

        # when compiling a specific module the mtstudio copy command doesn't get invoked
        # so every module copies its own stuff
        # note that while the project files could be copied to a flattened directory structure
        # the rg and prjinc files have relative include paths, hence we need to preserve
        # the directory structure
        if (GOSPEL_ON_DOME)
            set(DOME_SHARE_LOCATION "\\\\CONTROL\\share\\PROJECTS\\mtstudio")
            set(DOME_SHARE_MODULE_LOCATION "${DOME_SHARE_LOCATION}\\$(Platform)\\modules\\$(Configuration)")
            string(REPLACE "${CMAKE_SOURCE_DIR}/projects/" "" PROJECT_RELATIVE_MODULE_LOCATION ${CMAKE_CURRENT_SOURCE_DIR})
            set(DOME_SHARE_PROJECT_LOCATION "${DOME_SHARE_LOCATION}\\projects\\${PROJECT_RELATIVE_MODULE_LOCATION}")
            set(DOME_COPY_CMD
                mkdir "${DOME_SHARE_MODULE_LOCATION}" > nul 2> nul\n
                mkdir "${DOME_SHARE_PROJECT_LOCATION}" > nul 2> nul\n
                echo ------ Sync ${target_name}: ------\n
                xcopy \"$(OutDir)$(TargetName)$(TargetExt)\" \"${DOME_SHARE_MODULE_LOCATION}\\\" /Y /F\n
                xcopy \"${CMAKE_CURRENT_SOURCE_DIR}\\*.prj\" \"${DOME_SHARE_PROJECT_LOCATION}\\\" /Y /F\n)
            add_custom_command(TARGET ${target_name} POST_BUILD COMMAND ${DOME_COPY_CMD})
        endif()
    else ()
        add_custom_target(${target_name} DEPENDS ${shader_files} ${shader_file_targets})
        add_dependencies(mtstudio ${target_name})
    endif ()
endfunction()
