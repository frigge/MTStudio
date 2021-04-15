#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

#include "../../aperture/src/aperture.h"

namespace
{
struct FilterSettings
{
	glm::ivec2 tiling                  = glm::ivec2(2);
	uint32_t   kernel_size             = 7;
	uint32_t   max_steps               = 1;
	uint32_t   mipmap_level            = 0;
	float      subsampling             = 1.0f;
	float      sampling_radius         = 0.01f;
	float      hemisphere_radius_scale = 10.f;
	float      jitter_radius           = 1.f;
} settings;

struct Info
{
	glm::ivec2 input_res;
	glm::ivec2 output_res;
};

enum OutputFormat {
	OUTPUT_FORMAT_HEMISPHERE = 0,
	OUTPUT_FORMAT_PLANE
};

enum Model {
	MODEL_SIMPLIFIED_RAYLEIGH_SOMMERFELD = 0,
	MODEL_FRESNEL_KIRCHHOF,
	MODEL_RAYLEIGH_SOMMERFELD,
	MODEL_FRAUENHOFER
};

struct HostSettings
{
	OutputFormat output_format;
	Model        model;
} host_settings;

}  // namespace

void init_cx_convolution(App &               app,
                         GLFWwindow *        window,
                         RenderGraph::Graph &graph,
                         Renderer &          renderer,
                         const SceneConfig & cfg)
{
	auto &experiment = app.experiments[app.experimentMap["cx_convolution"]];
	if (experiment.settings.empty()) {
		experiment.settings.add(Info{});
	}

	auto &info = cast<Info>(experiment.settings[0]);
	// app.default_output = "output_debug";
	for (const auto &node : cfg.nodes) {
		if (node.type_string != "Hologram") continue;
		for (auto kv : node.settings) {
			kv.value_parser.str = kv.value;
			if (kv.key == "image") {
				//TODO parse image
				Texture tx;
				tx.load(kv.value, 0);

				auto &apertureImageNode = graph.getImageNode("aperture/aperture");
				apertureImageNode.width  = tx.width();
				apertureImageNode.height = tx.height();
				apertureImageNode.create(&graph, &renderer);
				RenderGraph::uploadTexture(
				    &renderer, tx, graph.imageStore[apertureImageNode.idx[0]]);
			}
		}
	}
	auto &gaborSettingsNode = graph.getBufferNode("cx_convolution/kernel_settings");

	gaborSettingsNode.size = sizeof(settings);
	auto &scene = app.scenes.sub(app.active_scene);

	auto &pNode = graph.getPipelineNode("cx_convolution/kernel/pipe");
	auto &dNode = graph.descriptorSetNodes[pNode.descriptorSets[0]];

	//descriptors[3] should be input image  (cx)
	auto &inImgMeta = dNode.imageViewMeta[dNode.descriptors[3].idx];
	auto &inImgNode = graph.imageNodes[inImgMeta.imageIdx];

	//descriptors[6] should be output image (cx_filtered)
	auto &outImgMeta = dNode.imageViewMeta[dNode.descriptors[6].idx];
	auto &outImgNode = graph.imageNodes[outImgMeta.imageIdx];

	uint32_t out_w = outImgNode.width >> outImgMeta.baseMipLevel;
	uint32_t out_h = outImgNode.height >> outImgMeta.baseMipLevel;

	uint32_t in_w = inImgNode.width >> inImgMeta.baseMipLevel;
	uint32_t in_h = inImgNode.height >> inImgMeta.baseMipLevel;

	info.output_res = glm::ivec2(out_w, out_h);
	info.input_res = glm::ivec2(in_w, in_h);

	//run once per output pixel
	pNode.compute_threads = out_w * out_h + 64;

	pNode.shaders[0].specializationInfo.dataSize = sizeof(host_settings.output_format);
	pNode.shaders[0].specializationInfo.pData = &host_settings.output_format;
	pNode.shaders[0].specializationMap.add({0, 0, sizeof(host_settings.output_format)});

	// graph.getPipelineNode("cx_convolution/upsample/pipe").compute_threads =
	//     imgNode.width * imgNode.height + 64;
	graph.getPipelineNode("aperture_to_cx/pipe").compute_threads = in_w * in_h + 64;
}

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
	init_cx_convolution(app, window, graph, renderer, cfg);
}

void aligned_text(float &maxItemWidth, const char *label, const char *fmt, ...)
{
	ImGui::SetNextItemWidth(maxItemWidth);
	float       itemWidth = ImGui::CalcTextSize(label).x;
	ImGui::Text("%s", label);
	ImGui::SameLine();
	ImGui::Dummy(ImVec2(maxItemWidth - itemWidth, 0));
	ImGui::SameLine();
	maxItemWidth = std::max(maxItemWidth, itemWidth);

	va_list args;
	va_start(args, fmt);
	ImGui::TextV(fmt, args);
    va_end(args);
}

glm::vec3 polar_to_cartesian(float cosTheta,
                             float sinTheta,
                             float cosPhi,
                             float sinPhi)
{
	return glm::vec3(sinTheta * cosPhi, sinTheta * sinPhi, cosTheta);
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	auto &experiment = app.experiments[app.experimentMap["cx_convolution"]];
	auto &info = cast<Info>(experiment.settings[0]);

	ImGui::Begin("Properties");
	if (ImGui::CollapsingHeader("kernel settings")) {
		app.reset |=
		    ImGui::DragInt2("Tiling", (int *)&settings.tiling, 1, 1, 512);
		app.reset |= ImGui::DragInt(
		    "Kernel Size", (int *)&settings.kernel_size, 1, 1, 32);
		app.reset |= ImGui::DragInt(
		    "Max Steps Size", (int *)&settings.max_steps, 1, 1, 32);
		app.reset |= ImGui::DragInt(
		    "Mipmap level", (int *)&settings.mipmap_level, 1, 1, 32);
		app.reset |= ImGui::DragFloat(
		    "Subsampling", &settings.subsampling, 0.01, 0.01f, 10.0f);
		app.reset |= ImGui::DragFloat(
		    "Sampling Radius", &settings.sampling_radius, 0.01f, 0.001f, 0.5f);
		app.reset |= ImGui::DragFloat("Hemisphere Radius Scale",
		                              &settings.hemisphere_radius_scale,
		                              0.01f,
		                              1.f,
		                              100.f);
		app.reset |= ImGui::DragFloat(
		    "Jitter Radius", &settings.jitter_radius, 0.01f, 0.f, 2.f);

		glm::vec2 aperture_size;
		{
			auto &apertureSettingsNode =
			    graph.getBufferNode("spectral_settings/aperture_settings");
			BufferMapper mapper(apertureSettingsNode.buffers[0]);
			auto *aperture = (Aperture*)mapper.data;
			aperture_size.x = aperture->width;
			aperture_size.y = aperture->height;
		}

		glm::vec2 tile_size = glm::vec2(aperture_size) * settings.subsampling /
		                      glm::vec2(settings.tiling);

		glm::vec2 radius = glm::vec2(settings.sampling_radius) * tile_size;
		float hemisphere_radius =
		    glm::length(tile_size) * settings.hemisphere_radius_scale;

		glm::ivec2 input_res;
		input_res.x = info.input_res.x >> settings.mipmap_level;
		input_res.y = info.input_res.x >> settings.mipmap_level;

		glm::ivec2 hemisphere_res = info.output_res / settings.tiling;

		static float maxItemWidth = 0;

		ImGui::Text("Info:");
		ImGui::Indent();
		aligned_text(maxItemWidth, "kernel_radius:", "(%f, %f) micron", radius.x, radius.y);
		aligned_text(maxItemWidth, "Hemisphere radius:", "%f micron", hemisphere_radius);
		aligned_text(maxItemWidth, "Tile Size:", "(%f, %f) micron", tile_size.x, tile_size.y);
		aligned_text(maxItemWidth, "Texel Size:", "%f micron", aperture_size.x / input_res.x);
		glm::ivec2 texels_per_tile = input_res / settings.tiling;
		aligned_text(maxItemWidth,
		             "Num Texels Per Tile:",
		             "(%i, %i)",
		             texels_per_tile.x,
		             texels_per_tile.y);
		aligned_text(maxItemWidth,
		             "Output Res:",
		             "(%i, %i) px",
		             info.output_res.x,
		             info.output_res.y);
		aligned_text(maxItemWidth, "Hemisphere resolution:", "(%i, %i) px", hemisphere_res.x, hemisphere_res.y);

		float     lambda             = 0.65;
		glm::vec3 point_on_hemisphere_center = glm::vec3(0, 0, 1) * hemisphere_radius;

		float min_phase_start = hemisphere_radius * 2.f * PI / lambda;
		float     min_phase_end =
		    glm::distance(point_on_hemisphere_center, glm::vec3(radius, 0)) *
		    2.f * PI / lambda;

		float theta = 0.5f / float(hemisphere_res.x) * PI;
		float     sinTheta = sin(theta);
		float     cosTheta = cos(theta);
		float     sinPhi   = 0.f;
		float     cosPhi   = 1.f;
		glm::vec3 point_on_hemisphere_corner =
		    polar_to_cartesian(cosTheta, sinTheta, cosPhi, sinPhi) * hemisphere_radius;
		float max_phase_start =
		    glm::distance(point_on_hemisphere_corner, glm::vec3(radius, 0)) *
		    2.f * PI / lambda;
		float max_phase_end =
		    glm::distance(point_on_hemisphere_corner, glm::vec3(radius, 0)) *
		    2.f * PI / lambda;

		float min_phase_coverage = min_phase_end - min_phase_start;
		float max_phase_coverage = max_phase_end - max_phase_start;
		aligned_text(maxItemWidth, "Phase Range:", "[%f .. %f]", min_phase_coverage, max_phase_coverage);
		ImGui::Unindent();

		auto old_format = host_settings.output_format;
		ImGui::RadioButton("Output Hemisphere", (int*)&host_settings.output_format, OUTPUT_FORMAT_HEMISPHERE);
		ImGui::RadioButton("Output Plane", (int*)&host_settings.output_format, OUTPUT_FORMAT_PLANE);

		ImGui::RadioButton("Fresnel-Kirchhof", (int*)&host_settings.model, MODEL_FRESNEL_KIRCHHOF);
		ImGui::RadioButton("Rayleigh-Sommerfeld", (int*)&host_settings.model, MODEL_RAYLEIGH_SOMMERFELD);
		ImGui::RadioButton("Frauenhofer", (int*)&host_settings.model, MODEL_FRAUENHOFER);

		if (old_format != host_settings.output_format) {
			app.reset = true;
			auto &pNode = graph.getPipelineNode("cx_convolution/kernel/pipe");
			renderer.ctx.dev.waitIdle();
			pNode.create(&graph, &renderer);

			auto &rpNode = graph.getRenderPassNode("cx_convolution/kernel/rp");
			for (int i = 0; i < Renderer::MAX_FRAMES_IN_FLIGHT; ++i) {
				rpNode.fillCommandBuffer(&graph, &renderer, i);
			}
		}
	}

	auto s = app.commonGPUState.s;
	// bool enabled_changed = RenderGraph::enable_renderpass(graph, renderer, "init/rp", s == 0);
	// bool enabled_changed = RenderGraph::enable_renderpass(
	//     graph, renderer, "cx_convolution/update/rp", s > 0 && s < settings.max_steps);

	// enabled_changed |= RenderGraph::enable_renderpass(
	//     graph, renderer, "cx_convolution/kernel/rp", s < settings.max_steps);

	// if (enabled_changed) {
	// 	renderer.ctx.dev.waitIdle();
	// 	// TODO too lazy to find the renderpasses i actually need to re
	// 	// record, so just re record everything. For each image that is
	// 	// used in this renderpass the set of transitions in the previous
	// 	// and next renderpass have potentially changed
	// 	for (int i = 0; i < Renderer::MAX_FRAMES_IN_FLIGHT; ++i) {
	// 		for (auto &node : graph.renderPassNodes) {
	// 			node.fillCommandBuffer(&graph, &renderer, i);
	// 		}
	// 	}
	// }
	{
		auto &       settingsNode = graph.getBufferNode("cx_convolution/kernel_settings");
		BufferMapper mapper(settingsNode.buffers[idx]);
		std::memcpy(mapper.data, &settings, sizeof(settings));
	}
	ImGui::End();
}
}
