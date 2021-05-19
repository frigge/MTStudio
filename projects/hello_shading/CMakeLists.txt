add_module(hello_shading
 src/hello_shading.cpp
 ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/blinn_phong.frag
 ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/blinn_phong.vert
 ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/ground_plane.comp
)
