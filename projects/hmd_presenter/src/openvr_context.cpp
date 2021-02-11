#include "openvr_context.h"

// returns VK_FORMAT_UNDEFINED if fmt aint supported
VkFormat is_fmt_supported(vk::Format _fmt) {
	VkFormat fmt = (VkFormat)_fmt;
	switch (fmt) {
	case VK_FORMAT_R8G8B8A8_UNORM:
	case VK_FORMAT_R8G8B8A8_SRGB:
	case VK_FORMAT_B8G8R8A8_UNORM:
	case VK_FORMAT_B8G8R8A8_SRGB:
	case VK_FORMAT_R32G32B32A32_SFLOAT:
	case VK_FORMAT_R32G32B32_SFLOAT:
	case VK_FORMAT_R16G16B16A16_SFLOAT:
	case VK_FORMAT_A2R10G10B10_UINT_PACK32:
    return fmt;

	default:
    return VK_FORMAT_UNDEFINED;
	}
}

OpenVRContext::~OpenVRContext() {
  this->shutdown();
}

#if !defined(_WIN32)
# define sprintf_s(buf, ...) snprintf((buf), sizeof(buf), __VA_ARGS__)
#endif

bool OpenVRContext::init() {
  // General vr system init, loads VR API if installed
  vr::EVRInitError eError = vr::VRInitError_None;
  pHmd = vr::VR_Init(&eError, vr::VRApplication_Utility);
  if (eError != vr::VRInitError_None) {
    pHmd = nullptr;
    char buf[1024];
    sprintf_s(buf, "Unable to init VR runtime: %s", vr::VR_GetVRInitErrorAsEnglishDescription(eError));
    fprintf(stderr, "%s\n", buf);
    return false;
  }

  pRenderModels = (vr::IVRRenderModels*)vr::VR_GetGenericInterface(vr::IVRRenderModels_Version, &eError);
  if (!pRenderModels) {
    vr::VR_Shutdown();
    pHmd = nullptr;

    char buf[1024];
    sprintf_s(buf, "Unable to init VR runtime: %s", vr::VR_GetVRInitErrorAsEnglishDescription(eError));
    fprintf(stderr, "%s\n", buf);
    return false;
  }

  if (!vr::VRCompositor()) {
    shutdown();
    fprintf(stderr, "Compositor not available!\n");
    return false;
  }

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

void OpenVRContext::present(Renderer& renderer, uint32_t idx) const {
	vr::VRTextureBounds_t bounds;
  bounds.uMin = 0.0f;
  bounds.uMax = 1.0f;
  bounds.vMin = 0.0f;
  bounds.vMax = 1.0f;

  VkImage  pImg = renderer.ctx.swapchain.images[idx];
  VkFormat fmt  = is_fmt_supported(renderer.ctx.swapchain.getFormat().format);
  if (fmt == VK_FORMAT_UNDEFINED) {
	  fprintf(stderr, "Invalid swapchain format for vr-present!\n");
    return;
  }

  vr::VRVulkanTextureData_t vulkanData;
  vulkanData.m_nImage            = (uint64_t)pImg;
  vulkanData.m_pDevice           = (VkDevice_T *)renderer.ctx.dev;
  vulkanData.m_pPhysicalDevice   = (VkPhysicalDevice_T *)renderer.ctx.physicalDevice;
  vulkanData.m_pInstance         = (VkInstance_T *)renderer.ctx.instance;
  vulkanData.m_pQueue            = (VkQueue_T *)renderer.ctx.graphicsQueue;
  vulkanData.m_nQueueFamilyIndex = renderer.ctx.queueFamily;
  vulkanData.m_nWidth            = renderer.ctx.swapchain.width;
  vulkanData.m_nHeight           = renderer.ctx.swapchain.height;
  vulkanData.m_nFormat           = (uint32_t)renderer.ctx.swapchain.getFormat().format;
  vulkanData.m_nSampleCount      = 1ui32;

  vr::Texture_t tex;
  tex.eType       = vr::TextureType_Vulkan;
  tex.eColorSpace = vr::ColorSpace_Auto;
  tex.handle      = &vulkanData;

  vr::EVRCompositorError err = vr::EVRCompositorError::VRCompositorError_None;
  err = vr::VRCompositor()->Submit(vr::Eye_Left, &tex, &bounds);
  err = vr::VRCompositor()->Submit(vr::Eye_Right, &tex, &bounds);
  // todo err check useful?
}

std::string OpenVRContext::getTrackedDeviceProp(vr::TrackedDeviceIndex_t dev, vr::TrackedDeviceProperty prop, vr::TrackedPropertyError* pErrorOut) {
  if (!pHmd) {
    fprintf(stderr, "No device available/initialized\n");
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
