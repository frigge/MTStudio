# first fetch us the openvr libraries
if (NOT PLATFORM)
  if (CMAKE_SIZEOF_VOID_P MATCHES 8)
    set(PLATFORM 64)
  else()
    set(PLATFORM 32)
  endif()
endif()


if (${CMAKE_SYSTEM_NAME} MATCHES "Windows")
  set(WINDOWS_PATH_SUFFIXES win${PLATFORM} Win${PLATFORM} x${PLATFORM})
endif()


find_library(OPENVR_LIBRARIES
  NAMES
    openvr_api
  PATHS
    ${CMAKE_SOURCE_DIR}/lib/openvr/bin
    ${CMAKE_SOURCE_DIR}/lib/openvr/lib
  PATH_SUFFIXES
    osx32
    linux64
    ${WINDOWS_PATH_SUFFIXES}
  NO_DEFAULT_PATH
  NO_CMAKE_FIND_ROOT_PATH
)

set(OPENVR_INCLUDE_DIR ${CMAKE_SOURCE_DIR}/lib/openvr/headers/)

# create target as experiment/project
add_experiment(hmd_presenter
 src/hmd_presenter.cpp
 src/OpenVRContext.h src/OpenVRContext.cpp
)


# further dependencies regarding openvr
target_link_libraries(hmd_presenter_experiment PUBLIC ${OPENVR_LIBRARIES}) 
target_include_directories(hmd_presenter_experiment PUBLIC ${OPENVR_INCLUDE_DIR})
