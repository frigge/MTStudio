#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

#ifdef WIN32
#include <filesystem>
#else
#include <experimental/filesystem>
#endif

namespace
{
struct
{
	float blubb;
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
	graph.getBufferNode("lf_settings").size = sizeof(settings);
	app.gui_callbacks.push_back({[]() {return false;}, GuiCallbackType::PROPERTIES});

#ifdef WIN32
	namespace fs = std::filesystem;
#else
	namespace fs = std::experimental::filesystem;
#endif
	String basepath;
	for (auto node : cfg.nodes) {
		if (node.type_string == "Lightfield") {
			for (auto &kv : node.settings) {
				if (kv.key == "path") {
					basepath = kv.value;
				}
			}
		}
	}

	if (basepath.empty()) return;
	Array<String> paths;
	for (const auto &it : fs::directory_iterator(basepath.begin())) {
		paths.add(std::string(it.path()).c_str());
	}

	std::sort(paths.begin(), paths.end(), [](const String &a, const String &b) {
		return std::lexicographical_compare(
		    a.begin(), a.end(), b.begin(), b.end());
	});

	auto &lfImageNode = graph.getImageNode("lightfield");
	uint32_t i = 0;
	uint32_t firstImageIdx = graph.imageStore.size();
	for (const auto &path : paths) {
		Texture tx;
		tx.load(path, 4);
		lfImageNode.width  = tx.width();
		lfImageNode.height = tx.height();
		lfImageNode.format = (vk::Format)tx.format();
		graph.imageStore.add(Image(renderer.ctx.vma_allocator,
								   renderer.ctx.dev,
		                           tx.width(),
		                           tx.height(),
		                           1,
		                           1,
		                           lfImageNode.format,
		                           (vk::ImageUsageFlags)lfImageNode.usage,
		                           vk::ImageAspectFlagBits::eColor));

		RenderGraph::uploadTexture(&renderer, tx, graph.imageStore.last());
		printf("loaded image %s\n", path.begin());
	}

	for (int j = 0; j < Renderer::MAX_FRAMES_IN_FLIGHT; ++j) {
		for (int i = firstImageIdx; i < graph.imageStore.size(); ++i) {
			lfImageNode.idx.add(i);
		}
	}
}

void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	auto &settingsNode = graph.getBufferNode("lf_settings");
	BufferMapper mapper(settingsNode.buffers[idx]);
	std::memcpy(mapper.data, &settings, sizeof(settings));
}
}
