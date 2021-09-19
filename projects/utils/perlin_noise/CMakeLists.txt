set(perlin_noise_SHADER_INCLUDE_DIRECTORIES
  ../../misc/src/shaders)

add_module(perlin_noise
  src/perlin_noise.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/turbulence.comp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/perlin_noise.comp)
