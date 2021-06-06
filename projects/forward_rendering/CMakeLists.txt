add_module(forward_rendering
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/diffuse_forward.frag
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/diffuse_forward.vert
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/forward.frag
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/pbr_forward.frag
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/forward_pc.vert
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/forward.vert
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/pbr_forward.vert)

