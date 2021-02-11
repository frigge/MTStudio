#pragma once

#include "renderer.h"
#include "openvr.h"

struct OpenVRContext {
public:
  OpenVRContext() = default; 
  ~OpenVRContext();

  // must call to get a valid context
  bool init();
  void shutdown();

  bool reopen();

  bool isOpen() const;

  void present(Renderer& renderer, uint32_t idx) const;

  std::string getTrackedDeviceProp(vr::TrackedDeviceIndex_t device, vr::TrackedDeviceProperty prop, vr::TrackedPropertyError* pErrorOut = nullptr);

  static bool isPossible();

public:
  vr::IVRSystem*       pHmd = nullptr;
  vr::IVRRenderModels* pRenderModels = nullptr;
};
