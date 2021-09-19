set(hologram_SHADER_INCLUDE_DIRECTORIES
  ../../misc/src/shaders 
  ../wave_optics/src/shaders 
  ../../rendering/shading/src/shaders)

add_module(hologram src/hologram.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/hologram_speckle_accumulation.comp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/hologram_reference_wave_scaling.comp)
