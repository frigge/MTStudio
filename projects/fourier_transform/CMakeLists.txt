add_experiment(fourier_transform
  src/vk_fft.cpp
  ../wave_optics/src/wave_optics.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/cx_to_radiance.comp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/f_lowpass.comp
  )

add_experiment(fourier_transform_test
  src/vk_fft_test_experiment.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/ias_init.comp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/ias_update.comp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/f_propagation.comp)

add_experiment(fft_copy_image
  src/fft_copy_image.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/fft_copy_to_io.comp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/fft_copy_from_io.comp)
