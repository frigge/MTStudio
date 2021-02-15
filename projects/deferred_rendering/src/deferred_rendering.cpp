#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

#include "cdf_computation.h"

#include "deferred_rendering.h"

void create_and_init_materials(RenderGraph::Graph &graph,
                               Renderer &          renderer,
                               const char *        asset_module_path,
                               const char *        material_module_path)
{
	String str = String().format("%s/scene", asset_module_path);
	if (!graph.assetNodeMap.contains(str.begin())) return;
	auto &assetNode = graph.getAssetNode(str.begin());
	str.format("%s/albedo", material_module_path);
	if (!graph.bufferNodeMap.contains(str.begin())) return;
	auto &albedoBufferNode = graph.getBufferNode(str.begin());
	str.format("%s/specularity", material_module_path);
	auto &specularBufferNode = graph.getBufferNode(str.begin());
	str.format("%s/roughness", material_module_path);
	auto &roughnessBufferNode = graph.getBufferNode(str.begin());

	uint32_t objectCnt = assetNode.objects.meshData.perMesh.firstVertex.size();
	albedoBufferNode.size    = sizeof(glm::vec4) * objectCnt;
	specularBufferNode.size  = sizeof(glm::vec4) * objectCnt;
	roughnessBufferNode.size = sizeof(float) * objectCnt;
	albedoBufferNode.create(&graph, &renderer);
	roughnessBufferNode.create(&graph, &renderer);
	specularBufferNode.create(&graph, &renderer);

	{
		BufferMapper albedoMapper(albedoBufferNode.buffers[0]);
		BufferMapper roughnessMapper(roughnessBufferNode.buffers[0]);
		BufferMapper specularMapper(specularBufferNode.buffers[0]);
		auto *       albedoData    = (glm::vec4 *)albedoMapper.data;
		auto *       specularData  = (glm::vec4 *)specularMapper.data;
		auto *       roughnessData = (float *)roughnessMapper.data;
		for (uint32_t i = 0; i < objectCnt; ++i) {
			uint32_t firstTriangle =
			    assetNode.objects.meshData.perMesh.firstIndex[i] / 3;
			uint32_t matIdx =
			    assetNode.objects.meshData.perTriangle.materials[firstTriangle];
			albedoData[i] =
			    glm::vec4(assetNode.objects.materials[matIdx].albedo.value, 1);
			specularData[i] =
			    glm::vec4(assetNode.objects.materials[matIdx].specular.value, 1);
			roughnessData[i] =
			    assetNode.objects.materials[matIdx].roughness.value;
		}
	}
}

void material_gui(App &               app,
                  RenderGraph::Graph &graph,
                  Renderer &          renderer,
                  const char *        material_module_path)
{
	auto &scene = app.scenes.sub(app.active_scene);
	auto  idx   = app.commonGPUState.current_selection;
	if (idx == ~0u) return;

	String str;
	str.format("%s/scene", scene.modulePath.begin());
	auto &assetNode = graph.getAssetNode(str.begin());
	auto &object    = scene.objects[idx];
	if (object.dataIdx != ~0u) {
		str.zero();
		str.format("%s/albedo", material_module_path);
		auto &albedoBufferNode = graph.getBufferNode(str.begin());
		str.zero();
		str.format("%s/specularity", material_module_path);
		auto &specularBufferNode = graph.getBufferNode(str.begin());
		str.zero();
		str.format("%s/roughness", material_module_path);
		auto &roughnessBufferNode = graph.getBufferNode(str.begin());

		BufferMapper albedoMapper(albedoBufferNode.buffers[0]);
		BufferMapper specularMapper(specularBufferNode.buffers[0]);
		BufferMapper roughnessMapper(roughnessBufferNode.buffers[0]);

		auto *albedoData    = (glm::vec4 *)albedoMapper.data;
		auto *specularData  = (glm::vec4 *)specularMapper.data;
		auto *roughnessData = (float *)roughnessMapper.data;

		ImGui::Text("%s", scene.names[object.nameIdx].begin());
		app.reset |= ImGui::ColorEdit3(
		    "Albedo", (float *)&albedoData[idx], ImGuiColorEditFlags_Float);
		app.reset |= ImGui::ColorEdit3(
		    "Specular", (float *)&specularData[idx], ImGuiColorEditFlags_Float);

		app.reset |=
		    ImGui::SliderFloat("Roughness", &roughnessData[idx], 0.f, 1.f);
	}
}

void init_no_imgui_output_pass(RenderGraph::Graph &graph, Renderer &renderer)
{
	auto &outputNode = graph.getRenderPassNode("output");
	//TODO
	// outputNode.customDraw =
	//     [](RenderGraph::Graph *graph, Renderer *renderer, uint32_t idx) {
	// 	    auto &renderPass =
	// 	        renderer->passes[graph->renderPassNodeMap["output"]];
	// 	    auto  cmd             = renderPass.beginSubCommandBuffer(idx);
	// 	    auto &outputImageNode = graph->getImageNode("output");
	// 	    auto &outputImage = graph->imageStore[outputImageNode.idx[idx]];

	// 	    copy_image(cmd,
	// 	               outputImage.image,
	// 	               renderer->ctx.swapchain.images[idx],
	// 				   outputImage.width,
	// 				   outputImage.height,
	// 	               vk::ImageLayout::eGeneral,
	// 				   vk::ImageLayout::ePresentSrcKHR);
	// 	    cmd.end();
	//     };
}

void init_sky(RenderGraph::Graph &graph,
              Renderer &          renderer,
              const SceneConfig & cfg)
{
	const char *skyFileName = nullptr;
	for (const auto &node : cfg.nodes) {
		if (node.type == 1) {
			for (const auto &kv : node.settings) {
				if (kv.key == "sky") {
					skyFileName = kv.value.begin();
				}
			}
		}
	}

	if (skyFileName) {
		Texture skytx;
		skytx.load(skyFileName, 4);
		auto &skyImageNode  = graph.getImageNode("sky");
		skyImageNode.width  = skytx.width();
		skyImageNode.height = skytx.height();

		auto &skypdfPipelineNode  = graph.getPipelineNode("sky_pdf/pipe");
		auto &skycdfuPipelineNode = graph.getPipelineNode("sky_cdf/cdf_u/pipe");
		auto &skycdfvPipelineNode = graph.getPipelineNode("sky_cdf/cdf_v/pipe");
		skypdfPipelineNode.compute_threads  = skytx.width() * skytx.height();
		skycdfuPipelineNode.compute_threads = skytx.width() * skytx.height();
		skycdfvPipelineNode.compute_threads = skytx.width() * skytx.height();
		auto &skypdfImageNode  = graph.getImageNode("sky_cdf_images/pdf");
		auto &skycdfNode       = graph.getImageNode("sky_cdf_images/cdf");
		auto &skytmpCDFNode    = graph.getImageNode("sky_cdf_images/cdf_tmp");
		skypdfImageNode.width  = skytx.width();
		skypdfImageNode.height = skytx.height();
		skycdfNode.width       = skytx.width();
		skycdfNode.height      = skytx.height() + 1;
		skytmpCDFNode.width    = skytx.width();
		skytmpCDFNode.height   = skytx.height() + 1;

		skyImageNode.create(&graph, &renderer);
		RenderGraph::uploadTexture(
		    &renderer, skytx, graph.imageStore[skyImageNode.idx[0]]);
	}
}

void init_deferred_rendering(App &               app,
                             GLFWwindow *        window,
                             RenderGraph::Graph &graph,
                             Renderer &          renderer,
                             const SceneConfig & cfg)
{
	auto &scene = app.scenes.sub(app.active_scene);

	auto &camObj = scene.objects[app.cameras[scene.camIdx].objIdx];
	scene.transformations[camObj.transformationIdx] = glm::inverse(glm::lookAt(
	    glm::vec3(0, 4, 10.0f), glm::vec3(0, 2, 0), glm::vec3(0, 1, 0)));

	create_and_init_materials(
	    graph, renderer, "scene_geometry", "pbr_materials");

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
	init_deferred_rendering(app, window, graph, renderer, cfg);
	init_sky(graph, renderer, cfg);
}


void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	ImGui::Begin("Properties");
	if (graph.bufferNodeMap.contains("pbr_materials/albedo")) {
		if (ImGui::CollapsingHeader("Material")) {
			material_gui(app, graph, renderer, "pbr_materials");
		}
	}
	ImGui::End();
}
}
