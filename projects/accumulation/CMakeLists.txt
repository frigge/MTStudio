set(accumulation_SHADER_INCLUDE_DIRECTORIES ../misc/src/shaders)
add_module(accumulation
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/xma.comp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/accumulation.comp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/add.comp
)
