include(add_glsl_shader)

function(add_experiment name)
  set(target_name ${name}_experiment)
  foreach(source_file ${ARGN})
	get_filename_component(ext ${source_file} EXT)
	if (${ext} STREQUAL ".cpp")
	  list(APPEND cpp_files ${source_file})
	elseif(${ext} MATCHES "^.glsl$|^.comp$|^.frag$|^.vert$|^.geom$|^.rgen$|^.rmiss$|^.rahit$|^.rchit$")
	  add_glsl_shader(${source_file})
	  list(APPEND glsl_files ${source_file})
	endif()
  endforeach()

  if (EXCLUSIVE_EXPERIMENT)
	add_library(${target_name} STATIC ${cpp_files} ${glsl_files})
  else()
	add_library(${target_name} MODULE ${cpp_files} ${glsl_files})
	target_compile_definitions(${target_name} PRIVATE -DMT_MODULE_LIB -DVKR_LIB)

	set_property(TARGET ${target_name} PROPERTY LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/modules)
	set_property(TARGET ${target_name} PROPERTY POSITION_INDEPENDENT_CODE ON)
	set_property(TARGET ${target_name} PROPERTY BUILD_RPATH "../")
  endif()
  set_property(TARGET ${target_name} PROPERTY CXX_STANDARD 17)
  target_link_libraries(${target_name} PUBLIC mtstudio_core)
  target_include_directories(${target_name} PUBLIC
	${CMAKE_SOURCE_DIR}/src/
	lib/vkrenderer/src
	lib/imgui/examples
	lib/imgui
	lib/ImGuizmo/
	lib/vkrenderer/libs/include/container
	)
  
  if (WITH_CUDA)
    set_property(TARGET ${target_name} PROPERTY CUDA_SEPARABLE_COMPILATION ON)
    target_link_libraries(${target_name} PUBLIC ${CUDA_LIBRARIES})
  endif ()
endfunction()
