set(multiview_hemispherical_lightfield_SHADER_INCLUDE_DIRECTORIES
  ../misc/src/shaders
  ../deferred_rendering/src/shaders)

add_module(multiview_hemispherical_lightfield
 src/multiview_hemispherical_lightfield.cpp
 ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/to_lightfield.comp)
