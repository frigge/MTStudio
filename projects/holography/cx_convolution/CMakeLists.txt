set(cx_convolution_SHADER_INCLUDE_DIRECTORIES
  ../../misc/src/shaders
  ../../rendering/shading/src/shaders
  ../wave_optics/src/shaders)

add_module(cx_convolution
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/cx_convolution.comp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/upsample.comp
  src/cx_convolution.cpp)
