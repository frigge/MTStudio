set(raytracing_SHADER_INCLUDE_DIRECTORIES
  ../rendering/deferred_rendering/src/shaders
  ../misc/src/shaders)

add_module(raytracing
  src/raytracing.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/primary_rays.comp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/intersect_occlusion_rays.rgen
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/miss.rmiss
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/general_closesthit.rgen
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/occlusion_ray_directions.comp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/raygen.rgen
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/anyhit.rahit
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/general_closesthit.rchit
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/general_closesthit.rmiss
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/general_anyhit.rgen
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/general_anyhit.rahit
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/general_anyhit.rmiss)
