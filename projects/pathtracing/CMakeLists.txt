add_experiment(pathtracing
        src/pathtracing.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/init_pathtracing.comp
        ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/shadow_rays.comp
        ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/extension_rays.comp
        ${CMAKE_CURRENT_SOURCE_DIR}/src/shaders/lighting.comp)
