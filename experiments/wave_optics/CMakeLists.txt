add_experiment(double_slit
  src/wave_optics.cpp
  src/double_slit_experiment.cpp
  ${CMAKE_SOURCE_DIR}/src/deferred_rendering.cpp
  ${CMAKE_SOURCE_DIR}/src/mip_generation.cpp
  ${CMAKE_SOURCE_DIR}/src/cdf_computation.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/aperture_partitioning.comp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/aperture_diffraction.comp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/diffraction_spheremap.comp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/frauenhofer_diffraction.comp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/specle_aperture.comp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/pdf_from_visible_geometry.comp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/gabor_kernel_test.comp)

add_experiment(surface_diffraction
  src/wave_optics.cpp
  src/surface_diffraction_experiment.cpp
  ${CMAKE_SOURCE_DIR}/src/cdf_computation.cpp
  ${CMAKE_SOURCE_DIR}/src/deferred_rendering.cpp
  ${CMAKE_SOURCE_DIR}/src/shaders/perlin_noise.comp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/surface_diffraction_deferred.comp)

add_experiment(gabor_kernel_test
  src/gabor_kernel_test_experiment.cpp)
