cmake_minimum_required(VERSION 3.10)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_VERBOSE_MAKEFILE ON)

project(mtstudio)

option(WITH_CUDA "Enable Cuda features in mtstudio" OFF)
if (WITH_CUDA)
  add_definitions("-DMT_WITH_CUDA")
  enable_language(CUDA)
endif ()

# /MP option only makes sense if compiler is msvc
# Thus https://stackoverflow.com/a/33859728
add_compile_options("$<$<CXX_COMPILER_ID:MSVC>:/MP>")
# should actually be std library query, but oh well
add_compile_options($<$<CXX_COMPILER_ID:MSVC>:-DNOMINMAX>)
add_compile_options($<$<CXX_COMPILER_ID:MSVC>:-DWIN32_LEAN_AND_MEAN>)
# https://stackoverflow.com/a/51190178
add_compile_options("$<$<CONFIG:DEBUG>:-DDEBUG>")

if (APPLE)
  include_directories(/usr/local/include)
  link_directories(/usr/local/lib)
endif ()

option(SHARED_MTCORE "Build mtstudio_core as shared library" ON)
set(EXCLUSIVE_EXPERIMENT "" CACHE STRING "Build only one experiment and statically link against it")

if (WIN32)
  # Play nice, and ask for glfw first
  find_package(glfw3 CONFIG QUIET)

  if (NOT ${glfw3_FOUND})
    SET(GLFW_DIRECTORY ${CMAKE_CURRENT_LIST_DIR}/lib/glfw)
    SET(GLFW_INCLUDE_DIR "${GLFW_DIRECTORY}/glfw-3.2.1.bin.WIN64/include" CACHE PATH "")
    include_directories(${GLFW_INCLUDE_DIR})
    SET(GLFW_LIBRARIES_PATH "${GLFW_DIRECTORY}/glfw-3.2.1.bin.WIN64/lib-vc2015" CACHE PATH "Path to glfw3.lib")
    link_directories(${GLFW_LIBRARIES_PATH})
    SET(GLFW_LIBRARIES glfw3dll)
  else()
    set(GLFW_LIBRARIES glfw)
  endif()

elseif(UNIX)
	find_package(glfw3 REQUIRED)
	set(GLFW_LIBRARIES glfw)
endif()

include_directories(${GLFW_INCLUDE_DIR})
link_directories(${GLFW_LIBRARIES_PATH})

if (LINUX)
	set(ADDITIONAL_LINUX_LIBS
		stdc++fs
		dl)
endif()

set(VKFFT_DIRECTORY ${CMAKE_CURRENT_LIST_DIR}/lib/VkFFT)
set(VKFFT_INCLUDE_DIR ${VKFFT_DIRECTORY}/lib)

include_directories(${VKFFT_INCLUDE_DIR})

set(files
  src/scene_config.cpp
  src/scene_config_parser.cpp
  src/experiment.cpp
  src/gui.cpp
  src/node_editor.cpp)

set(shader_src
  ${CMAKE_SOURCE_DIR}/src/shaders/deferred_rt_shadows.comp
  ${CMAKE_SOURCE_DIR}/src/shaders/memset_image.comp
  ${CMAKE_SOURCE_DIR}/src/shaders/constant.frag
  ${CMAKE_SOURCE_DIR}/src/shaders/constant_color.frag
  ${CMAKE_SOURCE_DIR}/src/shaders/imgui.vert
  ${CMAKE_SOURCE_DIR}/src/shaders/imgui.frag
  ${CMAKE_SOURCE_DIR}/src/shaders/raygen.rgen
  ${CMAKE_SOURCE_DIR}/src/shaders/gbuffer.rgen
  ${CMAKE_SOURCE_DIR}/src/shaders/anyhit.rahit
  ${CMAKE_SOURCE_DIR}/src/shaders/miss.rmiss
  ${CMAKE_SOURCE_DIR}/src/shaders/reduce_rows.comp
  ${CMAKE_SOURCE_DIR}/src/shaders/reduce_columns.comp
  ${CMAKE_SOURCE_DIR}/src/shaders/sobel.comp
  ${CMAKE_SOURCE_DIR}/src/shaders/intersect_occlusion_rays.rgen
  ${CMAKE_SOURCE_DIR}/src/shaders/occlusion_ray_directions.comp
  ${CMAKE_SOURCE_DIR}/src/shaders/tonemapping.comp
  ${CMAKE_SOURCE_DIR}/src/shaders/accumulation.comp
  ${CMAKE_SOURCE_DIR}/src/shaders/xma.comp
  ${CMAKE_SOURCE_DIR}/src/shaders/turbulence.comp
  ${CMAKE_SOURCE_DIR}/src/shaders/sine.comp
  ${CMAKE_SOURCE_DIR}/src/shaders/overlay.comp
  ${CMAKE_SOURCE_DIR}/src/shaders/alpha_over.comp
  ${CMAKE_SOURCE_DIR}/src/shaders/cx_to_phase_amplitude.comp

  ${CMAKE_SOURCE_DIR}/src/shaders/fft_data_prep.comp
  ${CMAKE_SOURCE_DIR}/src/shaders/fft_present.comp

  ${CMAKE_SOURCE_DIR}/src/shaders/simple_raytracer.rahit
  ${CMAKE_SOURCE_DIR}/src/shaders/simple_raytracer.rchit
  ${CMAKE_SOURCE_DIR}/src/shaders/simple_raytracer.rgen
  ${CMAKE_SOURCE_DIR}/src/shaders/simple_raytracer.rmiss
  )

set(imgui_files
  lib/imgui/imgui.cpp
  lib/imgui/imgui_draw.cpp
  lib/imgui/imgui_widgets.cpp
  lib/imgui/imgui_demo.cpp
  lib/imgui/examples/imgui_impl_glfw.cpp
  lib/ImGuizmo/ImGuizmo.cpp
  lib/vkrenderer/src/imgui_vkrenderer.cpp

#  src/simple_raytracer_experiment.cpp
  )

add_subdirectory(lib/vkrenderer)

# TODO: probably better to make the output dir a configurable option
function(add_glsl_shader filepath)
  get_filename_component(filename ${filepath} NAME)
  set(glsl_target_env vulkan1.1)
  if (APPLE)
	set(glsl_target_env vulkan1.0)
  endif()
  add_custom_command(
	COMMAND glslc -I "${CMAKE_SOURCE_DIR}/src/shaders" --target-env=${glsl_target_env} ${filepath} -o ${CMAKE_BINARY_DIR}/shaders/${filename}.spv
	OUTPUT ${CMAKE_BINARY_DIR}/shaders/${filename}.spv
	MAIN_DEPENDENCY ${filepath}
	USES_TERMINAL)
endfunction()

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
endfunction()

if(UNIX)
  # TODO: asan is also stable in latest msvc  
  set(CMAKE_CONFIGURATION_TYPES "Debug;Release" CACHE STRING "" FORCE)
  set(CMAKE_BUILD_TYPE ${CMAKE_BUILD_TYPE} CACHE STRING "Release;Debug;asan" FORCE)
  set(CMAKE_CXX_FLAGS_ASAN "-g -O0 -fno-omit-frame-pointer -fsanitize=address" CACHE STRING "Address sanitizer flags" FORCE)
  set(CMAKE_CXX_FLAGS_DEBUG "-g -O0" )
endif(UNIX)


file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/shaders)
file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/modules)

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

add_hlsl_shader_module(compute_pdf src/shaders/compute_pdf.hlsl rgba32 compute)

foreach(shader ${shader_src})
  add_glsl_shader(${shader})
  list(APPEND shaders ${shader})
endforeach()

if (SHARED_MTCORE)
	add_library(mtstudio_core SHARED ${files} ${imgui_files} ${tracy_files})
	target_link_libraries(mtstudio_core PUBLIC ${ADDITIONAL_LINUX_LIBS})
else()
	add_library(mtstudio_core STATIC ${files} ${imgui_files} ${tracy_files})
endif()

# TODO: make the module dir a configurable option
if(WIN32)
  set(mt_modules ${CMAKE_CURRENT_BINARY_DIR}/modules/)
  macro(to_define_win_path InputPath ResultingPath)
    string(REGEX REPLACE "/" "\\\\\\\\" ${ResultingPath} "${InputPath}")
  endmacro()
  to_define_win_path(${mt_modules} mt_modules)
  message(STATUS "Setting MT_MODULE_DIR to " ${mt_modules})
  target_compile_definitions(mtstudio_core PRIVATE MT_MODULE_DIR="${mt_modules}")
endif()

add_executable(mtstudio src/main.cpp ${shaders})
add_dependencies(mtstudio compute_pdf)
set_property(TARGET mtstudio PROPERTY CXX_STANDARD 17)

if (EXCLUSIVE_EXPERIMENT)
  target_compile_definitions(mtstudio PUBLIC -DEXCLUSIVE_EXPERIMENT)
  target_compile_definitions(mtstudio_core PUBLIC -DEXCLUSIVE_EXPERIMENT)
else()
  target_compile_definitions(mtstudio_core PRIVATE -DMT_CORE_LIB -DVKR_LIB)
  set_property(TARGET mtstudio_core PROPERTY POSITION_INDEPENDENT_CODE ON)
endif()

target_link_libraries(mtstudio PUBLIC mtstudio_core)

if (UNIX)
  set_target_properties(mtstudio PROPERTIES COMPILE_FLAGS -pthread LINK_FLAGS -pthread)
endif()

target_link_libraries(mtstudio_core PUBLIC
  ${Vulkan_LIBRARIES}
  vkr
  ${THREAD}
  ${GLFW_LIBRARIES})

target_link_libraries(mtstudio PUBLIC mtstudio_core ${ADDITIONAL_LINUX_LIBS})

target_include_directories(mtstudio_core PUBLIC
  lib/vkrenderer/src
  lib/imgui/examples
  lib/imgui
  lib/ImGuizmo/)

target_include_directories(mtstudio PUBLIC
  lib/vkrenderer/src
  lib/imgui/examples
  lib/imgui
  lib/ImGuizmo/)

#EXPERIMENTS GO HERE
#=============================================================================
file(GLOB projects "projects/" "projects/*")

foreach(project ${projects})
  add_subdirectory(${project})
endforeach()

add_experiment(rt_deferred_shadows
  src/rt_deferred_shadows_experiment.cpp)

add_experiment(simple_raymarcher
  src/simple_raymarcher_experiment.cpp
  ${CMAKE_SOURCE_DIR}/src/shaders/raymarcher.comp)

add_experiment(simple_raytracer
  src/simple_raytracer_experiment.cpp)

if (EXCLUSIVE_EXPERIMENT)
  set(target_name ${EXCLUSIVE_EXPERIMENT}_experiment)
  set_property(TARGET ${target_name} PROPERTY CXX_STANDARD 17)
  target_link_libraries(${target_name} PUBLIC mtstudio_core)
  target_include_directories(${target_name} PUBLIC
	lib/vkrenderer/src
	lib/imgui/examples
	lib/imgui
	lib/ImGuizmo/
	lib/vkrenderer/libs/include/container
	)

  target_link_libraries(mtstudio PUBLIC ${target_name})
  target_compile_definitions(${target_name} PUBLIC -DEXCLUSIVE_EXPERIMENT)
endif()
#=============================================================================
