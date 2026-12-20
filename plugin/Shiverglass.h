#pragma once
#include "IPlug_include_in_plug_hdr.h"
#include "ParamMap.h"
#include "HostAdapter.h"

const int kNumPresets = 1;

using namespace iplug;
using namespace igraphics;

class Shiverglass final : public Plugin
{
public:
  Shiverglass(const InstanceInfo& info);

#if IPLUG_DSP
  void OnReset() override;
  void ProcessBlock(sample** inputs, sample** outputs, int nFrames) override;
private:
  sg::HostAdapter mAdapter;
#endif
};
