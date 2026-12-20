#include "Shiverglass.h"
#include "IPlug_include_in_plug_src.h"
#include "IControls.h"
#include <array>

Shiverglass::Shiverglass(const InstanceInfo& info)
: iplug::Plugin(info, MakeConfig(sg::kNumParams, kNumPresets))
{
  // Every host parameter comes from the ParamMap table (single source of ranges/defaults).
  for (int i = 0; i < sg::kNumParams; ++i) {
    const sg::ParamSpec& s = sg::paramSpec(i);
    IParam* p = GetParam(i);
    switch (s.kind) {
      case sg::ParamKind::Double:
        p->InitDouble(s.name, s.def, s.min, s.max, s.step, s.unit, 0, "", IParam::ShapePowCurve(s.shapeExp));
        break;
      case sg::ParamKind::Percent:
        p->InitPercentage(s.name, s.def, s.min, s.max);
        break;
      case sg::ParamKind::Enum:
        p->InitEnum(s.name, int(s.def), sg::kNumNoteValues);
        for (int n = 0; n < sg::kNumNoteValues; ++n) p->SetDisplayText(n, sg::noteValueNames()[n]);
        break;
      case sg::ParamKind::Bool:
        p->InitBool(s.name, s.def >= 0.5);
        break;
    }
  }
  MakeDefaultPreset("Init", 1);

#if IPLUG_EDITOR
  mMakeGraphicsFunc = [&]() {
    return MakeGraphics(*this, PLUG_WIDTH, PLUG_HEIGHT, PLUG_FPS, GetScaleForScreen(PLUG_WIDTH, PLUG_HEIGHT));
  };
  mLayoutFunc = [&](IGraphics* pGraphics) {
    pGraphics->AttachPanelBackground(IColor(255, 24, 26, 34));
    pGraphics->LoadFont("Roboto-Regular", ROBOTO_FN);
    const IRECT b = pGraphics->GetBounds();
    pGraphics->AttachControl(new ITextControl(b.GetFromTop(50), "Shiverglass", IText(28, IColor(255, 220, 226, 240))));
  };
#endif
}

#if IPLUG_DSP
void Shiverglass::OnReset()
{
  mAdapter.prepare(GetSampleRate(), GetBlockSize());
}

void Shiverglass::ProcessBlock(sample** inputs, sample** outputs, int nFrames)
{
  std::array<double, sg::kNumParams> v;
  for (int i = 0; i < sg::kNumParams; ++i) v[i] = GetParam(i)->Value();
  mAdapter.setTempo(GetTempo());
  mAdapter.setParams(sg::paramsFromValues(v));
  mAdapter.process(inputs, NInChansConnected(), outputs, NOutChansConnected(), nFrames);
}
#endif
