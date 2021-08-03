#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

namespace
{
struct
{
	float depth      = .65f;
	float wavelength = .65f;
	float plate_size = .65f;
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
	auto &bufferNode = graph.getBufferNode("parameters");
	bufferNode.size = sizeof(settings);

	auto &posBufferNode   = graph.getBufferNode("zone_positions");
	auto &indexBufferNode = graph.getBufferNode("zone_indices");

	uint32_t numSegments = 128;
	posBufferNode.size = sizeof(glm::vec2) * (numSegments + 1);
	indexBufferNode.size = sizeof(uint16_t) * numSegments * 3;

	posBufferNode.create(&graph, &renderer);
	indexBufferNode.create(&graph, &renderer);
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	if (ImGui::Begin("Properties")) {
		if (ImGui::CollapsingHeader("Fresnel Zones")) {
			app.reset |= ImGui::DragFloat("Depth",
			                              &settings.depth,
			                              settings.wavelength * 0.25f,
			                              settings.wavelength,
			                              settings.wavelength * 100.f);
			app.reset |=
			    ImGui::DragFloat("wavelength", &settings.wavelength, .01f);
			app.reset |= ImGui::DragFloat("plate_size",
			                              &settings.plate_size,
			                              settings.wavelength * 0.25f,
			                              settings.wavelength,
			                              settings.wavelength * 100.f);
		}
	}
	ImGui::End();

	uint32_t numSegments = 16;
	auto &posBufferNode   = graph.getBufferNode("zone_positions");
	auto &indexBufferNode = graph.getBufferNode("zone_indices");

	{
		BufferMapper mapper(posBufferNode.buffers[0]);
		auto *data = (glm::vec2*) mapper.data;
		data[0] = glm::vec2(0);
		float radius = 1.f;
		for (uint32_t i = 0; i < numSegments; ++i) {
			float theta = float(i) / numSegments * 2.f * PI;
			auto p0 = glm::vec2(sin(theta), cos(theta)) * radius;
			data[i + 1] = p0;
		}

	}
	{
		BufferMapper mapper(indexBufferNode.buffers[0]);
		auto *data = (uint32_t*) mapper.data;
		for (uint32_t i = 0; i < numSegments; ++i) {
			data[i * 3] = 0;
			data[i * 3 + 1] = i + 1;
			data[i * 3 + 2] = ((i + 1) % numSegments) + 1;
		}
	}

	auto &bufferNode = graph.getBufferNode("parameters");
	BufferMapper mapper(bufferNode.buffers[idx]);
	std::memcpy(mapper.data, &settings, sizeof(settings));
}
}
