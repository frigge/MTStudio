set(shaders
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/diffuse_forward.frag
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/diffuse_forward.vert
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/forward.frag
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/pbr_forward.frag
  "${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/pbr_forward.frag OUTPUT pbr_forward_pbr DEFINES PBR"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/pbr_forward.frag OUTPUT pbr_forward_pbr_sky DEFINES SKY PBR"
  "${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/pbr_forward.frag OUTPUT pbr_forward_shadow DEFINES SHADOWS")

if (APPLE)
  set (shaders ${shaders} "${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/pbr_forward.vert DEFINES USE_METAL"
	"${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/forward.vert DEFINES USE_METAL")
else ()
  set (shaders ${shaders} ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/pbr_forward.vert
	${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/forward.vert)
endif ()

add_module(forward_rendering ${shaders})
