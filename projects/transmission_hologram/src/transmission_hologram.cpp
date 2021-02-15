#include "renderer.h"
#include "rendergraph_parser.h"

#include "scene_config.h"
#include "scene_config_parser.h"

#include "glm/gtc/type_ptr.hpp"
#include "img_io.h"

#include "gui.h"

#include <fstream>
#include "defer.h"

namespace
{
enum NodeType
{
	NODETYPE_Object   = 1,
	NODETYPE_Hologram = 2,
	NODETYPE_Ignore
};

NodeType parse_node_type(const cfg::Node &node)
{
	if (node.type_string == "Object") return NODETYPE_Object;
	if (node.type_string == "Hologram") return NODETYPE_Hologram;
	return NODETYPE_Ignore;
}

void parse_objects(App &app,
				   RenderGraph::Graph &graph,
                   Renderer &          renderer,
                   SceneConfig         cfg)
{
	auto &assetNode = graph.getAssetNode("scene_geometry/scene");
	auto &transformationNode =
	    graph.getBufferNode("scene_geometry/transformations");

	auto &scene = app.scenes.sub(app.active_scene);

	BufferMapper mapper(transformationNode.buffers[0]);
	auto *       data = (glm::mat4 *)mapper.data;

	for (auto &node : cfg.nodes) {
		if (parse_node_type(node) != NODETYPE_Object) continue;

		for (auto &kv : node.settings) {
			const char* name = node.name.begin();
			if (!scene.objectMap.contains(name)) continue;
			uint32_t objIdx = scene.objectMap[node.name];
			auto &obj = scene.objects[objIdx];

			glm::mat4 trans(1);
			if (kv.key == "position") {
				uint32_t i = 0;
				for (kv.value_parser.str = kv.value;
				     kv.value_parser.i < kv.value.size() && i < 3;
				     ++i) {
					float component =
					    std::atof(parse_next_token(kv.value_parser).str.begin());
					trans[3][i] = component;
				}
				data[obj.dataIdx] = trans;
				scene.transformations[obj.transformationIdx] = trans;
			}
		}
	}
}
}  // namespace

void init_transmission_hologram(App &               app,
                                GLFWwindow *        window,
                                RenderGraph::Graph &graph,
                                Renderer &          renderer,
                                const SceneConfig & cfg)
{
	auto &scene = app.scenes.sub(app.active_scene);
	add_point_light(app, scene, graph, renderer, {glm::vec4(0, 0, 0, 1), glm::vec4(1)});

	// split up rendering into two pipelines for holograms and regular
	// old deferred rendering
}

extern "C" {
void MT_DLL_EXPORT init(App &               app,
                        GLFWwindow *        window,
                        RenderGraph::Graph &graph,
                        Renderer &          renderer,
                        const SceneConfig & cfg);

void init(App &               app,
          GLFWwindow *        window,
          RenderGraph::Graph &graph,
          Renderer &          renderer,
          const SceneConfig & cfg)
{
	init_transmission_hologram(app, window, graph, renderer, cfg);
}
}
