# first fetch us the openvr libraries
find_library(OPENVR_LIBRARIES
  NAMES
    openvr_api
  PATHS
    ${CMAKE_SOURCE_DIR}/lib/openvr/lib
  PATH_SUFFIXES
    linux64
    linuxarm64
    win64
  NO_DEFAULT_PATH
  NO_CMAKE_FIND_ROOT_PATH
)

set(OPENVR_INCLUDE_DIR ${CMAKE_SOURCE_DIR}/lib/openvr/headers/)

# create target as experiment/project
add_experiment(hmd_presenter
  src/hmd_presenter.h src/hmd_presenter.cpp
  src/openvr_context.h src/openvr_context.cpp
  
  ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/eye_viewport_generation.comp
)


# further dependencies regarding openvr
target_link_libraries(hmd_presenter_experiment PUBLIC ${OPENVR_LIBRARIES}) 
target_include_directories(hmd_presenter_experiment PUBLIC ${OPENVR_INCLUDE_DIR})
