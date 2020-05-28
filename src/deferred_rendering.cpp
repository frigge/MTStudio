#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

#include "deferred_rendering.h"

void create_and_init_materials(RenderGraph::Graph &graph,
                               Renderer &          renderer,
                               const char *        asset_module_path,
                               const char *        material_module_path)
{
	String str;
	str.format("%s/scene", asset_module_path);
	auto &assetNode = graph.getAssetNode(str.begin());
	str.zero();
	str.format("%s/albedo", material_module_path);
	auto &albedoBufferNode = graph.getBufferNode(str.begin());
	str.zero();
	str.format("%s/roughness", material_module_path);
	auto &roughnessBufferNode = graph.getBufferNode(str.begin());

	uint32_t objectCnt =
	    assetNode.objects.meshData.perObject.firstVertex.size();
	albedoBufferNode.size  = sizeof(glm::vec4) * objectCnt;
	roughnessBufferNode.size  = sizeof(float) * objectCnt;
	albedoBufferNode.create(&renderer);
	roughnessBufferNode.create(&renderer);

	BufferMapper albedoMapper(renderer.ctx.dev,
						albedoBufferNode.buffers[0]);
	BufferMapper roughnessMapper(renderer.ctx.dev,
						roughnessBufferNode.buffers[0]);
	auto *albedoData = (glm::vec4 *)albedoMapper.data;
	auto *roughnessData = (float *)roughnessMapper.data;
	for (uint32_t i = 0; i < objectCnt; ++i) {
		uint32_t firstTriangle = assetNode.objects.meshData.perObject.firstIndex[i] / 3;
		uint32_t matIdx = assetNode.objects.meshData.perTriangle.materials[firstTriangle];
		albedoData[i] =
			glm::vec4(assetNode.objects.materials[matIdx].albedo.value, 1);
		roughnessData[i] =
			assetNode.objects.materials[matIdx].roughness.value;
	}
}

void material_gui(App &               app,
                  RenderGraph::Graph &graph,
                  Renderer &          renderer,
                  const char *        asset_module_path,
                  const char *        material_module_path)
{
	auto idx = app.commonGPUState.current_selection;
	if (idx == ~0u) return;

	String str;
	str.format("%s/scene", asset_module_path);
	auto &assetNode = graph.getAssetNode(str.begin());
	auto &scene     = app.scenes[app.active_scene];
	auto &object    = scene.objects[idx];
	if (object.meshIdx != ~0u) {
		str.zero();
		str.format("%s/albedo", material_module_path);
		auto &albedoBufferNode = graph.getBufferNode(str.begin());
		str.zero();
		str.format("%s/roughness", material_module_path);
		auto &roughnessBufferNode = graph.getBufferNode(str.begin());

		BufferMapper albedoMapper(renderer.ctx.dev,
							albedoBufferNode.buffers[0]);
		BufferMapper roughnessMapper(renderer.ctx.dev,
							roughnessBufferNode.buffers[0]);

		auto *albedoData = (glm::vec4 *)albedoMapper.data;
		auto *roughnessData = (float *)roughnessMapper.data;

		ImGui::Text(scene.names[object.nameIdx].begin());
		app.reset |= ImGui::ColorEdit3(
			"Albedo", (float *)&albedoData[idx], ImGuiColorEditFlags_Float);

		app.reset |= ImGui::SliderFloat("Roughness", &roughnessData[idx], 0.f, 1.f);
	}
}

void copy_image(vk::CommandBuffer cmd,
                vk::Image &       src,
                vk::Image &       dst,
                uint32_t          width,
                uint32_t          height,
                vk::ImageLayout   oldLayout,
                vk::ImageLayout   newLayout)
{
	using StageFlags  = vk::PipelineStageFlagBits;
	using AccessFlags = vk::AccessFlagBits;

	if (newLayout == vk::ImageLayout::eUndefined)
		newLayout = oldLayout;

	auto srcBarrier = Image::getMemoryBarrier(src, 1);
	srcBarrier.setSrcAccessMask(AccessFlags::eShaderWrite)
	    .setDstAccessMask(AccessFlags::eTransferRead)
	    .setOldLayout(oldLayout)
	    .setNewLayout(vk::ImageLayout::eTransferSrcOptimal);

	cmd.pipelineBarrier(vk::PipelineStageFlagBits::eAllCommands,
	                    StageFlags::eTransfer,
	                    {},
	                    {},
	                    {},
	                    {srcBarrier});

	auto dstBarrier = Image::getMemoryBarrier(dst, 1);
	dstBarrier.setDstAccessMask(AccessFlags::eTransferWrite)
	    .setOldLayout(vk::ImageLayout::eUndefined)
	    .setNewLayout(vk::ImageLayout::eTransferDstOptimal);

	cmd.pipelineBarrier(vk::PipelineStageFlagBits::eAllCommands,
	                    StageFlags::eTransfer,
	                    {},
	                    {},
	                    {},
	                    {dstBarrier});

	vk::ImageCopy region;
	region.setExtent({width, height, 1});
	region.srcSubresource.setLayerCount(1).setAspectMask(
	    vk::ImageAspectFlagBits::eColor);
	region.dstSubresource.setLayerCount(1).setAspectMask(
	    vk::ImageAspectFlagBits::eColor);
	cmd.copyImage(src,
	              vk::ImageLayout::eTransferSrcOptimal,
	              dst,
	              vk::ImageLayout::eTransferDstOptimal,
	              1,
	              &region);

	srcBarrier.setOldLayout(vk::ImageLayout::eTransferSrcOptimal)
	    .setNewLayout(oldLayout)
	    .setSrcAccessMask(AccessFlags::eTransferWrite)
	    .setDstAccessMask(AccessFlags::eShaderRead);

	cmd.pipelineBarrier(StageFlags::eTransfer,
	                    StageFlags::eAllCommands,
	                    {},
	                    {},
	                    {},
	                    {srcBarrier});

	dstBarrier.setSrcAccessMask(AccessFlags::eTransferWrite)
	    .setDstAccessMask(AccessFlags::eShaderRead)
	    .setOldLayout(vk::ImageLayout::eTransferDstOptimal)
	    .setNewLayout(newLayout);

	cmd.pipelineBarrier(StageFlags::eTransfer,
	                    vk::PipelineStageFlagBits::eAllCommands,
	                    {},
	                    {},
	                    {},
	                    {dstBarrier});
}

void init_no_imgui_output_pass(RenderGraph::Graph &graph, Renderer &renderer)
{
	auto &outputNode = graph.getRenderPassNode("output");
	outputNode.customDraw =
	    [](RenderGraph::Graph *graph, Renderer *renderer, uint32_t idx) {
		    auto &renderPassNode = graph->getRenderPassNode("output");
		    auto cmd = renderPassNode.beginSubCommandBuffer(
		        graph, renderer, idx);
		    auto &outputImageNode = graph->getImageNode("output");
			auto &outputImage = graph->imageStore[outputImageNode.idx[idx]];

		    copy_image(cmd,
		               outputImage.image,
		               renderer->ctx.swapchain.images[idx],
					   outputImage.width,
					   outputImage.height,
		               vk::ImageLayout::eGeneral,
					   vk::ImageLayout::ePresentSrcKHR);
		    cmd.end();
	    };
}

void init_deferred_rendering(App &               app,
                             GLFWwindow *        window,
                             RenderGraph::Graph &graph,
                             Renderer &          renderer,
                             const SceneConfig & cfg)
{
	loadScene(graph, renderer, "scene_geometry", "scene", cfg.geometry_file);
	auto &sceneAssetNode = graph.getAssetNode("scene_geometry/scene");
	auto &meshData = sceneAssetNode.objects.meshData;
	auto &scene = app.scenes[app.active_scene];

	for (uint32_t i = 0; i < meshData.perObject.names.size(); ++i) {
		auto &trans =
		    sceneAssetNode.objects.meshData.perObject.transformations[i];
		add_object(app, meshData.perObject.names[i].c_str(), i, trans);
	}

	app.cameras[scene.camIdx].model = glm::inverse(glm::lookAt(
	    glm::vec3(0, 4, 10.0f), glm::vec3(0, 2, 0), glm::vec3(0, 1, 0)));

	app.commonSettings.lightSettings.point_light_pos = glm::vec4(0, 20, 0, 1);
	app.commonSettings.lightSettings.light_intensity = 0.f;

	create_and_init_materials(
	    graph, renderer, "scene_geometry", "pbr_materials");

	app.gui_callbacks.push_back(
	    {[&renderer, &graph, &app]() {
		     if (ImGui::CollapsingHeader("Material")) {
			     material_gui(
			         app, graph, renderer, "scene_geometry", "pbr_materials");
			     return true;
		     }
			 return true;
	     },
	     GuiCallback::PROPERTIES});

	app.commonGPUState.numLights = 4;
	app.update_callbacks.push_back([](RenderGraph::Graph &graph,
	                                  Renderer &          renderer,
	                                  uint32_t            i,
	                                  float               delta) {
		if (graph.bufferNodeMap.contains("lights")) {
			auto &       lightBufferNode = graph.getBufferNode("lights");
			BufferMapper mapper(renderer.ctx.dev, lightBufferNode.buffers[0]);

			auto *data  = (PointLight *)mapper.data;
			static float phase = 0;
			phase += delta * 2.f * PI * .01f;
			phase = fmodf(phase, 2.f * PI);
			data[1].pos   = glm::vec4(sin(phase) * 20, cos(phase) * 20, 0, 1.f);
			data[1].color = glm::vec4(glm::vec3(abs(sin(phase * .2f)), abs(cos(phase * .2f)), 1.f), 1);
			data[2].pos   = glm::vec4(0, sin(phase) * 20, cos(phase) * 20, 1.f);
			data[2].color = glm::vec4(glm::vec3(.0), 1);

			data[3].pos   = glm::vec4(sin(phase) * 20, 10, cos(phase) * 20, 1.f);
			data[3].color = glm::vec4(glm::vec3(.5), 1);
		}
	});

	const char *skyFileName;
	for (const auto &node : cfg.nodes) {
		if (node.type == 0) {
			for (const auto &kv : node.settings) {
				if (kv.key == "sky") {
					skyFileName = kv.value.c_str();
				}
			}
		}
	}
	Texture skytx;
	skytx.load(skyFileName, 4);
	auto &skyImageNode  = graph.getImageNode("sky");
	skyImageNode.width = skytx.width();
	skyImageNode.height = skytx.height();
	skyImageNode.create(&graph, &renderer);
	RenderGraph::uploadTexture(
	    &renderer, skytx, graph.imageStore[skyImageNode.idx[0]]);
}
