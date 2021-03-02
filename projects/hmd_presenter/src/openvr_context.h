#pragma once

#include "openvr.h"
#include "str.h"

struct OpenVRContext {
public:
  OpenVRContext() = default; 
  ~OpenVRContext();

  // must call to get a valid context
  bool init();
  void shutdown();

  bool reopen();

  bool isOpen() const;

  String getTrackedDeviceProp(
	  vr::TrackedDeviceIndex_t  device,
	  vr::TrackedDeviceProperty prop,
	  vr::TrackedPropertyError *pErrorOut = nullptr);

  static bool isPossible();

public:
  vr::IVRSystem*       pHmd = nullptr;
  vr::IVRRenderModels* pRenderModels = nullptr;

  uint32_t renderWidth{ 0ui32 };
  uint32_t renderHeight{ 0ui32 };
};
