#include "openvr_context.h"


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

  return true;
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
