function(add_glsl_shader filepath)
  set(glsl_target_env vulkan1.1)
  #metal does not support vulkan1.1 (as of 12.06.21)
  if (APPLE)
    set(glsl_target_env vulkan1.0)
  endif()

  #add to the list of glsl files in case the parent scope actually creates a library
  #then this will attach the following stuff to the compile chain
  list(APPEND glsl_files ${filepath})
  set(glsl_files ${glsl_files} PARENT_SCOPE)
  get_filename_component(filename ${filepath} NAME)

  get_filename_component(ext ${filename} EXT)
  string(REGEX REPLACE ${ext} "" filename_base ${filename})

  cmake_parse_arguments(SHADER "" "OUTPUT" "DEFINES;INCLUDES" ${ARGN})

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
  set (OUTPUT ${CMAKE_BINARY_DIR}/shaders/${OUTPUT_FILENAME})

  set(depfile_target ${OUTPUT_FILENAME}.d)
  set(depfile ${CMAKE_BINARY_DIR}/CMakeFiles/CMakeTmp/${depfile_target})

  if ("${CMAKE_BUILD_TYPE}" STREQUAL "Debug")
	set(SHADER_COMPILER_FLAGS "-g" "-O0")
  else ()
	set(SHADER_COMPILER_FLAGS "-O")
  endif()

  #create makefile dependencies
  add_custom_command(
	COMMAND
		glslc
		${filepath}
		-M
		${defines}
		${include_path} > ${depfile}
	OUTPUT ${depfile}
	MAIN_DEPENDENCY ${filepath})

  #right now only unix makefiles reliably support dependency files
  #(supposedly Ninja as well but i could not confirm this)
  if (${CMAKE_GENERATOR} STREQUAL "Unix Makefiles")
	add_custom_command(
	  COMMAND 
		glslc
		${filepath} 
		${include_path}
		--target-env=${glsl_target_env} 
		${defines}
		${SHADER_COMPILER_FLAGS}
		-o ${OUTPUT}
	  OUTPUT ${OUTPUT}
	  MAIN_DEPENDENCY ${filepath}
	  DEPFILE ${depfile}
	  USES_TERMINAL)
  else()
	execute_process(COMMAND
	  glslc
	  ${filepath}
	  -M
	  ${include_path}
	  --target-env=${glsl_target_env}
	  ${defines}
	  OUTPUT_VARIABLE dependencies)

  # strip the target specifier with ": "
	string(REGEX REPLACE "^.*: " "" dependencies ${dependencies})
	separate_arguments(dependencies)

	add_custom_command(
	  COMMAND 
		glslc
		${filepath} 
		${include_path}
		--target-env=${glsl_target_env} 
		${defines}
		${SHADER_COMPILER_FLAGS}
		-o ${OUTPUT}
	  OUTPUT ${OUTPUT}
	  MAIN_DEPENDENCY ${filepath}
	  DEPENDS ${dependencies}
	  USES_TERMINAL)

  endif()
  add_custom_target(${OUTPUT_FILENAME}.spv DEPENDS ${OUTPUT})

  list(APPEND glsl_file_targets ${OUTPUT_FILENAME}.spv)
  set(glsl_file_targets ${glsl_file_targets} PARENT_SCOPE)
endfunction()
