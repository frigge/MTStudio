# TODO: probably better to make the output dir a configurable option
# TODO: use a find command for glslc instead of hoping it's in the path
function(add_glsl_shader filepath)
  get_filename_component(filename ${filepath} NAME)
  set(glsl_target_env vulkan1.1)
  if (APPLE)
    set(glsl_target_env vulkan1.0)
  endif()
  # strip the target specifier with ": "
  if (${CMAKE_GENERATOR} STREQUAL "Ninja")
	add_custom_command(
	  OUTPUT ${CMAKE_BINARY_DIR}/shaders/${filename}.spv
	  DEPENDS "${filepath}"
	  COMMAND 
	  glslc
		-MD -MF ${CMAKE_BINARY_DIR}/shaders/${filename}.d
		-I "${CMAKE_SOURCE_DIR}/src/shaders" 
		--target-env=${glsl_target_env} 
		${filepath} 
		-o ${CMAKE_BINARY_DIR}/shaders/${filename}.spv
	  DEPFILE "${CMAKE_BINARY_DIR}/shaders/${filename}.d")
  else()
	execute_process(COMMAND glslc ${filepath} -M -I ${CMAKE_SOURCE_DIR}/src/shaders/
					OUTPUT_VARIABLE dependencies)
	string(REGEX REPLACE "^.*: " "" dependencies ${dependencies})
	separate_arguments(dependencies)
	add_custom_command(
	  COMMAND 
	  glslc -I "${CMAKE_SOURCE_DIR}/src/shaders" 
	  --target-env=${glsl_target_env} 
	  ${filepath} 
	  -o ${CMAKE_BINARY_DIR}/shaders/${filename}.spv
	  OUTPUT ${CMAKE_BINARY_DIR}/shaders/${filename}.spv
	  MAIN_DEPENDENCY ${filepath}
	  DEPENDS ${dependencies}
	  USES_TERMINAL)
  endif()
endfunction()
