set(cdf_computation_SHADER_INCLUDE_DIRECTORIES
  ../../misc/src/shaders)

add_module(cdf_computation
  ${CMAKE_CURRENT_SOURCE_DIR}/src/cdf_computation.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/compute_cdf_u.comp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/compute_cdf_v.comp)
