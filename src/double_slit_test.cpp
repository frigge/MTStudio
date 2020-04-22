#include "renderer.h"
#include "rendergraph_parser.h"
#include "scene_config.h"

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
#include "double_slit_test.h"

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

struct alignas(16) SpectralLightSettings
{
	int   phase_bins{1};
	int   phase_samples{0};

	float phase_range{0.f};
	float wavelength_mean{.65};  // red
	float wavelength_deviation{0};
};

#define MAX_HOLOGRAM_POINTS 1024

struct alignas(16) ShaderSettings
{
	SpectralLightSettings light;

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
		OneShotCommandBuffer cmd{*renderer.ctx.dev,
		                         *renderer.ctx.commandPool,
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
		BufferMapper mapper(*renderer.ctx.dev, stagingBuffer);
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
void compute_rectangular_aperture_interference(App &         app,
                                               Array<float> &values,
                                               uint32_t      w,
                                               uint32_t      h,
                                               uint32_t      y,
                                               float         range)
{
	float     lambda = settings.gpu.light.wavelength_mean / pow(10, 5);
	glm::mat4 invMv  = app.cameras[0].model;
	glm::mat4 proj   = glm::perspective(
        glm::radians(app.cameras[0].fov), w / float(h), 0.1f, 100.f);
	proj[1][1] *= -1.f;
	glm::mat4 invProj = glm::inverse(proj);

	glm::vec3 n(0, 0, -1);
	glm::vec3 p(0);

	float slit_width  = settings.gpu_aperture_settings.width / pow(10, 5);
	float slit_height = settings.gpu_aperture_settings.height / pow(10, 5);

	for (uint32_t i = 0; i < values.size(); ++i) {
		float a     = slit_width * 0.5f;
		float b     = slit_height * 0.5f;
		float k     = 2.f * PI / lambda;
		float theta = ((i / float(values.size())) * 2.f - 1.f) * PI * range;
		float phi   = 0;
		auto  sinc_value1 = sinc(theta * k * a);
		auto  sinc_value2 = sinc(phi * k * b);
		values[i]         = 16 * (a * a) * (b * b) * sinc_value1 * sinc_value1 *
		            sinc_value2 * sinc_value2;
	}
}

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

bool draw_3d_pos(
    const char *label, glm::mat4 vp, ImRect rect, glm::vec4 pos, bool selected)
{
	glm::vec2 mousePos = ImGui::GetMousePos();
	auto *    drawList = ImGui::GetWindowDrawList();
	glm::vec2 size(rect.Max.x - rect.Min.x, rect.Max.y - rect.Min.y);

	glm::vec4 screen_slit_pos = vp * pos;
	screen_slit_pos /= screen_slit_pos.w;
	glm::vec2 px =
	    (glm::vec2(screen_slit_pos.x, screen_slit_pos.y) + glm::vec2(1)) * 0.5f;
	px = glm::vec2(px.x, 1.f - px.y);
	px *= size;

	px += glm::vec2(rect.Min);
	drawList->AddText(
	    px + glm::vec2(0, -20), IM_COL32(255, 255, 255, 255), label);

	bool  hovered = false;
	auto  color   = IM_COL32(255, 255, 255, 255);
	float radius  = 4.f;
	if (selected) {
		color  = IM_COL32(150, 150, 150, 255);
		radius = 3.f;
	} else {
		auto v = glm::vec2(px.x - mousePos.x, px.y - mousePos.y);

		float distsq = glm::dot(v, v);
		float dist   = sqrt(distsq);

		static const float click_radius = 8.f;
		hovered                         = dist < click_radius;
		if (hovered) {
			radius = click_radius;
			color  = IM_COL32(170, 170, 255, 255);
		}
	}
	drawList->AddCircleFilled(px, radius, color);

	return ImGui::IsMouseClicked(0) && hovered;
}

bool transform_3d_pos(const char *     label,
                      const glm::mat4 &view,
                      const glm::mat4 &proj,
                      const ImRect &   rect,
                      glm::vec4 *      pos,
                      bool             active)
{
	if (active) {
		glm::mat4 mat(1);
		mat[3] = *pos;

		ImGuizmo::Manipulate(glm::value_ptr(view),
		                     glm::value_ptr(proj),
		                     ImGuizmo::TRANSLATE,
		                     ImGuizmo::WORLD,
		                     glm::value_ptr(mat),
		                     NULL,
		                     NULL);
		*pos = mat[3];
		draw_3d_pos(label, proj * view, rect, *pos, true);
	} else {
		return draw_3d_pos(label, proj * view, rect, *pos, false);
	}
	return false;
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
		BufferMapper mapper(*renderer.ctx.dev, stagingBuffer);
		BufferMapper transformMapper(*renderer.ctx.dev,
		                             transformationNode.buffers[0]);

		auto *instanceData  = (VkGeometryInstanceNV *)mapper.data;
		auto *transformData = (glm::mat4 *)transformMapper.data;

		for (uint32_t i = 0; i < accelNode.bottomLevels.size(); ++i) {
			uint64_t accelHandle{0};
			renderer.ctx.dev->getAccelerationStructureHandleNV(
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
		OneShotCommandBuffer cmd{*renderer.ctx.dev,
		                         *renderer.ctx.commandPool,
		                         renderer.ctx.graphicsQueue};
		renderer.ctx.copyBuffer(
		    cmd.cmd, stagingBuffer.ref, instanceDataBuffer.buffers[0].ref);
		accelNode.buildAccelerationStructure(
		    cmd.cmd, &graph, &renderer, true, true);
	}
}

void copy_image(vk::CommandBuffer cmd,
                Image &           src,
                Image &           dst,
                vk::ImageLayout   layout)
{
	using StageFlags  = vk::PipelineStageFlagBits;
	using AccessFlags = vk::AccessFlagBits;

	auto srcBarrier = src.getMemoryBarrier();
	srcBarrier.setSrcAccessMask(AccessFlags::eShaderWrite)
	    .setDstAccessMask(AccessFlags::eTransferRead)
	    .setOldLayout(layout)
	    .setNewLayout(vk::ImageLayout::eTransferSrcOptimal);
	src.memoryBarrier(
	    cmd, srcBarrier, StageFlags::eComputeShader, StageFlags::eTransfer);

	auto dstBarrier = dst.getMemoryBarrier();
	dstBarrier.setDstAccessMask(AccessFlags::eTransferWrite)
	    .setOldLayout(layout)
	    .setNewLayout(vk::ImageLayout::eTransferDstOptimal);
	dst.memoryBarrier(
	    cmd, dstBarrier, StageFlags::eComputeShader, StageFlags::eTransfer);

	vk::ImageCopy region;
	region.setExtent({src.width, src.height, 1});
	region.srcSubresource.setLayerCount(1).setAspectMask(
	    vk::ImageAspectFlagBits::eColor);
	region.dstSubresource.setLayerCount(1).setAspectMask(
	    vk::ImageAspectFlagBits::eColor);
	cmd.copyImage(src.image,
	              vk::ImageLayout::eTransferSrcOptimal,
	              dst.image,
	              vk::ImageLayout::eTransferDstOptimal,
	              1,
	              &region);

	srcBarrier.setOldLayout(vk::ImageLayout::eTransferSrcOptimal)
	    .setNewLayout(layout)
	    .setSrcAccessMask(AccessFlags::eTransferWrite)
	    .setDstAccessMask(AccessFlags::eShaderRead);

	src.memoryBarrier(
	    cmd, srcBarrier, StageFlags::eTransfer, StageFlags::eComputeShader);

	dstBarrier.setSrcAccessMask(AccessFlags::eTransferWrite)
	    .setDstAccessMask(AccessFlags::eShaderRead)
	    .setOldLayout(vk::ImageLayout::eTransferDstOptimal)
	    .setNewLayout(layout);

	dst.memoryBarrier(
	    cmd, dstBarrier, StageFlags::eTransfer, StageFlags::eComputeShader);
}

void compute_cdf_2d(RenderGraph::Graph &    graph,
                    Renderer &              renderer,
                    RenderGraph::ImageNode &srcImageNode,
                    RenderGraph::ImageNode &dstImageNode,
                    RenderGraph::ImageNode &tmpImageNode,
                    const char *            cdf_module_path,
                    uint32_t                idx)
{
	auto & srcImage = graph.imageStore[srcImageNode.idx[idx]];
	auto & dstImage = graph.imageStore[dstImageNode.idx[idx]];
	auto & tmpImage = graph.imageStore[tmpImageNode.idx[idx]];
	String str;

	{
		str.format("%s/cdf_u/pipe", cdf_module_path);
		auto &cdfPipelineNode =
		    graph.getPipelineNode(str.begin());
		str.zero();
		str.format("%s/cdf_u/rp", cdf_module_path);
		auto &cdfRenderPassNode =
		    graph.getRenderPassNode(str.begin());
		str.zero();
		auto cmd =
		    cdfRenderPassNode.beginSubCommandBuffer(&graph, &renderer, idx);
		Deferred destroy_cmd([&cmd]() { cmd.end(); });

		cdfRenderPassNode.preTransitions(&graph, &renderer, idx);

		uint32_t threadCnt = srcImage.width * (srcImage.height + 1) + 64;
		auto &   pipeline  = renderer.computePipelines[cdfPipelineNode.idx];
		pipeline.bind(cmd);
		cdfPipelineNode.bindDescriptorSets(&graph, &renderer, idx, cmd);

		copy_image(cmd, srcImage, dstImage, vk::ImageLayout::eGeneral);
		for (uint32_t i = 0; i < ceil(log2(double(srcImage.width)));
		     ++i) {
			copy_image(cmd, dstImage, tmpImage, vk::ImageLayout::eGeneral);
			cmd.pushConstants(*pipeline.pipelineLayout,
			                  vk::ShaderStageFlagBits::eCompute,
			                  0,
			                  sizeof(uint32_t),
			                  &i);
			cmd.dispatch(threadCnt / 64, 1, 1);
		}
	}
	{
		str.format("%s/cdf_v/pipe", cdf_module_path);
		auto &cdfPipelineNode =
		    graph.getPipelineNode(str.begin());
		str.zero();
		str.format("%s/cdf_v/rp", cdf_module_path);
		auto &cdfRenderPassNode =
		    graph.getRenderPassNode(str.begin());
		str.zero();

		auto cmd =
		    cdfRenderPassNode.beginSubCommandBuffer(&graph, &renderer, idx);
		Deferred destroy_cmd([&cmd]() { cmd.end(); });

		uint32_t threadCnt = srcImage.width + 64;
		auto &   pipeline  = renderer.computePipelines[cdfPipelineNode.idx];
		pipeline.bind(cmd);
		cdfPipelineNode.bindDescriptorSets(&graph, &renderer, 0, cmd);

		for (uint32_t i = 0;
		     i < ceil(log2(double(srcImage.height)));
		     ++i) {
			copy_image(cmd, dstImage, tmpImage, vk::ImageLayout::eGeneral);
			cmd.pushConstants(*pipeline.pipelineLayout,
			                  vk::ShaderStageFlagBits::eCompute,
			                  0,
			                  sizeof(uint32_t),
			                  &i);
			cmd.dispatch(threadCnt / 64, 1, 1);
		}
		cdfRenderPassNode.postTransitions(&graph, &renderer, idx);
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

void parse_objects(RenderGraph::Graph &graph,
                   Renderer &          renderer,
                   SceneConfig         cfg)
{
	auto &assetNode = graph.getAssetNode("scene_geometry/scene");
	auto &transformationNode =
	    graph.getBufferNode("scene_geometry/transformations");

	BufferMapper mapper(*renderer.ctx.dev, transformationNode.buffers[0]);
	auto *       data = (glm::mat4 *)mapper.data;

	for (auto &node : cfg.nodes) {
		if (parse_node_type(node) != NODETYPE_Object) continue;

		auto &objectMap = assetNode.objects.meshData.objectMap;
		for (auto &kv : node.settings) {
			if (!objectMap.contains(node.name.c_str())) continue;
			uint32_t objIdx = objectMap[node.name.c_str()];

			glm::mat4 trans(1);
			if (kv.key == "position") {
				uint32_t i = 0;
				for (kv.value_parser.str = kv.value;
				     kv.value_parser.i < kv.value.size() && i < 3;
				     ++i) {
					float component =
					    std::atof(parse_next_token(kv.value_parser).data());
					trans[3][i] = component;
				}
				data[objIdx] = trans;
			}
		}
	}
}

void wave_optic_gui(App &app)
{
	if (ImGui::CollapsingHeader("Wave Light")) {
		app.reset |= ImGui::DragFloat("phase_range",
		                              &settings.gpu.light.phase_range,
		                              0.1f,
		                              0.0f,
		                              2.f * PI);
		app.reset |= ImGui::SliderInt(
		    "phase_bins", &settings.gpu.light.phase_bins, 1, 8);
		app.reset |= ImGui::DragInt("phase_samples",
		                            &settings.gpu.light.phase_samples,
		                            1.f,
		                            0,
		                            1 << 15);
		app.reset |= ImGui::SliderFloat(
		    "wavelength_mean", &settings.gpu.light.wavelength_mean, 0.4f, 0.7f);
		app.reset |=
		    ImGui::SliderFloat("wavelength_deviation",
		                       &settings.gpu.light.wavelength_deviation,
		                       0.0f,
		                       0.3f);
	}
}

struct WaveOpticMaterial
{
	float scale;
	float height;
};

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

void init_aperture_image(App &               app,
                         RenderGraph::Graph &graph,
                         Renderer &          renderer,
                         const char *        aperture_image_name)
{
	auto &apertureImageNode = graph.getImageNode(aperture_image_name);

	aperture_tx = Texture{apertureImageNode.width,
	                      apertureImageNode.height,
	                      VK_FORMAT_R32_SFLOAT};

	apertureImageNode.create(&graph, &renderer);
	auto *data = (float *)aperture_tx.data();
	for (uint32_t i = 0; i < aperture_tx.size() / sizeof(float); ++i) {
		data[i] = 0.f;
	}
	RenderGraph::uploadTexture(
	    &renderer, aperture_tx, graph.imageStore[apertureImageNode.idx[0]]);

	//init aperture cdf and tmp_cdf images
	auto &pdfImageNode    = graph.getImageNode("aperture_cdf/pdf");
	auto &cdfImageNode    = graph.getImageNode("aperture_cdf/cdf");
	auto &tmpcdfImageNode = graph.getImageNode("aperture_cdf/tmp_cdf");

	auto &hologramPDFImageNode = graph.getImageNode("hologram_sample_pdf");
	auto &hologramCDFImageNode = graph.getImageNode("hologram_sample_cdf");
	auto &specleAccImageNode   = graph.getImageNode("specle_accumulation");
	auto &hologramCDFTMPImageNode =
	    graph.getImageNode("hologram_sample_cdf_tmp");

	uint32_t w = apertureImageNode.width;
	uint32_t h = apertureImageNode.height;

	pdfImageNode.width     = w;
	pdfImageNode.height    = h;
	cdfImageNode.width     = w;
	cdfImageNode.height    = h + 1;
	tmpcdfImageNode.width  = w;
	tmpcdfImageNode.height = h + 1;
	specleAccImageNode.width  = w;
	specleAccImageNode.height = h;

	hologramPDFImageNode.width     = w;
	hologramPDFImageNode.height    = h;
	hologramCDFImageNode.width     = w;
	hologramCDFImageNode.height    = h + 1;
	hologramCDFTMPImageNode.width  = w;
	hologramCDFTMPImageNode.height = h + 1;
}

void reset_aperture_image(RenderGraph::Graph &graph,
                          Renderer &          renderer,
                          const char *        aperture_image_name,
                          float               fill_value)
{
	auto &imageNode = graph.getImageNode(aperture_image_name);
	auto *data      = (float *)aperture_tx.data();
	for (uint32_t i = 0; i < aperture_tx.size() / sizeof(float); ++i) {
		data[i] = fill_value;
	}
	RenderGraph::uploadTexture(
	    &renderer, aperture_tx, graph.imageStore[imageNode.idx[0]]);
}

void aperture_image_gui(App &               app,
                        RenderGraph::Graph &graph,
                        Renderer &          renderer,
                        const char *        aperture_image_name)
{
	auto &       imageNode  = graph.getImageNode(aperture_image_name);
	intptr_t     descIdx    = graph.descriptorSetNodeMap[aperture_image_name];
	static float fill_value = 0.f;
	ImGui::DragFloat("Fill Value", &fill_value, 0.01f, 0.f, 1.0f);
	if (ImGui::Button("Reset Image")) {
		reset_aperture_image(graph, renderer, aperture_image_name, fill_value);
		if (settings.gpu_aperture_settings.importance_sampling)
			enable_aperture_cdf_computation(graph, renderer, true);
		app.reset = true;
	}
	auto   clicked = ImGui::InvisibleButton("Image", ImVec2(256, 256));
	ImRect rect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
	auto   rect_size = glm::vec2(rect.Max) - glm::vec2(rect.Min);
	auto * drawList  = ImGui::GetWindowDrawList();
	drawList->AddImage((ImTextureID)descIdx, rect.Min, rect.Max);
	static int real_cursor_radius = 4;
	if (ImGui::IsItemHovered()) {
		drawList->AddCircle(ImGui::GetMousePos(),
		                    real_cursor_radius,
		                    IM_COL32(0, 0, 0, 255), 32, 2.f);
		drawList->AddCircle(ImGui::GetMousePos(),
		                    real_cursor_radius,
		                    IM_COL32(255, 255, 255, 255), 32, 1.f);
	}

	float      px_size       = imageNode.width / rect_size.x;
	int        cursor_radius = real_cursor_radius * px_size;
	glm::vec2  mpos          = ImGui::GetMousePos();
	glm::vec2  rmin          = rect.Min;
	glm::ivec2 image_mouse_px =
	    glm::ivec2(glm::vec2(mpos.x - rmin.x, mpos.y - rmin.y) * px_size);

	if (ImGui::IsAnyMouseDown() && ImGui::IsItemHovered()) {
		auto *data = (float *)aperture_tx.data();
		for (uint32_t y = 0; y < cursor_radius * 2; ++y) {
			for (uint32_t x = 0; x < cursor_radius * 2; ++x) {
				glm::ivec2 relative_cursor_px =
				    glm::ivec2(x, y) - glm::ivec2(cursor_radius);
				if (glm::length(glm::vec2(relative_cursor_px)) <
				    (cursor_radius)) {
					glm::ivec2 px  = image_mouse_px + relative_cursor_px;
					int        idx = int(px.y) * imageNode.width + int(px.x);
					if (px.x < 0 || px.y < 0 || px.x >= imageNode.width ||
					    px.y >= imageNode.height)
						continue;
					if (ImGui::IsMouseDown(0)) {
						auto v    = data[idx];
						data[idx] = std::min(1.f, v + fill_value);
					} else {
						auto v    = data[idx];
						data[idx] = std::max(0.f, v - fill_value);
					}
				}
			}
		}
		RenderGraph::uploadTexture(
		    &renderer, aperture_tx, graph.imageStore[imageNode.idx[0]]);

		enable_aperture_cdf_computation(graph, renderer, true);
		app.reset = true;
	}
	ImGui::DragInt(
	    "Cursor Radius", &real_cursor_radius, 1, 1, imageNode.width / 2);
}

}  // namespace

void create_and_init_surface_height(RenderGraph::Graph &graph,
                                    Renderer &          renderer)
{
	auto &assetNode = graph.getAssetNode("scene_geometry/scene");
	uint32_t objectCnt =
	    assetNode.objects.meshData.perObject.firstVertex.size();

	auto &heightsBufferNode = graph.getBufferNode("heights");
	heightsBufferNode.size  = sizeof(WaveOpticMaterial) * objectCnt;
	heightsBufferNode.create(&renderer);
	BufferMapper heightMapper(*renderer.ctx.dev,
						heightsBufferNode.buffers[0]);
	auto *wave_materials = (WaveOpticMaterial *)heightMapper.data;

	for (uint32_t i = 0; i < objectCnt; ++i) {
		wave_materials[i].scale = 1.f;
		wave_materials[i].height = 0.f;
	}
}

void init_surface_diffraction(App &               app,
                              GLFWwindow *        window,
                              RenderGraph::Graph &graph,
                              Renderer &          renderer,
                              const SceneConfig & cfg)
{
	loadScene(graph, renderer, "scene_geometry", "scene", cfg.geometry_file);

	settings.gpu_aperture_settings.importance_sampling = false;

	auto &assetNode = graph.getAssetNode("scene_geometry/scene");
	uint32_t objectCnt =
	    assetNode.objects.meshData.perObject.firstVertex.size();
	assetNode.objectCount = objectCnt;

	create_and_init_materials(
	    graph, renderer, "scene_geometry", "pbr_materials");
	create_and_init_surface_height(graph, renderer);

	init_aperture_image(app, graph, renderer, "aperture");

	auto &settingsNode = graph.getBufferNode("waveoptic_settings");
	settingsNode.size += sizeof(ShaderSettings);

	app.cameras[0].model = glm::inverse(glm::lookAt(
	    glm::vec3(0, 4, 10.0f), glm::vec3(0, 2, 0), glm::vec3(0, 1, 0)));

	app.gui_callbacks.push_back(
	    {[&renderer, &graph, &app]() {
			 wave_optic_gui(app);
		     auto idx = app.current_selection - 1;
		     if (ImGui::CollapsingHeader("Material") && idx >= 0) {
			     auto &heightsBufferNode = graph.getBufferNode("heights");
			     BufferMapper heightMapper(*renderer.ctx.dev,
			                               heightsBufferNode.buffers[0]);

			     auto *heightData = (WaveOpticMaterial *)heightMapper.data;
			     material_gui(
			         app, graph, renderer, "scene_geometry", "pbr_materials");

			     app.reset |= ImGui::SliderFloat(
			         "Height", &heightData[idx].height, 0.f, 10.f);
			     app.reset |= ImGui::SliderFloat(
			         "scale", &heightData[idx].scale, 0.f, 1.f);
		     }

		     if (ImGui::CollapsingHeader("Nanosurface")) {
				 aperture_image_gui(app, graph, renderer, "aperture");
			 }
		     return true;
	     },
	     GuiCallback::PROPERTIES});

	app.update_callbacks.push_back(
	    [](RenderGraph::Graph &graph, Renderer &renderer, uint32_t idx, float) {
		    auto &settingsNode = graph.getBufferNode("waveoptic_settings");
		    {
			    BufferMapper mapper(*renderer.ctx.dev,
			                        settingsNode.buffers[idx]);
			    std::memcpy(mapper.data, &settings, sizeof(ShaderSettings));
		    }
	    });
}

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

	auto &lightBufferNode = graph.getBufferNode("hologram_lights");
	lightBufferNode.size = sizeof(PointLight) * 1.f;
	lightBufferNode.create(&renderer);

	{
		BufferMapper mapper(*renderer.ctx.dev, lightBufferNode.buffers[0]);
		PointLight * data = (PointLight *)mapper.data;
		data->pos         = glm::vec4(0.f, 2.f, 0.f, 1.f);
		data->color       = glm::vec4(1);
	}

	if (graph.imageNodeMap.contains("debug")) {
		auto &debugImage  = graph.getImageNode("debug");
		debugImage.width  = renderer.ctx.swapchain.width;
		debugImage.height = renderer.ctx.swapchain.height;
	}

	// for (int i = 0; i < MAX_HOLOGRAM_POINTS; ++i) {
	// 	settings.gpu.hologram_pos[i] = glm::vec4(0, 0, 0, 1);
	// }

	auto &specleImageNode = graph.getImageNode("aperture");

	app.scenes.add(Scene());
	app.scenes.last().sceneModulePath = "hologram_geometry";
	app.scenes.last().camIdx = 1;
	app.cameras.add(Camera());
	app.cameras[1].res =
	    glm::ivec2(specleImageNode.width, specleImageNode.height);
	app.cameras[1].model = glm::inverse(
	    glm::lookAt(glm::vec3(0, 0, 0.6f), glm::vec3(0), glm::vec3(0, 1, 0)));

	std::string hologramGeometryFile;
	for (const auto &node : cfg.nodes) {
		if (parse_node_type(node) == NODETYPE_Hologram) {
			for (const auto &kv : node.settings) {
				if (kv.key == "path") {
					hologramGeometryFile = kv.value;
				}
			}
		}
	}

	loadScene(graph, renderer, "hologram_geometry", "scene", hologramGeometryFile);
	loadScene(graph, renderer, "scene_geometry", "scene", cfg.geometry_file);

	parse_objects(graph, renderer, cfg);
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
			     uint32_t camIdx = app.scenes[app.active_scene].camIdx;
			     app.reset |=
			         ImGui::DragFloat3("camera_position",
			                           (float *)&app.cameras[camIdx].model[3],
			                           0.01f,
			                           -100.0,
			                           100.f);
			     if (ImGui::Button("Reset Camera")) {
				     app.cameras[camIdx].model =
				         glm::inverse(glm::lookAt(glm::vec3(0, 0, -0.6f),
				                                  glm::vec3(0),
				                                  glm::vec3(0, 1, 0)));
				     app.reset = true;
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
			                                 0,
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
			 wave_optic_gui(app);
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

		     if (app.commonGPUState.s > 0) {
			     enable_aperture_cdf_computation(graph, renderer, settings.capture_speckle);
			     enable_hologram_cdf_computation(graph, renderer, settings.capture_speckle);
		     }

		     if (ImGui::CollapsingHeader("Kinoform")) {
			     aperture_image_gui(app, graph, renderer, "aperture");

			     bool importance_sampling =
			         settings.gpu_aperture_settings.importance_sampling;
			     app.reset |= ImGui::Checkbox("Importance Samplig",
			                                  &importance_sampling);
			     settings.gpu_aperture_settings.importance_sampling =
			         importance_sampling;
		     }

		     if (ImGui::CollapsingHeader("hologram")) {
			     auto        &hologram_geo_wireframe_pipeline_node =
			         graph.getPipelineNode("gbuffer_wire/pipeline");
			     if (ImGui::Checkbox(
			             "Show Hologram Geometry Wireframe",
			             &hologram_geo_wireframe_pipeline_node.enabled)) {
				     for (uint32_t i = 0;
				          i < renderer.ctx.swapchain.images.size();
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

					 for (uint32_t i = 0; i < renderer.ctx.swapchain.images.size(); ++i) {
					     graph.getRenderPassNode("hologram_view/gbuffer")
					         .fillCommandBuffer(&graph, &renderer, i);
				     }

				     enable_hologram_cdf_computation(
				         graph, renderer, settings.capture_speckle);
				     enable_aperture_cdf_computation(
				         graph, renderer, settings.capture_speckle);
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
	     GuiCallback::PROPERTIES});

	app.gui_callbacks.push_back(
	    {[&renderer, &graph, &app]() {
		     ImRect rect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax());
		     auto   w = renderer.ctx.swapchain.width;
		     auto   h = renderer.ctx.swapchain.height;

		     float     aspect = w / float(h);
		     glm::mat4 proj   = glm::perspective(
                 glm::radians(app.cameras[0].fov), aspect, 0.1f, 100.f);
		     auto view = glm::inverse(app.cameras[0].model);

		     bool clicked_something = false;
		     // for (int i = 0; i < settings.gpu.n_hologram_points; ++i) {
			 //     String str;
			 //     snprintf(str.begin(), str.capacity(), "Point_%i", i);
			 //     str.updateSize();

			 //     ++app.selection_idx;
			 //     if (transform_3d_pos(
			 //             str.begin(),
			 //             view,
			 //             proj,
			 //             rect,
			 //             &settings.gpu.hologram_pos[i],
			 //             app.current_selection == app.selection_idx)) {
			 // 	     app.current_selection = app.selection_idx;
			 // 	     clicked_something     = true;
			 //     }
		     // }
		     ++app.selection_idx;
		     if (transform_3d(app,
		                      "Hologram Camera",
		                      view,
		                      proj,
		                      rect,
		                      &app.cameras[app.scenes[1].camIdx].model,
		                      app.current_selection == app.selection_idx)) {
			     // vp->view = glm::inverse(trans);
			     app.current_selection = app.selection_idx;
			     clicked_something     = true;
		     }

		     if (ImGuizmo::IsUsing()) { app.reset = true; }

		     return ImGuizmo::IsUsing() || clicked_something;
	     },
	     GuiCallback::VIEWPORT});

	app.update_callbacks.push_back(
	    [](RenderGraph::Graph &graph, Renderer &renderer, uint32_t idx, float) {
		    if (!settings.cdf_cmd_buffers_initialized) {
			    for (uint32_t i = 0; i < renderer.ctx.swapchain.images.size();
			         ++i) {
				    {
						auto &aperturePDFImageNode =
							graph.getImageNode("aperture_cdf/pdf");
						auto &apertureCDFNode =
							graph.getImageNode("aperture_cdf/cdf");
						auto &tmpCDFNode =
							graph.getImageNode("aperture_cdf/tmp_cdf");

						compute_cdf_2d(graph,
									   renderer,
									   aperturePDFImageNode,
									   apertureCDFNode,
									   tmpCDFNode,
									   "aperture_cdf/cdf_computation",
									   i);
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
									   "compute_hologram_geometry_cdf",
									   i);
					}
			    }
			    settings.cdf_cmd_buffers_initialized = true;
		    }

			{
			    auto &transNode =
			        graph.getBufferNode("scene_geometry/transformations");
			    auto &sceneNode = graph.getAssetNode("scene_geometry/scene");
			    auto &names     = sceneNode.objects.meshData.perObject.names;
			    BufferMapper mapper(*renderer.ctx.dev, transNode.buffers[0]);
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
			    BufferMapper mapper(*renderer.ctx.dev,
			                        apertureSettingsNode.buffers[0]);
			    std::memcpy(mapper.data,
			                &settings.gpu_aperture_settings,
			                sizeof(Aperture));
		    }

		    auto &settingsNode = graph.getBufferNode("waveoptic_settings");
		    {
			    BufferMapper mapper(*renderer.ctx.dev,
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
