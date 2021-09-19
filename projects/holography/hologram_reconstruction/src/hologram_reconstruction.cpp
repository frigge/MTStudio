#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

namespace
{
struct
{
	glm::vec3 image_plane_center = glm::vec3(0.03, 0, 0.03);
	float aperture_size{32};    // micron
	float image_plane_size{32}; // micron
	float wavelength{650}; 		  // nm
	float max_holo_val{2464.f};
	float sub_holo{1.f}; 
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
	for (const auto &node : cfg.nodes) {
		if (node.type_string == "Hologram") {
			for (auto kv : node.settings.list) {
				kv.value_parser.str = kv.value;
				if (kv.key == "image") {
					Texture tx;
					tx.load(kv.value, 1);

					auto &apertureImageNode =
					    graph.getImageNode("aperture");
					apertureImageNode.width  = tx.width();
					apertureImageNode.height = tx.height();
					apertureImageNode.create(&graph, &renderer);
					RenderGraph::uploadTexture(
					    &renderer,
					    tx,
					    graph.imageStore[apertureImageNode.idx[0]]);
				}
			}
		}
	}

    auto &r = graph.getImageNode("reconstruction");
	graph.getPipelineNode("hologram_reconstruction/pipe").compute_threads =
	    r.width * r.height * r.depth + 64;

	graph.getPipelineNode("hologram_reconstruction_scaling/pipe").compute_threads =
	    r.width * r.height * r.depth + 64;
    
	graph.getPipelineNode("cx_to_radiance/pipe").compute_threads =
	    r.width * r.height * r.depth + 64;

	auto &settingsNode = graph.getBufferNode("recon_parameters");
	settingsNode.size += sizeof(settings);
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	ImGui::Begin("Properties");
	if(ImGui::CollapsingHeader("Recon Parameters")){
		app.reset |= ImGui::DragFloat3("Image plane center", glm::value_ptr(settings.image_plane_center), 0.001f, 0.0f, 1.0f);
		app.reset |= ImGui::DragFloat("image_plane_size (micron)", &settings.image_plane_size, 1.0f, 10.0f, 1e6f);
		app.reset |= ImGui::DragFloat("aperture_size (micron)", &settings.aperture_size, 1.0f, 10.0f, 1e6f);
		app.reset |= ImGui::DragFloat("wavelength (nm)", &settings.wavelength, 10.f, 250.f, 680.f);
		app.reset |= ImGui::DragFloat("max_hologram_value", &settings.max_holo_val, 1000.f, 100.f, 1000000.f);
		app.reset |= ImGui::DragFloat("sub_holo", &settings.sub_holo, 0.01f, 0.0f, 1.0f);
	}
	ImGui::End();

	{
		auto &settingsNode = graph.getBufferNode("recon_parameters");
		BufferMapper mapper(settingsNode.buffers[idx]);
		std::memcpy((char*)mapper.data, &settings, sizeof(settings));
	}
}
}
