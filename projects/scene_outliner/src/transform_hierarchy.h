#pragma once

struct App;
namespace RenderGraph
{
struct Graph;
}

struct Renderer;
struct PointLight;
struct AreaLight;

namespace Transformation
{
typedef void (*apply_transforms_to_leaves_t)(App                &app,
                                             RenderGraph::Graph &graph,
                                             Renderer           &renderer,
                                             uint32_t            objIdx,
                                             glm::mat4  *meshTransformations,
                                             PointLight *pointLights,
                                             AreaLight  *areaLights,
                                             glm::mat4   trans);

#ifdef TRANSFORMATION_INTERFACE_IMPL
apply_transforms_to_leaves_t apply_xforms = nullptr;
#endif
}

#define TRANSFORMATION_INIT_INTERFACE(app)                                   \
	do {                                                                     \
		auto &exp = app.experiments.get("scene_outliner");                   \
		Transformation::apply_xforms =                                       \
		    exp.get_proc_addr<Transformation::apply_transforms_to_leaves_t>( \
		        "apply_transforms_to_leaves");                               \
	} while (false)
