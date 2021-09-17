set(pathtracing_SHADER_INCLUDE_DIRECTORIES
  ../misc/src/shaders
  ../materials/src/shaders
  ../raytracing/src/shaders
  ../deferred_rendering/src/shaders
  ../shading/src/shaders)

add_module(pathtracing
  src/pathtracing.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/pt_init.comp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/pt_pre.comp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/pt_post.comp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/pt_diffuse.comp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/pt_pbr_material.comp)
