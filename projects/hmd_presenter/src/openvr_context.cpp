#include "openvr_context.h"
#include "debug_helper.h"

#include <cassert>

glm::mat4 ovr_to_glm_matrix(vr::HmdMatrix44_t const& mat) {
	glm::mat4 m;
	m[0] = {mat.m[0][0], mat.m[0][1], mat.m[0][2], mat.m[0][3]};
	m[1] = {mat.m[1][0], mat.m[1][1], mat.m[1][2], mat.m[1][3]};
	m[2] = {mat.m[2][0], mat.m[2][1], mat.m[2][2], mat.m[2][3]};
	m[3] = {mat.m[3][0], mat.m[3][1], mat.m[3][2], mat.m[3][3]};
	return m;
}

glm::mat4 ovr_to_glm_matrix(vr::HmdMatrix34_t const& mat) {
	glm::mat4 m;
	m[0] = {mat.m[0][0], mat.m[0][1], mat.m[0][2], mat.m[0][3]};
	m[1] = {mat.m[1][0], mat.m[1][1], mat.m[1][2], mat.m[1][3]};
	m[2] = {mat.m[2][0], mat.m[2][1], mat.m[2][2], mat.m[2][3]};
	m[3] = {.0f, .0f, .0f, 1.f};
	return m;
}

glm::mat4 get_projection_matrix(vr::IVRSystem *pHmd, vr::Hmd_Eye eye)
{
	vr::HmdMatrix44_t const mat = pHmd->GetProjectionMatrix(eye, .1f, 1000.f);
	glm::mat4 m = ovr_to_glm_matrix(mat);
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
	  String str;
    str.format("ERROR: Unable to init VR runtime: %s", vr::VR_GetVRInitErrorAsEnglishDescription(eError));
    fprintf(stderr, "%s\n", str.begin());
    return false;
  }

  pRenderModels = (vr::IVRRenderModels*)vr::VR_GetGenericInterface(vr::IVRRenderModels_Version, &eError);
  if (!pRenderModels) {
    vr::VR_Shutdown();
    pHmd = nullptr;

    String str;
    str.format("ERROR: Unable to init VR runtime: %s", vr::VR_GetVRInitErrorAsEnglishDescription(eError));
    fprintf(stderr, "%s\n", str.begin());
    return false;
  }

  if (!vr::VRCompositor()) {
    shutdown();
    fprintf(stderr, "ERROR: Compositor not available!\n");
    return false;
  }

  pHmd->GetRecommendedRenderTargetSize(&renderWidth, &renderHeight); 

  // fetch render matrices (eye pos and projection)
  renderMatrices.projectionLeft = get_projection_matrix(pHmd, vr::Eye_Left);
  renderMatrices.projectionRight = get_projection_matrix(pHmd, vr::Eye_Right);
  renderMatrices.eyePosLeft = get_eye_pos_matrix(pHmd, vr::Eye_Left);
  renderMatrices.eyePosRight = get_eye_pos_matrix(pHmd, vr::Eye_Right);

  return true;
}

void OpenVRContext::setup(RenderGraph::Graph &graph)
{
	auto &gbufferPass =
	    graph.renderPassNodes[graph.renderPassNodeMap["gbuffer/gbuffer"]];
	gbufferPass.inherit_swapchain_resolution = false;
	gbufferPass.width  = renderWidth * 2ui32;
	gbufferPass.height = renderHeight;

  if (graph.bufferNodeMap.contains("hmd_controller_vb")) {
		pControllerVertBuffer = &graph.getBufferNode("hmd_controller_vb");
  } else {
	  dbout("WARNING: No 'hmd_controller_vb' buffer node found. Controller rendering won't be possible!\n");
  }
}

void OpenVRContext::update(RenderGraph::Graph &graph)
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

	//TODO in sample called after render&present
  updateHmdMatrixPose();
}

void OpenVRContext::shutdown() {
  if (pHmd) {
    vr::VR_Shutdown();
    pHmd = nullptr;
    pRenderModels = nullptr;
  }
}

bool OpenVRContext::reopen() {
  shutdown();
  return init();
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

void OpenVRContext::updateHmdMatrixPose()
{
	vr::VRCompositor()->WaitGetPoses(
	    trackedDevicePoses, vr::k_unMaxTrackedDeviceCount, nullptr, 0ui32);

	int validPoseCount = 0;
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
