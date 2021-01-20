add_experiment(pathtracing
 src/pathtracing.cpp
 ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/pathtracing.rgen
 ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/pathtracing.rchit
 ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/pathtracing.rmiss
 ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/shadow.rgen
 ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/shadow.rahit
 ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/shadow.rmiss)
