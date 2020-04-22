#pragma once

#include "scene_config_parser.h"

class GLFWwindow;
namespace RenderGraph
{
struct Graph;
}
struct Renderer;

namespace pbr
{
struct alignas(32) Material
{
	glm::vec4 color{1};
	float     specularity{.2f};
	float     roughness{.2f};
	float     metalness{0.f};
};
}  // namespace pbr

void copy_image(vk::CommandBuffer cmd,
                vk::Image &       src,
                vk::Image &       dst,
                uint32_t          width,
                uint32_t          height,
                vk::ImageLayout   oldlayout,
                vk::ImageLayout   newLayout = vk::ImageLayout::eUndefined);

void init_no_imgui_output_pass(RenderGraph::Graph &graph, Renderer &renderer);

void material_gui(App &               app,
                  RenderGraph::Graph &graph,
                  Renderer &          renderer,
                  const char *        asset_module_path,
                  const char *        material_module_path);

void create_and_init_materials(RenderGraph::Graph &graph,
                               Renderer &          renderer,
                               const char *        asset_module_path,
                               const char *        material_module_path);

void init_deferred_rendering(App &               app,
                             GLFWwindow *        window,
                             RenderGraph::Graph &graph,
                             Renderer &          renderer,
                             const SceneConfig & cfg);
