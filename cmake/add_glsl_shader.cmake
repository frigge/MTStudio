function(add_glsl_shader filepath)
  set(glsl_target_env vulkan1.1)
  if (APPLE)
    set(glsl_target_env vulkan1.0)
  endif()

  list(APPEND glsl_files ${filepath})
  set(glsl_files ${glsl_files} PARENT_SCOPE)
  get_filename_component(filename ${filepath} NAME)

  if (${ARGC} GREATER 1)
	cmake_parse_arguments(SHADER "" "OUTPUT" "DEFINES" ${ARGN})

	set(define_list "")
	foreach(define ${SHADER_DEFINES})
	  list(APPEND define_list "-D${define}")
	endforeach()
	list(JOIN define_list " " defines)

	get_filename_component(ext ${filename} EXT)
	string(REGEX REPLACE ${ext} "" filename ${filename})

	set (target_name ${filename}${ext})

	if (SHADER_OUTPUT)
	  set (target_name ${SHADER_OUTPUT}${ext})
	endif()

	if (SHADER_DEFINES)
	  set (OUTPUT ${CMAKE_BINARY_DIR}/CMakeFiles/CMakeTmp/${target_name})

	  #need to do this when generating as well so that dependency computation works
	  execute_process(COMMAND 
		glslc -I "${CMAKE_SOURCE_DIR}/src/shaders" 
		--target-env=${glsl_target_env} 
		${filepath} 
		-E
		${defines} OUTPUT_FILE ${OUTPUT})

	  add_custom_target(
		${target_name}_preprocessor
		COMMAND 
		glslc -I "${CMAKE_SOURCE_DIR}/src/shaders" 
		--target-env=${glsl_target_env} 
		${filepath} 
		-E
		${defines} > ${OUTPUT})
	  list(APPEND glsl_file_targets ${target_name}_preprocessor)
	  set(glsl_file_targets ${glsl_file_targets} PARENT_SCOPE)

	  # add_custom_command(
	  #   COMMAND 
	  #   glslc -I "${CMAKE_SOURCE_DIR}/src/shaders" 
	  #   --target-env=${glsl_target_env} 
	  #   ${filepath} 
	  #   -E
	  #   ${defines} > ${OUTPUT}
	  #   OUTPUT ${OUTPUT}
	  #   MAIN_DEPENDENCY ${filepath})

	  add_glsl_shader(${OUTPUT} OUTPUT ${SHADER_OUTPUT})
	  set(glsl_files ${glsl_files} PARENT_SCOPE)
	  return()
	endif()
  endif()

  set (OUTPUT ${CMAKE_BINARY_DIR}/shaders/${filename}${ext}.spv)

  if (${CMAKE_GENERATOR} STREQUAL "Ninja")
	add_custom_command(
	  COMMAND 
	  glslc -I "${CMAKE_SOURCE_DIR}/src/shaders" 
	  --target-env=${glsl_target_env} 
	  ${filepath} 
	  ${defines}
	  -o ${OUTPUT}
	  OUTPUT ${OUTPUT}
	  MAIN_DEPENDENCY ${filepath}
	  USES_TERMINAL)
  else()
	execute_process(COMMAND glslc ${filepath} -M -I ${CMAKE_SOURCE_DIR}/src/shaders/
					OUTPUT_VARIABLE dependencies)

  # strip the target specifier with ": "
	string(REGEX REPLACE "^.*: " "" dependencies ${dependencies})
	separate_arguments(dependencies)

	add_custom_command(
	  COMMAND 
	  glslc -I "${CMAKE_SOURCE_DIR}/src/shaders" 
	  --target-env=${glsl_target_env} 
	  ${filepath} 
	  ${defines}
	  -o ${OUTPUT}
	  OUTPUT ${OUTPUT}
	  MAIN_DEPENDENCY ${filepath}
	  DEPENDS ${dependencies}
	  USES_TERMINAL)
  endif()

  set (source_file ${filepath} PARENT_SCOPE)
endfunction()
