if (WIN32)
  # let's first try the nice way
  find_package(assimp CONFIG QUIET)

  if(NOT ${assimp_FOUND})
    set(ASSIMP_DIRECTORY ${CMAKE_CURRENT_LIST_DIR}/lib/assimp)
    SET(ASSIMP_INCLUDE_DIR "${ASSIMP_DIRECTORY}/include" CACHE PATH "")
    
    set(ASSIMP_BUILD_DIRECTORY ${ASSIMP_DIRECTORY}/lib/x64 CACHE PATH "")
    
    set(ASSIMP_LIBRARY_NAME assimp-vc140-mt.lib)
    set(ASSIMP_IRRXML_NAME IrrXML.lib)
    set(ASSIMP_ZLIB_NAME zlibstatic)

    set(ASSIMP_LIBRARIES
        debug ${ASSIMP_BUILD_DIRECTORY}/Debug/${ASSIMP_LIBRARY_NAME}
        optimized ${ASSIMP_BUILD_DIRECTORY}/Release/${ASSIMP_LIBRARY_NAME}
        debug ${ASSIMP_BUILD_DIRECTORY}/Debug/${ASSIMP_IRRXML_NAME}
        optimized ${ASSIMP_BUILD_DIRECTORY}/Release/${ASSIMP_IRRXML_NAME}
        debug ${ASSIMP_BUILD_DIRECTORY}/Debug/${ASSIMP_ZLIB_NAME}d.lib
        optimized ${ASSIMP_BUILD_DIRECTORY}/Release/${ASSIMP_ZLIB_NAME}.lib)
  else()
    set(ASSIMP_LIBRARIES assimp::assimp)
  endif()
elseif(UNIX)
	find_package(assimp REQUIRED)
endif(WIN32)

if (UNIX OR NOT ${assimp_FOUND})
  include_directories(${ASSIMP_INCLUDE_DIR})
  link_directories(${ASSIMP_LIBRARY_DIRS})
endif()

add_module(object_loading
  src/object_loading.cpp
  ${CMAKE_SOURCE_DIR}/lib/vkrenderer/src/img_io.cpp
  ${CMAKE_SOURCE_DIR}/lib/vkrenderer/src/assimploader.cpp)

target_link_libraries(object_loading PUBLIC ${ASSIMP_LIBRARIES})
