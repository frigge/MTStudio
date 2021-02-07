add_experiment(raytracing
 src/raytracing.cpp
 ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/general_closesthit.rgen
 ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/general_closesthit.rchit
 ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/primary_rays.comp
 ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/general_closesthit.rmiss)
