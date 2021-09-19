set(shaders
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/diffuse_forward.frag
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/diffuse_forward.vert
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/forward.frag
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/pbr_forward.frag
  "${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/pbr_forward.frag OUTPUT pbr_forward_pbr DEFINES PBR"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/pbr_forward.frag OUTPUT pbr_forward_pbr_sky DEFINES SKY PBR"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/pbr_forward.frag OUTPUT pbr_forward_shadow DEFINES SHADOWS"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/pbr_forward.frag OUTPUT pbr_forward_shadow_sky DEFINES SKY SHADOWS"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/pbr_forward.frag OUTPUT pbr_forward_pbr_shadow_sky DEFINES PBR SHADOWS SKY")

if (APPLE)
  set (shaders ${shaders} "${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/pbr_forward.vert DEFINES USE_METAL"
	"${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/forward.vert DEFINES USE_METAL"
	"${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/forward.vert OUTPUT forward_jittered DEFINES JITTERED USE_METAL"
	"${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/forward.vert OUTPUT forward_pos_only DEFINES POS_ONLY USE_METAL")
else ()
  set (shaders ${shaders} ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/pbr_forward.vert
	${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/forward.vert
	"${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/forward.vert OUTPUT forward_jittered DEFINES JITTERED"
	"${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/forward.vert OUTPUT forward_pos_only DEFINES POS_ONLY")
endif ()

set(forward_rendering_SHADER_INCLUDE_DIRECTORIES
  ../../misc/src/shaders
  ../shading/src/shaders
  ../materials/src/shaders)
add_module(forward_rendering ${shaders})
