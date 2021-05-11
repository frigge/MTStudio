add_module(hello_culling
        src/hello_culling.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/hello_culling.vert
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/hello_culling.frag
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/frustrum_culling.comp
)