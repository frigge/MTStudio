set(hologram_reconstruction_SHADER_INCLUDE_DIRECTORIES
  ../../misc/src/shaders 
  ../../rendering/shading/src/shaders 
  ../wave_optics/src/shaders)

add_module(hologram_reconstruction src/hologram_reconstruction.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/hologram_reconstruction.comp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/hologram_reconstruction_scaling.comp)
