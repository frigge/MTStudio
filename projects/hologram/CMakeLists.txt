add_experiment(hologram src/hologram.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/hologram_speckle_accumulation.comp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/hologram_reference_wave_scaling.comp)
