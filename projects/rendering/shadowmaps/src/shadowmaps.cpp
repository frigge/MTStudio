#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

namespace
{
	struct ViewProjection
	{
		glm::mat4 view;
		glm::mat4 projection;
	};
struct
{
} settings;
}  // namespace

extern "C" {
void MT_DLL_EXPORT init(App &               app,
                        GLFWwindow *        window,
                        RenderGraph::Graph &graph,
                        Renderer &          renderer,
                        const SceneConfig & cfg);

void MT_DLL_EXPORT update(App &               app,
                          RenderGraph::Graph &graph,
                          Renderer &          renderer,
                          uint32_t            idx,
                          float               delta);

void init(App &               app,
          GLFWwindow *        window,
          RenderGraph::Graph &graph,
          Renderer &          renderer,
          const SceneConfig & cfg)

{
	//remember to initialize the shadow buffer with the correct size
	auto &shadowVPBufferNode = graph.getBufferNode("shadow/vp");
	shadowVPBufferNode.size = sizeof(glm::mat4) * 2;
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	auto &scene = app.scenes.sub(app.active_scene);

	//the scope is just to control the mapping/unmapping of the
	//resources. Feel free to use the map() and unmap() methods
	//directly.
	{
		auto &lightsBufferNode = graph.getBufferNode("lights");
		BufferMapper lightsBufferMapper(lightsBufferNode.buffers[0]);
		auto *       lights = (PointLight *)lightsBufferMapper.data;

		// TODO get the buffer that should hold the shadow view and projection
		// matrices and map it into host memory
		// delete this ==>
		auto &       shadowVPBufferNode = graph.getBufferNode("shadow/vp");
		BufferMapper shadowVPBufferMapper(shadowVPBufferNode.buffers[idx]);
		// <== until here
		auto *vpData = (ViewProjection *)shadowVPBufferMapper.data;

		//TODO find the light source in scene.objects. Hint: scene
		//contains an object map, from which you can query the object
		//index based on its name.

		//delete this ==>
		if (!scene.objectMap.contains("Light")) return;
		const auto &light = scene.objects[scene.objectMap["Light"]];
		//<== until here

		// TODO derive the view matrix form the transformation from the
		// light object (remember apply_transforms_to_leaves?).
		// Set the projection matrix to the correct FOV. You may use the w
		// component from the actual position of
		// the light source that is stored in the "lights" buffer and map it to
		// a reasonable FOV value.
		// remember the y axis flip.
		//delete this ==>
		vpData[light.dataIdx].view =
		    glm::inverse(scene.transformations[light.transformationIdx]);

		float fov = lights[light.dataIdx].pos.w * 2.f * PI;
		vpData[light.dataIdx].projection =
		    glm::perspective(fov, 1.f, .1f, 100.f);
		vpData[light.dataIdx].projection[1][1] *= -1.f;
		//<== until here
	}
}
}
