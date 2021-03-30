add_experiment(hologram_reconstruction src/hologram_reconstruction.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/hologram_reconstruction.comp
    ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/hologram_reconstruction_scaling.comp)