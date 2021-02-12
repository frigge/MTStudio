#include "openvr_presenter.h"

// returns VK_FORMAT_UNDEFINED if fmt aint supported
VkFormat is_fmt_supported(vk::Format _fmt)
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

bool OpenVRPresenter::present(OpenVRContext const &pVRContext,
                              RenderGraph::Graph & graph,
                              Renderer &           renderer,
                              uint32_t             idx)
{
	if (!pVRContext.isOpen()) return false;

	vr::VRTextureBounds_t bounds;
	bounds.uMin = 0.0f;
	bounds.uMax = 1.0f;
	bounds.vMin = 0.0f;
	bounds.vMax = 1.0f;

	VkImage  pImg = renderer.ctx.swapchain.images[idx];
	VkFormat fmt  = is_fmt_supported(renderer.ctx.swapchain.getFormat().format);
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
	vd.m_nWidth            = renderer.ctx.swapchain.width;
	vd.m_nHeight           = renderer.ctx.swapchain.height;
	vd.m_nFormat           = (uint32_t)fmt;
	vd.m_nSampleCount      = 1ui32;  // todo

	vr::Texture_t tex;
	tex.eType       = vr::TextureType_Vulkan;
	tex.eColorSpace = vr::ColorSpace_Auto;  // maybe a todo(?): would mean a
	                                        // dive into color spaces
	tex.handle = &vd;

	vr::EVRCompositorError lerr =
	                           vr::EVRCompositorError::VRCompositorError_None,
	                       rerr =
	                           vr::EVRCompositorError::VRCompositorError_None;

	lerr = vr::VRCompositor()->Submit(vr::Eye_Left, &tex, &bounds);
	rerr = vr::VRCompositor()->Submit(vr::Eye_Right, &tex, &bounds);

	return lerr != vr::EVRCompositorError::VRCompositorError_None &&
	       rerr != vr::EVRCompositorError::VRCompositorError_None;
}
