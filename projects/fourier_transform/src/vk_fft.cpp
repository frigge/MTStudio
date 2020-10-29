#include "renderer.h"
#include "rendergraph.h"
#include "scene_config.h"

#include "scene_config_parser.h"

#include "vkFFT.h"

#include "vk_fft.h"

void init_fft_computation(RenderGraph::Graph &graph, Renderer &renderer)
{
	for (int i = 0; i < graph.renderPassNodes.size(); ++i) {
		const auto &passNode = graph.renderPassNodes[i];
		if (passNode.name.endsWith("fft_in/rp") ||
		    passNode.name.endsWith("fft_out/rp")) {
			auto &pipeNode = graph.pipelineNodes[passNode.pipelines[0]];

			const auto &descNode =
			    graph.descriptorSetNodes[pipeNode.descriptorSets[0]];

			const auto &imgNode =
			    graph.imageNodes[descNode
			                         .imageViewMeta[descNode.descriptors[0].idx]
			                         .imageIdx];
			uint32_t computeThreads  = imgNode.width * imgNode.height + 64;
			pipeNode.compute_threads = computeThreads;

			// Allocate buffer for the input data.
			graph.bufferNodes[descNode.descriptors[1].idx].size =
			    sizeof(float) * 2 * imgNode.width * imgNode.height * 4 *
			    imgNode.depth;
		}
	}
}

struct VkFFT_Setup
{
	VkFFTConfiguration config;
	VkFFTApplication   app;
};

hashmap<String, VkFFT_Setup> vkfft_passes;

void init_fft(RenderGraph::Graph &graph,
              Renderer &          renderer,
              uint32_t            rpNodeIdx,
              bool                inverse)
{
	auto &      rpNode   = graph.renderPassNodes[rpNodeIdx];
	const auto &pipeNode = graph.pipelineNodes[rpNode.pipelines[0]];
	const auto &descNode = graph.descriptorSetNodes[pipeNode.descriptorSets[0]];

	auto &inputImageNode = graph.imageNodes[descNode.imageViewMeta[0].imageIdx];
	auto &ioBufferNode   = graph.bufferNodes[descNode.descriptors[1].idx];

	vkfft_passes.insert(rpNode.name, VkFFT_Setup());
	auto &setup = vkfft_passes[rpNode.name];

	setup.config = defaultVkFFTConfiguration;
	auto &config = setup.config;
	strcpy(config.shaderPath, "../lib/VkFFT/shaders/");
	// Configuration + FFT application .
	// FFT + iFFT sample code.
	// Setting up FFT configuration for forward and inverse FFT.
	/*config.numberBatches = 1;
	config.FFTdim =
	    inputImageNode.depth > 1 ? 3 : (inputImageNode.height > 1 ? 2 : 1);
	config.size[0] = inputImageNode.width;
	config.size[1] = inputImageNode.height;
	config.size[2] = inputImageNode.depth;*/
	auto tiles =
	    glm::vec2(inputImageNode.width, inputImageNode.height) / 512.f;
	config.FFTdim        = 2;
	config.numberBatches = tiles.x * tiles.y;
	config.size[0]       = 512;
	config.size[1]       = 512;
	config.size[2]       = 1;

	    config.performZeropadding[0] =
	    false;  // Perform padding with zeros on GPU. Still need to
	            // properly align input data (no need to fill padding
	            // area with meaningful data) but this will increase
	            // performance due to the lower amount of the memory
	            // reads/writes and omitting sequences only consisting
	            // of zeros.
	config.performZeropadding[1] = true;
	config.performZeropadding[2] = false;
	config.performConvolution =
	    false;                  // Perform convolution with precomputed kernel.
	config.performR2C = false;  // Perform R2C transform. Can be combined
	                            // with all other options.
	config.coordinateFeatures =
	    1;  // Specify dimensionality of the input feature vector
	        // (default 1). Each component is stored not as a vector,
	        // but as a separate system and padded on it's own according
	        // to other options (i.e. for x*y system of 3-vector, first
	        // x*y elements correspond to the first dimension, then goes
	        // x*y for the second, etc).
	config.inverse =
	    inverse;  // Direction of FFT. false - forward, true - inverse.
	config.device = (VkDevice *)&renderer.ctx.dev;

	VkBuffer *buffer = (VkBuffer *)&(ioBufferNode.buffers[0].ref.vkbuffer);
	config.buffer    = buffer;
	config.isInputFormatted =
	    false;  // set to true if input is a different buffer, so it can
	            // have zeropadding/R2C added
	config.inputBuffer =
	    buffer;  // you can specify first buffer to read data from to be
	             // different from the buffer FFT is performed on. FFT
	             // is still in-place on the second buffer, this is here
	             // just for convenience.
	config.isOutputFormatted =
	    false;  // set to true if output is a different buffer, so it
	            // can have zeropadding/C2R automatically removed
	config.outputBuffer     = buffer;
	config.bufferSize       = &ioBufferNode.size;
	config.inputBufferSize  = &ioBufferNode.size;
	config.outputBufferSize = &ioBufferNode.size;

	// Initialize each app.
	initializeVulkanFFT(&setup.app, config);

	auto &pass = renderer.passes[rpNodeIdx];
	for (int i = 0; i < Renderer::MAX_FRAMES_IN_FLIGHT; ++i) {
		auto cmd = pass.beginSubCommandBuffer(i);
		// Initialize applications. This function loads shaders, creates
		// pipeline and configures FFT based on configuration file. No
		// buffer allocations inside VkFFT library.
		// Submit FFT+iFFT
		vk::BufferMemoryBarrier barrier;
		barrier.setSrcQueueFamilyIndex(VK_QUEUE_FAMILY_IGNORED)
		    .setDstQueueFamilyIndex(VK_QUEUE_FAMILY_IGNORED)
		    .setBuffer(ioBufferNode.bufferRefs[i].vkbuffer)
		    .setOffset(0)
		    .setSize(ioBufferNode.size);
		cmd.pipelineBarrier(vk::PipelineStageFlagBits::eAllCommands,
		                    vk::PipelineStageFlagBits::eAllCommands,
		                    {},
		                    {},
		                    barrier,
		                    {});
		VkFFTAppend(&setup.app, cmd);
		cmd.pipelineBarrier(vk::PipelineStageFlagBits::eAllCommands,
		                    vk::PipelineStageFlagBits::eAllCommands,
		                    {},
		                    {},
		                    barrier,
		                    {});
		cmd.end();
	}
}

void enable_fft_computation(RenderGraph::Graph &graph, Renderer &renderer)
{
	for (int i = 0; i < graph.renderPassNodes.size(); ++i) {
		const auto &rpNode = graph.renderPassNodes[i];
		if (rpNode.name.endsWith("ifft_pass")) {
			init_fft(graph, renderer, i, true);
		} else if (rpNode.name.endsWith("fft_pass")) {
			init_fft(graph, renderer, i, false);
		}
	}
}

extern "C" {
void MT_DLL_EXPORT init(App &               app,
                        GLFWwindow *        window,
                        RenderGraph::Graph &graph,
                        Renderer &          renderer,
                        const SceneConfig & cfg);

void MT_DLL_EXPORT update(RenderGraph::Graph &graph,
                          Renderer &          renderer,
                          uint32_t            idx,
                          float               delta);

void init(App &               /*app*/,
          GLFWwindow *        /*window*/,
          RenderGraph::Graph &graph,
          Renderer &          renderer,
          const SceneConfig & /*cfg*/)
{
	init_fft_computation(graph, renderer);
}

void update(RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	static bool initialized = false;
	if (!initialized) {
		initialized = true;
		enable_fft_computation(graph, renderer);
	}
}
}
