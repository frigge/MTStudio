cmake_minimum_required(VERSION 3.10)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

project(mtstudio)

set(files
  lib/vkrenderer/src/imgui_vkrenderer.cpp
  src/scene_config.cpp
  src/scene_config_parser.cpp
  src/main.cpp)

set(imgui_files
  lib/imgui/imgui.cpp
  lib/imgui/imgui_draw.cpp
  lib/imgui/imgui_widgets.cpp
  lib/imgui/examples/imgui_impl_glfw.cpp
  )

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
  message("Debug Build")
  add_definitions("-O0 -DDEBUG")
  # add_definitions("-DTRACY_ENABLE")
	# set(tracy_files
	# libs/tracy/TracyClient.cpp)
endif()

add_subdirectory("lib/fmt")
add_subdirectory(lib/vkrenderer)

set(shader_src
  shaders/gbuffer.vert
  shaders/gbuffer.frag
  shaders/gbuffer_pos.frag
  shaders/deferred.vert
  shaders/deferred.frag
  shaders/basic_deferred.frag
  shaders/basic_deferred.comp
  shaders/diffuse_forward.frag
  shaders/diffuse_forward.vert
  shaders/deferred_rt_shadows.frag
  shaders/imgui.vert
  shaders/imgui.frag
  shaders/raygen.rgen
  shaders/rt_gbuffer.rgen
  shaders/rt_gbuffer.rchit
  shaders/rt_gbuffer.rmiss
  shaders/gbuffer.rgen
  shaders/anyhit.rahit
  shaders/miss.rmiss
  )

foreach(shader ${shader_src})
  get_filename_component(filename ${shader} NAME)
  add_custom_command(
	COMMAND glslc ${shader} -o ${CMAKE_BINARY_DIR}/shaders/${filename}.spv
	OUTPUT ${filename}.spv
	MAIN_DEPENDENCY ${shader}
	USES_TERMINAL)

  list(APPEND shaders ${shader})
endforeach(shader)

add_executable(mtstudio ${files} ${imgui_files} ${tracy_files} ${shaders})
set_property(TARGET mtstudio PROPERTY CXX_STANDARD 17)

link_directories(${ASSIMP_LIBRARY_DIRS})

target_link_libraries(mtstudio PUBLIC
  ${ASSIMP_LIBRARIES}
  ${Vulkan_LIBRARIES}
  # dl
  vkr
  pthread
  glfw)

target_include_directories(mtstudio PUBLIC
  lib/vkrenderer/src
  lib/imgui/examples
  lib/imgui
  Vulkan::Vulkan
  libs/VulkanMemoryAllocator/src)
