#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

namespace
{
struct
{
	glm::vec4 bbmin;
	glm::vec4 bbmax;
	int n_voxels{4};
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
	app.default_output = "output_position";
	auto &voxel_cam_buffer = graph.getBufferNode("voxelize/cam");
	voxel_cam_buffer.size = sizeof(glm::mat4) * 2;
	voxel_cam_buffer.create(&graph, &renderer);

	auto &settingsBufferNode = graph.getBufferNode("voxelize/settings");
	settingsBufferNode.size = sizeof(settings);

	auto &assetNode = graph.getAssetNode("scene_geometry/scene_pos_normal");
	auto &transNode = graph.bufferNodes[assetNode.transformationBufferIdx];
	auto *transformations = (glm::mat4*)transNode.buffers[0].map();
	BBox sceneBBox;
	auto &bboxes = assetNode.objects.meshData.perMesh.boundingBoxes;
	for (int i = 0; i < bboxes.size(); ++i) {
		const auto &objBBox = bboxes[i];
		glm::vec3   bbmin =
		    (transformations[i] *
		     glm::vec4(objBBox.bbmin.x, objBBox.bbmin.y, objBBox.bbmin.z, 1))
		        .xyz();
		glm::vec3 bbmax =
		    (transformations[i] *
		     glm::vec4(objBBox.bbmax.x, objBBox.bbmax.y, objBBox.bbmax.z, 1))
		        .xyz();
		sceneBBox |= BBox{Vec3f{bbmin.x, bbmin.y, bbmin.z},
		                  Vec3f{bbmax.x, bbmax.y, bbmax.z}};
	}

	{
		BufferMapper mapper(voxel_cam_buffer.buffers[0]);
		glm::mat4    proj = glm::mat4(1);

		proj           = glm::ortho(sceneBBox.bbmin.x,
                          sceneBBox.bbmax.x,
                          sceneBBox.bbmax.y,
                          sceneBBox.bbmin.y,
                          sceneBBox.bbmin.z,
                          sceneBBox.bbmax.z);
		glm::mat4 view = glm::mat4(1);

		std::memcpy(mapper.data, &view, sizeof(glm::mat4));
		std::memcpy(&((glm::mat4 *)mapper.data)[1], &proj, sizeof(glm::mat4));
	}
	settings.bbmin = glm::vec4(sceneBBox.bbmin.x, sceneBBox.bbmin.y, sceneBBox.bbmin.z, 1);
	settings.bbmax = glm::vec4(sceneBBox.bbmax.x, sceneBBox.bbmax.y, sceneBBox.bbmax.z, 1);
	
	auto &indexBufferNode = graph.getBufferNode("voxel_front_indices");
	indexBufferNode.size = 6 * sizeof(uint32_t);
	indexBufferNode.create(&graph, &renderer);

	{
		uint32_t indices[] = { 0, 1, 2, 2, 3, 0 };
		BufferMapper mapper(indexBufferNode.buffers[0]);
		std::memcpy(mapper.data, indices, sizeof(indices));
	}

	auto &imgNode = graph.getImageNode("voxelize/position");

	auto &voxelFrontAssetNode = graph.getAssetNode("voxel_pos");
	voxelFrontAssetNode.objectCount = pow(4, settings.n_voxels);

	auto &posBufferNode = graph.getBufferNode("voxel_pos");
	posBufferNode.size = sizeof(glm::vec3) * 4;
	posBufferNode.create(&graph, &renderer);
	{
		BufferMapper mapper(posBufferNode.buffers[0]);
		glm::vec3    positions[] = {
            {-1, -1, 0}, {1, -1, 0}, {1, 1, 0}, {-1, 1, 0}};
		std::memcpy(mapper.data, positions, sizeof(positions));
	}
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	if (ImGui::Begin("Properties")) {
		if (ImGui::CollapsingHeader("Voxelization")) {
			bool changed =
			    ImGui::DragInt("N Voxels Exp", &settings.n_voxels, 1, 0, 10);
			auto &imgNode      = graph.getImageNode("voxelize/position");
			int voxels = pow(4, settings.n_voxels);
			glm::ivec2 voxelCnt(sqrt(voxels));
			int voxel_width = imgNode.width / voxelCnt.x;
			int n_mip_levels = log2(imgNode.width);
			ImGui::Text("N Voxels: %i, voxel cnt: (%i, %i)",
			            voxels,
			            voxelCnt.x,
			            voxelCnt.y);

			ImGui::Text("Voxel width: %i", voxel_width);

			if (changed) {
				auto &voxelFrontAssetNode = graph.getAssetNode("voxel_pos");
				auto &rpNode = graph.getRenderPassNode("forward/rp");
				auto &pass = renderer.passes[rpNode.idx];
				voxelFrontAssetNode.objectCount = voxels;
				renderer.ctx.dev.waitIdle();
				for (auto &cmdBuffer : pass.commandBuffers) {
					cmdBuffer.initialized = false;
				}
			}

		}
	}
	ImGui::End();


	auto &assetNode = graph.getAssetNode("scene_geometry/scene_pos_normal");
	auto &transNode = graph.bufferNodes[assetNode.transformationBufferIdx];
	auto *transformations = (glm::mat4*)transNode.buffers[0].map();
	auto &bboxes = assetNode.objects.meshData.perMesh.boundingBoxes;
	BBox sceneBBox;
	for (int i = 0; i < bboxes.size(); ++i) {
		const auto &objBBox = bboxes[i];
		glm::vec3   bbmin =
		    (transformations[i] *
		     glm::vec4(objBBox.bbmin.x, objBBox.bbmin.y, objBBox.bbmin.z, 1))
		        .xyz();
		glm::vec3 bbmax =
		    (transformations[i] *
		     glm::vec4(objBBox.bbmax.x, objBBox.bbmax.y, objBBox.bbmax.z, 1))
		        .xyz();
		sceneBBox |= BBox{Vec3f{bbmin.x, bbmin.y, bbmin.z},
		                  Vec3f{bbmax.x, bbmax.y, bbmax.z}};
	}
	transNode.buffers[0].unmap();

	const auto &scene = app.scenes.sub(app.active_scene);
	if (scene.objectMap.contains("bbox_control")) {
		const auto &obj   = scene.objects[scene.objectMap["bbox_control"]];
		const auto &trans = scene.transformations[obj.transformationIdx];
		glm::vec3   scale(glm::length(trans[0]),
                        glm::length(trans[1]),
                        glm::length(trans[2]));
		if (abs(scale.x) > 0 && abs(scale.y) > 0 && abs(scale.z) > 0) {
			settings.bbmin = glm::vec4(sceneBBox.bbmin.x * scale.x,
			                           sceneBBox.bbmin.y * scale.y,
			                           sceneBBox.bbmin.z * scale.z,
			                           1);
			settings.bbmax = glm::vec4(sceneBBox.bbmax.x * scale.x,
			                           sceneBBox.bbmax.y * scale.y,
			                           sceneBBox.bbmax.z * scale.z,
			                           1);
		}
		auto bbox_size = (settings.bbmax - settings.bbmin).xyz();
		float aspect = bbox_size.x / bbox_size.y;
		if (aspect < 1) {
			settings.bbmin *= glm::vec4(1.f/aspect, 1, 1, 1);
			settings.bbmax *= glm::vec4(1.f/aspect, 1, 1, 1);
		} else {
			settings.bbmin *= glm::vec4(1, aspect, 1, 1);
			settings.bbmax *= glm::vec4(1, aspect, 1, 1);
		}
		settings.bbmin += glm::vec4(trans[3].xyz(), 0);
		settings.bbmax += glm::vec4(trans[3].xyz(), 0);
	}

	auto &settingsBufferNode = graph.getBufferNode("voxelize/settings");
	{
		BufferMapper mapper(settingsBufferNode.buffers[idx]);
		std::memcpy(mapper.data, &settings, sizeof(settings));
	}
	auto &voxel_cam_buffer = graph.getBufferNode("voxelize/cam");
	{
		BufferMapper mapper(voxel_cam_buffer.buffers[0]);
		glm::mat4    proj = glm::mat4(1);

		proj           = glm::ortho(settings.bbmin.x,
                          settings.bbmax.x,
                          settings.bbmax.y,
                          settings.bbmin.y,
                          settings.bbmin.z,
                          settings.bbmax.z);
		glm::mat4 view = glm::mat4(1);

		std::memcpy(mapper.data, &view, sizeof(glm::mat4));
		std::memcpy(&((glm::mat4 *)mapper.data)[1], &proj, sizeof(glm::mat4));
	}
}
}
