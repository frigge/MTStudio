#pragma once

#include "renderer.h"
#include "rendergraph.h"
#include "openvr_context.h"

namespace vr
{

bool present(OpenVRContext const &pVRContext,
             RenderGraph::Graph & graph,
             Renderer &           renderer,
             uint32_t             idx);
}
