#include "openvr_context.h"
#include "debug_helper.h"
#include "buffer.h"

#include <cassert>

inline Camera &get_current_cam(App &app)
{
	return app.cameras[app.scenes.sub(app.active_scene).camIdx];
}

inline glm::mat4 get_view_matrix(App &app)
{
	Scene &   scene  = app.scenes.sub(app.active_scene);
	Camera &  camera = app.cameras[scene.camIdx];
	SceObject &camObject = scene.objects[camera.objIdx];
	return glm::inverse(scene.transformations[camObject.transformationIdx]);
}

// returns VK_FORMAT_UNDEFINED if fmt aint supported
inline VkFormat is_fmt_supported(vk::Format _fmt)
{
	VkFormat fmt = (VkFormat)_fmt;
	switch (fmt) {
	case VK_FORMAT_R8G8B8A8_UNORM:
	case VK_FORMAT_R8G8B8A8_SRGB:
	case VK_FORMAT_B8G8R8A8_UNORM:
	case VK_FORMAT_B8G8R8A8_SRGB:
	case VK_FORMAT_R32G32B32A32_SFLOAT:
	case VK_FORMAT_R32G32B32_SFLOAT:
	case VK_FORMAT_R16G16B16A16_SFLOAT:
	case VK_FORMAT_A2R10G10B10_UINT_PACK32: return fmt;

	default: return VK_FORMAT_UNDEFINED;
	}
}

glm::mat4 ovr_to_glm_matrix(vr::HmdMatrix44_t const& mat) {
	glm::mat4 m;
	m[0] = {mat.m[0][0], mat.m[0][1], mat.m[0][2], mat.m[0][3]};
	m[1] = {mat.m[1][0], mat.m[1][1], mat.m[1][2], mat.m[1][3]};
	m[2] = {mat.m[2][0], mat.m[2][1], mat.m[2][2], mat.m[2][3]};
	m[3] = {mat.m[3][0], mat.m[3][1], mat.m[3][2], mat.m[3][3]};
	return glm::transpose(m);
}

glm::mat4 ovr_to_glm_matrix(vr::HmdMatrix34_t const& mat) {
	glm::mat4 m;
	m[0] = {mat.m[0][0], mat.m[0][1], mat.m[0][2], mat.m[0][3]};
	m[1] = {mat.m[1][0], mat.m[1][1], mat.m[1][2], mat.m[1][3]};
	m[2] = {mat.m[2][0], mat.m[2][1], mat.m[2][2], mat.m[2][3]};
	m[3] = {.0f, .0f, .0f, 1.f};
	return glm::transpose(m);
}

glm::mat4 get_projection_matrix(vr::IVRSystem *pHmd, vr::Hmd_Eye eye, float near, float far)
{
	vr::HmdMatrix44_t const mat = pHmd->GetProjectionMatrix(eye, near, far);
	glm::mat4 m = ovr_to_glm_matrix(mat);
	m[1][1] *= -1.f;
	return m;
}

glm::mat4 get_eye_pos_matrix(vr::IVRSystem *pHmd, vr::Hmd_Eye eye)
{
	vr::HmdMatrix34_t const mat = pHmd->GetEyeToHeadTransform(eye);
	glm::mat4 m = ovr_to_glm_matrix(mat);
	return glm::inverse(m);
}

OpenVRContext::~OpenVRContext() {
  this->shutdown();
}

bool OpenVRContext::init() {
  // General vr system init, loads VR API if installed
  vr::EVRInitError eError = vr::VRInitError_None;
  pHmd = vr::VR_Init(&eError, vr::VRApplication_Scene);
  if (eError != vr::VRInitError_None) {
	  pHmd = nullptr;
	  fprintf(stderr,
		      "ERROR: Unable to init VR runtime: %s\n",
		      vr::VR_GetVRInitErrorAsEnglishDescription(eError));
	  return false;
  }

  pRenderModels = (vr::IVRRenderModels*)vr::VR_GetGenericInterface(vr::IVRRenderModels_Version, &eError);
  if (!pRenderModels) {
	  vr::VR_Shutdown();
	  pHmd = nullptr;

	  fprintf(stderr,
		      "ERROR: Unable to init VR runtime: %s\n",
		      vr::VR_GetVRInitErrorAsEnglishDescription(eError));
	  return false;
  }

  if (!vr::VRCompositor()) {
    shutdown();
    fprintf(stderr, "ERROR: Compositor not available!\n");
    return false;
  }

  pHmd->GetRecommendedRenderTargetSize(&renderWidth, &renderHeight); 

  return true;
}

bool OpenVRContext::setup(App &app, RenderGraph::Graph &graph)
{
	// fetch render matrices (eye pos and projection)
	Camera const &cam              = get_current_cam(app);
	renderMatrices.projectionLeft  = get_projection_matrix(pHmd, vr::Eye_Left, cam.near, cam.far);
	renderMatrices.projectionRight = get_projection_matrix(pHmd, vr::Eye_Right, cam.near, cam.far);
	renderMatrices.eyePosLeft      = get_eye_pos_matrix(pHmd, vr::Eye_Left);
	renderMatrices.eyePosRight     = get_eye_pos_matrix(pHmd, vr::Eye_Right);

	glm::vec4 forward{0.0f, 0.0f, -1.0f, 0.0f};
	glm::vec4 leftForward  = renderMatrices.eyePosLeft * forward;
	glm::vec4 rightForward = renderMatrices.eyePosRight * forward;
	fprintf(stdout,
	        "LEFT_EYE_MATRIX: %s\nRIGHT_EYE_MATRIX: %s\n",
	        mat_str(renderMatrices.eyePosLeft).c_str(),
	        mat_str(renderMatrices.eyePosRight).c_str());
	fprintf(stdout,
	        "LEFT_FORWARD: %s\nRIGHT_FORWARD: %s\n",
	        vec_str(leftForward).c_str(),
	        vec_str(rightForward).c_str());

	// force gbuffer res to recommended from openvr
	//TODO: module communication
	RenderGraph::RenderPassNode &gbufferPass =
	    graph.renderPassNodes[graph.renderPassNodeMap["gbuffer/gbuffer"]];
	gbufferPass.inherit_swapchain_resolution = false;
	gbufferPass.width                        = renderWidth * 2ui32;
	gbufferPass.height                       = renderHeight;

	// find buffer to upload the matices to
	String matDataPath = (settings.gbufferPath + "/viewports").build();
	if (graph.bufferNodeMap.contains(matDataPath)) {
		pMatDataNode = &graph.getBufferNode(matDataPath);
	} else {
		fprintf(stderr, "ERROR: '%s' not found!\n", matDataPath.begin());
		return false;
	}

	// TODO whole controller thingie
	// if (graph.bufferNodeMap.contains("hmd_controller_vb")) {
	//	pControllerVertBuffer = &graph.getBufferNode("hmd_controller_vb");
	//} else {
	//  dbout("WARNING: No 'hmd_controller_vb' buffer node found. Controller
	//  rendering won't be possible!\n");
	//}

	return true;
}

void OpenVRContext::update(App &app, RenderGraph::Graph &graph, uint32_t idx)
{
	assert(isOpen());

	vr::VREvent_t event;
	while (pHmd->PollNextEvent(&event, sizeof(event))) {
		switch (event.eventType) {
		case vr::VREvent_TrackedDeviceActivated:
			setupTrackedDevice(event.trackedDeviceIndex);
			printf("INFO: Device %u attached.\n", event.trackedDeviceIndex);
			break;

		case vr::VREvent_TrackedDeviceDeactivated:
			printf("INFO: Device %u detached.\n", event.trackedDeviceIndex);
			break;

		case vr::VREvent_TrackedDeviceUpdated:
			printf("INFO: Device %u updated.\n", event.trackedDeviceIndex);
		}
	}

	// steamvr controller states
	for (vr::TrackedDeviceIndex_t unDevice = 0;
	     unDevice < vr::k_unMaxTrackedDeviceCount;
	     ++unDevice) {
		vr::VRControllerState_t state;
		if (pHmd->GetControllerState(unDevice, &state, sizeof(state))) {
			showTrackedDevice[unDevice] = state.ulButtonPressed == 0;
		}
	}

	if (pControllerVertBuffer && pHmd->IsInputAvailable()) {
		updateControllerAxes(graph);
	}

	updateTrackedPoses();

	// upload render matrices
	if (pMatDataNode) {
		glm::mat4 const scene2hmd =
		    renderMatrices.hmdPose * get_view_matrix(app);
		glm::mat4 const mats[4] = {renderMatrices.eyePosLeft * scene2hmd,
		                           renderMatrices.projectionLeft,
		                           renderMatrices.eyePosRight * scene2hmd,
		                           renderMatrices.projectionRight};

		BufferMapper matDataMapped(pMatDataNode->buffers[idx]);
		std::memcpy((uint32_t *)matDataMapped.data + 4, &mats, sizeof(mats));
	}
}

bool OpenVRContext::present(RenderGraph::Graph &graph,
                            Renderer &          renderer,
                            uint32_t            idx) const
{
	vr::EVRCompositorError lerr =
	                           vr::EVRCompositorError::VRCompositorError_None,
	                       rerr =
	                           vr::EVRCompositorError::VRCompositorError_None;

	static vr::VRTextureBounds_t bounds;
	bounds.uMin = 0.0f;
	bounds.uMax = 0.5f;
	bounds.vMin = 0.0f;
	bounds.vMax = 1.0f;

	// query information of image to be presented
	Image const &outputImage =
	    graph.imageStore[graph.getImageNode(settings.imagePath).idx[idx]];
	VkImage pImg = (settings.useSwapchainImage) ? renderer.ctx.swapchain.images[idx] : outputImage.image;
	glm::ivec2 res =
	    (settings.useSwapchainImage)
	        ? glm::ivec2(renderer.ctx.swapchain.width, renderer.ctx.swapchain.height)
	        : glm::ivec2(outputImage.width, outputImage.height);

	// check if the hmd does support the format
	VkFormat fmt = is_fmt_supported(
	    (settings.useSwapchainImage) ? renderer.ctx.swapchain.getFormat().format
	                                 : outputImage.format);
	if (fmt == VK_FORMAT_UNDEFINED) {
		fprintf(stderr, "ERROR: Invalid swapchain format for vr-present!\n");
		return false;
	}

	vr::VRVulkanTextureData_t vd;
	vd.m_nImage            = (uint64_t)pImg;
	vd.m_pDevice           = (VkDevice_T *)renderer.ctx.dev;
	vd.m_pPhysicalDevice   = (VkPhysicalDevice_T *)renderer.ctx.physicalDevice;
	vd.m_pInstance         = (VkInstance_T *)renderer.ctx.instance;
	vd.m_pQueue            = (VkQueue_T *)renderer.ctx.graphicsQueue;
	vd.m_nQueueFamilyIndex = renderer.ctx.queueFamily;
	vd.m_nWidth            = res.x;
	vd.m_nHeight           = res.y;
	vd.m_nFormat           = (uint32_t)fmt;
	vd.m_nSampleCount      = 1ui32;  //TODO

	vr::Texture_t tex;
	tex.eType       = vr::TextureType_Vulkan;
	tex.eColorSpace = vr::ColorSpace_Auto;
	tex.handle      = &vd;

	lerr = vr::VRCompositor()->Submit(vr::Eye_Left, &tex, &bounds);

	bounds.uMin = 0.5f;
	bounds.uMax = 1.0f;
	rerr        = vr::VRCompositor()->Submit(vr::Eye_Right, &tex, &bounds);

	return lerr != vr::EVRCompositorError::VRCompositorError_None &&
	       rerr != vr::EVRCompositorError::VRCompositorError_None;
}

void OpenVRContext::shutdown() {
  if (pHmd) {
    vr::VR_Shutdown();
    pHmd = nullptr;
    pRenderModels = nullptr;
  }
}

bool OpenVRContext::reopen(App &app, RenderGraph::Graph &graph)
{
	shutdown();
	if (!init()) return false;
	setup(app, graph);
	return true;
}

bool OpenVRContext::isOpen() const {
  return !!pHmd;
}

String OpenVRContext::getTrackedDeviceProp(vr::TrackedDeviceIndex_t dev, vr::TrackedDeviceProperty prop, vr::TrackedPropertyError* pErrorOut) {
  if (!pHmd) {
    fprintf(stderr, "ERROR: No device available/initialized\n");
    if (pErrorOut) *pErrorOut = vr::ETrackedPropertyError::TrackedProp_InvalidDevice;
    return "";
  }

  // first acquire length of property string..
  uint32_t len = pHmd->GetStringTrackedDeviceProperty(dev, prop, nullptr, 0, pErrorOut);
  if (len == 0) return "";

  //.. and now the actual property value
  String val;
  val.resize(len);
  (void)pHmd->GetStringTrackedDeviceProperty(dev, prop, val.begin(), len, pErrorOut);
  return val;
}

bool OpenVRContext::isPossible() {
  return vr::VR_IsHmdPresent() && vr::VR_IsRuntimeInstalled();
}

void OpenVRContext::setupTrackedDevice(vr::TrackedDeviceIndex_t devIndex)
{  // TODO
}

void OpenVRContext::updateControllerAxes(RenderGraph::Graph& graph)
{
  std::vector<float> vertData;

  trackedControllerCount = 0;

  for (vr::TrackedDeviceIndex_t unTrackedDevice =
	       vr::k_unTrackedDeviceIndex_Hmd + 1;
	   unTrackedDevice < vr::k_unMaxTrackedDeviceCount;
	   ++unTrackedDevice) {
	  // only connected controller
	  if (!pHmd->IsTrackedDeviceConnected(unTrackedDevice) ||
		  !pHmd->GetTrackedDeviceClass(unTrackedDevice) !=
		      vr::TrackedDeviceClass_Controller) {
		  continue;
	  }

	  trackedControllerCount++;

	  if (!trackedDevicePoses[unTrackedDevice].bPoseIsValid) continue;

	  //TODO
  }

  //TODO controllerVertDataBuffer update
}

void OpenVRContext::updateTrackedPoses()
{
	vr::VRCompositor()->WaitGetPoses(
	    trackedDevicePoses, vr::k_unMaxTrackedDeviceCount, nullptr, 0ui32);

	validPoseCount = 0;
	poseClasses.clear();

	for (int nDevice = 0; nDevice < vr::k_unMaxTrackedDeviceCount; ++nDevice) {
		if (trackedDevicePoses[nDevice].bPoseIsValid) {
			validPoseCount++;

			mat4DevicePoses[nDevice] = ovr_to_glm_matrix(
			    trackedDevicePoses[nDevice].mDeviceToAbsoluteTracking);

			if (deviceClasses[nDevice] == 0) {
				switch (pHmd->GetTrackedDeviceClass(nDevice)) {
				case vr::TrackedDeviceClass_Controller:
					deviceClasses[nDevice] = 'C';
					break;
				case vr::TrackedDeviceClass_HMD:
					deviceClasses[nDevice] = 'H';
					break;
				case vr::TrackedDeviceClass_Invalid:
					deviceClasses[nDevice] = 'I';
					break;
				case vr::TrackedDeviceClass_GenericTracker:
					deviceClasses[nDevice] = 'G';
					break;
				case vr::TrackedDeviceClass_TrackingReference:
					deviceClasses[nDevice] = 'T';
					break;
				default: deviceClasses[nDevice] = '?'; break;
				}
			}
			poseClasses += deviceClasses[nDevice];
		}
	}

	// store the hmd pose matrix extra
	if (trackedDevicePoses[vr::k_unTrackedDeviceIndex_Hmd].bPoseIsValid) {
		renderMatrices.hmdPose =
		    glm::inverse(mat4DevicePoses[vr::k_unTrackedDeviceIndex_Hmd]);
	}
}
