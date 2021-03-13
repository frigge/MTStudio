#pragma once

#include "openvr.h"
#include "str.h"
#include "glm_include.h"
#include "rendergraph.h"
#include "scene_config.h"


struct OpenVRContext
{
public:
	OpenVRContext() = default;
	~OpenVRContext();

	// must call to get a valid context
	bool init();
	bool setup(App &app, RenderGraph::Graph &graph);

	void update(App &app, RenderGraph::Graph &graph, uint32_t idx);
	bool present(RenderGraph::Graph &graph,
	             Renderer &          renderer,
	             uint32_t            idx) const;

	void shutdown();

	bool reopen(App &app, RenderGraph::Graph &graph);

	bool isOpen() const;

	String getTrackedDeviceProp(vr::TrackedDeviceIndex_t  device,
	                            vr::TrackedDeviceProperty prop,
	                            vr::TrackedPropertyError *pErrorOut = nullptr);

	static bool isPossible();

private:
	void setupTrackedDevice(vr::TrackedDeviceIndex_t);
	void updateControllerAxes(RenderGraph::Graph &graph);
	void updateTrackedPoses();

public:
	vr::IVRSystem *      pHmd          = nullptr;
	vr::IVRRenderModels *pRenderModels = nullptr;

	uint32_t renderWidth{0ui32};
	uint32_t renderHeight{0ui32};

	vr::TrackedDevicePose_t trackedDevicePoses[vr::k_unMaxTrackedDeviceCount];
	glm::mat4               mat4DevicePoses[vr::k_unMaxTrackedDeviceCount];
	bool                    showTrackedDevice[vr::k_unMaxTrackedDeviceCount];
	int                     trackedControllerCount{0};
	int                     validPoseCount{0};

	// poses classes we saw for this frame
	std::string poseClasses;
	// for each device a char representing its class
	char deviceClasses[vr::k_unMaxTrackedDeviceCount];

	RenderGraph::BufferNode *pControllerVertBuffer{nullptr};
	RenderGraph::BufferNode *pMatDataNode{nullptr};

	struct
	{
		glm::mat4 projectionLeft;
		glm::mat4 projectionRight;
		glm::mat4 eyePosLeft;
		glm::mat4 eyePosRight;
		glm::mat4 hmdPose;
	} renderMatrices;

	// eye * hmd * view
	glm::vec4 curLookDirection{0.0f, 0.0f, -1.0f, 0.0f};
	// hmd * view
	glm::vec4 curHmdPosition{0.0f};
	// eye * hmd * view
	glm::vec4 curLeftEyePos{0.0f};
	// eye * hmd * view
	glm::vec4 curRightEyePos{0.0f};


	struct
	{
		bool   useSwapchainImage{false};
		String imagePath{"imgui/output"};
		String gbufferPath{"gbuffer"};
	} settings;
};
