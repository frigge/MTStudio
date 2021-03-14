function(add_hlsl_shader_module name filepath)
  list(LENGTH ARGN shaderc)
  math(EXPR shaderc "(${shaderc} / 2) - 1")
  get_filename_component(filename ${filepath} NAME)
  foreach(i RANGE ${shaderc})
	math(EXPR entryidx "${i} * 2 + 0")
	math(EXPR stageidx "${i} * 2 + 1")
	list(GET ARGN ${entryidx} entry)
	list(GET ARGN ${stageidx} stage)
	set(output )
	add_custom_command(
	  COMMAND glslc -fshader-stage=${stage} -fentry-point=${entry} ${CMAKE_SOURCE_DIR}/${filepath} -fhlsl_functionality1 -o ${CMAKE_BINARY_DIR}/shaders/${filename}.${entry}.spv
	  OUTPUT ${CMAKE_BINARY_DIR}/shaders/${filename}.${entry}.spv
	  MAIN_DEPENDENCY ${filepath}
	  USES_TERMINAL)
	list(APPEND spv_file_outputs ${filename}.${entry}.spv)
	list(APPEND spv_files ${CMAKE_BINARY_DIR}/shaders/${filename}.${entry}.spv)
  endforeach()
  message("spv_files to link together: ${spv_files}")
  message("spv files outputs: ${spv_file_outputs}")
  add_custom_target(${name}
	COMMAND spirv-link ${spv_files} -o ${CMAKE_BINARY_DIR}/shaders/${filename}.spv
	DEPENDS ${spv_file_outputs}
	USES_TERMINAL
	SOURCES ${filepath})
	# set(shaders ${shaders} "${filepath}" PARENT_SCOPE)
endfunction()