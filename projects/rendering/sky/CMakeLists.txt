set(sky_SHADER_INCLUDE_DIRECTORIES
  ../../misc/src/shaders
  ../materials/src/shaders
  ../shading/src/shaders
  ../deferred_rendering/src/shaders)

add_module(sky
 src/sky.cpp
 ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/sky.comp
 "${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/sky.comp OUTPUT sky_ao DEFINES AO"
)
