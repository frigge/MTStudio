set(wavelet_transform_SHADER_INCLUDE_DIRECTORIES
  ../../misc/src/shaders
  ../../rendering/shading/src/shaders
  ../../wave_optics/src/shaders)

add_module(wavelet_transform
 src/wavelet_transform.cpp
 ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/wavelet_transform.comp
)
