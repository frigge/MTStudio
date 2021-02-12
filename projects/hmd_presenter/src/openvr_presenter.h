#pragma once

#include "renderer.h"
#include "rendergraph.h"
#include "openvr_context.h"

struct OpenVRPresenter
{
public:
	OpenVRPresenter()  = default;
	~OpenVRPresenter() = default;

	static bool present(OpenVRContext const &pVRContext,
	                    RenderGraph::Graph & graph,
	                    Renderer &           renderer,
	                    uint32_t             idx);
};
