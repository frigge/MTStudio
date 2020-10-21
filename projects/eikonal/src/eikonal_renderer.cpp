#include "renderer.h"
#include "rendergraph_parser.h"
#include "scene_config.h"

#include <GLFW/glfw3.h>

#include "imgui.h"
#include "imgui_internal.h"

#include "eikonal_renderer.h"

struct Light
{
	glm::vec4 direction{1};
	glm::vec4 color{1};
};

struct EikonalRendererSettings
{
	Light      light;
	glm::ivec2 patch_cnt{256, 256};
	float      stepsize{.01};
} eikonal_settings;

struct LightView
{
	glm::mat4 view;
} light_view;

bool eikonal_initialized{false};
bool step_eikonal{false};
bool animate_eikonal_wavefront{false};

namespace
{
void init_eikonal_wavefront_buffers(RenderGraph::Graph &graph, Renderer &renderer)
{
	auto &patchPosBufferNode = graph.getBufferNode("wavefront_vis/wavefront");
	patchPosBufferNode.size  = sizeof(glm::vec3) * 4 *
	                          eikonal_settings.patch_cnt.x *
	                          eikonal_settings.patch_cnt.y;
	patchPosBufferNode.create(&graph, &renderer);

	auto &patchNormalBufferNode = graph.getBufferNode("wavefront_vis/normals");
	patchNormalBufferNode.size  = sizeof(glm::vec3) * 4 *
	                             eikonal_settings.patch_cnt.x *
	                             eikonal_settings.patch_cnt.y;
	patchNormalBufferNode.create(&graph, &renderer);

	auto &patchColorBufferNode = graph.getBufferNode("wavefront_vis/colors");
	patchColorBufferNode.size  = sizeof(glm::vec3) * 4 *
	                             eikonal_settings.patch_cnt.x *
	                             eikonal_settings.patch_cnt.y;
	patchColorBufferNode.create(&graph, &renderer);

	auto &patchIndexBufferNode = graph.getBufferNode("wavefront_vis/indices");
	patchIndexBufferNode.size = sizeof(uint32_t) * 2 * 3 *
	                            eikonal_settings.patch_cnt.x *
	                            eikonal_settings.patch_cnt.y;
	patchIndexBufferNode.create(&graph, &renderer);

	auto &wavefrontPipeline = graph.getPipelineNode("wavefront_vis/init");
	wavefrontPipeline.compute_threads =
	    eikonal_settings.patch_cnt.x * eikonal_settings.patch_cnt.y;

	auto &volumeImageNode    = graph.getImageNode("volume");
	auto &spherePipelineNode = graph.getPipelineNode("sphere_volume/pipe");
	spherePipelineNode.compute_threads =
	    volumeImageNode.width * volumeImageNode.height * volumeImageNode.depth;

	auto &lightViewNode = graph.getBufferNode("light_view");
	lightViewNode.size = sizeof(light_view);
	lightViewNode.create(&graph, &renderer);

	eikonal_settings.light.direction =
	    glm::vec4(glm::normalize(glm::vec3(-1, -1, 0)), 0);

	light_view.view = glm::lookAt(
	    glm::vec3(0), glm::normalize(glm::vec3(-1, -1, 0)), glm::vec3(0, 1, 0));

	{
		BufferMapper mapper(renderer.ctx.dev, lightViewNode.buffers[0]);
		std::memcpy(mapper.data, &light_view, sizeof(light_view));
	}

	auto &settingsNode = graph.getBufferNode("imgui/settings");
	settingsNode.size = sizeof(eikonal_settings);
	settingsNode.create(&graph, &renderer);

	{
		BufferMapper mapper(renderer.ctx.dev, settingsNode.buffers[0]);
		std::memcpy(mapper.data, &eikonal_settings, sizeof(eikonal_settings));
	}
}

void step_eikonal_wavefront(RenderGraph::Graph &graph,
                            Renderer &          renderer,
                            uint32_t            idx)
{
	OneShotCommandBuffer cmd{renderer.ctx.dev,
	                         renderer.ctx.commandPool,
	                         renderer.ctx.graphicsQueue};
}


enum NodeType
{
	NODETYPE_Settings,
	NODETYPE_Light,
	NODETYPE_NOPE
};

NodeType parse_node_type(const cfg::Node &node)
{
	if (node.type_string == "Settings") {
		return NODETYPE_Settings;
	}
	if (node.type_string == "Light") {
		return NODETYPE_Light;
	}
	return NODETYPE_NOPE;
}

void parse_settings(SceneConfig cfg)
{
	for (auto &node : cfg.nodes) {
		node.type = parse_node_type(node);
	}
}
}  // namespace

void init_eikonal_renderer(App &               app,
                           GLFWwindow *        window,
                           RenderGraph::Graph &graph,
                           Renderer &          renderer,
                           const SceneConfig & cfg)
{
	loadScene(app.scenes[app.active_scene],
	          graph,
	          renderer,
	          "scene",
	          cfg.geometry_file);

	init_eikonal_wavefront_buffers(graph, renderer);
	parse_settings(cfg);

	app.update_callbacks.push_back([](RenderGraph::Graph &graph,
	                                  Renderer &          renderer,
	                                  uint32_t            idx,
	                                  float               delta) {
		if (idx == 0 && !eikonal_initialized) {
			OneShotCommandBuffer cmd{renderer.ctx.dev,
			                         renderer.ctx.commandPool,
			                         renderer.ctx.graphicsQueue};

			uint32_t queueIdx = graph.createRenderQueue("wavefront_vis/init");
			RenderQueueElement &e = graph.queues[queueIdx];
			renderer.executeQueue(cmd.cmd, e, idx);

			eikonal_initialized = true;
		}
		static float time{0};
		time += delta * 40.f;
		static int last_step_time = 0;
		if (idx == 0 && (step_eikonal ||
		                 (animate_eikonal_wavefront && (int(time) % 1) == 0 &&
		                  int(time) != last_step_time))) {
			OneShotCommandBuffer cmd{renderer.ctx.dev,
			                         renderer.ctx.commandPool,
			                         renderer.ctx.graphicsQueue};
			// for (int i = 0; i < 500; ++i) {
			vk::BufferMemoryBarrier barrier;
			for (auto bufferNodeName :
			     {"wavefront_vis/wavefront", "wavefront_vis/normals"}) {
				auto &buffer = graph.getBufferNode(bufferNodeName).buffers[0];
				barrier.setBuffer(buffer.ref.vkbuffer)
				    .setSize(buffer.ref.size)
				    .setSrcAccessMask(vk::AccessFlagBits::eVertexAttributeRead)
				    .setDstAccessMask(vk::AccessFlagBits::eShaderWrite)
				    .setSrcQueueFamilyIndex(renderer.ctx.queueFamily)
				    .setDstQueueFamilyIndex(renderer.ctx.queueFamily);

				cmd.cmd.pipelineBarrier(
				    vk::PipelineStageFlagBits::eVertexInput,
				    vk::PipelineStageFlagBits::eComputeShader,
				    {},
				    {},
				    {barrier},
				    {});
			}
			last_step_time = int(time);
			uint32_t queueIdx = graph.createRenderQueue("wavefront_vis/step");
			RenderQueueElement &e = graph.queues[queueIdx];
			renderer.executeQueue(cmd.cmd, e, idx);
			for (auto bufferNodeName :
			     {"wavefront_vis/wavefront", "wavefront_vis/normals"}) {
				auto &buffer = graph.getBufferNode(bufferNodeName).buffers[0];
				barrier.setBuffer(buffer.ref.vkbuffer)
				    .setSize(buffer.ref.size)
				    .setSrcAccessMask(vk::AccessFlagBits::eShaderWrite)
				    .setDstAccessMask(vk::AccessFlagBits::eVertexAttributeRead)
				    .setSrcQueueFamilyIndex(renderer.ctx.queueFamily)
				    .setDstQueueFamilyIndex(renderer.ctx.queueFamily);

				cmd.cmd.pipelineBarrier(
				    vk::PipelineStageFlagBits::eComputeShader,
				    vk::PipelineStageFlagBits::eVertexInput,
				    {},
				    {},
				    {barrier},
				    {});
			}
			// }

			if (step_eikonal) step_eikonal = false;
		}
	});
	app.gui_callbacks.push_back(
	    {[]() {
		     if (ImGui::Button("reset wavefront")) {
			     eikonal_initialized = false;
		     }
		     if (ImGui::Button("step wavefront")) { step_eikonal = true; }
		     ImGui::Checkbox("animate wavefront", &animate_eikonal_wavefront);
			 return true;
	     },
	     GuiCallbackType::PROPERTIES});
}
