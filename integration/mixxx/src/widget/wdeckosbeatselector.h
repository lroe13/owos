#pragma once

#include <QComboBox>
#include <memory>
#include "effects/defs.h"
#include "widget/wbasewidget.h"

class ControlProxy;
class EffectsManager;
class QDomNode;
class SkinContext;

// Edits a real mapped parameter whose manifest declares Beats. Values are
// configured parameter values, not measured or DSP-adjusted audible periods.
class WDeckOSBeatSelector final : public QComboBox, public WBaseWidget {
  public:
    WDeckOSBeatSelector(QWidget* parent, EffectsManager* effectsManager);
    ~WDeckOSBeatSelector() override;
    void setup(const QDomNode& node, const SkinContext& context);

  private:
    void bindParameter();
    void refreshValue();
    EffectsManager* m_effectsManager;
    EffectSlotPointer m_effect;
    EffectParameterSlotBasePointer m_parameter;
    std::unique_ptr<ControlProxy> m_control;
};
