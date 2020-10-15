#include "rendergraph.h"
#include "renderer.h"
#include "scene_config.h"

#include "vkFFT.h"

#include "vk_fft.h"


bool ends_with(String &str, const char *suffix)
{
	size_t suffix_len = strlen(suffix);
	size_t str_len    = str.size();
	if (str_len < suffix_len) return false;
	StringView tailView(str.begin() + (str_len - suffix_len));
	return tailView == suffix;
}

void enable_fft_computation(App &               app,
                           RenderGraph::Graph &graph,
                           Renderer &          renderer)
{
	for (auto &rpNode : graph.renderPassNodes) {
		if (ends_with(rpNode.name, "ifft_pass")) {
			init_fft(graph, renderer, rpNode, true);
		} else if (ends_with(rpNode.name, "fft_pass")) {
			init_fft(graph, renderer, rpNode, false);
		}
	}
}

struct VkFFT_Setup
{
	Array<VkFFTConfiguration> configs_per_swapchain;
	Array<VkFFTApplication>   apps_per_swapchain;
};

hashmap<String, VkFFT_Setup> vkfft_passes;

void init_fft(RenderGraph::Graph &         graph,
              Renderer &                   renderer,
              RenderGraph::RenderPassNode &rpNode,
              bool                         inverse)
{
	Image *                  inputImage;
	RenderGraph::BufferNode *ioBuffer;

	{
		String copyInModuleName = rpNode.name.replace(
		    inverse ? "/ifft_pass" : "/fft_pass", "/copy_to_io");
		String copyOutModuleName = rpNode.name.replace(
		    inverse ? "/ifft_pass" : "/fft_pass", "/write_image");
		auto& copyInDesc = graph.getDescriptorSetNode(
		    (copyInModuleName + "/desc").build().begin());
		inputImage = &graph.imageStore[copyInDesc.imageViewMeta[0].imageIdx];
		ioBuffer   = &graph.bufferNodes[copyInDesc.descriptors[1].idx];

		uint32_t compute_threads = inputImage->width * inputImage->height;
		graph.getPipelineNode((copyInModuleName + "/pipe").build().begin())
		    .compute_threads = compute_threads;
		graph.getPipelineNode((copyOutModuleName + "/pipe").build().begin())
		    .compute_threads = compute_threads;
	}

	String vk_fft_pass =
	    rpNode.name.replace(inverse ? "/ifft_pass" : "/fft_pass", "/fft_io");

	size_t bufferSize = ((uint64_t)1 /* features */) * sizeof(float) * 2 *
	                    inputImage->width * inputImage->height *
	                    inputImage->depth;
	auto ioBufferIdx = graph.bufferNodeMap[vk_fft_pass];

	// Allocate buffer for the input data.
	ioBuffer->size                = bufferSize;
	ioBuffer->per_swapchain_image = true;
	ioBuffer->usage |= VK_BUFFER_USAGE_STORAGE_BUFFER_BIT |
	                   VK_BUFFER_USAGE_TRANSFER_SRC_BIT |
	                   VK_BUFFER_USAGE_TRANSFER_DST_BIT;
	ioBuffer->createBufferPerSwapchainImage(&renderer);

	vkfft_passes.insert(vk_fft_pass, VkFFT_Setup());
	auto &setup = vkfft_passes[vk_fft_pass];

	setup.configs_per_swapchain.resize(renderer.MAX_FRAMES_IN_FLIGHT);
	setup.apps_per_swapchain.resize(renderer.MAX_FRAMES_IN_FLIGHT);

	for (uint32_t i = 0; i < renderer.MAX_FRAMES_IN_FLIGHT; i++) {
		auto &config = setup.configs_per_swapchain[i];
		strcpy(config.shaderPath, "../lib/VkFFT/shaders/");
		// Configuration + FFT application .
		// FFT + iFFT sample code.
		// Setting up FFT configuration for forward and inverse FFT.
		config.numberBatches = 1;
		config.FFTdim =
		    inputImage->depth > 1 ? 3 : (inputImage->height > 1 ? 2 : 1);
		config.size[0] = inputImage->width;
		config.size[1] = inputImage->height;
		config.size[2] = inputImage->depth;

		// PARAMETERS THAT CAN BE ADJUSTED FOR SPECIFIC GPU's - this
		// configuration is by no means final form
		switch (renderer.ctx.physicalDevice.getProperties().vendorID) {
		case 0x10DE:  // NVIDIA - change to 128 before Pascal
			config.coalescedMemory = 32;
			if (config.size[1] > 512)
				config.registerBoost = 4;
			else
				config.registerBoost = 1;
			break;
		case 0x8086:  // INTEL
			config.coalescedMemory = 64;
			config.registerBoost   = 1;
			break;
		case 0x13B5:  // AMD
			config.coalescedMemory = 64;
			if (config.size[1] > 512)
				config.registerBoost = 4;
			else
				config.registerBoost = 1;
			break;
		default:
			config.coalescedMemory = 64;
			config.registerBoost   = 1;
			break;
		}

		config.performZeropadding[0] =
		    false;  // Perform padding with zeros on GPU. Still need to
		            // properly align input data (no need to fill padding
		            // area with meaningful data) but this will increase
		            // performance due to the lower amount of the memory
		            // reads/writes and omitting sequences only consisting
		            // of zeros.
		config.performZeropadding[1] = false;
		config.performZeropadding[2] = false;
		config.performConvolution =
		    false;  // Perform convolution with precomputed kernel.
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

		VkBuffer *buffer = (VkBuffer *)&(ioBuffer->buffers[i].ref.vkbuffer);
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
		config.bufferSize       = &bufferSize;
		config.inputBufferSize  = &bufferSize;
		config.outputBufferSize = &bufferSize;

		// Initialize each app.
		setup.apps_per_swapchain[i].initializeVulkanFFT(config);
	}
	rpNode.customDraw = [&rpNode, &ioBuffer, &setup](RenderGraph::Graph *graph,
	                                                 Renderer *renderer,
	                                                 uint32_t  i) {
		// Initialize applications. This function loads shaders, creates
		// pipeline and configures FFT based on configuration file. No
		// buffer allocations inside VkFFT library.
		// Submit FFT+iFFT
		uint32_t renderPassIdx = graph->renderPassNodeMap[rpNode.name];
		auto &   pass          = renderer->passes[renderPassIdx];
		auto     cmd           = pass.beginSubCommandBuffer(i);
		vk::BufferMemoryBarrier barrier;
		barrier.setSrcQueueFamilyIndex(VK_QUEUE_FAMILY_IGNORED)
		    .setDstQueueFamilyIndex(VK_QUEUE_FAMILY_IGNORED)
		    .setBuffer(ioBuffer->bufferRefs[i].vkbuffer)
		    .setOffset(0)
		    .setSize(ioBuffer->size);
		cmd.pipelineBarrier(vk::PipelineStageFlagBits::eAllCommands,
		                    vk::PipelineStageFlagBits::eAllCommands,
		                    {},
		                    {},
		                    barrier,
		                    {});
		setup.apps_per_swapchain[i].VkFFTAppend(cmd);
		// app_inverse[i].VkFFTAppend(cmd);
		cmd.pipelineBarrier(vk::PipelineStageFlagBits::eAllCommands,
		                    vk::PipelineStageFlagBits::eAllCommands,
		                    {},
		                    {},
		                    barrier,
		                    {});
		cmd.end();
	};
}