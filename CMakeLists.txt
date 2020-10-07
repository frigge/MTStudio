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
  src/shaders/gbuffer.vert
  src/shaders/gbuffer_jittered.vert
  src/shaders/gbuffer.frag
  src/shaders/gbuffer_no_textures.frag
  src/shaders/gbuffer_debug_normal.frag
  src/shaders/gbuffer_pos.frag
  src/shaders/deferred.vert
  src/shaders/deferred.frag
  src/shaders/basic_deferred.frag
  src/shaders/basic_deferred.comp
  src/shaders/pbr_deferred.comp
  src/shaders/diffuse_forward.frag
  src/shaders/diffuse_forward.vert
  src/shaders/forward.frag
  src/shaders/forward.vert
  src/shaders/deferred_rt_shadows.comp
  src/shaders/raymarcher.comp
  src/shaders/memset_image.comp
  src/shaders/eikonal_camera.comp
  src/shaders/volume_vert.vert
  src/shaders/wavefront_vert.vert
  src/shaders/sphere_volume.comp
  src/shaders/init_wavefront.comp
  src/shaders/step_wavefront.comp
  src/shaders/constant.frag
  src/shaders/constant_color.frag
  src/shaders/imgui.vert
  src/shaders/imgui.frag
  src/shaders/raygen.rgen
  src/shaders/rt_gbuffer.rgen
  src/shaders/rt_gbuffer.rchit
  src/shaders/rt_gbuffer.rmiss
  src/shaders/gbuffer.rgen
  src/shaders/anyhit.rahit
  src/shaders/miss.rmiss
  src/shaders/reduce_rows.comp
  src/shaders/reduce_columns.comp
  src/shaders/sobel.comp
  src/shaders/intersect_occlusion_rays.rgen
  src/shaders/occlusion_ray_directions.comp
  src/shaders/tonemapping.comp
  src/shaders/accumulation.comp
  src/shaders/xma.comp
  src/shaders/turbulence.comp
  src/shaders/sine.comp
  src/shaders/overlay.comp

  #experiments stuff
  src/shaders/aperture_partitioning.comp
  src/shaders/aperture_evaluation.comp
  src/shaders/compute_cdf_u.comp
  src/shaders/compute_cdf_v.comp
  src/shaders/aperture_diffraction.comp
  src/shaders/frauenhofer_diffraction.comp
  src/shaders/specle_aperture.comp
  src/shaders/surface_diffraction_deferred.comp
  src/shaders/pdf_from_visible_geometry.comp
  
  src/shaders/fft_data_prep.comp
  src/shaders/fft_present.comp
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

function(add_experiment name)
  set(target_name ${name}_experiment)
  if (EXCLUSIVE_EXPERIMENT)
	add_library(${target_name} STATIC ${ARGN})
  else()
	add_library(${target_name} MODULE ${ARGN})
	target_compile_definitions(${target_name} PRIVATE -DMT_MODULE_LIB -DVKR_LIB)

	set_property(TARGET ${target_name} PROPERTY LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/modules)
	set_property(TARGET ${target_name} PROPERTY POSITION_INDEPENDENT_CODE ON)
	set_property(TARGET ${target_name} PROPERTY BUILD_RPATH "../")
  endif()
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
  get_filename_component(filename ${shader} NAME)
  add_custom_command(
	COMMAND glslc --target-env=vulkan1.1 ${CMAKE_SOURCE_DIR}/${shader} -o ${CMAKE_BINARY_DIR}/shaders/${filename}.spv
	OUTPUT ${filename}.spv
	MAIN_DEPENDENCY ${shader}
	USES_TERMINAL)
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
add_experiment(ft_double_slit
  src/wave_optics.cpp
  src/cdf_computation.cpp
  src/mip_generation.cpp
  src/deferred_rendering.cpp
  src/ft_double_slit_experiment.cpp)

add_experiment(double_slit
  src/wave_optics.cpp
  src/cdf_computation.cpp
  src/mip_generation.cpp
  src/deferred_rendering.cpp
  src/double_slit_experiment.cpp)

add_experiment(surface_diffraction
  src/wave_optics.cpp
  src/cdf_computation.cpp
  src/deferred_rendering.cpp
  src/surface_diffraction_experiment.cpp)

add_experiment(deferred_rendering
  src/cdf_computation.cpp
  src/deferred_rendering.cpp
  src/deferred_rendering_experiment.cpp)

add_experiment(eikonal_rendering
  src/eikonal_renderer.cpp
  src/eikonal_renderer_experiment.cpp)

add_experiment(rt_deferred_shadows
  src/rt_deferred_shadows_experiment.cpp)

add_experiment(rt_gbuffer
  src/cdf_computation.cpp
  src/rt_gbuffer_experiment.cpp)

add_experiment(simple_raymarcher
  src/simple_raymarcher_experiment.cpp)

add_experiment(forward_rendering
  src/forward_rendering_experiment.cpp)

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
