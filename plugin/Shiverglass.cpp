#include "Shiverglass.h"
#include "IPlug_include_in_plug_src.h"
#include "IControls.h"
#include "Layout.h"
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
  // Feedback up to 100% and Freeze can sound forever: hosts must not cut the tail or suspend us on silence.
  SetTailSize(kTailInfinite);

#if IPLUG_EDITOR
  mMakeGraphicsFunc = [&]() {
    return MakeGraphics(*this, PLUG_WIDTH, PLUG_HEIGHT, PLUG_FPS, GetScaleForScreen(PLUG_WIDTH, PLUG_HEIGHT));
  };
  mLayoutFunc = [&](IGraphics* pGraphics) {
    pGraphics->AttachPanelBackground(IColor(255, 24, 26, 34));
    pGraphics->LoadFont("Roboto-Regular", ROBOTO_FN);

    const IColor text(255, 220, 226, 240);
    const IVStyle style = DEFAULT_STYLE
      .WithColor(kBG, IColor(255, 24, 26, 34))
      .WithColor(kFG, IColor(255, 52, 58, 76))
      .WithColor(kPR, IColor(255, 120, 170, 230))
      .WithColor(kFR, IColor(255, 90, 100, 130))
      .WithColor(kHL, IColor(60, 160, 200, 255))
      .WithColor(kX1, IColor(255, 150, 200, 255))
      .WithLabelText(IText(14, text))
      .WithValueText(IText(13, text))
      .WithShowValue(true);

    // Builds the control for one parameter, chosen by its kind.
    auto attach = [&](const IRECT& r, int idx) {
      const sg::ParamSpec& s = sg::paramSpec(idx);
      switch (s.kind) {
        case sg::ParamKind::Enum:
          pGraphics->AttachControl(new IVMenuButtonControl(r.GetCentredInside(r.W() - 20.f, 60.f), idx, s.name, style));
          break;
        case sg::ParamKind::Bool:
          pGraphics->AttachControl(new IVToggleControl(r.GetCentredInside(r.W() - 30.f, 60.f), idx, s.name, style, "OFF", "ON"));
          break;
        default:
          pGraphics->AttachControl(new IVKnobControl(r.GetPadded(-6.f), idx, s.name, style));
          break;
      }
    };

    const IRECT b = pGraphics->GetBounds();
    const IRECT title = b.GetFromTop(50.f);
    const IRECT utility = b.GetFromBottom(90.f);
    const IRECT main = b.GetReducedFromTop(50.f).GetReducedFromBottom(90.f).GetPadded(-10.f);

    pGraphics->AttachControl(new ITextControl(title.GetReducedFromRight(220.f), "Shiverglass", IText(28, text)));
    attach(title.GetFromRight(200.f).GetPadded(-6.f), sg::kLayoutOrder[sg::kFreezeSlot]);

    for (int slot = 0; slot < sg::kMainSlots; ++slot)
      attach(main.GetGridCell(slot / sg::kMainCols, slot % sg::kMainCols, sg::kMainRows, sg::kMainCols), sg::kLayoutOrder[slot]);

    pGraphics->AttachControl(new IPanelControl(utility, IColor(255, 32, 35, 46)));
    for (int i = 0; i < sg::kUtilitySlots; ++i)
      attach(utility.GetGridCell(0, i, 1, sg::kUtilitySlots), sg::kLayoutOrder[sg::kUtilityFirst + i]);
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
  if (mResumePending) { mAdapter.resume(); mResumePending = false; }
  mLastParams = sg::paramsFromValues(v, mLastParams);
  mAdapter.setTempo(GetTempo());
  mAdapter.setParams(mLastParams);
  mAdapter.process(inputs, NInChansConnected(), outputs, NOutChansConnected(), nFrames);
}
#endif

#if defined VST3_API
Steinberg::tresult PLUGIN_API Shiverglass::process(Steinberg::Vst::ProcessData& data)
{
  const Steinberg::tresult result = Plugin::process(data);
  if (GetBypassed()) mResumePending = true;
  return result;
}
#endif
