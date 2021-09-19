set(scandolo2018quad_SHADER_INCLUDE_DIRECTORIES
  ../wave_optics/src/shaders
  ../../rendering/shading/src/shaders
  ../../misc/src/shaders)

add_module(scandolo2018quad
  src/scandolo2018quad.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/aperture_partitioning.comp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/aperture_evaluation.comp
)
