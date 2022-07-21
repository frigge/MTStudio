set(lightfield_SHADER_INCLUDE_DIRECTORIES
  ../misc/src/shaders)

add_module(lightfield
  src/lightfield.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/lightfield.comp)
