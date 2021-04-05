#include "glm_include.h"

#include "object_loading.h"
#include "scene_config_parser.h"
#include "ImGuizmo.h"

namespace
{
ImGuiTreeNodeFlags leafFlags = ImGuiTreeNodeFlags_Leaf |
                               ImGuiTreeNodeFlags_NoTreePushOnOpen |
                               ImGuiTreeNodeFlags_Bullet;
ImGuiTreeNodeFlags innerFlags =
    ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_OpenOnDoubleClick;

}

//@EXERCISE_FN 04
void updateCameraBuffer(App &               app,
                        RenderGraph::Graph &graph,
                        Renderer &          renderer,
                        const Camera &      cam,
                        uint32_t            idx)
{
	if (app.scenes.list.empty()) return;
	auto &scene = app.scenes.sub(app.active_scene);
	auto  str   = String().format("%s/vp", scene.modulePath.begin());

	if (graph.bufferNodeMap.contains(str)) {
		auto &camobj = scene.objects[cam.objIdx];
		auto &model  = scene.transformations[camobj.transformationIdx];

		glm::mat4 view = glm::inverse(model);
		glm::mat4 proj = glm::perspective(glm::radians(cam.fov),
		                                  cam.res.x / float(cam.res.y),
		                                  cam.near,
		                                  cam.far);

		proj[1][1] *= -1.f;

		auto &       bufferNode = graph.getBufferNode(str.begin());
		auto         device     = renderer.ctx.dev;
		BufferMapper mapper(bufferNode.buffers[idx]);
		std::memcpy(mapper.data, &view, sizeof(glm::mat4));
		std::memcpy((uint8_t *)mapper.data + sizeof(glm::mat4),
		            &proj,
		            sizeof(glm::mat4));
	}
}

glm::mat3 yawCamera(float value)
{
	auto axis = glm::vec3(0, 1, 0);

	glm::mat3 rotation =
	    glm::mat3(glm::rotate(glm::mat4(1), value * PI * -2.f, axis));

	return rotation;
}

glm::mat3 pitchCamera(glm::mat4 const &camModel, float value)
{
	auto      axis = glm::vec3(camModel[0]);
	glm::mat3 rotation =
	    glm::mat3(glm::rotate(glm::mat4(1), value * PI * -1.f, axis));

	return rotation;
}

void updateCamera(App& app,GLFWwindow *        window,
                  RenderGraph::Graph &graph,
                  Renderer &          renderer,
                  float               delta,
                  float               sensitivity = 0.2f)
{
	glm::dvec2 pos;
	glfwGetCursorPos(window, &pos.x, &pos.y);
	glm::vec2 newpos(pos);

	auto &    scene  = app.scenes.sub(app.active_scene);
	auto &    cam    = app.cameras[scene.camIdx];
	auto &    camobj = scene.objects[cam.objIdx];
	auto &    model  = scene.transformations[camobj.transformationIdx];
	glm::mat3 rotation(model);
	glm::vec4 translation = model[3];

	app.state.mouse.moved = false;
	if (app.state.mouse.captured) {
		glm::ivec2 size;
		glfwGetWindowSize(window, &size.x, &size.y);

		glm::vec2 dist        = newpos - app.state.mouse.pos;
		app.state.mouse.moved = glm::dot(dist, dist) > 0.1f;

		dist /= glm::vec2(size);
		dist *= sensitivity;

		auto yaw   = yawCamera(dist.x);
		auto pitch = pitchCamera(model, dist.y);
		model      = yaw * pitch * rotation;
	}

	glm::vec3 x = rotation[0];
	glm::vec3 y = rotation[1];
	glm::vec3 z = rotation[2];
	x *= cam.speed * delta;
	y *= cam.speed * delta;
	z *= cam.speed * delta;

	bool key_pressed = false;
	if (app.state.keyboard.pressed[GLFW_KEY_W]) {
		cam.vel -= z;
		key_pressed = true;
	}
	if (app.state.keyboard.pressed[GLFW_KEY_S]) {
		cam.vel += z;
		key_pressed = true;
	}
	if (app.state.keyboard.pressed[GLFW_KEY_A]) {
		cam.vel -= x;
		key_pressed = true;
	}
	if (app.state.keyboard.pressed[GLFW_KEY_D]) {
		cam.vel += x;
		key_pressed = true;
	}
	if (app.state.keyboard.pressed[GLFW_KEY_Q]) {
		cam.vel -= y;
		key_pressed = true;
	}
	if (app.state.keyboard.pressed[GLFW_KEY_E]) {
		cam.vel += y;
		key_pressed = true;
	}

	if (!key_pressed) cam.vel += cam.vel * -1.f * std::min(0.999999999f, 1.0f);

	if (glm::length(cam.vel) > 10.f) cam.vel = glm::normalize(cam.vel) * 10.f;

	translation += glm::vec4(cam.vel * delta, 0);
	model[3] = translation;

	updateCameraBuffer(app, graph, renderer, cam, renderer.currentFrame);

	app.state.mouse.pos = newpos;
}

void initTextures(RenderGraph::Graph &     graph,
                  Renderer &               renderer,
                  RenderGraph::AssetNode & assetNode,
                  RenderGraph::ImageNode & albedoTexturesNode,
                  RenderGraph::ImageNode & specularTexturesNode,
                  RenderGraph::BufferNode &txIndicesBufferNode)
{
	auto  objCnt = assetNode.objects.meshData.perMesh.firstIndex.size();

	struct TextureIdx
	{
		uint32_t albedo;
		uint32_t specular;
	};
	Array<TextureIdx> textureIndices;
	textureIndices.resize(objCnt);
	std::memset(
	    textureIndices.begin(), ~0u, sizeof(TextureIdx) * textureIndices.size());

	Array<Array<uint32_t>> materialToObjectMapping;
	materialToObjectMapping.resize(assetNode.objects.textures.size());

	for (int i = 0; i < objCnt; ++i) {
		auto matIdx =
		    assetNode.objects.meshData.perTriangle
		        .materials[assetNode.objects.meshData.perMesh.firstIndex[i] /
		                   3];

		if (matIdx < materialToObjectMapping.size())
			materialToObjectMapping[matIdx].add(i);
	}

    albedoTexturesNode.idx.add(graph.imageStore.size());

	uint32_t imageStoreSize = graph.imageStore.size();
	for (uint32_t i = 0; i < assetNode.objects.textures.size(); ++i) {
		const auto &tx     = assetNode.objects.textures[i];
		if (!tx.albedo.empty()) {
			Texture host_tx;
			host_tx.load(tx.albedo.begin());
			graph.imageStore.add(Image(renderer.ctx.vma_allocator,
			                           renderer.ctx.dev,
			                           host_tx.width(),
			                           host_tx.height(),
			                           1,
			                           host_tx.levels(),
			                           (vk::Format)host_tx.format(),
			                           vk::ImageUsageFlagBits::eSampled |
			                               vk::ImageUsageFlagBits::eTransferDst,
			                           vk::ImageAspectFlagBits::eColor));
#ifdef DEBUG
			String debugName;
			debugName.format(
			    "%s[%i]",
			    albedoTexturesNode.name.begin(),
			    graph.imageStore.size() - albedoTexturesNode.idx[0] - 1);
			vk::DebugUtilsObjectNameInfoEXT objectNameInfo(
			    vk::ObjectType::eImage,
			    (uint64_t)VkImage(graph.imageStore.last().image),
			    debugName.begin());
			renderer.ctx.dev.setDebugUtilsObjectNameEXT(objectNameInfo,
			                                             renderer.ctx.dldi);
#endif
			uint32_t firstIdx = albedoTexturesNode.idx[0];
			auto &   image    = graph.imageStore.last();
			RenderGraph::uploadTexture(&renderer, host_tx, image);
			for (uint32_t objIdx : materialToObjectMapping[i]) {
				textureIndices[objIdx].albedo =
				    graph.imageStore.size() - firstIdx - 1;
			}
		}
	}
	if (graph.imageStore.size() == imageStoreSize) {
		graph.imageStore.add(Image(renderer.ctx.vma_allocator,
		                           renderer.ctx.dev,
		                           2,
		                           2,
		                           1,
		                           1,
		                           vk::Format::eR8G8B8A8Unorm,
		                           vk::ImageUsageFlagBits::eSampled |
		                               vk::ImageUsageFlagBits::eTransferDst,
		                           vk::ImageAspectFlagBits::eColor));
		imageStoreSize++;
	}

    for (int i = 0; i < Renderer::MAX_FRAMES_IN_FLIGHT; ++i) {
        for (int j = 0; j < albedoTexturesNode.array_size; ++j) {
            uint32_t imageIdx = std::min(uint32_t(graph.imageStore.size() - 1),
                                         albedoTexturesNode.idx[0] + j);
            if(i+j != 0) albedoTexturesNode.idx.add(imageIdx); // First element is already set by default
        }
    }


    specularTexturesNode.idx.add(graph.imageStore.size());
    for (uint32_t i = 0; i < assetNode.objects.textures.size(); ++i) {
	    const auto &tx     = assetNode.objects.textures[i];
	    if (!tx.specular.empty()) {
		    Texture host_tx;
			host_tx.load(tx.specular.begin());
		    graph.imageStore.add(Image(renderer.ctx.vma_allocator,
		                               renderer.ctx.dev,
		                               host_tx.width(),
		                               host_tx.height(),
		                               1,
		                               host_tx.levels(),
		                               (vk::Format)host_tx.format(),
		                               vk::ImageUsageFlagBits::eSampled |
		                                   vk::ImageUsageFlagBits::eTransferDst,
		                               vk::ImageAspectFlagBits::eColor));
#ifdef DEBUG
		    String debugName;
		    debugName.format(
		        "%s[%i]",
		        specularTexturesNode.name.begin(),
		        graph.imageStore.size() - specularTexturesNode.idx[0] - 1);
		    vk::DebugUtilsObjectNameInfoEXT objectNameInfo(
		        vk::ObjectType::eImage,
		        (uint64_t)VkImage(graph.imageStore.last().image),
		        debugName.begin());
		    renderer.ctx.dev.setDebugUtilsObjectNameEXT(objectNameInfo,
		                                                 renderer.ctx.dldi);
#endif
		    uint32_t firstIdx = specularTexturesNode.idx[0];
		    auto &   image    = graph.imageStore.last();
		    RenderGraph::uploadTexture(&renderer, host_tx, image);
			for (uint32_t objIdx : materialToObjectMapping[i]) {
				textureIndices[objIdx].specular =
				    graph.imageStore.size() - firstIdx - 1;
			}
	    }
    }

	if (graph.imageStore.size() == imageStoreSize) {
        specularTexturesNode.idx[0] = imageStoreSize - 1;
	}

     for (int i = 0; i < Renderer::MAX_FRAMES_IN_FLIGHT; ++i) {
	     for (int j = 0; j < specularTexturesNode.array_size; ++j) {
	 		uint32_t imageIdx = std::min(uint32_t(graph.imageStore.size() - 1),
	 		                             specularTexturesNode.idx[0] + j);
             if(i+j != 0) specularTexturesNode.idx.add(imageIdx);
	 	}
	 }

	txIndicesBufferNode.size = sizeof(TextureIdx) * (textureIndices.size());
	txIndicesBufferNode.create(&graph, &renderer);
	{
		BufferMapper mapper(txIndicesBufferNode.buffers[0]);
		std::memcpy(mapper.data,
		            textureIndices.begin(),
		            sizeof(TextureIdx) * textureIndices.size());
	}
}

void init_indirect_buffer(RenderGraph::Graph &    graph,
                          Renderer &              renderer,
                          RenderGraph::AssetNode &assetNode)
{
	if (assetNode.objects.meshData.perMesh.firstIndex.size() <= 1 ||
	    assetNode.indirectBufferIdx == ~0u)
		return;
	assetNode.objectCount =
	    assetNode.objects.meshData.perMesh.firstIndex.size();

	auto &bufferNode = graph.bufferNodes[assetNode.indirectBufferIdx];
	bufferNode.size = 
	    assetNode.objectCount * sizeof(VkDrawIndexedIndirectCommand);

	bufferNode.create(&graph, &renderer);

	for (auto &buffer : bufferNode.buffers) {
		BufferMapper mapper(buffer);
		auto *       data = (VkDrawIndexedIndirectCommand *)mapper.data;
		for (int i = 0; i < assetNode.objectCount; ++i) {
			data[i].indexCount =
			    assetNode.objects.meshData.perMesh.triangleCnt[i] * 3;
			data[i].firstIndex =
			    assetNode.objects.meshData.perMesh.firstIndex[i];

			data[i].instanceCount = 1;
			data[i].vertexOffset  = 0;
			data[i].firstInstance = 0;
		}
	}
}

void load_scene(Scene &             scene,
                RenderGraph::Graph &graph,
                Renderer &          renderer,
                const char *        assetNodeName,
                const String &      filename,
                bool                renormalize_origins,
                float               scale = 1.0)
{
	String str;
	str.format("%s/%s", scene.modulePath.begin(), assetNodeName);
	auto &assetNode = graph.getAssetNode(str.begin());
	if (!filename.empty())
		assetNode.objects =
		    geometryloader::load(filename.begin(), false, renormalize_origins, scale);

	if (assetNode.objects.meshData.perVertex.positions.empty()) {
		printf("WARNING: geometry file %s is empty or wasn't loaded\n",
		       filename.begin());
	}

	str.format("%s/position", scene.modulePath.begin());
	auto &posNode = graph.getVertexAttributeNode(str.begin());
	str.format("%s/normal", scene.modulePath.begin());
	auto &normalNode = graph.getVertexAttributeNode(str.begin());
	str.format("%s/tangent", scene.modulePath.begin());
	auto &tangentNode = graph.getVertexAttributeNode(str.begin());
	str.format("%s/uv", scene.modulePath.begin());
	auto &uvNode = graph.getVertexAttributeNode(str.begin());
	str.format("%s/transformations", scene.modulePath.begin());
	auto &transformationNode = graph.getBufferNode(str.begin());
	str.format("%s/objectIdxMap", scene.modulePath.begin());
	auto &objectIdxMapNode = graph.getBufferNode(str.begin());

	auto &meshData = assetNode.objects.meshData;
	auto  objCnt = meshData.perMesh.firstIndex.size();
	transformationNode.size = sizeof(glm::mat4) * objCnt;
	transformationNode.create(&graph, &renderer);

	if (transformationNode.buffers.size() > 0){
		BufferMapper mapper(transformationNode.buffers[0]);
		auto *data = (glm::mat4*)mapper.data;
		for (uint32_t i = 0; i < objCnt; ++i) {
			data[i] = meshData.perMesh.transformations[i];
			// data[i] = glm::mat4(1);
		}
	}

	// objIdxMapNode.size = sizeof(uint32_t) * objCnt;
	// objIdxMap.create(&renderer);

	scene.drawIdxMap.resize(objCnt);
	{
		// BufferMapper mapper(objIdxMap.buffers[0]);
		for (uint32_t i = 0; i < objCnt; ++i) {
			scene.drawIdxMap[i] = scene.objects.size();
			add_object(scene,
					   meshData.perMesh.names[i].begin(),
					   SceneObjectType::MESH,
					   i,
					   meshData.perMesh.transformations[i]);
		}
	}

	auto &posBufferNode     = graph.bufferNodes[posNode.bufferIdx];
	auto &normalBufferNode  = graph.bufferNodes[normalNode.bufferIdx];
	auto &tangentBufferNode = graph.bufferNodes[tangentNode.bufferIdx];
	auto &uvBufferNode      = graph.bufferNodes[uvNode.bufferIdx];
	auto &indexBufferNode   = graph.bufferNodes[assetNode.indexBufferIdx];

	posBufferNode.size = sizeof(glm::vec3) *
	                     assetNode.objects.meshData.perVertex.positions.size();
	normalBufferNode.size =
	    sizeof(glm::vec3) * assetNode.objects.meshData.perVertex.normals.size();
	tangentBufferNode.size =
	    sizeof(glm::vec3) * assetNode.objects.meshData.perVertex.tangents.size();
	uvBufferNode.size =
	    sizeof(glm::vec2) * assetNode.objects.meshData.perVertex.uvs.size();

	indexBufferNode.size =
	    assetNode.objects.meshData.perTriangle.indices.size() *
	    sizeof(uint32_t);

	assetNode.createGeometryBuffers(&graph, &renderer);

	RenderGraph::AssetNode::uploadData(
	    &renderer,
	    assetNode.objects.meshData.perVertex.positions,
	    posBufferNode.buffers[0]);

	if (!normalBufferNode.buffers.empty()) {
		RenderGraph::AssetNode::uploadData(
			&renderer,
			assetNode.objects.meshData.perVertex.normals,
			normalBufferNode.buffers[0]);
	}

	if (!tangentBufferNode.buffers.empty()) {
		RenderGraph::AssetNode::uploadData(
			&renderer,
			assetNode.objects.meshData.perVertex.tangents,
			tangentBufferNode.buffers[0]);
	}

	if (!uvBufferNode.buffers.empty()) {
		RenderGraph::AssetNode::uploadData(
		    &renderer,
		    assetNode.objects.meshData.perVertex.uvs,
		    uvBufferNode.buffers[0]);
	}

	RenderGraph::AssetNode::uploadData(
	    &renderer,
	    assetNode.objects.meshData.perTriangle.indices,
	    indexBufferNode.buffers[0]);

	init_indirect_buffer(graph, renderer, assetNode);

	if (graph.bufferNodeMap.contains("pbr_materials/texture_indices")) {
		initTextures(graph,
					 renderer,
					 assetNode,
					 graph.getImageNode("pbr_materials/albedo_textures"),
					 graph.getImageNode("pbr_materials/specular_textures"),
					 graph.getBufferNode("pbr_materials/texture_indices"));
	}
}

void parse_options(App &               app,
                   GLFWwindow *        window,
                   RenderGraph::Graph &graph,
                   Renderer &          renderer,
                   SceneConfig const & cfg)
{
	glm::mat4 camTrans = glm::inverse(glm::lookAt(
	    glm::vec3(0, 1.0, -0.6f), glm::vec3(0), glm::vec3(0, 1, 0)));

	Camera   cam;
	uint32_t sceneIdx = ~0u;
	auto     width    = renderer.ctx.swapchain.width;
	auto     height   = renderer.ctx.swapchain.height;
	cam.res           = glm::ivec2(width, height);
	PointLight light;
	bool       has_light = false;
	bool       has_scene = false;

	Array<uint32_t> objects;

	for (uint32_t i = 0; i < cfg.nodes.size(); ++i) {
		const auto &node = cfg.nodes[i];
		String geometryFile;
		bool   recenter = false;
		float  scale    = 1.0f;
		if (node.type_string == "Scene") {
			has_scene = true;
			sceneIdx  = app.scenes.list.size();
			app.scenes.insert(node.name, Scene());
			auto &scene      = app.scenes.sub(sceneIdx);
			scene.modulePath = "scene_geometry";

			for (auto const &kv : node.settings) {
				if (kv.key == "geometry") { geometryFile = kv.value; }
				if (kv.key == "recenter") {
					recenter = cfg::parse_bool(kv.value);
				}
				if (kv.key == "scale") { scale = cfg::parse_float(kv.value); }
				if (kv.key == "asset_modulepath") {
					scene.modulePath = kv.value;
				}
			}
			if (!geometryFile.empty())
				load_scene(app.scenes.sub(sceneIdx),
				           graph,
				           renderer,
				           "scene",
				           geometryFile,
				           recenter,
				           scale);
		} else if (node.type_string == "PointLight") {
			has_light = true;
			glm::vec3 pos{0};
			glm::vec3 color{1};
			for (auto kv : node.settings) {
				if (kv.key == "position") {
					kv.value_parser.str = kv.value;
					for (int i = 0; i < 3; i++) {
						auto token = parse_next_token(kv.value_parser);
						cfg::assert_token_type(
						    kv.value_parser, token, cfg::Token::Type::Number);
						pos[i] = cfg::parse_float(token.str);
					}
				} else if (kv.key == "color") {
					kv.value_parser.str = kv.value;
					for (int i = 0; i < 3; i++) {
						auto token = parse_next_token(kv.value_parser);
						cfg::assert_token_type(
						    kv.value_parser, token, cfg::Token::Type::Number);
						color[i] = cfg::parse_float(token.str);
					}
				}
			}
			light = PointLight{glm::vec4(pos, 1), glm::vec4(color, 1)};
		} else if (node.type_string == "Camera") {
			glm::vec3 pos{0.f, 0.f, 1.f};
			glm::vec3 center{0.f, 0.f, 0.f};
			for (auto kv : node.settings) {
				if (kv.key == "position" || kv.key == "focus-point") {
					kv.value_parser.str = kv.value;
					for (int i = 0; i < 3; ++i) {
						auto token = parse_next_token(kv.value_parser);
						cfg::assert_token_type(
						    kv.value_parser, token, cfg::Token::Type::Number);
						pos[i] = cfg::parse_float(token.str);
					}
				} else if (kv.key == "center") {
					kv.value_parser.str = kv.value;
					for (int i = 0; i < 3; ++i) {
						auto token = parse_next_token(kv.value_parser);
						cfg::assert_token_type(
						    kv.value_parser, token, cfg::Token::Type::Number);
						center[i] = cfg::parse_float(token.str);
					}
				} else if (kv.key == "near") {
					kv.value_parser.str = kv.value;
					auto token          = parse_next_token(kv.value_parser);
					cfg::assert_token_type(
					    kv.value_parser, token, cfg::Token::Type::Number);
					cam.near = cfg::parse_float(token.str);
				} else if (kv.key == "far") {
					kv.value_parser.str = kv.value;
					auto token          = parse_next_token(kv.value_parser);
					cfg::assert_token_type(
					    kv.value_parser, token, cfg::Token::Type::Number);
					cam.far = cfg::parse_float(token.str);
				} else if (kv.key == "fov") {
					kv.value_parser.str = kv.value;
					auto token          = parse_next_token(kv.value_parser);
					cfg::assert_token_type(
					    kv.value_parser, token, cfg::Token::Type::Number);
					cam.fov = cfg::parse_float(token.str);
				} else if (kv.key == "res") {
					kv.value_parser.str = kv.value;
					auto token          = parse_next_token(kv.value_parser);
					cfg::assert_token_type(
					    kv.value_parser, token, cfg::Token::Type::Number);
					cam.res.x = cfg::parse_float(token.str);
					if (peek_next_token(kv.value_parser).type ==
					    cfg::Token::Type::Number) {
						cam.res.y = cfg::parse_float(token.str);
					} else {
						cam.res.y = cam.res.x;
					}
				} else if (kv.key == "speed") {
					kv.value_parser.str = kv.value;
					auto token          = parse_next_token(kv.value_parser);
					cfg::assert_token_type(
					    kv.value_parser, token, cfg::Token::Type::Number);
					cam.speed = cfg::parse_float(token.str);
				}
				else {
					cfg::report_error_and_exit(cfg::report_parser_error(
					    kv.value_parser, "Unknown token"));
				}
			}
			camTrans =
			    glm::inverse(glm::lookAt(pos, center, glm::vec3(0, 1, 0)));
		} else if (node.type_string == "Object") {
			objects.add(i);
		}
	}

	if (has_scene) {
		auto &scene = app.scenes.sub(sceneIdx);
		if (has_light) add_point_light(app, scene, graph, renderer, light);
		scene.camIdx = app.cameras.size();
		add_camera(app, scene, cam, camTrans);

		if (!objects.empty()) {
			auto &assetNode = graph.getAssetNode(
			    String().format("%s/scene", scene.modulePath.begin()).begin());
			auto &transformationNode = graph.getBufferNode(String().format(
			    "%s/transformations", scene.modulePath.begin()));
			BufferMapper mapper(transformationNode.buffers[0]);
			auto *       data = (glm::mat4 *)mapper.data;

			for (uint32_t i : objects) {
				const auto &node = cfg.nodes[i];
				if (!scene.objectMap.contains(node.name)) continue;
				uint32_t objIdx = scene.objectMap[node.name];
				auto &   obj    = scene.objects[objIdx];

				glm::mat4 trans(1);
				for (auto kv : node.settings) {
					kv.value_parser.str = kv.value;
					if (kv.key == "position") {
						uint32_t i = 0;
						for (; kv.value_parser.i < kv.value.size() && i < 3;
						     ++i) {
							auto token = cfg::parse_next_token(kv.value_parser);
							cfg::assert_token_type(kv.value_parser,
							                       token,
							                       cfg::Token::Type::Number);
							float component = cfg::parse_float(token.str);
							trans[3][i]     = component;
						}
					} else if (kv.key == "scale") {
						auto token = cfg::parse_next_token(kv.value_parser);
						cfg::assert_token_type(
						    kv.value_parser, token, cfg::Token::Type::Number);
						float scale = cfg::parse_float(token.str);
						trans[0] *= scale;
						trans[1] *= scale;
						trans[2] *= scale;
					}
				}
				data[obj.dataIdx]                            = trans;
				scene.transformations[obj.transformationIdx] = trans;
			}
		}
	} else {
		cfg::report_error_and_exit("You need a scene for a Light or a Camera");
	}
}

void draw_object_gui(App& app, RenderGraph::Graph& graph, Renderer& renderer, Scene& scene)
{

	if (ImGui::CollapsingHeader("Object")) {
		if (app.commonGPUState.current_selection < ~0u) {
			auto        objIdx = app.commonGPUState.current_selection;
			auto &      obj    = scene.objects[objIdx];
			const char *name   = scene.names[obj.nameIdx].begin();

			PointLight *lights         = nullptr;
			glm::mat4 * meshTransforms = nullptr;
			if (graph.bufferNodeMap.contains("lights") &&
			    !graph.getBufferNode("lights").buffers.empty()) {
				lights = (PointLight *)graph.getBufferNode("lights")
				             .buffers[0]
				             .map();
			}
			String str =
			    String().format("%s/transformations", scene.modulePath.begin());
			uint32_t transNodeIdx = ~0u;

			if (graph.bufferNodeMap.contains(str)) {
				transNodeIdx     = graph.bufferNodeMap[str];
				auto &bufferNode = graph.bufferNodes[transNodeIdx];
				if (!bufferNode.buffers.empty()) {
					meshTransforms = (glm::mat4 *)bufferNode.buffers[0].map();
				}
			}
			ImGui::Text("%s", name);
			bool  changed = false;
			auto &trans   = scene.transformations[obj.transformationIdx];
			changed |= ImGui::DragFloat3("Translation", (float *)&trans[3]);
			glm::vec3 scale(glm::length(trans[0]),
			                glm::length(trans[1]),
			                glm::length(trans[2]));
			if (ImGui::DragFloat3("Scale", (float *)&scale)) {
				trans[0] =
				    scale.x > 0 ? glm::normalize(trans[0]) * scale.x : trans[0];
				trans[1] =
				    scale.y > 0 ? glm::normalize(trans[1]) * scale.y : trans[1];
				trans[2] =
				    scale.z > 0 ? glm::normalize(trans[2]) * scale.z : trans[2];
				changed = true;
			}
			if (changed) {
				apply_transforms_to_leafs(app,
				                          graph,
				                          renderer,
				                          objIdx,
				                          meshTransforms,
				                          lights,
				                          glm::mat4(1));
			}

			switch (obj.type) {
			case SceneObjectType::POINTLIGHT: {
				app.reset |= ImGui::ColorEdit3(
				    name,
				    (float *)&lights[obj.dataIdx].color,
				    ImGuiColorEditFlags_Float | ImGuiColorEditFlags_HDR);
				break;
			}
			case SceneObjectType::CAMERA: {
				auto &cam = app.cameras[obj.dataIdx];
				app.reset |= ImGui::SliderFloat("FOV", &cam.fov, 1.f, 179.f);
				app.reset |= ImGui::DragFloat("Near Plane", &cam.near);
				app.reset |= ImGui::DragFloat("Far Plane", &cam.far);
				app.reset |= ImGui::DragFloat("Speed", &cam.speed);
				break;
			}
			default: break;
			}
			if (lights) { graph.getBufferNode("lights").buffers[0].unmap(); }
			if (meshTransforms) {
				graph.bufferNodes[transNodeIdx].buffers[0].unmap();
			}
		}
	}
}

void draw_outliner_nodes(App &                  app,
                         RenderGraph::Graph &   graph,
                         const Array<uint32_t> &nodes,
                         const String &         filter)
{
	auto &scene = app.scenes.sub(app.active_scene);
	for (uint32_t i : nodes) {
		const auto &object = scene.objects[i];
		StringView  name   = scene.names[object.nameIdx];

		ImGuiTreeNodeFlags flags = innerFlags;
		if (object.dataIdx < ~0u) { flags = leafFlags; }
		if (!filter.empty() && !name.contains(filter)) { continue; }
		if (i == app.commonGPUState.current_selection) {
			flags |= ImGuiTreeNodeFlags_Selected;
		}

		ImGui::PushID(i);
		if (object.type == SceneObjectType::POINTLIGHT) {
			ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(255, 255, 0, 255));
		}
		bool node_open =
		    ImGui::TreeNodeEx(name.begin(), flags) && object.dataIdx == ~0u;

		if (object.type == SceneObjectType::POINTLIGHT) {
			ImGui::PopStyleColor();
		}

		if (ImGui::IsItemClicked()) {
			app.commonGPUState.current_selection = i;
		}
		ImGui::PopID();

		if (node_open) {
			draw_outliner_nodes(app, graph, object.children, filter);
			ImGui::TreePop();
		}
	}
}

void draw_outliner(App &app, RenderGraph::Graph &graph, Renderer &renderer)
{
	String scene_path =
	    (app.scenes.sub(app.active_scene).modulePath + "/scene").build();
	static Array<const char *> scenes;
	if (scenes.empty()) {
		for (const Scene &scene : app.scenes.list) {
			scenes.add(scene.modulePath.begin());
		}
	}

	ImGui::Begin("Outliner");
	ImGui::Combo("Active Scene",
	             (int *)&app.active_scene,
	             scenes.begin(),
	             scenes.size());

	auto &scene = app.scenes.sub(app.active_scene);
	if (ImGui::Button("Add Empty")) { add_object(scene, "Empty"); }

	auto meshCnt = 0;
	if (graph.assetNodeMap.contains(scene_path)) {
		auto &sceneAssetNode = graph.getAssetNode(scene_path.begin());
		auto &meshData       = sceneAssetNode.objects.meshData;
		meshCnt              = meshData.perMesh.names.size();
	}

	ImGui::SameLine();
	if (ImGui::Button("Remove Empty")) {
		if (app.commonGPUState.current_selection >= meshCnt)
			remove_object(scene,
			              scene.names[app.commonGPUState.current_selection]);
	}

	bool noValidItemSelected =
	    app.commonGPUState.current_selection == ~0u ||
	    scene.objects[app.commonGPUState.current_selection].dataIdx < ~0u;

	if (noValidItemSelected) {
		ImGui::PushItemFlag(ImGuiItemFlags_Disabled, true);
		ImGui::PushStyleVar(ImGuiStyleVar_Alpha,
		                    ImGui::GetStyle().Alpha * 0.5f);
	}

	ImGui::SameLine();
	if (ImGui::Button("Add Child(ren)")) {
		ImGui::OpenPopup("add_child_list_popup");
	}
	if (noValidItemSelected) {
		ImGui::PopItemFlag();
		ImGui::PopStyleVar();
	}

	static hashset<uint32_t> popup_selection;
	static uint32_t          popup_hovered_item{~0u};
	if (ImGui::BeginPopup("add_child_list_popup")) {
		static String filter;
		ImGui::PushID(filter.begin());
		ImGui::InputText("Filter", filter.begin(), filter.capacity());
		ImGui::PopID();
		filter.updateSize();

		for (uint32_t i = 0; i < scene.objects.size(); ++i) {
			ImGuiTreeNodeFlags flags  = leafFlags;
			const auto &       object = scene.objects[i];
			StringView         name   = scene.names[object.nameIdx];
			if (popup_selection.contains(i))
				flags |= ImGuiTreeNodeFlags_Selected;

			if ((!filter.empty() && !name.contains(filter))) { continue; }
			ImGui::TreeNodeEx(name.begin(), flags);
			if (!ImGui::IsMouseDown(0)) popup_hovered_item = ~0u;
			if (ImGui::IsMouseDown(0) && ImGui::IsItemHovered() &&
			    i != popup_hovered_item) {
				popup_hovered_item = i;

				ImGuiIO &io = ImGui::GetIO();
				if (io.KeyCtrl) {
					if (popup_selection.contains(i))
						popup_selection.remove(i);
					else
						popup_selection.insert(i);
				}
			} else if (ImGui::IsKeyReleased(GLFW_KEY_ENTER)) {
				filter.zero();
				ImGui::CloseCurrentPopup();
				break;
			} else if (ImGui::IsKeyReleased(GLFW_KEY_ESCAPE)) {
				popup_selection.clear();
				filter.zero();
				ImGui::CloseCurrentPopup();
				break;
			}
		}
		ImGui::EndPopup();
	}
	if (popup_selection.size() > 0 && ImGui::IsKeyReleased(GLFW_KEY_ENTER)) {
		String str;
		str.format("%s/transformations", scene.modulePath.begin());
		glm::mat4 * transformationData = nullptr;
		PointLight *pointLightData     = nullptr;
		if (graph.bufferNodeMap.contains(str)) {
			auto &transNode    = graph.getBufferNode(str.begin());
			transformationData = (glm::mat4 *)transNode.buffers[0].map();
		}
		BufferMapper pointLightMapper(graph.getBufferNode("lights").buffers[0]);

		for (uint32_t item : popup_selection) {
			set_parent(app, item, app.commonGPUState.current_selection);
			apply_transforms_to_leafs(app,
			                          graph,
			                          renderer,
			                          app.commonGPUState.current_selection,
			                          transformationData,
			                          (PointLight *)pointLightMapper.data);
		}
		popup_selection.clear();
		if (transformationData) {
			auto &transNode = graph.getBufferNode(str.begin());
			transNode.buffers[0].unmap();
		}
	}

	static String filter;
	ImGui::InputText("Filter", filter.begin(), filter.capacity());
	filter.updateSize();

	ImGui::BeginChild("Outliner/List");
	static Array<uint32_t> objects;
	if (objects.capacity() != scene.objects.capacity()) {
		objects.reserve(scene.objects.capacity());
		objects.freeze_storage(true);
	}
	objects.clear();
	for (uint32_t i = 0; i < scene.objects.size(); ++i) {
		if (scene.objects[i].parentIdx == ~0u) { objects.add(i); }
	}
	draw_outliner_nodes(app, graph, objects, filter);
	ImGui::EndChild();
	ImGui::End();
}

//@EXERCISE_FN 04
bool draw_3d_pos(const char *  label,
                 const Camera &cam,
                 glm::mat4     vp,
                 ImRect        rect,
                 glm::vec4     pos,
                 bool          selected,
                 bool *        hovered)
{
	// TODO implement this
	//@EXERCISE
	glm::vec2 mousePos = ImGui::GetMousePos();
	auto *    drawList = ImGui::GetWindowDrawList();
	glm::vec2 size(rect.Max.x - rect.Min.x, rect.Max.y - rect.Min.y);

	glm::vec4 screen_pos = vp * pos;
	if (screen_pos.w < cam.near) return false;

	screen_pos /= screen_pos.w;
	glm::vec2 px =
	    (glm::vec2(screen_pos.x, screen_pos.y) + glm::vec2(1)) * 0.5f;
	px = glm::vec2(px.x, 1.f - px.y);
	px *= size;
	// <==

	// image pixel coordinate to screen pixel offset
	px += glm::vec2(rect.Min);

	// TODO check if pixel is inside image rect
	//@EXERCISE
	if (px.x < rect.Min.x || px.y < rect.Min.y || px.x >= rect.Max.x ||
	    px.y >= rect.Max.y)
		return false;
	// <==

	*hovered     = false;
	auto  color  = IM_COL32(255, 255, 255, 255);
	float radius = 4.f;

	// TODO draw the points using the imgui drawlist api
	//@EXERCISE
	if (selected) {
		color  = IM_COL32(150, 150, 150, 255);
		radius = 3.f;
		drawList->AddText(px + glm::vec2(0, -20), color, label);
	} else {
		float dist = glm::distance(px, mousePos);

		static const float click_radius = 8.f;
		*hovered                        = dist < click_radius;
		if (*hovered) {
			radius = click_radius;
			color  = IM_COL32(170, 170, 255, 255);
			drawList->AddText(px + glm::vec2(0, -20), color, label);
		}
	}
	drawList->AddCircleFilled(px, radius, color);
	// <==

	return ImGui::IsMouseClicked(0) && *hovered;
}

//@EXERCISE_FN 04
bool transform_3d(App &            app,
                  const char *     label,
                  const Camera &   cam,
                  const glm::mat4 &view,
                  const glm::mat4 &proj,
                  const ImRect &   rect,
                  glm::mat4 *      mat,
                  bool             active,
                  bool *           hovered)
{
	if (active) {
		int operation;
		switch (app.transMode) {
		case TransformationMode::Translation:
			operation = ImGuizmo::TRANSLATE;
			break;
		case TransformationMode::Rotation: operation = ImGuizmo::ROTATE; break;
		case TransformationMode::Scale: operation = ImGuizmo::SCALE; break;
		}

		ImGuizmo::Manipulate(glm::value_ptr(view),
		                     glm::value_ptr(proj),
		                     (ImGuizmo::OPERATION)operation,
		                     ImGuizmo::LOCAL,
		                     (float *)mat);
		glm::vec4 pos = (*mat)[3];
		draw_3d_pos(label, cam, proj * view, rect, pos, true, hovered);
	} else {
		glm::vec4 pos = (*mat)[3];
		return draw_3d_pos(label, cam, proj * view, rect, pos, false, hovered);
	}
	return false;
}


void picking(App &app, RenderGraph::Graph &graph, Renderer &renderer)
{
	Vec2f px                 = ImGui::GetMousePos();
	Vec2f cursor             = px - app.viewport_origin;

	if (!graph.imageNodeMap.contains("gbuffer/objectidx")) return;
	auto  objectIdxImageNode = graph.getImageNode("gbuffer/objectidx");
	auto &objectIdxImg       = graph.imageStore[objectIdxImageNode.idx[0]];
	auto &scene              = app.scenes.sub(app.active_scene);

	cursor *= 1.f / app.viewport_image_scale;
	if (cursor.x < 0 || cursor.y < 0 || cursor.x >= objectIdxImg.width ||
	    cursor.y >= objectIdxImg.height) {
		app.commonGPUState.object_under_mouse = ~0u;
		return;
	}
	Array<uint16_t> objectIdx;
	objectIdx.resize(1);
	downloadImage(renderer,
	              objectIdxImg,
	              objectIdx.begin(),
	              glm::ivec2(cursor.x, cursor.y),
	              glm::ivec2(1));
	uint32_t idx = objectIdx[0] - 1;

	ImGuiIO &io = ImGui::GetIO();
	if (io.KeyCtrl && objectIdx[0]) {
		idx                  = scene.drawIdxMap[idx];
		const auto &object   = scene.objects[idx];
		const char *name     = scene.names[object.nameIdx].begin();
		auto *      drawList = ImGui::GetWindowDrawList();
		auto        color    = IM_COL32(170, 170, 255, 255);
		drawList->AddText(px + Vec2f(0, -20), color, name);
		app.commonGPUState.object_under_mouse = objectIdx[0];
		if (ImGui::IsItemClicked()) {
			app.commonGPUState.current_selection = idx;
			return;
		}
	} else {
		app.commonGPUState.object_under_mouse = ~0u;
	}
}

void draw_viewport(App& app, RenderGraph::Graph& graph, Renderer &renderer)
{
	// reset selection index for picking update
	app.selection_idx = 0;

	
	ImRect rect(app.viewport_origin, app.viewport_origin + app.viewport_size);
	ImGuizmo::SetRect(rect.Min.x, rect.Min.y, rect.Max.x, rect.Max.y);
	ImGuizmo::SetDrawlist();

	auto &      scene  = app.scenes.sub(app.active_scene);
	uint32_t    camIdx = scene.camIdx;
	const auto &cam    = app.cameras[camIdx];

	float     aspect = cam.res.x / float(cam.res.y);
	glm::mat4 proj =
	    glm::perspective(glm::radians(cam.fov), aspect, cam.near, cam.far);

	auto view = glm::inverse(
	    scene.transformations[scene.objects[cam.objIdx].transformationIdx]);

	bool point_hovered = false;
	{
		String str;
		str.format("%s/transformations", scene.modulePath.begin());
		if (!graph.bufferNodeMap.contains(str)) { return; }
		auto &transNode = graph.getBufferNode(str.begin());

		// TODO use the BufferMapper struct to map transNode.buffers[0]
		// into host memory.
		//@EXERCISE

		glm::mat4 * data        = nullptr;
		PointLight *pointLights = nullptr;

		if (!transNode.buffers.empty()) {
			data = (glm::mat4 *)transNode.buffers[0].map();
		}

		if (graph.bufferNodeMap.contains("lights") &&
		    !graph.getBufferNode("lights").buffers.empty()) {
			auto &lightsBufferNode = graph.getBufferNode("lights");
			pointLights = (PointLight *)lightsBufferNode.buffers[0].map();
		}

		// <==
		// Data now contains the gpu transformations

		for (uint32_t i = 0; i < scene.objects.size(); ++i) {
			auto &object = scene.objects[i];
			auto  trans  = scene.transformations[object.transformationIdx];

			auto localToWorld = compute_local_to_world_space_trans(app, i);
			trans             = localToWorld * trans;
			const char *name  = scene.names[object.nameIdx].begin();

			glm::mat4 deltaTrans = trans;
			bool      show_handle =
			    object.dataIdx == ~0u ||
			    app.commonGPUState.current_selection == app.selection_idx ||
			    object.type != SceneObjectType::MESH;
			if (show_handle &&
			    transform_3d(
			        app,
			        name,
			        cam,
			        view,
			        proj,
			        rect,
			        &trans,
			        app.commonGPUState.current_selection == app.selection_idx,
			        &point_hovered)) {
				app.commonGPUState.current_selection = app.selection_idx;
			}
			if (ImGuizmo::IsUsing() &&
			    i == app.commonGPUState.current_selection) {
				deltaTrans = glm::inverse(deltaTrans) * trans;
				scene.transformations[object.transformationIdx] *= deltaTrans;
				apply_transforms_to_leafs(
				    app, graph, renderer, i, data, pointLights, localToWorld);
			}

			++app.selection_idx;
		}

		if (data) { transNode.buffers[0].unmap(); }

		if (pointLights) {
			auto &lightsBufferNode = graph.getBufferNode("lights");
			lightsBufferNode.buffers[0].unmap();
		}
	}
	if (!point_hovered) { picking(app, graph, renderer); }

	app.reset |= ImGuizmo::IsUsing();
}

extern "C" {

	//@EXERCISE_FN 03
void apply_transforms_to_leafs(App &               app,
                               RenderGraph::Graph &graph,
                               Renderer &          renderer,
                               uint32_t            objIdx,
                               glm::mat4 *         meshTransformations,
                               PointLight *        pointLights,
                               glm::mat4           trans)
{
	Scene &scene       = app.scenes.sub(app.active_scene);
	auto & object      = scene.objects[objIdx];
	auto & objectTrans = scene.transformations[object.transformationIdx];

	// TODO update passed through transformation to gather all
	// transformations of the chain
	//@EXERCISE delete this ==>
	trans = trans * objectTrans;
	// until here <==

	// TODO if this is a leaf node, update the object.dataIdx'th gpu
	// transformation.
	//@EXERCISE delete this ==>
	if (object.dataIdx != ~0u) {
		switch (object.type) {
		case SceneObjectType::MESH: {
			meshTransformations[object.dataIdx] = trans;
			break;
		}
		case SceneObjectType::POINTLIGHT: {
			pointLights[object.dataIdx].pos = trans[3];
			break;
		}
		case SceneObjectType::CAMERA: {
			updateCameraBuffer(app,
			                   graph,
			                   renderer,
			                   app.cameras[object.dataIdx],
			                   renderer.currentFrame);
			break;
		}
		default:
			// not a leaf or simply has no geometry
			break;
		}
	}
	// until here <==

	// TODO recursively pass updated transformation to all children
	//@EXERCISE delete this ==>
	for (uint32_t childIdx : object.children) {
		apply_transforms_to_leafs(app,
		                          graph,
		                          renderer,
		                          childIdx,
		                          meshTransformations,
		                          pointLights,
		                          trans);
	}
	// until here <==
}

void init(App &               app,
          GLFWwindow *        window,
          RenderGraph::Graph &graph,
          Renderer &          renderer,
          const SceneConfig & cfg)

{
	parse_options(app, window, graph, renderer, cfg);
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	if (!app.windows.set.contains("Viewport")) return;
	ImGuizmo::Enable(true);

	auto &scene = app.scenes.sub(app.active_scene);

	if (ImGui::Begin("Viewport")) {
		// extends common_viewport_gui functionality
		draw_viewport(app, graph, renderer);
	}
	ImGui::End();

	// completely moved from gui.cpp
	draw_outliner(app, graph, renderer);

	// extends common_properties_gui functionality
	if (ImGui::Begin("Properties")) {
		draw_object_gui(app, graph, renderer, scene);
	}
	ImGui::End();

	if (!app.scenes.list.empty())
		updateCamera(app, app.pWindow, graph, renderer, delta);
}
}
