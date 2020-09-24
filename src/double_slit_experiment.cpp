#include "renderer.h"
#include "rendergraph_parser.h"

#include "scene_config.h"
#include "scene_config_parser.h"

#include "glm/gtc/type_ptr.hpp"
#include "img_io.h"

#include "ImGuizmo.h"
#include "gui.h"

#ifdef WIN32
	#include <filesystem>
#else
	#include <experimental/filesystem>
#endif
#include <fstream>

#include "defer.h"
#include "deferred_rendering.h"
#include "cdf_computation.h"

#include "wave_optics.h"

namespace
{
enum ApertureType : int
{
	APERTURE_TYPE_RECTANGLE = 0,
	APERTURE_TYPE_ELIPSE    = 1
};

enum Method : int
{
	METHOD_MONTECARLO  = 0,
	METHOD_FRAUENHOFER = 1
};

struct alignas(16) Aperture
{
	glm::vec4 right{1, 0, 0, 0.0};
	glm::vec4 up{0, 1, 0, 0.0};
	glm::vec4 normal{0, 0, 1, 0.0};
	glm::vec4 pos{0, 0, 0.4, 1.0};
	float     width{1.5};
	float     height{1.5};
	float     importance_sampling{1.f};
};

#define MAX_HOLOGRAM_POINTS 1024

struct alignas(16) ShaderSettings
{
	SpectralSettings spectral;

	glm::vec4 hologram_pos[32];
	int       n_hologram_points{0};
	int       aperture_samples{1};
};

struct Settings
{
	ShaderSettings gpu;
	Aperture       gpu_aperture_settings;
	bool           symmetric_aperture{true};
	bool           cdf_cmd_buffers_initialized{false};
	int            current_method{METHOD_MONTECARLO};
	bool           hologram_mode{false};
	bool           capture_speckle{false};
} settings;

void downloadData(const Renderer &renderer, Image &img, int row, float *data)
{
	size_t size = img.width * 1 * img.depth * 4;
	Buffer stagingBuffer(VmaVulkanAllocator{renderer.ctx.vma_allocator},
	                     size * sizeof(float),
	                     vk::BufferUsageFlagBits::eTransferDst,
	                     Buffer::host_visible_flags);

	{
		OneShotCommandBuffer cmd{renderer.ctx.dev,
		                         renderer.ctx.commandPool,
		                         renderer.ctx.graphicsQueue};
		auto                 prev_layout = img.layout;
		img.setLayout(cmd.cmd, vk::ImageLayout::eTransferSrcOptimal);

		vk::BufferImageCopy copyRegion;
		copyRegion.setBufferOffset(0)
		    .setImageOffset({0, row, 0})
		    .setImageExtent({img.width, 1, 1})
		    .imageSubresource.setAspectMask(vk::ImageAspectFlagBits::eColor)
		    .setLayerCount(1);

		cmd.cmd.copyImageToBuffer(
		    img.image, img.layout, stagingBuffer.ref.vkbuffer, {copyRegion});

		img.setLayout(cmd.cmd, prev_layout);
	}
	{
		BufferMapper mapper(renderer.ctx.dev, stagingBuffer);
		for (uint32_t i = 0; i < img.width; ++i) {
			glm::vec4 px = ((glm::vec4 *)mapper.data)[i];
			data[i]      = (px.x + px.y + px.z) / 3.f;
		}
	}
}

float sinc(float x)
{
	if (x == 0.f) return 1.f;
	return sin(x) / x;
}

struct Ray
{
	glm::vec3 o, dir;
};

Ray createCameraRay(glm::vec2 pixelCenter,
                    glm::vec2 res,
                    glm::mat4 mvInverse,
                    glm::mat4 projInverse)
{
	const glm::vec2 inUV = pixelCenter / res;
	glm::vec2       d    = inUV * 2.0f - 1.0f;

	glm::vec4 target = projInverse * glm::vec4(d.x, d.y, 1, 1);
	Ray       r;

	target /= target.w;
	r.dir = (mvInverse * glm::vec4(glm::normalize(glm::vec3(target)), 0));
	r.o   = glm::vec3(mvInverse * glm::vec4(0, 0, 0, 1));

	return r;
}

bool intersect_plane(Ray r, glm::vec3 p, glm::vec3 n, glm::vec3 &hitp)
{
	float d = (glm::dot(p, n) - glm::dot(r.o, n)) / glm::dot(r.dir, n);
	hitp    = r.o + d * r.dir;
	return glm::dot(-r.dir, n) > 0.0001f;
}

// http://scienceworld.wolfram.com/physics/FraunhoferDiffractionRectangularAperture.html
// void compute_rectangular_aperture_interference(App &         app,
//                                                Array<float> &values,
//                                                uint32_t      w,
//                                                uint32_t      h,
//                                                uint32_t      y,
//                                                float         range)
// {
// 	float     lambda = settings.gpu.light.wavelength_mean / pow(10, 5);
// 	glm::mat4 invMv  = app.cameras[0].model;
// 	glm::mat4 proj   = glm::perspective(
//         glm::radians(app.cameras[0].fov), w / float(h), 0.1f, 100.f);
// 	proj[1][1] *= -1.f;
// 	glm::mat4 invProj = glm::inverse(proj);

// 	glm::vec3 n(0, 0, -1);
// 	glm::vec3 p(0);

// 	float slit_width  = settings.gpu_aperture_settings.width / pow(10, 5);
// 	float slit_height = settings.gpu_aperture_settings.height / pow(10, 5);

// 	for (uint32_t i = 0; i < values.size(); ++i) {
// 		float a     = slit_width * 0.5f;
// 		float b     = slit_height * 0.5f;
// 		float k     = 2.f * PI / lambda;
// 		float theta = ((i / float(values.size())) * 2.f - 1.f) * PI * range;
// 		float phi   = 0;
// 		auto  sinc_value1 = sinc(theta * k * a);
// 		auto  sinc_value2 = sinc(phi * k * b);
// 		values[i]         = 16 * (a * a) * (b * b) * sinc_value1 * sinc_value1 *
// 		            sinc_value2 * sinc_value2;
// 	}
// }

void compute_eliptic_aperture_interference(Array<float> &values)
{
	for (uint32_t i = 0; i < values.size(); ++i) {
		float x = float(i) / values.size();
		x *= 2.f;
		x -= 1.f;
		x *= 10.f;
		auto sinc_value = sinc(x);
		values[i]       = sinc_value * sinc_value;
	}
}

struct Plot
{
	ArrayView<float> values;
	ImU32            color;
	const char *     name{nullptr};
};

void plot_curves(const Array<Plot> &plots)
{
	auto * drawList = ImGui::GetWindowDrawList();
	ImRect rect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());

	glm::vec2 textPos = rect.Min;
	for (uint32_t i = 0; i < plots.size(); ++i) {
		float     last       = plots[i].values[0];
		glm::vec2 frame_size = glm::vec2(rect.Max) - glm::vec2(rect.Min);
		int       size       = plots[i].values.size();
		int       res_w      = ImMin((int)frame_size.x, size) - 1;
		int       item_count = size - 1;

		const float t_step   = 1.0f / (float)res_w;
		float       maxvalue = 0;
		{
			float t = 0.0f;
			for (int n = 0; n < res_w; n++) {
				const int   v_idx = (int)(t * item_count + 0.5f);
				const float v     = plots[i].values[v_idx];
				maxvalue          = std::max(maxvalue, v);
				t += t_step;
			}
		}

		const float inv_scale = 1.f / maxvalue;

		// Point in the normalized space
		// of our target rectangle
		if (plots[i].name) {
			drawList->AddText(textPos, plots[i].color, plots[i].name);
			textPos.y += ImGui::CalcTextSize(plots[i].name).y;
		}

		{
			float  v0  = plots[i].values[0];
			float  t0  = 0.0f;
			ImVec2 tp0 = ImVec2(t0, 1.0f - ImSaturate(v0 * inv_scale));
			for (int n = 0; n < res_w; n++) {
				const float  t1     = t0 + t_step;
				const int    v1_idx = (int)(t0 * item_count + 0.5f);
				const float  v1     = plots[i].values[v1_idx];
				const ImVec2 tp1 =
				    ImVec2(t1, 1.0f - ImSaturate(v1 * inv_scale));

				// NB: Draw calls are merged together by the DrawList system.
				// Still, we should render our batch are lower level to save a
				// bit of CPU.
				ImVec2 pos0 = ImLerp(rect.Min, rect.Max, tp0);
				ImVec2 pos1 = ImLerp(rect.Min, rect.Max, tp1);

				drawList->AddLine(pos0, pos1, plots[i].color, 2.f);

				t0  = t1;
				tp0 = tp1;
			}
		}
	}
}

void plot_graph(const Array<float> &values, const Array<float> &nominal_values)
{
	glm::vec2 plot_size = ImVec2(0, ImGui::GetContentRegionAvail().x);
	ImGui::Dummy({ImGui::CalcItemWidth(), ImGui::CalcItemWidth()});

	ImRect rect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
	ImGui::RenderFrame(
	    rect.Min, rect.Max, IM_COL32(50, 50, 50, 255), true, false);

	Array<Plot>  plots;
	static float nominal_alpha{0.3f};
	static float actual_alpha{0.8f};
	plots.add(
	    Plot{nominal_values, IM_COL32(80, 80, 80, nominal_alpha * 255.f)});
	plots.add(Plot{values, IM_COL32(255, 0, 0, actual_alpha * 255.f)});
	plot_curves(plots);
	ImGui::SliderFloat("Nominal Alpha", &nominal_alpha, 0.f, 1.f);
	ImGui::SliderFloat("Actual Alpha", &actual_alpha, 0.f, 1.f);
}

void updateAccelerationStructureInstanceData(RenderGraph::Graph &graph,
                                             Renderer &          renderer)
{
	auto &accelNode = graph.getAccelerationStructureNode("rt_shadows/accel");
	auto &instanceDataBuffer = graph.bufferNodes[accelNode.instanceDataIdx];
	auto &transformationNode =
	    graph.getBufferNode("scene_geometry/transformations");

	StagingBuffer stagingBuffer(VmaVulkanAllocator{renderer.ctx.vma_allocator},
	                            instanceDataBuffer.buffers[0].ref.size);

	{
		BufferMapper mapper(renderer.ctx.dev, stagingBuffer);
		BufferMapper transformMapper(renderer.ctx.dev,
		                             transformationNode.buffers[0]);

		auto *instanceData  = (VkGeometryInstanceNV *)mapper.data;
		auto *transformData = (glm::mat4 *)transformMapper.data;

		for (uint32_t i = 0; i < accelNode.bottomLevels.size(); ++i) {
			uint64_t accelHandle{0};
			renderer.ctx.dev.getAccelerationStructureHandleNV(
			    accelNode.bottomLevels[i].structure,
			    sizeof(accelHandle),
			    &accelHandle,
			    renderer.ctx.dldi);

			auto t = transformData[i];

			auto x                    = t[0];
			auto y                    = t[1];
			auto z                    = t[2];
			instanceData[i].transform = glm::mat3x4{x.x, y.x, z.x, t[3].x,
			                                        x.y, y.y, z.y, t[3].y,
			                                        x.z, y.z, z.z, t[3].z};
			instanceData[i].instanceId = i;
			instanceData[i].mask       = 0xff;
			instanceData[i].hitGroupId = 0;
			instanceData[i].flags =
			    VK_GEOMETRY_INSTANCE_TRIANGLE_CULL_DISABLE_BIT_NV;
			instanceData[i].accelerationStructureHandle = accelHandle;
		}
	}
	{
		OneShotCommandBuffer cmd{renderer.ctx.dev,
		                         renderer.ctx.commandPool,
		                         renderer.ctx.graphicsQueue};
		copyBuffer(
		    cmd.cmd, stagingBuffer.ref, instanceDataBuffer.buffers[0].ref);
		accelNode.buildAccelerationStructure(
		    cmd.cmd, &graph, &renderer, true, true);
	}
}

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

	auto &scene = app.scenes[app.active_scene];

	BufferMapper mapper(renderer.ctx.dev, transformationNode.buffers[0]);
	auto *       data = (glm::mat4 *)mapper.data;

	for (auto &node : cfg.nodes) {
		if (parse_node_type(node) != NODETYPE_Object) continue;

		for (auto &kv : node.settings) {
			const char* name = node.name.c_str();
			if (!scene.objectMap.contains(name)) continue;
			uint32_t objIdx = scene.objectMap[node.name.c_str()];
			auto &obj = scene.objects[objIdx];

			glm::mat4 trans(1);
			if (kv.key == "position") {
				uint32_t i = 0;
				for (kv.value_parser.str = kv.value;
				     kv.value_parser.i < kv.value.size() && i < 3;
				     ++i) {
					float component =
					    std::atof(parse_next_token(kv.value_parser).raw.data());
					trans[3][i] = component;
				}
				data[obj.dataIdx] = trans;
				scene.transformations[obj.transformationIdx] = trans;
			}
		}
	}
}

Texture aperture_tx;

void enable_hologram_camera(RenderGraph::Graph &graph,
                            Renderer &          renderer,
                            bool                enable)
{
	renderer
	    .passes
	        [graph.renderPassNodeMap["hologram_view/gbuffer"]]
	    .enabled = enable;
	renderer
	    .passes
	        [graph.renderPassNodeMap["hologram_deferred/rp"]]
	    .enabled = enable;
	renderer
	    .passes
	        [graph.renderPassNodeMap["hologram_geometry_pdf/rp"]]
	    .enabled = enable;
}

void enable_aperture_cdf_computation(RenderGraph::Graph &graph,
                                     Renderer &          renderer,
                                     bool                enable)
{
	renderer
	    .passes
	        [graph.renderPassNodeMap["aperture_cdf/pdf_computation/rp"]]
	    .enabled = enable;
	renderer
	    .passes
	        [graph.renderPassNodeMap["aperture_cdf/cdf_computation/cdf_u/rp"]]
	    .enabled = enable;
	renderer
	    .passes
	        [graph.renderPassNodeMap["aperture_cdf/pdf_computation/rp"]]
	    .enabled = enable;
}

void enable_hologram_cdf_computation(RenderGraph::Graph &graph,
                                     Renderer &          renderer,
                                     bool                enable)
{
	renderer
	    .passes
	        [graph.renderPassNodeMap["compute_hologram_geometry_cdf/cdf_v/rp"]]
	    .enabled = enable;
	renderer
	    .passes
	        [graph.renderPassNodeMap["compute_hologram_geometry_cdf/cdf_u/rp"]]
	    .enabled = enable;
}

}  // namespace

void init_double_slit_test(App &               app,
                           GLFWwindow *        window,
                           RenderGraph::Graph &graph,
                           Renderer &          renderer,
                           const SceneConfig & cfg)
{
	auto &settingsNode = graph.getBufferNode("waveoptic_settings");
	settingsNode.size += sizeof(ShaderSettings);

	auto &apertureSettingsNode = graph.getBufferNode("aperture_settings");
	apertureSettingsNode.size += sizeof(Aperture);

	auto &hologramViewProjNode = graph.getBufferNode("hologram_geometry/vp");
	hologramViewProjNode.size  = sizeof(glm::mat4) * 2;

	if (graph.imageNodeMap.contains("debug")) {
		auto &debugImage  = graph.getImageNode("debug");
		debugImage.width  = renderer.ctx.swapchain.width;
		debugImage.height = renderer.ctx.swapchain.height;
	}

	auto &specleImageNode = graph.getImageNode("aperture");

	app.scenes.add(Scene());
	app.scenes.last().modulePath = "hologram_geometry";
	app.scenes.last().camIdx = 1;
	Camera cam;
	cam.res = glm::ivec2(specleImageNode.width, specleImageNode.height);
	add_camera(app, app.scenes[1], cam, glm::inverse(
	    glm::lookAt(glm::vec3(0, 0, 0.6f), glm::vec3(0), glm::vec3(0, 1, 0))));

	String hologramGeometryFile;
	for (const auto &node : cfg.nodes) {
		if (parse_node_type(node) == NODETYPE_Hologram) {
			for (const auto &kv : node.settings) {
				if (kv.key == "path") {
					hologramGeometryFile = kv.value.c_str();
				}
			}
		}
	}


	auto &lightBufferNode = graph.getBufferNode("lights");
	auto &spectralLightBufferNode = graph.getBufferNode("spectral_lights");
	spectralLightBufferNode.size = sizeof(SpectralLight) * MAX_LIGHTS;
	lightBufferNode.create(&renderer);
	spectralLightBufferNode.create(&renderer);

	add_point_light(app.scenes[0], graph, renderer, PointLight{glm::vec4(0.f, 0.f, 0.f, 1.f), glm::vec4(1)});
	loadScene(app.scenes[0], graph, renderer, "scene", cfg.geometry_file);
	loadScene(app.scenes[1], graph, renderer, "scene", hologramGeometryFile);
	
	{
		BufferMapper mapper(renderer.ctx.dev, spectralLightBufferNode.buffers[0]);
		SpectralLight * data = (SpectralLight *)mapper.data;
		data[0] = SpectralLight();
	}

	parse_objects(app, graph, renderer, cfg);
	{
		auto &assetNode = graph.getAssetNode("hologram_geometry/scene");
		auto &albedoBufferNode =
		    graph.getBufferNode("hologram_materials/albedo");
		auto &roughnessBufferNode =
		    graph.getBufferNode("hologram_materials/roughness");
		albedoBufferNode.size     = sizeof(glm::vec4) * assetNode.objectCount;
		roughnessBufferNode.size  = sizeof(float) * assetNode.objectCount;

		create_and_init_materials(
		    graph, renderer, "hologram_geometry", "hologram_materials");
	}

	graph.getRenderPassNode("aperture_cdf/cdf_computation/cdf_u/rp")
	    .customDraw = [](RenderGraph::Graph *, Renderer *, uint32_t) {};

	graph.getRenderPassNode("aperture_cdf/cdf_computation/cdf_v/rp")
	    .customDraw = [](RenderGraph::Graph *, Renderer *, uint32_t) {};

	uint32_t compute_threads = specleImageNode.width * specleImageNode.height;
	graph.getPipelineNode("specle/pipe").compute_threads = compute_threads;
	graph.getPipelineNode("aperture_cdf/pdf_computation/pipe").compute_threads =
	    compute_threads;
	graph.getPipelineNode("aperture_cdf/cdf_computation/cdf_u/pipe")
	    .compute_threads = compute_threads;
	graph.getPipelineNode("aperture_cdf/cdf_computation/cdf_v/pipe")
	    .compute_threads = compute_threads;
	graph.getPipelineNode("compute_hologram_geometry_cdf/cdf_u/pipe")
	    .compute_threads = compute_threads;
	graph.getPipelineNode("compute_hologram_geometry_cdf/cdf_v/pipe")
	    .compute_threads = compute_threads;
	graph.getPipelineNode("hologram_deferred/pipe")
	    .compute_threads = compute_threads;
	graph.getPipelineNode("hologram_geometry_pdf/pipe")
	    .compute_threads = compute_threads;

	auto &hologram_view_rp  = graph.getRenderPassNode("hologram_view/gbuffer");
	for (const uint32_t outputIdx : hologram_view_rp.outputs) {
		auto &imageNode = graph.imageNodes[outputIdx];
		imageNode.inherit_swapchain_resolution = false;

		imageNode.width  = specleImageNode.width;
		imageNode.height = specleImageNode.width;
	}
	hologram_view_rp.width  = specleImageNode.width;
	hologram_view_rp.height = specleImageNode.height;

	init_aperture_image(app, graph, renderer, "aperture");
	app.update_callbacks.push_back(
	    [](RenderGraph::Graph &graph, Renderer &renderer, uint32_t, float) {
		    {
			    BufferMapper mapper(
			        renderer.ctx.dev,
			        graph.getBufferNode("quad_locations").buffers[0]);
			    *((uint32_t *)mapper.data) = 0;
		    }
	});
	auto & partNode = graph.getRenderPassNode("aperture_partitioning/rp");
	partNode.customDraw = [&partNode](RenderGraph::Graph * graph, Renderer * renderer, uint32_t i) {
		    uint32_t renderPassIdx = graph->renderPassNodeMap[partNode.name];
		    auto &   pass          = renderer->passes[renderPassIdx];
		    auto     cmd           = pass.beginSubCommandBuffer(i);
		    partNode.preTransitions(graph, renderer, i);
		    for (uint32_t pipelineIdx : partNode.pipelines) {
			    auto &pipelineNode = graph->pipelineNodes[pipelineIdx];
			    auto &pipeline = renderer->computePipelines[pipelineNode.idx];
			    for (uint32_t i = 0; i < 8; i++) {
				    cmd.pushConstants(*pipeline.pipelineLayout,
				                      vk::ShaderStageFlagBits::eCompute,
				                      0,
				                      sizeof(uint32_t),
				                      &i);
				    pipelineNode.execute(graph,
				                                    renderer,
				                                    0,
				                                    cmd,
				                                    partNode.width,
				                                    partNode.height);
			    }
		    }
		    partNode.postTransitions(graph, renderer, i);
		    cmd.end();
	    };

	app.gui_callbacks.push_back(
	    {[&renderer, &graph, &app]() {
		     // static Camera tmp_cam;
		     if (ImGui::CollapsingHeader("Camera")) {
			     uint32_t hologramDeferredPassIdx =
			         graph.renderPassNodeMap["hologram_deferred/rp"];
			     uint32_t apertureDiffractionPassIdx =
			         graph.renderPassNodeMap["aperture_diffraction/rp"];

			     auto &hologramPass = renderer.passes[hologramDeferredPassIdx];
			     auto &apertureDiffractionPass =
			         renderer.passes[apertureDiffractionPassIdx];

			     bool hologramMode = hologramPass.enabled;
			     if (ImGui::RadioButton("Hologram Cam", hologramMode) &&
			         !hologramMode) {
				     enable_hologram_camera(graph, renderer, true);
				     apertureDiffractionPass.enabled = false;
				     app.active_scene                = 1;
				     app.reset                       = true;
			     }
			     if (ImGui::RadioButton("Scene Cam", !hologramMode) &&
			         hologramMode) {
				     enable_hologram_camera(graph, renderer, false);
				     apertureDiffractionPass.enabled = true;
				     app.active_scene                = 0;
				     app.reset                       = true;
			     }
		     }
		     if (ImGui::CollapsingHeader("Aperture")) {
			     app.reset |= ImGui::Checkbox("symmetric_aperture",
			                                  &settings.symmetric_aperture);
			     app.reset |= ImGui::DragFloat(
			         settings.symmetric_aperture ? "aperture_size" : "aperture_width",
			         &settings.gpu_aperture_settings.width,
			         0.01f,
			         0.0f,
			         100.f);
			     if (!settings.symmetric_aperture) {
				     app.reset |= ImGui::DragFloat(
				         "aperture_height",
				         &settings.gpu_aperture_settings.height,
				         0.01f,
				         0.0f,
				         100.f);
			     } else {
				     settings.gpu_aperture_settings.height =
				         settings.gpu_aperture_settings.width;
			     }

			     app.reset |= ImGui::DragInt("Aperture Samples",
			                                 &settings.gpu.aperture_samples,
			                                 1,
			                                 1,
			                                 64);
		     }

		     // if (ImGui::CollapsingHeader("Method")) {
		     //     static const char *methods[] = {"Monte-Carlo Huygens",
		     //                                     "Frauenhofer"};
		     //     reset |= ImGui::Combo("Rendering Method",
		     //                           &settings.current_method,
		     //                           methods,
		     //                           sizeof(methods) / sizeof(const char
		     //                           *));
		     // }
			 bool importance_sampling = settings.gpu_aperture_settings.importance_sampling;
		     spectral_gui(app,
		                  renderer,
		                  graph.getBufferNode("spectral_lights"),
						  settings.gpu.spectral);
			 settings.gpu_aperture_settings.importance_sampling = importance_sampling;
		     if (ImGui::CollapsingHeader("Settings IO")) {
			     static String filename(".dss");
			     ImGui::InputText(
			         "Filename", filename.begin(), filename.capacity());
			     filename.updateSize();
			     if (ImGui::Button("Save Settings")) {
				     std::ofstream stream(filename.begin(),
				                          std::ostream::binary);
				     stream.write((const char *)&settings, sizeof(settings));
				     stream.write((const char *)&app.cameras[0],
				                  sizeof(Camera));
				     auto &apertureImageNode = graph.getImageNode("aperture");
				     stream.write((const char *)&apertureImageNode.width,
				                  sizeof(uint32_t));
				     stream.write((const char *)&apertureImageNode.height,
				                  sizeof(uint32_t));
					 stream.write((const char*)aperture_tx.data(), aperture_tx.size());
			     }

			     static int    settings_filename_idx{-1};
			     Array<String> settings_filenames;
			     #ifdef WIN32
			     namespace fs = std::filesystem;
			     #else
			     namespace fs = std::experimental::filesystem;
			     #endif
			     for (auto &f : fs::directory_iterator(".")) {
				     std::string filename = f.path().string();
				     if (StringView(filename.c_str()).contains(".dss")) {
					     settings_filenames.add(String(filename.c_str()));
				     }
			     }
			     Array<const char *> settings_file_refs;
			     for (const auto &f : settings_filenames)
				     settings_file_refs.add(f.begin());
			     ImGui::Combo("Settings",
			                  &settings_filename_idx,
			                  settings_file_refs.begin(),
			                  settings_file_refs.size());

			     if (ImGui::Button("Load Settings")) {
				     std::ifstream stream(
				         settings_file_refs[settings_filename_idx],
				         std::ostream::binary);
				     stream.read((char *)&settings, sizeof(settings));
				     stream.read((char *)&app.cameras[0], sizeof(Camera));
				     auto &apertureImageNode = graph.getImageNode("aperture");
					 uint32_t w, h;
					 stream.read((char *)&w, sizeof(uint32_t));
					 stream.read((char *)&h, sizeof(uint32_t));
				     if (w == apertureImageNode.width &&
				         h == apertureImageNode.height) {
					     stream.read((char *)aperture_tx.data(),
					                 aperture_tx.size());
				     }
					 else {
						 Array<char> data;
					     auto *aperture_tx_data = (float *)aperture_tx.data();
					     data.resize(w * h * sizeof(float));
					     stream.read((char*)data.begin(), data.size());
						 auto *read_data = (float *)data.begin();
					     for (uint32_t y = 0; y < apertureImageNode.height;
					          ++y) {
						     for (uint32_t x = 0; x < apertureImageNode.width;
						          ++x) {
							     glm::ivec2 coord(
							         float(x) / apertureImageNode.width * w,
							         float(y) / apertureImageNode.height * h);
							     aperture_tx_data[y * apertureImageNode.width +
							                      x] =
							         read_data[coord.y * w + coord.x];
						     }
					     }
				     }
				     RenderGraph::uploadTexture(
				         &renderer,
				         aperture_tx,
				         graph.imageStore[apertureImageNode.idx[0]]);

				     app.reset = true;
			     }
		     }
		     // if (ImGui::CollapsingHeader("Plot")) {
			 //     static Array<float> values;
			 //     auto &imageNode = graph.getImageNode("accumbuffer");
			 //     auto &img       = graph.imageStore[imageNode.idx[0]];
			 //     if (values.size() < img.width) values.resize(img.width);

			 //     static uint32_t row{img.height / 2};
			 //     static float    range{1.f};
			 //     ImGui::SliderInt("row", (int *)&row, 0, img.height - 1);
			 //     bool range_changed =
			 //         ImGui::SliderFloat("range", &range, 0, 1.f);
			 //     downloadData(renderer, img, row, values.begin());
			 //     static Array<float> nominal_values;
			 //     if (nominal_values.empty() || app.reset || range_changed) {
			 // 	     nominal_values.resize(values.size());
			 // 	     compute_rectangular_aperture_interference(
			 // 	         nominal_values, img.width, img.height, row, range);
			 //     }
			 //     plot_graph(values, nominal_values);
		     // }

		     if (app.scenes[app.active_scene].commonGPUState.s > 0) {
			     // enable_aperture_cdf_computation(graph, renderer, settings.capture_speckle);
			     enable_hologram_cdf_computation(graph, renderer, settings.capture_speckle);
		     }

		     if (ImGui::CollapsingHeader("Kinoform")) {
				 bool importance_sampling = settings.gpu_aperture_settings.importance_sampling;
			     aperture_image_gui(
			         app,
			         graph,
			         renderer,
			         "aperture",
			         &importance_sampling);
				 settings.gpu_aperture_settings.importance_sampling = importance_sampling;
		     }

		     if (ImGui::CollapsingHeader("hologram")) {
			     auto        &hologram_geo_wireframe_pipeline_node =
			         graph.getPipelineNode("gbuffer_wire/pipeline");
			     if (ImGui::Checkbox(
			             "Show Hologram Geometry Wireframe",
			             &hologram_geo_wireframe_pipeline_node.enabled)) {
				     for (uint32_t i = 0;
				          i < renderer.MAX_FRAMES_IN_FLIGHT;
				          ++i) {
					     graph.getRenderPassNode("gbuffer/gbuffer")
					         .fillCommandBuffer(&graph, &renderer, i);
				     }
					 app.reset = true;
			     }
			     if (ImGui::Checkbox("Capture Specle Pattern",
			                         &settings.capture_speckle)) {
				     app.reset = true;
				     renderer.passes[graph.renderPassNodeMap["specle/rp"]]
				         .enabled = settings.capture_speckle;
					 auto &wire_pipeline_node = graph.getPipelineNode("hologram_gbuffer_wire/pipeline");
				     wire_pipeline_node.enabled = !settings.capture_speckle;

					 for (uint32_t i = 0; i < renderer.MAX_FRAMES_IN_FLIGHT; ++i) {
					     graph.getRenderPassNode("hologram_view/gbuffer")
					         .fillCommandBuffer(&graph, &renderer, i);
				     }

				     enable_hologram_cdf_computation(
				         graph, renderer, settings.capture_speckle);
				     // enable_aperture_cdf_computation(
				     //     graph, renderer, settings.capture_speckle);
			     }
			     auto &descNodeIdx = graph.descriptorSetNodeMap["aperture"];
			     ImGui::Image((ImTextureID)intptr_t(descNodeIdx),
			                  ImVec2(256, 256));

			     app.reset |= ImGui::DragInt("N Hologram Positions",
			                                 &settings.gpu.n_hologram_points,
			                                 1,
			                                 0,
			                                 MAX_HOLOGRAM_POINTS);
		     }
		     if (app.active_scene == 1  && app.reset) {
				 enable_hologram_cdf_computation(graph, renderer, true);
			 }
		     return true;
	     },
	     GuiCallbackType::PROPERTIES});

	app.update_callbacks.push_back(
	    [](RenderGraph::Graph &graph, Renderer &renderer, uint32_t idx, float) {
		    if (!settings.cdf_cmd_buffers_initialized) {
			    {
				    auto &aperturePDFImageNode =
				        graph.getImageNode("aperture_cdf/cdf_images/pdf");
				    auto &apertureCDFNode =
				        graph.getImageNode("aperture_cdf/cdf_images/cdf");
				    auto &tmpCDFNode =
				        graph.getImageNode("aperture_cdf/cdf_images/cdf_tmp");

				    compute_cdf_2d(graph,
				                   renderer,
				                   aperturePDFImageNode,
				                   apertureCDFNode,
				                   tmpCDFNode,
				                   "aperture_cdf/cdf_computation");
			    }

			    {
				    auto &hologramPDFImageNode =
				        graph.getImageNode("hologram_sample_pdf");
				    auto &hologramCDFNode =
				        graph.getImageNode("hologram_sample_cdf");
				    auto &tmpCDFNode =
				        graph.getImageNode("hologram_sample_cdf_tmp");

				    compute_cdf_2d(graph,
				                   renderer,
				                   hologramPDFImageNode,
				                   hologramCDFNode,
				                   tmpCDFNode,
				                   "compute_hologram_geometry_cdf");
			    }
			    settings.cdf_cmd_buffers_initialized = true;
		    }

			{
			    auto &transNode =
			        graph.getBufferNode("scene_geometry/transformations");
			    auto &sceneNode = graph.getAssetNode("scene_geometry/scene");
			    auto &names     = sceneNode.objects.meshData.perObject.names;
			    BufferMapper mapper(renderer.ctx.dev, transNode.buffers[0]);
			    auto *       data = (glm::mat4 *)mapper.data;
			    for (uint32_t i = 0; i < names.size(); ++i) {
				    if (names[i] == "aperture") {
					    settings.gpu_aperture_settings.right  = data[i][0];
					    settings.gpu_aperture_settings.up     = data[i][1];
					    settings.gpu_aperture_settings.normal = data[i][2];
					    settings.gpu_aperture_settings.pos    = data[i][3];
				    }
			    }
		    }

		    {
			    auto &apertureSettingsNode =
			        graph.getBufferNode("aperture_settings");
			    BufferMapper mapper(renderer.ctx.dev,
			                        apertureSettingsNode.buffers[0]);
			    std::memcpy(mapper.data,
			                &settings.gpu_aperture_settings,
			                sizeof(Aperture));
		    }

		    auto &settingsNode = graph.getBufferNode("waveoptic_settings");
		    {
			    BufferMapper mapper(renderer.ctx.dev,
			                        settingsNode.buffers[idx]);
			    std::memcpy(mapper.data, &settings, sizeof(ShaderSettings));
		    }
	    });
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
	init_double_slit_test(app, window, graph, renderer, cfg);
}
}
