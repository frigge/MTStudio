#include "rendergraph.h"
#include "renderer.h"
#include "scene_config.h"

#include "vkFFT.h"

#include "vk_fft.h"

void init_fft_computation(RenderGraph::Graph &graph, Renderer &renderer)
{
	for (int i = 0; i < graph.renderPassNodes.size(); ++i) {
		const auto &outPassNode = graph.renderPassNodes[i];
		if (!outPassNode.name.endsWith("fft_out/rp")) continue;

		const auto &fftPassNode = graph.renderPassNodes[outPassNode.dependencies[0]];
		const auto &inPassNode  = graph.renderPassNodes[fftPassNode.dependencies[0]];

		auto &inPipeNode  = graph.pipelineNodes[inPassNode.pipelines[0]];
		auto &outPipeNode = graph.pipelineNodes[outPassNode.pipelines[0]];

		const auto &outDescNode =
		    graph.descriptorSetNodes[outPipeNode.descriptorSets[0]];

		const auto &imgNode =
		    graph.imageNodes[outDescNode
		                         .imageViewMeta[outDescNode.descriptors[0].idx]
		                         .imageIdx];

		uint32_t computeThreads = imgNode.width * imgNode.height + 64;

		outPipeNode.compute_threads = computeThreads;
		inPipeNode.compute_threads  = computeThreads;

		// Allocate buffer for the input data.
		graph.bufferNodes[outDescNode.descriptors[1].idx].size =
		    sizeof(float) * 2 * imgNode.width * imgNode.height * imgNode.depth;
	}
}

struct VkFFT_Setup
{
	Array<VkFFTConfiguration> configs_per_swapchain;
	Array<VkFFTApplication>   apps_per_swapchain;
};

hashmap<String, VkFFT_Setup> vkfft_passes;

void init_fft(RenderGraph::Graph &graph,
              Renderer &          renderer,
              uint32_t            rpNodeIdx,
              bool                inverse)
{
	auto &      rpNode       = graph.renderPassNodes[rpNodeIdx];
	const auto &copy_to_pass = graph.renderPassNodes[rpNode.dependencies[0]];
	const auto &copy_to_pipe = graph.pipelineNodes[copy_to_pass.pipelines[0]];
	const auto &copyInDesc =
	    graph.descriptorSetNodes[copy_to_pipe.descriptorSets[0]];

	auto &inputImageNode =
	    graph.imageNodes[copyInDesc.imageViewMeta[0].imageIdx];
	auto &ioBufferNode = graph.bufferNodes[copyInDesc.descriptors[1].idx];

	size_t bufferSize = sizeof(float) * 2 * inputImageNode.width *
	                    inputImageNode.height * inputImageNode.depth;

	// Allocate buffer for the input data.
	ioBufferNode.size = bufferSize;
	ioBufferNode.create(&renderer);

	vkfft_passes.insert(rpNode.name, VkFFT_Setup());
	auto &setup = vkfft_passes[rpNode.name];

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
		    inputImageNode.depth > 1 ? 3 : (inputImageNode.height > 1 ? 2 : 1);
		config.size[0] = inputImageNode.width;
		config.size[1] = inputImageNode.height;
		config.size[2] = inputImageNode.depth;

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

		VkBuffer *buffer = (VkBuffer *)&(ioBufferNode.buffers[i].ref.vkbuffer);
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
		setup.apps_per_swapchain[i].VkFFTAppend(cmd);
		// app_inverse[i].VkFFTAppend(cmd);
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
