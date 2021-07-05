add_module(ssao
 ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/ssao.comp
 src/ssao.cpp
)

add_module(ssr
 "${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/ssr.comp OUTPUT ssr_anyhit DEFINES ANYHIT"
 "${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/ssr.comp OUTPUT ssr_closesthit"
 ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/reflection_rays.comp
 ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/compute_reflection.comp
 src/ssr.cpp
)
