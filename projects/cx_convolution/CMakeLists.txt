add_experiment(cx_convolution
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/cx_convolution.comp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/upsample.comp
  src/cx_convolution.cpp)

add_experiment(cx_convolution_test
  src/cx_convolution_test.cpp)
