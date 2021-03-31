add_experiment(eikonal_rendering
  src/eikonal_renderer.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/volume_vert.vert
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/eikonal_camera.comp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/wavefront_vert.vert
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/sphere_volume.comp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/init_wavefront.comp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/step_wavefront.comp)
