#include "glm_include.h"
#include "rendergraph.h"

#include "scene_config.h"
#include "scene_config_parser.h"

#include "hmd_presenter.h"
#include "openvr_presenter.h"

OpenVRContext* g_openVRContext = nullptr;

inline bool init()
{
	if (!g_openVRContext) g_openVRContext = new OpenVRContext();
	bool b = g_openVRContext->init();
#if defined(DEBUG)
	if (b) printf("OpenVR context successfully established\n");
#endif
	return b;
}


extern "C" {

bool get_instance_extensions(Array<String> &instanceExtensionsOut)
{
	if (!init()) return false;

	// get instance extensions into space separated char array
	uint32_t len =
	    vr::VRCompositor()->GetVulkanInstanceExtensionsRequired(nullptr, 0ui32);
	char *buf = new char[len];
	buf[0]    = '\0';
	vr::VRCompositor()->GetVulkanInstanceExtensionsRequired(buf, len);

	// explode at spaces and store in instanceExtensionsOut
	String curExtStr;
	for (uint32_t i = 0; i < len && buf[i] != '\0'; i++) {
		if (buf[i] == ' ') {
			instanceExtensionsOut.add(String());
			instanceExtensionsOut.last() = std::move(curExtStr);
			curExtStr.clear();
		} else {
			curExtStr.add(buf[i]);
		}
	}
	if (!curExtStr.empty()) {
		instanceExtensionsOut.add(String());
		instanceExtensionsOut.last() = std::move(curExtStr);
	}

	delete[] buf;

	return true;
}

bool get_device_extensions(VkPhysicalDevice physicalDevice, Array<String>& deviceExtensionsOut)
{
	if (!init()) return false;

	// get device extensions into space separated char array
	uint32_t len = vr::VRCompositor()->GetVulkanDeviceExtensionsRequired(
	    (VkPhysicalDevice_T *)physicalDevice, nullptr, 0ui32);
	char *buf = new char[len];
	buf[0]    = '\0';
	vr::VRCompositor()->GetVulkanDeviceExtensionsRequired(
	    (VkPhysicalDevice_T *)physicalDevice, buf, len);

	// explode at spaces and store in deviceExtensionsOutString curExtStr;
	String curExtStr;
	for (uint32_t i = 0; i < len && buf[i] != '\0'; i++) {
		if (buf[i] == ' ') {
			deviceExtensionsOut.add(curExtStr);
			curExtStr.clear();
		} else {
			curExtStr.add(buf[i]);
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
	init();
}


void update(App &               app,
            RenderGraph::Graph &graph,
            Renderer &          renderer,
            uint32_t            idx,
            float               delta)
{
}

void hmd_present(App &               app,
                 RenderGraph::Graph &graph,
                 Renderer &          renderer,
                 uint32_t            idx,
                 float               delta)
{
	if (!g_openVRContext || !g_openVRContext->isOpen())
		return;
	//else if (graph.queues.size() < 3)
	//	return;

	OpenVRPresenter::present(*g_openVRContext, graph, renderer, idx);
}

}
