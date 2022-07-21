add_module(misc
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/memset_image.comp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/constant.frag
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/constant_color.frag
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/sobel.comp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/sine.comp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/alpha_over.comp
)
