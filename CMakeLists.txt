cmake_minimum_required(VERSION 3.10)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

project(mtstudio)

option(SHARED_MTCORE "Build mtstudio_core as shared library" ON)
set(EXCLUSIVE_EXPERIMENT "" CACHE STRING "Build only one experiment and statically link against it")

if (WIN32)
	SET(GLFW_DIRECTORY ${CMAKE_CURRENT_LIST_DIR}/lib/glfw)
	SET(GLFW_INCLUDE_DIR "${GLFW_DIRECTORY}/glfw-3.2.1.bin.WIN64/include" CACHE PATH "")
	include_directories(${GLFW_INCLUDE_DIR})
	SET(GLFW_LIBRARIES_PATH "${GLFW_DIRECTORY}/glfw-3.2.1.bin.WIN64/lib-vc2015" CACHE PATH "Path to glfw3.lib")
	link_directories(${GLFW_LIBRARIES_PATH})
	SET(GLFW_LIBRARIES glfw3dll)
	
elseif(UNIX)
	find_package(glfw3 REQUIRED)
	set(GLFW_LIBRARIES glfw)
endif()

include_directories(${GLFW_INCLUDE_DIR})
link_directories(${GLFW_LIBRARIES_PATH})


if (WIN32)
	set(ASSIMP_DIRECTORY ${CMAKE_CURRENT_LIST_DIR}/lib/assimp)
	SET(ASSIMP_INCLUDE_DIR "${ASSIMP_DIRECTORY}/include" CACHE PATH "")
	
	set(ASSIMP_BUILD_DIRECTORY ${ASSIMP_DIRECTORY}/lib/x64 CACHE PATH "")
	
	set(ASSIMP_LIBRARY_NAME assimp-vc140-mt.lib)
	set(ASSIMP_IRRXML_NAME IrrXML.lib)
	set(ASSIMP_ZLIB_NAME zlibstatic)

	set(ASSIMP_LIBRARIES
			debug ${ASSIMP_BUILD_DIRECTORY}/Debug/${ASSIMP_LIBRARY_NAME}
			optimized ${ASSIMP_BUILD_DIRECTORY}/Release/${ASSIMP_LIBRARY_NAME}
			debug ${ASSIMP_BUILD_DIRECTORY}/Debug/${ASSIMP_IRRXML_NAME}
			optimized ${ASSIMP_BUILD_DIRECTORY}/Release/${ASSIMP_IRRXML_NAME}
			debug ${ASSIMP_BUILD_DIRECTORY}/Debug/${ASSIMP_ZLIB_NAME}d.lib
			optimized ${ASSIMP_BUILD_DIRECTORY}/Release/${ASSIMP_ZLIB_NAME}.lib)
	
elseif(UNIX)
	find_package(assimp REQUIRED)
endif(WIN32)

include_directories(${ASSIMP_INCLUDE_DIR})
link_directories(${ASSIMP_LIBRARY_DIRS})

if (UNIX)
	set(ADDITIONAL_LINUX_LIBS
		stdc++fs
		dl)
endif()

set(VKFFT_DIRECTORY ${CMAKE_CURRENT_LIST_DIR}/lib/VkFFT)
set(VKFFT_INCLUDE_DIR ${VKFFT_DIRECTORY}/lib)

include_directories(${VKFFT_INCLUDE_DIR})

set(files
  lib/vkrenderer/src/img_io.cpp
  lib/vkrenderer/src/assimploader.cpp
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
  ${CMAKE_SOURCE_DIR}/src/shaders/compute_cdf_u.comp
  ${CMAKE_SOURCE_DIR}/src/shaders/compute_cdf_v.comp

  ${CMAKE_SOURCE_DIR}/src/shaders/fft_data_prep.comp
   ${CMAKE_SOURCE_DIR}/src/shaders/fft_present.comp
  )

set(imgui_files
  lib/imgui/imgui.cpp
  lib/imgui/imgui_draw.cpp
  lib/imgui/imgui_widgets.cpp
  lib/imgui/imgui_demo.cpp
  lib/imgui/examples/imgui_impl_glfw.cpp
  lib/ImGuizmo/ImGuizmo.cpp
  lib/vkrenderer/src/imgui_vkrenderer.cpp
  )

add_subdirectory(lib/vkrenderer)

function(add_glsl_shader filepath)
  get_filename_component(filename ${filepath} NAME)
  add_custom_command(
	COMMAND glslc -I "${CMAKE_SOURCE_DIR}/src/shaders" --target-env=vulkan1.1 ${filepath} -o ${CMAKE_BINARY_DIR}/shaders/${filename}.spv
	OUTPUT ${filename}.spv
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
	Vulkan::Vulkan
	lib/vkrenderer/libs/VulkanMemoryAllocator/src
	lib/vkrenderer/libs/include/container
	)
endfunction()

set(CMAKE_CONFIGURATION_TYPES "Debug;Release" CACHE STRING "" FORCE)
set(CMAKE_BUILD_TYPE ${CMAKE_BUILD_TYPE} CACHE STRING "Release;Debug;asan" FORCE)
set(CMAKE_CXX_FLAGS_ASAN "-g -O0 -DDEBUG -fno-omit-frame-pointer -fsanitize=address" CACHE STRING "Address sanitizer flags" FORCE)

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
  message("Debug Build")
  add_definitions("-O0 -DDEBUG")
endif()


if (WIN32)
	add_definitions(-DNOMINMAX -DWIN32_LEAN_AND_MEAN /MP)
endif()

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
	  OUTPUT ${filename}.${entry}.spv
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

add_hlsl_shader_module(compute_cdf src/shaders/compute_cdf.hlsl cdf_u compute cdf_v compute)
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

add_executable(mtstudio src/main.cpp ${shaders})
add_dependencies(mtstudio compute_cdf compute_pdf)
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
  ${ASSIMP_LIBRARIES}
  ${Vulkan_LIBRARIES}
  vkr
  ${THREAD}
  ${GLFW_LIBRARIES})

target_link_libraries(mtstudio PUBLIC mtstudio_core ${ADDITIONAL_LINUX_LIBS})

target_include_directories(mtstudio_core PUBLIC
  lib/vkrenderer/src
  lib/imgui/examples
  lib/imgui
  lib/ImGuizmo/
  Vulkan::Vulkan
  lib/VulkanMemoryAllocator/src)

target_include_directories(mtstudio PUBLIC
  lib/vkrenderer/src
  lib/imgui/examples
  lib/imgui
  lib/ImGuizmo/
  Vulkan::Vulkan
  lib/VulkanMemoryAllocator/src)

#EXPERIMENTS GO HERE
#=============================================================================
file(GLOB experiments "experiments/" "experiments/*")

foreach(experiment ${experiments})
  add_subdirectory(${experiment})
endforeach()

add_experiment(deferred_rendering
  src/cdf_computation.cpp
  src/deferred_rendering.cpp
  src/deferred_rendering_experiment.cpp
  ${CMAKE_SOURCE_DIR}/src/shaders/gbuffer.vert
  ${CMAKE_SOURCE_DIR}/src/shaders/gbuffer_jittered.vert
  ${CMAKE_SOURCE_DIR}/src/shaders/gbuffer.frag
  ${CMAKE_SOURCE_DIR}/src/shaders/gbuffer_no_textures.frag
  ${CMAKE_SOURCE_DIR}/src/shaders/gbuffer_debug_normal.frag
  ${CMAKE_SOURCE_DIR}/src/shaders/gbuffer_pos.frag
  ${CMAKE_SOURCE_DIR}/src/shaders/deferred.vert
  ${CMAKE_SOURCE_DIR}/src/shaders/deferred.frag
  ${CMAKE_SOURCE_DIR}/src/shaders/basic_deferred.frag
  ${CMAKE_SOURCE_DIR}/src/shaders/basic_deferred.comp
  ${CMAKE_SOURCE_DIR}/src/shaders/pbr_deferred.comp)

add_experiment(eikonal_rendering
  src/eikonal_renderer.cpp
  src/eikonal_renderer_experiment.cpp
  ${CMAKE_SOURCE_DIR}/src/shaders/volume_vert.vert
  ${CMAKE_SOURCE_DIR}/src/shaders/eikonal_camera.comp
  ${CMAKE_SOURCE_DIR}/src/shaders/wavefront_vert.vert
  ${CMAKE_SOURCE_DIR}/src/shaders/sphere_volume.comp
  ${CMAKE_SOURCE_DIR}/src/shaders/init_wavefront.comp
  ${CMAKE_SOURCE_DIR}/src/shaders/step_wavefront.comp)

add_experiment(rt_deferred_shadows
  src/rt_deferred_shadows_experiment.cpp)

add_experiment(rt_gbuffer
  src/cdf_computation.cpp
  src/rt_gbuffer_experiment.cpp
  ${CMAKE_SOURCE_DIR}/src/shaders/rt_gbuffer.rgen
  ${CMAKE_SOURCE_DIR}/src/shaders/rt_gbuffer.rchit
  ${CMAKE_SOURCE_DIR}/src/shaders/rt_gbuffer.rmiss)

add_experiment(simple_raymarcher
  src/simple_raymarcher_experiment.cpp
  ${CMAKE_SOURCE_DIR}/src/shaders/raymarcher.comp)

add_experiment(forward_rendering
  src/forward_rendering_experiment.cpp
  ${CMAKE_SOURCE_DIR}/src/shaders/diffuse_forward.frag
  ${CMAKE_SOURCE_DIR}/src/shaders/diffuse_forward.vert
  ${CMAKE_SOURCE_DIR}/src/shaders/forward.frag
  ${CMAKE_SOURCE_DIR}/src/shaders/forward.vert)

add_experiment(gabor_kernel_test
  src/gabor_kernel_test_experiment.cpp)

add_experiment(vk_fft
  src/vk_fft_experiment.cpp)

if (EXCLUSIVE_EXPERIMENT)
  set(target_name ${EXCLUSIVE_EXPERIMENT}_experiment)
  set_property(TARGET ${target_name} PROPERTY CXX_STANDARD 17)
  target_link_libraries(${target_name} PUBLIC mtstudio_core)
  target_include_directories(${target_name} PUBLIC
	lib/vkrenderer/src
	lib/imgui/examples
	lib/imgui
	lib/ImGuizmo/
	Vulkan::Vulkan
	lib/vkrenderer/libs/VulkanMemoryAllocator/src
	lib/vkrenderer/libs/include/container
	)

  target_link_libraries(mtstudio PUBLIC ${target_name})
  target_compile_definitions(${target_name} PUBLIC -DEXCLUSIVE_EXPERIMENT)
endif()
#=============================================================================
