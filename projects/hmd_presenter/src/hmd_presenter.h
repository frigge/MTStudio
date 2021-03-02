#pragma once

#include <memory>

#include "openvr_context.h"

extern std::unique_ptr<OpenVRContext> g_openVRContext;


extern "C" {

bool MT_DLL_EXPORT
get_instance_extensions(Array<String> &             instanceExtensionsOut,
                        vk::PhysicalDeviceFeatures &deviceFeaturesOut);

bool MT_DLL_EXPORT get_device_extensions(vk::PhysicalDevice physicalDevice,
                                         Array<String> &deviceExtensionsOut);

void MT_DLL_EXPORT init(App &               app,
                        GLFWwindow *        window,
                        RenderGraph::Graph &graph,
                        Renderer &          renderer,
                        const SceneConfig & cfg);

void MT_DLL_EXPORT update(App &               app,
                          RenderGraph::Graph &graph,
                          Renderer &          renderer,
                          uint32_t            idx,
                          float               delta);

void MT_DLL_EXPORT hmd_present(App &               app,
                               RenderGraph::Graph &graph,
                               Renderer &          renderer,
                               uint32_t            idx,
                               float               delta);
}