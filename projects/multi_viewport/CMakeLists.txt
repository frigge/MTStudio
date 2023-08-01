set(multi_viewport_SHADER_INCLUDE_DIRECTORIES
  ../misc/src/shaders)

add_module(multi_viewport
  src/multi_viewport.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/multi_viewport_gbuffer.frag
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/multi_viewport_gbuffer.vert
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/multi_viewport_gbuffer.geom
  "${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/multi_viewport_gbuffer.geom OUTPUT multi_viewport_gbuffer_custom DEFINES CUSTOM_VIEWPORTS"
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/viewport_generation.comp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/multiview_deferred.comp)
