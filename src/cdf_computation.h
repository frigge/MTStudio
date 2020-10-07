#pragma once

void copy_image(vk::CommandBuffer cmd,
                vk::Image &       src,
                vk::Image &       dst,
                uint32_t          width,
                uint32_t          height,
                vk::ImageLayout   oldlayout,
                vk::ImageLayout   newLayout = vk::ImageLayout::eUndefined);

void compute_cdf_2d(RenderGraph::Graph &    graph,
                    Renderer &              renderer,
                    RenderGraph::ImageNode &srcImageNode,
                    RenderGraph::ImageNode &dstImageNode,
                    RenderGraph::ImageNode &tmpImageNode,
                    const char *            cdf_module_path);

void enable_cdf_computation(RenderGraph::Graph &graph,
                            Renderer &          renderer,
                            const char *        cdf_module_path,
                            bool                enable);
