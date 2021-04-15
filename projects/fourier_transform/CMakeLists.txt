add_experiment(fourier_transform
  src/fft.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/cx_to_radiance.comp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/f_lowpass.comp
  )

add_experiment(fft_copy_image
  src/fft_copy_image.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/fft_copy_to_io.comp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/fft_copy_from_io.comp)
