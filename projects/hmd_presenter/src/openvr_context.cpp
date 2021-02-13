#include "openvr_context.h"


OpenVRContext::~OpenVRContext() {
  this->shutdown();
}

#if !defined(_WIN32)
# define sprintf_s(buf, ...) snprintf((buf), sizeof(buf), __VA_ARGS__)
#endif

bool OpenVRContext::init() {
  // General vr system init, loads VR API if installed
  vr::EVRInitError eError = vr::VRInitError_None;
  pHmd = vr::VR_Init(&eError, vr::VRApplication_Scene);
  if (eError != vr::VRInitError_None) {
    pHmd = nullptr;
    char buf[1024];
    sprintf_s(buf, "ERROR: Unable to init VR runtime: %s", vr::VR_GetVRInitErrorAsEnglishDescription(eError));
    fprintf(stderr, "%s\n", buf);
    return false;
  }

  pRenderModels = (vr::IVRRenderModels*)vr::VR_GetGenericInterface(vr::IVRRenderModels_Version, &eError);
  if (!pRenderModels) {
    vr::VR_Shutdown();
    pHmd = nullptr;

    char buf[1024];
    sprintf_s(buf, "ERROR: Unable to init VR runtime: %s", vr::VR_GetVRInitErrorAsEnglishDescription(eError));
    fprintf(stderr, "%s\n", buf);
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

std::string OpenVRContext::getTrackedDeviceProp(vr::TrackedDeviceIndex_t dev, vr::TrackedDeviceProperty prop, vr::TrackedPropertyError* pErrorOut) {
  if (!pHmd) {
    fprintf(stderr, "ERROR: No device available/initialized\n");
    if (pErrorOut) *pErrorOut = vr::ETrackedPropertyError::TrackedProp_InvalidDevice;
    return "";
  }

  // first acquire length of property string..
  uint32_t len = pHmd->GetStringTrackedDeviceProperty(dev, prop, nullptr, 0, pErrorOut);
  if (len == 0) return "";

  //.. and now the actual property value
  char* buf = new char[len];
  (void)pHmd->GetStringTrackedDeviceProperty(dev, prop, buf, len, pErrorOut);
  std::string val = buf;
  delete[] buf;
  return val;
}

bool OpenVRContext::isPossible() {
  return vr::VR_IsHmdPresent() && vr::VR_IsRuntimeInstalled();
}
