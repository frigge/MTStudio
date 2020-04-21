#pragma once

#include "imgui.h"
#include "imgui_internal.h"
#include "img_io.h"

bool MT_DLL_EXPORT transform_3d(App &            app,
                                const char *     label,
                                const glm::mat4 &view,
                                const glm::mat4 &proj,
                                const ImRect &   rect,
                                glm::mat4 *      mat,
                                bool             active);
