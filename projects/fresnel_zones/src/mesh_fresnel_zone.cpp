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

	auto &bufferNode = graph.getBufferNode("parameters");
	BufferMapper mapper(bufferNode.buffers[idx]);
	std::memcpy(mapper.data, &settings, sizeof(settings));
}
}
