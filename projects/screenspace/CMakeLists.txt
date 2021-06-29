add_module(ssao
 ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/ssao.comp
 src/ssao.cpp
)

add_module(ssr
 ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/ssr.comp
 src/ssr.cpp
)
