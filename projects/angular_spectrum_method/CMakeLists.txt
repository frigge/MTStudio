add_experiment(angular_spectrum_method
  src/asm.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/ias_init.comp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/ias_update.comp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/f_propagation.comp)
