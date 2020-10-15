#include "renderer.h"
#include "rendergraph_parser.h"

#include "scene_config.h"
#include "scene_config_parser.h"

#include "vk_fft.h"

void init_fft_test(App &               app,
                   GLFWwindow *        window,
                   RenderGraph::Graph &graph,
                   Renderer &          renderer,
                   const SceneConfig & cfg)
{
	auto &specleImageNode = graph.getImageNode("specle");
	// TODO Temporary hack to load a .raw file.
	auto filehandle = fopen(
	    "D:/diffraction/mtstudio/resources/"
	    "4phaseTargetFresnel_XY_D_2048_2048_8bit_e.raw",
	    "rb");
	if (filehandle) {
		auto aperture_tx = Texture(2048, 2048, VkFormat::VK_FORMAT_R32_SFLOAT);
		unsigned char buf;
		for (int i = 0; i < 2048 * 2048; i++) {
			assert(fread(&buf, 1, 1, filehandle) > 0);
			((float *)aperture_tx.data())[i] = float(buf) / 256;
		}
		fclose(filehandle);
		specleImageNode.width  = aperture_tx.width();
		specleImageNode.height = aperture_tx.height();
		specleImageNode.format = vk::Format::eR32Sfloat;
		specleImageNode.create(&graph, &renderer);
		RenderGraph::uploadTexture(
		    &renderer, aperture_tx, graph.imageStore[specleImageNode.idx[0]]);
	} else {
		printf("%s\n", strerror(errno));
		specleImageNode.width  = 2048;
		specleImageNode.height = 2048;
		specleImageNode.format = vk::Format::eR32Sfloat;
		specleImageNode.create(&graph, &renderer);
	}

	enable_fft_computation(app, graph, renderer);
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
	init_fft_test(app, window, graph, renderer, cfg);
}
}
