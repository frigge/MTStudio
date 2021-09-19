set(voxelization_SHADER_INCLUDE_DIRECTORIES
  ../../misc/src/shaders)

add_module(voxelization
  src/voxelization.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/voxelization_pc.vert
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/voxelization.vert
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/voxelization.frag
  "${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/voxelization.comp OUTPUT voxelization_min DEFINES MIN"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/voxelization.comp OUTPUT voxelization_max")

