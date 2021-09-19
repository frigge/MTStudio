set(double_slit_SHADER_INCLUDE_DIRECTORIES
  ../../misc/src/shaders
  ../../rendering/shading/src/shaders)

add_module(double_slit
  src/wave_optics.cpp
  src/double_slit_experiment.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/aperture_diffraction.comp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/cx_to_phase_amplitude.comp
  # ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/diffraction_spheremap.comp
  # ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/frauenhofer_diffraction.comp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/pdf_from_visible_geometry.comp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/gabor_kernel_test.comp)

set(surface_diffraction_SHADER_INCLUDE_DIRECTORIES
  ${double_slit_SHADER_INCLUDE_DIRECTORIES}
  ../../rendering/materials/src/shaders)

add_module(surface_diffraction
  src/wave_optics.cpp
  src/surface_diffraction_experiment.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/surface_diffraction_deferred.comp)
