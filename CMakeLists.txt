cmake_minimum_required(VERSION 3.10)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_VERBOSE_MAKEFILE ON)

project(mtstudio)

option(WITH_CUDA "Enable Cuda features in mtstudio" OFF)
if (WITH_CUDA)
  add_definitions("-DMT_WITH_CUDA")
  set(CMAKE_CUDA_STANDARD 14)
  set(CMAKE_CUDA_STANDARD_REQUIRED ON)
  enable_language(CUDA)
  # apparently it is still required to link the libraries manually to each target
  find_package(CUDA REQUIRED)
endif ()

list(APPEND CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/cmake")
include(add_glsl_shader)
include(add_module)
include(add_hlsl_shader_module)

# TODO: export targets: https://pabloariasal.github.io/2018/02/19/its-time-to-do-cmake-right/
# /MP option only makes sense if compiler is msvc
# Thus https://stackoverflow.com/a/33859728
# this gets passed to the nvcc compiler
if(MSVC AND NOT WITH_CUDA)
	add_compile_options("$<$<CXX_COMPILER_ID:MSVC>:/MP>")
endif()
# should actually be std library query, but oh well
add_compile_options($<$<CXX_COMPILER_ID:MSVC>:-DNOMINMAX>)
add_compile_options($<$<CXX_COMPILER_ID:MSVC>:-DWIN32_LEAN_AND_MEAN>)
# https://stackoverflow.com/a/51190178
add_compile_options("$<$<CONFIG:DEBUG>:-DDEBUG>")
add_compile_options("$<$<CONFIG:asan>:-DDEBUG>")
if (NOT MSVC)
	add_compile_options("-fno-exceptions")
endif()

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

set(files
  src/scene_config.cpp
  src/scene_config_parser.cpp
  src/experiment.cpp
  src/gui.cpp
  src/node_editor.cpp)

set(shader_src
  ${CMAKE_SOURCE_DIR}/src/shaders/imgui.vert
  ${CMAKE_SOURCE_DIR}/src/shaders/imgui.frag
  ${CMAKE_SOURCE_DIR}/src/shaders/overlay.comp)

set(imgui_files
  lib/imgui/imgui.cpp
  lib/imgui/imgui_draw.cpp
  lib/imgui/imgui_widgets.cpp
  lib/imgui/imgui_tables.cpp
  lib/imgui/backends/imgui_impl_glfw.cpp
  lib/ImGuizmo/ImGuizmo.cpp
  lib/vkrenderer/src/imgui_vkrenderer.cpp)

add_subdirectory(lib/vkrenderer)

if(UNIX)
  # TODO: asan is also stable in latest msvc  
  set(CMAKE_CONFIGURATION_TYPES "Debug;Release" CACHE STRING "" FORCE)
  set(CMAKE_BUILD_TYPE ${CMAKE_BUILD_TYPE} CACHE STRING "Release;Debug;asan" FORCE)
  set(CMAKE_CXX_FLAGS_ASAN "-g -DDEBUG -O2 -fno-omit-frame-pointer -fsanitize=address" CACHE STRING "Address sanitizer flags" FORCE)
  set(CMAKE_CXX_FLAGS_DEBUG "-g -O0" )
  set(CMAKE_CXX_FLAGS_RELEASE "-O2" )
endif(UNIX)

file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/shaders)
file(MAKE_DIRECTORY ${CMAKE_BINARY_DIR}/modules)

# add_hlsl_shader_module(compute_pdf src/shaders/compute_pdf.hlsl rgba32 compute)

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

  set(MT_PATH_DEBUG_RELEASE_OVERRIDE "ignored" CACHE STRING "Relative to the working directory, where are module files? Default: Debug/Release")
  if(NOT "${MT_PATH_DEBUG_RELEASE_OVERRIDE}" STREQUAL "ignored")
      target_compile_definitions(mtstudio_core PRIVATE "MT_DLL_PATH_DEBUG_OR_RELEASE=${MT_PATH_DEBUG_RELEASE_OVERRIDE}")
  endif()
endif()

add_executable(mtstudio src/main.cpp ${shaders})
# add_dependencies(mtstudio compute_pdf)
set_property(TARGET mtstudio PROPERTY CXX_STANDARD 17)

# Dome Stuff
# needed since special behaviour for dome is inevitable
site_name(hostname)
if (${hostname} STREQUAL "MASTER")
	set(GOSPEL_ON_DOME ON)
endif()

# all ig nodes need to be able to access the same version of binaries and resources
# hence we copy it to share
if (GOSPEL_ON_DOME)
	set(DOME_SHARE_LOCATION "\\\\CONTROL\\share\\PROJECTS\\mtstudio")
	set(DOME_SHARE_EXE_LOCATION "${DOME_SHARE_LOCATION}\\$(Platform)")
	set(DOME_COPY_CMD
		mkdir "${DOME_SHARE_EXE_LOCATION}" > nul 2> nul\n
		echo ------ Sync executable: ------\n
		xcopy \"$(OutDir)$(TargetName)$(TargetExt)\" \"${DOME_SHARE_EXE_LOCATION}\\\" /Y /F\n
		xcopy \"$(OutDir)\\*.dll\" \"${DOME_SHARE_EXE_LOCATION}\\\" /Y /F\n
		xcopy \"${CMAKE_BINARY_DIR}\\*.dll\" \"${DOME_SHARE_EXE_LOCATION}\\\" /Y /F\n
		echo ------ Sync resources: ------\n
		xcopy \"${CMAKE_SOURCE_DIR}\\resources\" \"${DOME_SHARE_LOCATION}\\resources\" /I /E /D /Y /F)
	add_custom_command(TARGET mtstudio POST_BUILD COMMAND ${DOME_COPY_CMD})
	set_target_properties(mtstudio PROPERTIES VS_DEBUGGER_WORKING_DIRECTORY "${DOME_SHARE_EXE_LOCATION}")
	set_target_properties(mtstudio PROPERTIES VS_USER_PROPS "${CMAKE_BINARY_DIR}/DomeDebugging.Cpp.user.props")
endif()

if (EXCLUSIVE_EXPERIMENT)
  target_compile_definitions(mtstudio PUBLIC -DEXCLUSIVE_EXPERIMENT)
  target_compile_definitions(mtstudio_core PUBLIC -DEXCLUSIVE_EXPERIMENT)
else()
  target_compile_definitions(mtstudio_core PRIVATE -DMT_CORE_LIB -DVKR_LIB)
  set_property(TARGET mtstudio_core PROPERTY POSITION_INDEPENDENT_CODE ON)
endif()

if (WITH_CUDA)
  target_link_libraries(mtstudio PUBLIC ${CUDA_LIBRARIES})
  target_link_libraries(mtstudio_core PUBLIC ${CUDA_LIBRARIES})
  set_property(TARGET mtstudio PROPERTY CUDA_SEPARABLE_COMPILATION ON)
  set_property(TARGET mtstudio_core PROPERTY CUDA_SEPARABLE_COMPILATION ON)
endif ()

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
  lib/imgui
  lib/imgui/examples
  lib/imgui/backends
  lib/ImGuizmo/)

target_include_directories(mtstudio PUBLIC
  lib/vkrenderer/src
  lib/imgui/examples
  lib/imgui/backends
  lib/imgui
  lib/ImGuizmo/)

#=============================================================================
file(GLOB projects "projects/" "projects/*")

foreach(project ${projects})
  if (NOT ${project} STREQUAL "template")
  add_subdirectory(${project})
  endif()
endforeach()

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
