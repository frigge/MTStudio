set(fresnel_zones_SHADER_INCLUDE_DIRECTORIES
  ../../misc/src/shaders 
  ../../rendering/shading/src/shaders 
  ../wave_optics/src/shaders)

add_module(fresnel_zones
  src/fresnel_zones.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/fresnel_zone_plates.comp)

set(mesh_fresnel_zones_SHADER_INCLUDE_DIRECTORIES
  ${fresnel_zones_SHADER_INCLUDE_DIRECTORIES}
  ../../utils/cdf_computation/src/shaders 
  ../../rendering/deferred_rendering/src/shaders)

add_module(mesh_fresnel_zones
  src/mesh_fresnel_zone.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/zone_pos.vert
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/zone_pattern.frag
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/importance_sample_points.comp)
