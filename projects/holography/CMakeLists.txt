file(GLOB projects "*/")

foreach(project ${projects})
  if (IS_DIRECTORY ${project})
	add_subdirectory(${project})
  endif ()
endforeach()
