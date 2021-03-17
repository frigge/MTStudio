add_experiment(multi_viewport
 src/multi_viewport.cpp

        ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/multi_viewport_gbuffer.frag
        ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/multi_viewport_gbuffer.vert
        ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/multi_viewport_gbuffer.geom
        ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/viewport_generation.comp
        ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/multiview_deferred.comp
)
