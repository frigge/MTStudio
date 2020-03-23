#include "glm_include.h"
#include "rendergraph.h"
#include "scene_config.h"
#include "deferred_rendering.h"

namespace
{
namespace pbr
{
struct Material
{
	glm::vec3 color{1};
	float     roughness{.2};
};
}  // namespace pbr
}  // namespace

void init_deferred_rendering(GLFWwindow *        window,
                             RenderGraph::Graph &graph,
                             Renderer &          renderer,
                             const SceneConfig & cfg)
{
	loadScene(graph,
	          renderer,
	          &graph.getPipelineNode("gbuffer/pipeline"),
	          cfg.geometry_file);

	auto &lightBufferNode = graph.getBufferNode("lights");
	lightBufferNode.size = sizeof(PointLight) * MAX_LIGHTS;

	auto &assetNode = graph.getAssetNode("scene_geometry/scene");
	uint32_t objectCnt =
	    assetNode.objects.meshData.perObject.firstVertex.size();
	auto &materialsBufferNode = graph.getBufferNode("materials");
	materialsBufferNode.size  = sizeof(pbr::Material) * objectCnt;
	materialsBufferNode.create(&renderer);

	app.cam.model = glm::inverse(glm::lookAt(
	    glm::vec3(0, 4, 10.0f), glm::vec3(0, 2, 0), glm::vec3(0, 1, 0)));

	{
		BufferMapper mapper(*renderer.ctx.dev,
							materialsBufferNode.buffers[0]);
		auto *materialData = (pbr::Material*)mapper.data;
		for (uint32_t i = 0; i < objectCnt; ++i) {
			uint32_t firstTriangle = assetNode.objects.meshData.perObject.firstIndex[i] / 3;
			uint32_t matIdx = assetNode.objects.meshData.perTriangle.materials[firstTriangle];
			materialData[i].color =
			    assetNode.objects.materials[matIdx].albedo.value;
			materialData[i].roughness =
			    assetNode.objects.materials[matIdx].roughness.value;
		}
	}

	app.gui_callbacks.push_back(
	    {[&renderer, &graph, objectCnt]() {
		     auto &assetNode = graph.getAssetNode("scene_geometry/scene");
		     auto &materialsBufferNode = graph.getBufferNode("materials");
		     auto &names = assetNode.objects.meshData.perObject.names;
		     {
				 BufferMapper mapper(*renderer.ctx.dev,
									 materialsBufferNode.buffers[0]);

				 auto *materialData = (pbr::Material *)mapper.data;
				 for (uint32_t i = 0; i < objectCnt; ++i) {
					 String str;
				     snprintf(str.begin(),
				              str.capacity(),
				              "%s: Albedo",
				              names[i].c_str());
				     app.reset |=
				         ImGui::ColorEdit3(str.begin(),
				                           (float *)&materialData[i].color,
				                           ImGuiColorEditFlags_Float);

				     snprintf(str.begin(),
				              str.capacity(),
				              "%s: Roughness",
				              names[i].c_str());
				     app.reset |= ImGui::SliderFloat(
				         str.begin(), &materialData[i].roughness, 0.f, 1.f);
			     }
		     }
		     return true;
	     },
	     GuiCallback::PROPERTIES});

	app.update_callbacks.push_back([](RenderGraph::Graph &graph,
	                                  Renderer &          renderer,
	                                  uint32_t            i,
	                                  float               delta) {
		auto &       lightBufferNode = graph.getBufferNode("lights");
		BufferMapper mapper(*renderer.ctx.dev, lightBufferNode.buffers[0]);

		auto *data = (PointLight*) mapper.data;
		data->pos   = app.commonSettings.lightSettings.point_light_pos;
		data->color = glm::vec4(glm::vec3(app.commonSettings.lightSettings.light_intensity), 1);
	});
}
