
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

#include "fresnel_zones.h"

#define MAX_ZONE_PLATES 4096
namespace
{
struct
{
	int   num_points   = 1000;
	int   num_segments = 128;
	float plate_scale  = 0.5f;
} settings;

void update_points(RenderGraph::BufferNode &sizeBuffer,
                   RenderGraph::BufferNode &weightBuffer)
{
	auto *size   = (float *)sizeBuffer.buffers[0].map();
	auto *weight = (float *)weightBuffer.buffers[0].map();

	for (int i = 0; i < settings.num_points; ++i) {
		size[i]   = settings.plate_scale;
		weight[i] = 1.f / settings.num_points;
	}
	sizeBuffer.buffers[0].unmap();
	weightBuffer.buffers[0].unmap();
}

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
	auto &posBufferNode   = graph.getBufferNode("zone_positions");
	auto &indexBufferNode = graph.getBufferNode("zone_indices");
	auto &zonePosBufferNode    = graph.getBufferNode("zone_plate_pos");
	auto &zoneSizeBufferNode   = graph.getBufferNode("zone_plate_size");
	auto &zoneWeightBufferNode = graph.getBufferNode("zone_plate_weight");

	posBufferNode.size = sizeof(glm::vec2) * (settings.num_segments + 1);
	indexBufferNode.size = sizeof(uint32_t) * settings.num_segments * 3;
	zonePosBufferNode.size    = sizeof(glm::vec2) * MAX_ZONE_PLATES;
	zoneSizeBufferNode.size   = sizeof(float) * MAX_ZONE_PLATES;
	zoneWeightBufferNode.size = sizeof(float) * MAX_ZONE_PLATES;

	auto &assetNode       = graph.getAssetNode("zones");
	assetNode.objectCount = settings.num_points;
	zonePosBufferNode.create(&graph, &renderer);
	zoneSizeBufferNode.create(&graph, &renderer);
	zoneWeightBufferNode.create(&graph, &renderer);
	update_points(zoneSizeBufferNode, zoneWeightBufferNode);
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	if (ImGui::Begin("Properties")) {
		if (ImGui::CollapsingHeader("Mesh Fresnel Zones")) {
			bool points_dirty = false;
			if (ImGui::InputInt("Num points", &settings.num_points)) {
				auto &assetNode = graph.getAssetNode("zones");
				auto &point_placing_node =
				    graph.getPipelineNode("compute_positions/compute/pipe");
				point_placing_node.compute_threads = settings.num_points + 64;
				assetNode.objectCount              = settings.num_points;
				points_dirty                       = true;
			}
			points_dirty |=
			    ImGui::InputInt("Num segments", &settings.num_segments);
			points_dirty |= ImGui::DragFloat(
			    "plate scale", &settings.plate_scale, 0.01f, 0.01f, 1.f);

			if (points_dirty) {
				update_points(graph.getBufferNode("zone_plate_size"),
				              graph.getBufferNode("zone_plate_weight"));

				auto &rpNode = graph.getRenderPassNode("forward");
				auto &pass   = renderer.passes[rpNode.idx];
				renderer.waitIdle();
				for (auto &cmdBuffer : pass.commandBuffers) {
					cmdBuffer.initialized = false;
				}
				app.reset = true;
			}
		}
	}
	ImGui::End();

	auto &posBufferNode   = graph.getBufferNode("zone_positions");
	auto &indexBufferNode = graph.getBufferNode("zone_indices");

	{
		BufferMapper mapper(posBufferNode.buffers[0]);
		auto *data = (glm::vec2*) mapper.data;
		data[0] = glm::vec2(0);
		float radius = 1.f;
		for (uint32_t i = 0; i < settings.num_segments; ++i) {
			float theta = float(i) / settings.num_segments * 2.f * PI;
			auto p0 = glm::vec2(sin(theta), cos(theta)) * radius;
			data[i + 1] = p0;
		}

	}
	{
		BufferMapper mapper(indexBufferNode.buffers[0]);
		auto *data = (uint32_t*) mapper.data;
		for (uint32_t i = 0; i < settings.num_segments; ++i) {
			data[i * 3] = 0;
			data[i * 3 + 1] = i + 1;
			data[i * 3 + 2] = ((i + 1) % settings.num_segments) + 1;
		}
	}
}
}
