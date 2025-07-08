set(projects
    misc
    utils
    rendering
    camera
    multi_viewport
    multi_window
    lightfield
    # template
    pipelines
    scene_outliner
    viewport_ui
    pathtracing
    # _dome
    # draw_pushconstant
    holography
    # hello_world
    # hello_rasterization
    # teamprojekt2022
    # audio
    raytracing)


foreach(project ${projects})
  if (NOT ${project} STREQUAL "template"
  AND NOT ${project} STREQUAL ".DS_Store"
  AND NOT ${project} MATCHES "^_.*$")
  add_subdirectory(${project})
  endif()
endforeach()
