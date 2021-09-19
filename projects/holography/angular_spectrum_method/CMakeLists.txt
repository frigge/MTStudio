set(angular_spectrum_method_SHADER_INCLUDE_DIRECTORIES
  ../wave_optics/src/shaders
  ../../misc/src/shaders
  ../../rendering/materials/src/shaders
  ../../rendering/shading/src/shaders)

add_module(angular_spectrum_method
  src/asm.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/ias_init.comp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/ias_update.comp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/f_propagation.comp)
