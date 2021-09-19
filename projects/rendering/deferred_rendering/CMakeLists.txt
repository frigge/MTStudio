set(deferred_rendering_SHADER_INCLUDE_DIRECTORIES
  ../../misc/src/shaders
  ../materials/src/shaders
  ../shading/src/shaders)

add_module(deferred_rendering
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/gbuffer.vert
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/gbuffer_pc.vert
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/deferred_rt_shadows.comp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/gbuffer.rgen
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/gbuffer_jittered.vert
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/gbuffer_jittered_pc.vert
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/gbuffer.frag
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/gbuffer_no_textures.frag
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/gbuffer_debug_normal.frag
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/gbuffer_pos.frag
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/pbr_deferred.comp
  "${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/pbr_deferred.comp OUTPUT pbr_deferred_shadows DEFINES SHADOWS")
