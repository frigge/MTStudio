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
#include "cdf_computation.h"

#include "wave_optics.h"

#include "../../imgui_plot/imgui_plot.h"

namespace
{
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

struct alignas(16) ShaderSettings
{
	SpectralSettings spectral;
};

struct Settings
{
	ShaderSettings gpu;
	bool           symmetric_aperture{true};
	bool           cdf_cmd_buffers_initialized{false};
	bool           hologram_mode{false};
	bool           capture_speckle{false};
} settings;

void downloadData(const Renderer &renderer, Image &img, int row, float *data)
{
	size_t size = img.width * 1 * img.depth * 4;
	Buffer stagingBuffer(VmaVulkanAllocation{renderer.ctx.vma_allocator},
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
		BufferMapper mapper(stagingBuffer);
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


void updateAccelerationStructureInstanceData(RenderGraph::Graph &graph,
                                             Renderer &          renderer)
{
	auto &accelNode = graph.getAccelerationStructureNode("rt_shadows/accel");
	auto &instanceDataBuffer = graph.bufferNodes[accelNode.instanceDataIdx];
	auto &transformationNode =
	    graph.getBufferNode("scene_geometry/transformations");

	StagingBuffer stagingBuffer(VmaVulkanAllocation{renderer.ctx.vma_allocator},
	                            instanceDataBuffer.buffers[0].ref.size);

	{
		BufferMapper mapper(stagingBuffer);
		BufferMapper transformMapper(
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
			instanceData[i].instanceCustomIndex = i;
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

Texture aperture_tx;

void enable_aperture_cdf_computation(RenderGraph::Graph &graph,
                                     Renderer &          renderer,
                                     bool                enable)
{
	renderer
	    .passes
	        [graph.renderPassNodeMap["aperture_pdf/rp"]]
	    .enabled = enable;

	enable_cdf_computation(graph, renderer, "aperture_cdf", enable);
}

}  // namespace

void init_double_slit_test(App &               app,
                           GLFWwindow *        window,
                           RenderGraph::Graph &graph,
                           Renderer &          renderer,
                           const SceneConfig & cfg)
{
	auto &apertureImage = graph.getImageNode("aperture/aperture");
	auto &aperturePdfImage =
	    graph.getImageNode("aperture_cdf_images/pdf");
	aperturePdfImage.width  = apertureImage.width;
	aperturePdfImage.height = apertureImage.height;

	add_point_light(app,
	                app.scenes.sub(0),
	                graph,
	                renderer,
	                PointLight{glm::vec4(0.f, 0.f, 0.f, 1.f), glm::vec4(1)});

	parse_objects(app, graph, renderer, cfg);

	uint32_t compute_threads = apertureImage.width * apertureImage.height;
	graph.getPipelineNode("aperture_pdf/pipe").compute_threads =
	    compute_threads;

	app.update_callbacks.push_back(
	    [](RenderGraph::Graph &graph, Renderer &renderer, uint32_t idx, float) {
		    {
			    auto &apertureSettingsNode =
			        graph.getBufferNode("spectral_settings/aperture_settings");
			    auto &transNode =
			        graph.getBufferNode("scene_geometry/transformations");
			    auto &sceneNode = graph.getAssetNode("scene_geometry/scene");
			    auto &names     = sceneNode.objects.meshData.perMesh.names;
			    BufferMapper mapper(transNode.buffers[0]);
			    BufferMapper aperture_mapper(
			                        apertureSettingsNode.buffers[0]);
			    auto *       data = (glm::mat4 *)mapper.data;
				auto * aperture_data = (Aperture*)aperture_mapper.data;
			    for (uint32_t i = 0; i < names.size(); ++i) {
				    if (names[i] == "aperture") {
					    aperture_data->right  = data[i][0];
					    aperture_data->up     = data[i][1];
					    aperture_data->normal = data[i][2];
					    aperture_data->pos    = data[i][3];
				    }
			    }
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
