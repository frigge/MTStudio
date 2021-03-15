# TODO: probably better to make the output dir a configurable option
# TODO: use a find command for glslc instead of hoping it's in the path
function(add_glsl_shader filepath)
  get_filename_component(filename ${filepath} NAME)
  set(glsl_target_env vulkan1.1)
  if (APPLE)
    set(glsl_target_env vulkan1.0)
  endif()
  execute_process(COMMAND glslc -M -I "${CMAKE_SOURCE_DIR}/src/shaders" ${filepath} OUTPUT_VARIABLE dependencies)
  string(REPLACE ":" "" dependency_list ${dependencies})
  string(REPLACE " " ";" dependency_list ${dependency_list})
  list(POP_FRONT dependency_list)
  list(POP_FRONT dependency_list)
  message("Dependency List: " ${dependency_list})
  add_custom_command(
	COMMAND glslc -I "${CMAKE_SOURCE_DIR}/src/shaders" --target-env=${glsl_target_env} ${filepath} -o ${CMAKE_BINARY_DIR}/shaders/${filename}.spv
	OUTPUT ${CMAKE_BINARY_DIR}/shaders/${filename}.spv
	MAIN_DEPENDENCY ${filepath}
	DEPENDS ${dependencies_list}
	USES_TERMINAL)
endfunction()
