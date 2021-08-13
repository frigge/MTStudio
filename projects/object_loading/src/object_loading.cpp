<<<<<<< HEAD
#include <deque>
#include "glm_include.h"
=======

#include "parser_base.h"
>>>>>>> master
#include "scene_config_parser.h"

namespace
{
	struct Object
	{
		String name;
	};

	struct TextureIdx
	{
		uint32_t albedo;
		uint32_t specular;
		uint32_t roughness;
		uint32_t normal;
		uint32_t emit;
	};
}  // namespace

//here we load the textures from disk. Assimploader loads the fbx file
//with all the geometry. The textures are not packet into the fbx file
//itself but just referenced by the file name. The texture file names
//are stored in assetNode.objects.textures, where we have one per
//Material. So we have to map that to the objects here first.
void initTextures(RenderGraph::Graph &     graph,
                  Renderer &               renderer,
                  RenderGraph::AssetNode & assetNode,
                  RenderGraph::BufferNode &txIndicesBufferNode)
{
	if (!graph.imageNodeMap.contains("pbr_materials/textures")) return;

	auto objCnt = assetNode.objects.meshData.perMesh.firstIndex.size();
	Array<TextureIdx> textureIndices;
	textureIndices.resize(objCnt);
	std::memset(textureIndices.begin(),
	            ~0u,
	            sizeof(TextureIdx) * textureIndices.size());

	//this will help us map the textures to the correct objects
	Array<Array<uint32_t>> texturesToObjectMapping;
	texturesToObjectMapping.resize(assetNode.objects.textures.size());

	for (int i = 0; i < objCnt; ++i) {
		//as the name suggests,
		//assetNode.objects.meshData.perTriangle.materials stores the
		//material index per triangle. We divide by 3 to convert a
		//triangle vertex index to a triangle index.
		auto matIdx =
		    assetNode.objects.meshData.perTriangle
		        .materials[assetNode.objects.meshData.perMesh.firstIndex[i] /
		                   3];

		//if this triangle has a valid material, we add it to the mapping.
		if (matIdx < texturesToObjectMapping.size())
			texturesToObjectMapping[matIdx].add(i);
	}

	// count textures first and make the texture array big enough to hold all
	// textures;
	uint32_t array_size = 0;
	for (uint32_t i = 0; i < assetNode.objects.textures.size(); ++i) {
		auto &txFileName = assetNode.objects.textures[i];
		array_size += txFileName.albedo.empty() ? 0 : 1;
		array_size += txFileName.specular.empty() ? 0 : 1;
		array_size += txFileName.normal.empty() ? 0 : 1;
	}

	array_size = std::max(array_size, 1u);
	//create dummy textures to initialize everything up
	//lets have the rendergraph do as much work as possible for us.
	//we will correct a bit later on
	auto &texturesNode = graph.getImageNode("pbr_materials/textures");
	texturesNode.array_size = array_size;
	texturesNode.width      = 4;
	texturesNode.height     = 4;
	texturesNode.create(&graph, &renderer, false);

	uint32_t imageStoreSize = graph.imageStore.size();
	int textureOffset = 0;
	for (uint32_t i = 0; i < assetNode.objects.textures.size(); ++i) {
		const auto &tx = assetNode.objects.textures[i];

		// this iterates through the members of PBRTextureFilenames (see
		// assimploader.h), by casting it to an array of String. Kind of
		// ugly, but whatever.  0 : albedo, 1 : specular, 2 : roughness, 3
		//: normal, 4 : emit. We are only interested in 0, 1, 2, because
		// the Bistro scene packs everything in the specular texture (and
		// we don't care about emit). Check if your definition of
		// PBRTextureFilenames agrees with this order. Otherwise you have
		// the wrong vkrenderer version.
		for (int textureTypeIndex : {0, 1, 3}) {
			//here we cast to a String* and dereference the correct
			//member. This works because PBRTextureFilenames is just a
			//struct with 5 Strings and sizeof(struct {String; String;
			//String; String; String;} == sizeof(String[5])
			String &txFileName = ((String *)&tx)[textureTypeIndex];
			if (txFileName.empty()) { continue; }
			Texture host_tx;
			host_tx.load(txFileName.begin());
			texturesNode.levels = host_tx.levels();
			texturesNode.format = (vk::Format)host_tx.format();
			texturesNode.createArrayElement(
			    &graph,
			    &renderer,
			    std::max(texturesNode.width, host_tx.width()),
			    std::max(texturesNode.height, host_tx.height()),
			    1,
			    textureOffset,
			    vk::ImageAspectFlagBits::eColor,
			    true,
			    false);

			uint32_t imageIdx = texturesNode.idx[textureOffset];
			auto &   image    = graph.imageStore[imageIdx];
			RenderGraph::uploadTexture(&renderer, host_tx, image);
			for (uint32_t objIdx : texturesToObjectMapping[i]) {
				((uint32_t *)&textureIndices[objIdx])[textureTypeIndex] = textureOffset;
			}
			++textureOffset;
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
	assetNode.objectCount = objCnt;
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

	if (graph.bufferNodeMap.contains("pbr_materials/texture_indices")) {
		initTextures(graph,
		             renderer,
		             assetNode,
		             graph.getBufferNode("pbr_materials/texture_indices"));
	}
}

void parse_options(App &               app,
                   GLFWwindow *        window,
                   RenderGraph::Graph &graph,
                   Renderer &          renderer,
                   SceneConfig const & cfg)
{
	Array<glm::mat4>  camTrans;
	Array<String>     camNames;
	Array<String>     pointLightNames;
	Array<String>     areaLightNames;
	Array<Camera>     cams;
	Array<PointLight> pointLights;
	Array<AreaLight>  areaLights;
	uint32_t          camIdx = ~0u;

	// Add default camera data
    camTrans.add(glm::inverse(glm::lookAt(
            glm::vec3(0, 1.0, -0.6f), glm::vec3(0), glm::vec3(0, 1, 0))));
    camNames.add("Camera");
    cams.add(Camera());

	uint32_t sceneIdx = ~0u;
	auto     width    = renderer.ctx.swapchain.width;
	auto     height   = renderer.ctx.swapchain.height;
	cams[0].res       = glm::ivec2(width, height);
	Array<uint32_t> objects;

	for (uint32_t i = 0; i < cfg.nodes.size(); ++i) {
        const auto &node = cfg.nodes[i];
        String geometryFile;
        bool   recenter = false;
        float  scale    = 1.0f;
        if (node.type_string == "Scene") {
            sceneIdx  = app.scenes.list.size();
            app.scenes.insert(node.name, Scene());
            auto &scene      = app.scenes.sub(sceneIdx);
            scene.modulePath = "scene_geometry";

			const char* assetName = "scene";
            for (auto const &kv : node.settings) {
                if (kv.key == "geometry") { geometryFile = kv.value; }
                if (kv.key == "recenter") {
                    recenter = cfg::parse_bool(kv.value);
                }
                if (kv.key == "scale") { scale = cfg::parse_float(kv.value); }
                if (kv.key == "asset_modulepath") {
                    scene.modulePath = kv.value;
                }
                if (kv.key == "asset") {
                    assetName = kv.value.begin();
                }

            }
            if (!geometryFile.empty())
                load_scene(app.scenes.sub(sceneIdx),
                           graph,
                           renderer,
                           assetName,
                           geometryFile,
                           recenter,
                           scale);
        } else if (node.type_string == "PointLight") {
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
			pointLights.add(PointLight{glm::vec4(pos, 1), glm::vec4(color, 1)});
			pointLightNames.add(node.name);
		} else if (node.type_string == "RectLight") {
			glm::vec4 pos{0, 0, 0, 1};
			glm::vec4 u{0};
			glm::vec4 v{0};
			glm::vec4 color{0, 0, 0, 1};
			for (auto kv : node.settings) {
				if (kv.key == "position") {
					kv.value_parser.str = kv.value;
					for (int i = 0; i < 3; i++) {
						auto token = parse_next_token(kv.value_parser);
						cfg::assert_token_type(
							kv.value_parser, token, cfg::Token::Type::Number);
						pos[i] = cfg::parse_float(token.str);
					}
				} else if (kv.key == "u") {
					kv.value_parser.str = kv.value;
					for (int i = 0; i < 3; i++) {
						auto token = parse_next_token(kv.value_parser);
						cfg::assert_token_type(
							kv.value_parser, token, cfg::Token::Type::Number);
						u[i] = cfg::parse_float(token.str);
					}
				} else if (kv.key == "v") {
					kv.value_parser.str = kv.value;
					for (int i = 0; i < 3; i++) {
						auto token = parse_next_token(kv.value_parser);
						cfg::assert_token_type(
							kv.value_parser, token, cfg::Token::Type::Number);
						v[i] = cfg::parse_float(token.str);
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
			areaLights.add(AreaLight{
			    glm::mat4(
			        u, v, glm::vec4(glm::cross(u.xyz(), v.xyz()), 0), pos),
			    color});
			areaLightNames.add(node.name);
		} else if (node.type_string == "Camera") {
			++camIdx;
            // In case of an additional camera being created, add default properties accordingly.
            if(camIdx == cams.size()) {
                cams.add(Camera());
                cams.last().res = {width, height};
                camTrans.add(camTrans[0]);
                camNames.add("Camera");
            }
			if (!node.name.empty())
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

    if (!app.scenes.list.empty()) {
        auto &scene = app.scenes.sub(sceneIdx);
		if (!pointLights.empty()) {
			for (int i = 0; i < pointLights.size(); ++i) {
				add_point_light(app,
				                scene,
				                graph,
				                renderer,
				                pointLights[i],
				                pointLightNames[i]);
			}
		}
		if (!areaLights.empty()) {
			for (int i = 0; i < areaLights.size(); ++i) {
				add_area_light(app,
				               scene,
				               graph,
				               renderer,
				               areaLights[i],
				               areaLightNames[i]);
			}
		}
		scene.camIdx = app.cameras.size();
		for (uint32_t i = 0; i < cams.size(); ++i) {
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
                if (!scene.objectMap.contains(node.name)) {
					add_object(scene, node.name, SceneObjectType::OBJECT);
				}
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

						glm::vec3 scale(cfg::parse_float(token.str));
						if (cfg::peek_next_token(kv.value_parser).type ==
						    cfg::Token::Type::Number) {
							token = cfg::parse_next_token(kv.value_parser);
							cfg::assert_token_type(
									kv.value_parser, token, cfg::Token::Type::Number);
							scale.y = cfg::parse_float(token.str);

							token = cfg::parse_next_token(kv.value_parser);
							cfg::assert_token_type(
									kv.value_parser, token, cfg::Token::Type::Number);
							scale.z = cfg::parse_float(token.str);
						}

						trans[0] *= scale.x;
                        trans[1] *= scale.y;
                        trans[2] *= scale.z;
                    }
                }
				if (obj.dataIdx < ~0u) data[obj.dataIdx] = trans;
				scene.transformations[obj.transformationIdx] = trans;
			}
        }
    } else {
        cfg::report_error_and_exit("You need a scene for a Light or a Camera");
    }
}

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
