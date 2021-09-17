set(hologram2_SHADER_INCLUDE_DIRECTORIES
  ../shading/src/shaders
  ../wave_optics/src/shaders
  ../deferred_rendering/src/shaders
  ../cdf_computation/src/shaders
  ../misc/src/shaders)

add_module(hologram2 src/hologram.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/hologram_speckle_accumulation2.comp)
