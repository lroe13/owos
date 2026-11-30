#include "widget/wdeckosbeatselector.h"

#include <QSignalBlocker>
#include <cmath>
#include "control/controlproxy.h"
#include "effects/effectparameterslotbase.h"
#include "widget/effectwidgetutils.h"

namespace {
QString beatLabel(double value) {
    if (value > 0 && value < 1 && qFuzzyCompare(1.0 / value, std::round(1.0 / value))) {
        return QStringLiteral("1/%1").arg(static_cast<int>(std::round(1.0 / value)));
    }
    return QString::number(value, 'g', 4);
}
} // namespace

WDeckOSBeatSelector::WDeckOSBeatSelector(QWidget* parent, EffectsManager* effectsManager)
        : QComboBox(parent), WBaseWidget(this), m_effectsManager(effectsManager) {
    setFocusPolicy(Qt::ClickFocus);
    setStyleSheet(QStringLiteral(
            "QComboBox { background:#252932; color:#edf0f4; border:0; font-size:12px; }"
            "QComboBox:disabled { color:#727985; }"
            "QAbstractItemView { background:#191e24; color:#edf0f4;"
            "selection-background-color:#2b5d8c; font-size:16px; }"
            "QAbstractItemView::item { min-height:32px; }"));
    connect(this, QOverload<int>::of(&QComboBox::activated), this, [this](int index) {
        if (!isEnabled() || !m_control || !m_parameter || index < 0) {
            return;
        }
        const auto manifest = m_parameter->getManifest();
        const double value = itemData(index).toDouble();
        if (manifest && std::isfinite(value) && value >= manifest->getMinimum() &&
                value <= manifest->getMaximum()) {
            m_control->set(value); // Native parameterN raw units; no DSP/scaler copy.
        }
    });
    refreshValue();
}

WDeckOSBeatSelector::~WDeckOSBeatSelector() = default;

void WDeckOSBeatSelector::setup(const QDomNode& node, const SkinContext& context) {
    const auto chain = EffectWidgetUtils::getEffectChainFromNode(node, context, m_effectsManager);
    m_effect = EffectWidgetUtils::getEffectSlotFromNode(node, context, chain);
    if (m_effect) {
        connect(m_effect.data(), &EffectSlot::effectChanged, this, &WDeckOSBeatSelector::bindParameter);
        connect(m_effect.data(), &EffectSlot::parametersChanged, this, &WDeckOSBeatSelector::bindParameter);
    }
    bindParameter();
}

void WDeckOSBeatSelector::bindParameter() {
    if (m_parameter) {
        disconnect(m_parameter.data(), nullptr, this, nullptr);
    }
    m_parameter.clear();
    m_control.reset();
    if (m_effect && m_effect->isLoaded()) {
        const auto type = EffectManifestParameter::ParameterType::Knob;
        for (unsigned int index = 0; index < static_cast<unsigned int>(m_effect->getLoadedParameters().value(type).size()); ++index) {
            const auto slot = m_effect->getEffectParameterSlot(type, index);
            const auto manifest = slot ? slot->getManifest() : EffectManifestParameterPointer();
            if (!manifest || manifest->unitsHint() != EffectManifestParameter::UnitsHint::Beats) {
                continue;
            }
            m_parameter = slot;
            m_control = std::make_unique<ControlProxy>(m_effect->getGroup(),
                    QStringLiteral("parameter%1").arg(index + 1), this);
            connect(slot.data(), &EffectParameterSlotBase::valueChanged,
                    this, [this](double) { refreshValue(); });
            connect(slot.data(), &EffectParameterSlotBase::updated,
                    this, &WDeckOSBeatSelector::bindParameter);
            break;
        }
    }
    refreshValue();
}

void WDeckOSBeatSelector::refreshValue() {
    const QSignalBlocker blocker(this);
    clear();
    const auto manifest = m_parameter ? m_parameter->getManifest() : EffectManifestParameterPointer();
    if (!manifest || !m_control || !m_control->valid() ||
            !std::isfinite(manifest->getMinimum()) || !std::isfinite(manifest->getMaximum())) {
        addItem(QStringLiteral("—"));
        setEnabled(false);
        setToolTip(tr("No mapped beat parameter for this effect"));
        return;
    }
    const double current = m_control->get();
    int selected = -1;
    // Restrict choices to the actual manifest range. Nonpreset controller values
    // remain visible rather than being rounded to a fictitious beat division.
    for (int exponent = -6; exponent <= 6; ++exponent) {
        const double value = std::ldexp(1.0, exponent);
        if (value < manifest->getMinimum() || value > manifest->getMaximum()) {
            continue;
        }
        if (qFuzzyCompare(value, current)) {
            selected = count();
        }
        addItem(beatLabel(value), value);
    }
    const bool selectable = count() > 0;
    if (selected < 0 && std::isfinite(current)) {
        selected = count();
        addItem(beatLabel(current), current);
    }
    setCurrentIndex(selected);
    setEnabled(selectable);
    setToolTip(tr("%1: configured beat parameter. Effect quantization, triplets and "
                  "missing-tempo fallback may change the audible period.").arg(manifest->name()));
}
