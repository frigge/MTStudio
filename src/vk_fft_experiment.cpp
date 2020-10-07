#include "renderer.h"
#include "rendergraph_parser.h"

#include "scene_config.h"
#include "scene_config_parser.h"

#include "glm/gtc/type_ptr.hpp"
#include "img_io.h"

#include "ImGuizmo.h"
#include "gui.h"
#include "vkFFT.h"

#ifdef WIN32
#include <filesystem>
#else
#include <experimental/filesystem>
#endif
#include <fstream>

struct HoloSettings
{
	float ap_distance = -0.646;
	float wavelength = 532;
};

HoloSettings holo_settings;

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
	}

	uint32_t compute_threads = specleImageNode.width * specleImageNode.height;
	graph.getPipelineNode("fft_data_prep/pipe").compute_threads =
	    compute_threads;
	graph.getPipelineNode("fft_present/pipe").compute_threads = compute_threads;

	auto &fftBufferNode = graph.getBufferNode("fft_buffer");
	auto &fftRPNode     = graph.getRenderPassNode("fft_pass");

	static const uint32_t benchmark_dimensions[4] = {2048	, 2048, 1, 2};

	Array<VkFFTConfiguration> &forward_configuration =
	    *new Array<VkFFTConfiguration>();
	Array<VkFFTConfiguration> &inverse_configuration =
	    *new Array<VkFFTConfiguration>();
	Array<VkFFTApplication> &app_forward = *new Array<VkFFTApplication>();
	Array<VkFFTApplication> &app_inverse = *new Array<VkFFTApplication>();
	VkDeviceSize             bufferSize;

	forward_configuration.resize(renderer.MAX_FRAMES_IN_FLIGHT);
	inverse_configuration.resize(renderer.MAX_FRAMES_IN_FLIGHT);
	app_forward.resize(renderer.MAX_FRAMES_IN_FLIGHT);
	app_inverse.resize(renderer.MAX_FRAMES_IN_FLIGHT);

	for (uint32_t i = 0; i < renderer.MAX_FRAMES_IN_FLIGHT; i++) {
		strcpy(forward_configuration[i].shaderPath, "../lib/VkFFT/shaders/");
		strcpy(inverse_configuration[i].shaderPath, "../lib/VkFFT/shaders/");
		// Configuration + FFT application .
		// FFT + iFFT sample code.
		// Setting up FFT configuration for forward and inverse FFT.
		forward_configuration[i].numberBatches = 1;
		forward_configuration[i].FFTdim =
		    benchmark_dimensions[3];  // FFT dimension, 1D, 2D or 3D
		                              // (default 1).
		forward_configuration[i].size[0] =
		    benchmark_dimensions[0];  // Multidimensional FFT dimensions sizes
		                              // (default 1). For best performance (and
		                              // stability), order dimensions in
		                              // descendant size order as: x>y>z.
		forward_configuration[i].size[1] = benchmark_dimensions[1];
		forward_configuration[i].size[2] = benchmark_dimensions[2];

		// PARAMETERS THAT CAN BE ADJUSTED FOR SPECIFIC GPU's - this
		// configuration is by no means final form
		switch (renderer.ctx.physicalDevice.getProperties().vendorID) {
		case 0x10DE:  // NVIDIA - change to 128 before Pascal
			forward_configuration[i].coalescedMemory = 32;
			if (forward_configuration[i].size[1] > 512)
				forward_configuration[i].registerBoost = 4;
			else
				forward_configuration[i].registerBoost = 1;
			break;
		case 0x8086:  // INTEL
			forward_configuration[i].coalescedMemory = 64;
			forward_configuration[i].registerBoost   = 1;
			break;
		case 0x13B5:  // AMD
			forward_configuration[i].coalescedMemory = 64;
			if (forward_configuration[i].size[1] > 512)
				forward_configuration[i].registerBoost = 4;
			else
				forward_configuration[i].registerBoost = 1;
			break;
		default:
			forward_configuration[i].coalescedMemory = 64;
			forward_configuration[i].registerBoost   = 1;
			break;
		}

		forward_configuration[i].performZeropadding[0] =
		    false;  // Perform padding with zeros on GPU. Still need to
		            // properly align input data (no need to fill padding
		            // area with meaningful data) but this will increase
		            // performance due to the lower amount of the memory
		            // reads/writes and omitting sequences only consisting
		            // of zeros.
		forward_configuration[i].performZeropadding[1] = false;
		forward_configuration[i].performZeropadding[2] = false;
		forward_configuration[i].performConvolution =
		    false;  // Perform convolution with precomputed kernel.
		forward_configuration[i].performR2C =
		    false;  // Perform R2C transform. Can be combined with all other
		           // options.
		forward_configuration[i].coordinateFeatures =
		    1;  // Specify dimensionality of the input feature vector
		        // (default 1). Each component is stored not as a vector,
		        // but as a separate system and padded on it's own according
		        // to other options (i.e. for x*y system of 3-vector, first
		        // x*y elements correspond to the first dimension, then goes
		        // x*y for the second, etc).
		forward_configuration[i].inverse =
		    false;  // Direction of FFT. false - forward, true - inverse.
		// After this, configuration file contains pointers to Vulkan
		// objects needed to work with the GPU: VkDevice* device - created
		// device, [VkDeviceSize *bufferSize, VkBuffer *buffer,
		// VkDeviceMemory* bufferDeviceMemory] - allocated GPU memory FFT is
		// performed on. [VkDeviceSize *kernelSize, VkBuffer *kernel,
		// VkDeviceMemory* kernelDeviceMemory] - allocated GPU memory, where
		// kernel for convolution is stored
		forward_configuration[i].device = (VkDevice *)&renderer.ctx.dev;
	}
	// Buffer size is the same across all.
	bufferSize = ((uint64_t)forward_configuration[0].coordinateFeatures) *
	             sizeof(float) * 2 * forward_configuration[0].size[0] *
	             forward_configuration[0].size[1] *
	             forward_configuration[0].size[2];

	/// RANDOMIZE DATA EACH FRAME.
	/*app.update_callbacks.push_back(
	    [&fftBufferNode, &forward_configuration](
	        RenderGraph::Graph &graph, Renderer &renderer, uint32_t i, float) {
	        size_t numFloats = size_t(forward_configuration[i].size[0]) *
	                           forward_configuration[i].size[1];
	        float *buffer_input =
	            (float *)malloc((uint64_t)numFloats * sizeof(float));
	        assert(buffer_input);
	        for (uint64_t j = 0; j < numFloats; j++) {
	            buffer_input[j] =
	                (glm::sin)(float(j % forward_configuration[i].size[0]) *
	   0.37);  // 2 * ((float)rand()) / RAND_MAX - 1.0;
	        }
	        {
	            BufferMapper mapper(renderer.ctx.dev, fftBufferNode.buffers[i]);
	            memcpy(mapper.data, buffer_input, numFloats * sizeof(float));
	        }
	        free(buffer_input);
	    });*/

	

	// Allocate buffer for the input data.

	fftBufferNode.size                = bufferSize;
	fftBufferNode.per_swapchain_image = true;
	fftBufferNode.usage |= VK_BUFFER_USAGE_STORAGE_BUFFER_BIT |
	                       VK_BUFFER_USAGE_TRANSFER_SRC_BIT |
	                       VK_BUFFER_USAGE_TRANSFER_DST_BIT;
	fftBufferNode.createBufferPerSwapchainImage(&renderer);

	for (int i = 0; i < renderer.MAX_FRAMES_IN_FLIGHT; i++) {
		size_t numFloats = size_t(forward_configuration[i].size[0]) *
		                   forward_configuration[i].size[1];
		float *buffer_input = (float *)malloc(
		    (uint64_t)(numFloats) *
		    sizeof(float));
		assert(buffer_input);
		{
			BufferMapper mapper(renderer.ctx.dev, fftBufferNode.buffers[i]);
			memcpy(mapper.data, buffer_input, numFloats * sizeof(float));
		}
		free(buffer_input);
	}

	for (uint32_t i = 0; i < renderer.MAX_FRAMES_IN_FLIGHT; i++) {
		VkBuffer *buffer = (VkBuffer *)&(fftBufferNode.buffers[i].ref.vkbuffer);
		forward_configuration[i].buffer = buffer;
		forward_configuration[i].isInputFormatted =
		    false;  // set to true if input is a different buffer, so it can
		            // have zeropadding/R2C added
		forward_configuration[i].inputBuffer =
		    buffer;  // you can specify first buffer to read data from to be
		             // different from the buffer FFT is performed on. FFT
		             // is still in-place on the second buffer, this is here
		             // just for convenience.
		forward_configuration[i].isOutputFormatted =
		    false;  // set to true if output is a different buffer, so it
		            // can have zeropadding/C2R automatically removed
		forward_configuration[i].outputBuffer     = buffer;
		forward_configuration[i].bufferSize       = &bufferSize;
		forward_configuration[i].inputBufferSize  = &bufferSize;
		forward_configuration[i].outputBufferSize = &bufferSize;
		// Now we will create a similar configuration for inverse FFT and
		// change inverse parameter to true.
		inverse_configuration[i] = forward_configuration[i];
		inverse_configuration[i].inputBuffer =
		    buffer;  // If you continue working with previous data, select
		             // the FFT buffer as initial
		inverse_configuration[i].outputBuffer = buffer;
		inverse_configuration[i].inverse      = true;

		// Initialize each app.
		app_forward[i].initializeVulkanFFT(forward_configuration[i]);
		app_inverse[i].initializeVulkanFFT(inverse_configuration[i]);
	}
	fftRPNode.customDraw =
	    [&fftRPNode, &fftBufferNode, &app_forward, &app_inverse](
	        RenderGraph::Graph *graph, Renderer *renderer, uint32_t i) {
		    // Initialize applications. This function loads shaders, creates
		    // pipeline and configures FFT based on configuration file. No
		    // buffer allocations inside VkFFT library.
		    // Submit FFT+iFFT
		    uint32_t renderPassIdx = graph->renderPassNodeMap[fftRPNode.name];
		    auto &   pass          = renderer->passes[renderPassIdx];
		    auto     cmd           = pass.beginSubCommandBuffer(i);
		    vk::BufferMemoryBarrier barrier;
		    barrier.setSrcQueueFamilyIndex(VK_QUEUE_FAMILY_IGNORED)
		        .setDstQueueFamilyIndex(VK_QUEUE_FAMILY_IGNORED)
		        .setBuffer(fftBufferNode.bufferRefs[i].vkbuffer)
		        .setOffset(0)
		        .setSize(fftBufferNode.size);
		    cmd.pipelineBarrier(vk::PipelineStageFlagBits::eAllCommands,
		                        vk::PipelineStageFlagBits::eAllCommands,
		                        {},
		                        {},
		                        barrier,
		                        {});
		    app_forward[i].VkFFTAppend(cmd);
			  //app_inverse[i].VkFFTAppend(cmd);
		    cmd.pipelineBarrier(vk::PipelineStageFlagBits::eAllCommands,
		                        vk::PipelineStageFlagBits::eAllCommands,
		                        {},
		                        {},
		                        barrier,
		                        {});
		    cmd.end();
	    };

	app.gui_callbacks.push_back(
	    {[]() {
		     ImGui::DragFloat("Wavelength (nm)", &holo_settings.wavelength);
		     ImGui::DragFloat("Distance (m)", &holo_settings.ap_distance);
		     return false;
	     },
	     GuiCallbackType::PROPERTIES});
	app.update_callbacks.push_back(
	    [](RenderGraph::Graph & graph, Renderer &renderer, uint32_t i, float) {
		    BufferMapper mapper(renderer.ctx.dev,
		        graph.getBufferNode("present_settings").buffers[0]);
		    memcpy(mapper.data, &holo_settings, sizeof(holo_settings));
	    });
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
