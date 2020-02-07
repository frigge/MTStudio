#include "rendergraph.h"

#define IM_VEC2_CLASS_EXTRA    \
	ImVec2(const glm::vec2 &f) \
	{                          \
		x = f.x;               \
		y = f.y;               \
	}                          \
	operator glm::vec2() const { return glm::vec2(x, y); }

#include "imgui.h"

#include <string>
#include <GLFW/glfw3.h>

#ifndef PI
#define PI 3.14159265358979323846f
#endif

struct Camera
{
	glm::mat4 model{1};
	glm::vec3 vel{0};
	float     fov{45.f};
};

struct MouseState {
	glm::vec2 pos;
	bool pressed{false};
	bool captured{false};
	bool moved;
};

struct KeyState {
	bool pressed[GLFW_KEY_LAST + 1];
};

struct InputState {
	MouseState mouse;
	KeyState keyboard;
};

struct GuiCallback
{
	std::function<bool()> cb;
	enum CallbackType {
		VIEWPORT,
		PROPERTIES,
		CUSTOM
	} type;
};

struct App
{
	std::vector<
	    std::function<void(RenderGraph::Graph &, Renderer &, uint32_t, float)>>
	                         update_callbacks;
	std::vector<GuiCallback> gui_callbacks;

	ImGuiID dockspace_id;

	bool initialized{false};

	InputState state;
	Camera     cam;
};

extern App app;

void downloadImage(const Renderer &renderer,
                   Image &         img,
                   void *          dst,
                   size_t          size);

void loadScene(RenderGraph::Graph &       graph,
               Renderer &                 renderer,
               RenderGraph::PipelineNode *pipelineNode,
               const std::string &        scene);

void updateCameraBuffer(RenderGraph::Graph &graph,
                        Renderer &          renderer,
                        const char *        mvpBufferNodeName,
                        const Camera &      cam,
                        uint32_t            idx);
