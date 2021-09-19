set(transmission_hologram_SHADER_INCLUDE_DIRECTORIES
  ../../rendering/shading/src/shaders
  ../wave_optics/src/shaders
  ../../rendering/deferred_rendering/src/shaders
  ../../misc/src/shaders)

add_module(transmission_hologram
  src/wave_optics.cpp
  src/transmission_hologram.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/transmission_hologram.comp)
