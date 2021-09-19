set(fourier_transform_SHADER_INCLUDE_DIRECTORIES
  ../../misc/src/shaders
  ../../rendering/shading/src/shaders
  ../wave_optics/src/shaders)

add_module(fourier_transform
  src/fft.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/cx_to_radiance.comp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/f_lowpass.comp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/fft_data_prep.comp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/fft_present.comp
  )

add_module(fft_copy_image
  src/fft_copy_image.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/fft_copy_to_io.comp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/fft_copy_from_io.comp)
