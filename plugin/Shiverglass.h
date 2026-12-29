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
#if defined VST3_API
  // While the host bypasses us, iPlug2 skips ProcessBlock; note it so the next block resumes cleanly.
  Steinberg::tresult PLUGIN_API process(Steinberg::Vst::ProcessData& data) override;
#endif
private:
  sg::HostAdapter mAdapter;
  sg::Params mLastParams;          // last accepted values, for ignoring non-finite host values
  bool mResumePending = false;     // audio thread only
#endif
};
