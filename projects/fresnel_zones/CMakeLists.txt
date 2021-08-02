add_module(fresnel_zones
  src/fresnel_zones.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/fresnel_zone_plates.comp)

add_module(mesh_fresnel_zones
  src/mesh_fresnel_zone.cpp)
