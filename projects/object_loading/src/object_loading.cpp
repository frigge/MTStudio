#include "glm_include.h"

#include "object_loading.h"
#include "scene_config_parser.h"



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
	if (assetNode.indirectBufferIdx == ~0u)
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
#ifdef DEBUG
	printf("Loading geometry file '%s'...\n", filename.begin());
#endif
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
    Array<glm::mat4> camTrans;
    Array<String>    camNames;
    Array<Camera>    cams;
    uint32_t         camIdx = ~0u;

    // Add default camera data
    camTrans.add(glm::inverse(glm::lookAt(
            glm::vec3(0, 1.0, -0.6f), glm::vec3(0), glm::vec3(0, 1, 0))));
    camNames.add("Camera");
    cams.add(Camera());

    uint32_t sceneIdx = ~0u;
    auto     width    = renderer.ctx.swapchain.width;
    auto     height   = renderer.ctx.swapchain.height;
    cams[0].res        = glm::ivec2(width, height);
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
            ++camIdx;
            // In case of an additional camera being created, add default properties accordingly.
            if(camIdx == cams.size()) {
                cams.add(Camera());
                cams.last().res = {width, height};
                camTrans.add(camTrans[0]);
                camNames.add("Camera");
            }
            camNames.last() = node.name;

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
                    cams[camIdx].near = cfg::parse_float(token.str);
                } else if (kv.key == "far") {
                    kv.value_parser.str = kv.value;
                    auto token          = parse_next_token(kv.value_parser);
                    cfg::assert_token_type(
                            kv.value_parser, token, cfg::Token::Type::Number);
                    cams[camIdx].far = cfg::parse_float(token.str);
                } else if (kv.key == "fov") {
                    kv.value_parser.str = kv.value;
                    auto token          = parse_next_token(kv.value_parser);
                    cfg::assert_token_type(
                            kv.value_parser, token, cfg::Token::Type::Number);
                    cams[camIdx].fov = cfg::parse_float(token.str);
                } else if (kv.key == "res") {
                    kv.value_parser.str = kv.value;
                    auto token          = parse_next_token(kv.value_parser);
                    cfg::assert_token_type(
                            kv.value_parser, token, cfg::Token::Type::Number);
                    cams[camIdx].res.x = cfg::parse_float(token.str);
                    if (peek_next_token(kv.value_parser).type ==
                        cfg::Token::Type::Number) {
                        cams[camIdx].res.y = cfg::parse_float(token.str);
                    } else {
                        cams[camIdx].res.y = cams[camIdx].res.x;
                    }
                } else if (kv.key == "speed") {
                    kv.value_parser.str = kv.value;
                    auto token          = parse_next_token(kv.value_parser);
                    cfg::assert_token_type(
                            kv.value_parser, token, cfg::Token::Type::Number);
                    cams[camIdx].speed = cfg::parse_float(token.str);
                }
                else {
                    cfg::report_error_and_exit(cfg::report_parser_error(
                            kv.value_parser, "Unknown token"));
                }
            }
            camTrans[camIdx] =
                    glm::inverse(glm::lookAt(pos, center, glm::vec3(0, 1, 0)));
        } else if (node.type_string == "Object") {
            objects.add(i);
        }
    }

    if (has_scene) {
        auto &scene = app.scenes.sub(sceneIdx);
        if (has_light) add_point_light(app, scene, graph, renderer, light);
        scene.camIdx = app.cameras.size();
        for(uint32_t i = 0; i < cams.size(); ++i) {
            add_camera(app, scene, cams[i], camTrans[i], camNames[i].begin());
        }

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


extern "C" {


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


}
}
