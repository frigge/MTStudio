#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

#include "fresnel_zones.h"

#define MAX_ZONE_PLATES 4096
namespace
{
struct ZonePlate
{
	glm::vec2 pos;
	float     depth;
	float     size;
};

struct
{
	int   num_points   = 1;
	int   num_segments = 8;
	float plate_scale  = 1.f;
} settings;

void update_points(RenderGraph::BufferNode &bufferNode)
{
	BufferMapper mapper(bufferNode.buffers[0]);
	auto *       data = (ZonePlate *)mapper.data;

	for (int i = 0; i < settings.num_points; ++i) {
		data[i].depth = 10e3;
		data[i].size  = settings.plate_scale;
		data[i].pos =
		    glm::vec2(0, (float(i) / settings.num_points) * 2.f - 1.f);
	}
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
	auto &zonesBufferNode = graph.getBufferNode("zone_plates");
	auto &paramBufferNode = graph.getBufferNode("lut_parameters");
	paramBufferNode.size += sizeof(uint32_t);

	uint32_t numSegments = 128;
	posBufferNode.size = sizeof(glm::vec2) * (numSegments + 1);
	indexBufferNode.size = sizeof(uint16_t) * numSegments * 3;
	zonesBufferNode.size = sizeof(ZonePlate) * MAX_ZONE_PLATES;

	auto &assetNode       = graph.getAssetNode("zones");
	assetNode.objectCount = settings.num_points;
	zonesBufferNode.create(&graph, &renderer);
	update_points(zonesBufferNode);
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
				auto &assetNode       = graph.getAssetNode("zones");
				assetNode.objectCount = settings.num_points;
				points_dirty = true;
			}

			points_dirty |= ImGui::DragFloat(
			    "plate scale", &settings.plate_scale, 0.01f, 0.01f, 1.f);

			if (points_dirty) {
				update_points(graph.getBufferNode("zone_plates"));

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

	auto &bufferNode = graph.getBufferNode("lut_parameters");
	BufferMapper mapper(bufferNode.buffers[0]);
	std::memcpy((uint8_t *)mapper.data + sizeof(ZoneSettings),
	            &settings.num_points,
	            sizeof(int));
}
}
