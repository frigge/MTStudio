#include "glm_include.h"

#include "scene_config.h"
#include "scene_config_parser.h"

#include "hmd_presenter.h"
#include "debug_helper.h"

std::unique_ptr<OpenVRContext> g_openVRContext = std::make_unique<OpenVRContext>();


void parse_options(SceneConfig const& cfg)
{
  for (auto node : cfg.nodes) {
		if (node.type_string == "HmdPresenter") {
		  for (auto &kv : node.settings) {
			  kv.value_parser.str = kv.value;
			  if (kv.key == "image_path") {
				  g_openVRContext->settings.imagePath = kv.value;
			  } else if (kv.key == "use_swapchain_image") {
				  g_openVRContext->settings.useSwapchainImage = cfg::parse_bool(
					  cfg::parse_next_token(kv.value_parser).str);
			  }
		  }
		} else if (node.type_string == "MultiViewport") {
			for (auto& kv : node.settings) { kv.value_parser.str = kv.value;
			if (kv.key == "gbuffer_path") {
					g_openVRContext->settings.gbufferPath = kv.value;
				}
			}
		}
  }
}


inline bool init_context()
{
	if (g_openVRContext && !g_openVRContext->isOpen()) {
		bool b = g_openVRContext->init();
		if (b) dbout("OpenVR context successfully established\n");
		return b;
	}
	return g_openVRContext && g_openVRContext->isOpen();
}


extern "C" {

bool get_instance_extensions(Array<String> &instanceExtensionsOut, vk::PhysicalDeviceFeatures& deviceFeaturesOut)
{
	if (!init_context()) return false;

	// get instance extensions into space separated char array
	uint32_t len =
	    vr::VRCompositor()->GetVulkanInstanceExtensionsRequired(nullptr, 0ui32);
	String str;
	str.resize(len);
	vr::VRCompositor()->GetVulkanInstanceExtensionsRequired(str.begin(), len);

	// explode at spaces and store in instanceExtensionsOut
	String curExtStr;
	for (uint32_t i = 0; i < len; i++) {
		if (str[i] == ' ') {
			instanceExtensionsOut.add(curExtStr);
			curExtStr.clear();
		} else {
			curExtStr.add(str[i]);
		}
	}
	if (!curExtStr.empty()) { instanceExtensionsOut.add(curExtStr); }

	return true;
}

bool get_device_extensions(vk::PhysicalDevice physicalDevice,
                           Array<String> &    deviceExtensionsOut)
{
	if (!init_context()) return false;

	// get device extensions into space separated char array
	uint32_t len = vr::VRCompositor()->GetVulkanDeviceExtensionsRequired(
	    (VkPhysicalDevice_T *)physicalDevice, nullptr, 0ui32);
	String str;
	str.resize(len);
	vr::VRCompositor()->GetVulkanDeviceExtensionsRequired(
	    (VkPhysicalDevice_T *)physicalDevice, str.begin(), len);

	// explode at spaces and store in deviceExtensionsOutString curExtStr;
	String curExtStr;
	for (uint32_t i = 0; i < len; i++) {
		if (str[i] == ' ') {
			deviceExtensionsOut.add(curExtStr);
			curExtStr.clear();
		} else {
			curExtStr.add(str[i]);
		}
	}
	if (!curExtStr.empty()) { deviceExtensionsOut.add(curExtStr); }

	return true;
}

void init(App &               app,
          GLFWwindow *        window,
          RenderGraph::Graph &graph,
          Renderer &          renderer,
          const SceneConfig & cfg)
{
	if (!init_context()) return;

	// parse options and check for sanity
  parse_options(cfg);
	if (!graph.imageNodeMap.contains(g_openVRContext->settings.imagePath)) { 
		fprintf(stderr,
		        "ERROR: ImageNode '%s' for HmdPresenter not found!\n",
		        g_openVRContext->settings.imagePath.begin());
		throw std::runtime_error("HmdPresenter got no image to present!");
	}

	g_openVRContext->setup(app, graph);

	//printf("HMD resolution: %dx%d\n", g_openVRContext->renderWidth, g_openVRContext->renderHeight);
}


void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
	if (g_openVRContext) g_openVRContext->update(app, graph, idx);
}

void present(App &               app,
             RenderGraph::Graph &graph,
             Renderer &          renderer,
             uint32_t            idx)
{
	if (g_openVRContext) g_openVRContext->present(graph, renderer, idx);
}


void getLookDirection(glm::vec4 &lookDirOut)
{
	if (g_openVRContext) lookDirOut = g_openVRContext->curLookDirection;
}
void getPositionLeftEye(glm::vec4 &positionOut)
{
	if (g_openVRContext) positionOut = g_openVRContext->curLeftEyePos;
}
void getPositionRightEye(glm::vec4 &positionOut)
{
	if (g_openVRContext) positionOut = g_openVRContext->curLookDirection;
}
void getHmdPosition(glm::vec4 &positionOut)
{
	if (g_openVRContext) positionOut = g_openVRContext->curLookDirection;
}


}
