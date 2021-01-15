add_experiment(forward_rendering
  src/forward_rendering.cpp
  ${CMAKE_SOURCE_DIR}/src/shaders/diffuse_forward.frag
  ${CMAKE_SOURCE_DIR}/src/shaders/diffuse_forward.vert
  ${CMAKE_SOURCE_DIR}/src/shaders/forward.frag
  ${CMAKE_SOURCE_DIR}/src/shaders/forward.vert)

