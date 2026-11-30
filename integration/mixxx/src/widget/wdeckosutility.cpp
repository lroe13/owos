#include "widget/wdeckosutility.h"

#include <QCoreApplication>
#include <QLabel>
#include <QLocale>
#include <QPushButton>
#include <QShowEvent>
#include <QSlider>
#include <QSysInfo>
#include <algorithm>
#include <cmath>

#include "control/controlobject.h"
#include "control/controlproxy.h"
#include "skin/legacy/skincontext.h"
#include "waveform/renderers/waveformwidgetrenderer.h"
#include "waveform/waveformwidgetfactory.h"

namespace {
const std::array<const char*, 8> kSections = {
        "General", "Display", "Waveforms", "Audio",
        "Controller", "Playback", "Network", "System"};
const std::array<const char*, 3> kAudioKeys = {"gain", "headGain", "headMix"};
const std::array<const char*, 3> kAudioLabels = {
        "Master gain", "Headphone gain", "Cue / master mix"};
const std::array<const char*, 3> kOverviewNames = {"Filtered", "HSV", "RGB"};
} // namespace

WDeckOSUtility::WDeckOSUtility(QWidget* parent)
        : WWidget(parent) {
    setObjectName(QStringLiteral("DeckOSUtilityNative"));
    setAttribute(Qt::WA_StyledBackground, true);
    setStyleSheet(QStringLiteral(
            "#DeckOSUtilityNative { background:#14171c; color:#eeeeee; }"
            "QLabel { color:#eeeeee; background:transparent; font-family:'DejaVu Sans'; }"
            "QPushButton { background:#343942; color:#eeeeee; border:0; border-radius:3px;"
            "font: bold 14px 'DejaVu Sans'; }"
            "QPushButton:disabled { color:#727985; }"
            "QPushButton#UtilitySidebar { text-align:left; padding-left:12px;"
            "background:#191d24; font-size:18px; font-weight:normal; }"
            "QPushButton#UtilitySidebar:checked { background:#2c527c; font-weight:bold; }"
            "QPushButton#UtilityRow { text-align:left; padding-left:14px;"
            "border-radius:0; background:#14171c; font-size:16px; font-weight:normal; }"
            "QPushButton#UtilityRow:checked { background:#2f6090; }"
            "QPushButton#ApplySettings { background:#2c527c; }"
            "QSlider::groove:horizontal { height:10px; background:#3a414d; }"
            "QSlider::sub-page:horizontal { background:#70c8aa; }"
            "QSlider::handle:horizontal { background:#eeeeee; width:14px; margin:-7px 0; }"));
    for (int i = 0; i < static_cast<int>(kSections.size()); ++i) {
        auto* button = new QPushButton(QString::fromLatin1(kSections[i]), this);
        button->setObjectName(QStringLiteral("UtilitySidebar"));
        button->setGeometry(4, 6 + i * 46, 147, 42);
        button->setCheckable(true);
        connect(button, &QPushButton::clicked, this, [this, i] {
            m_section = i;
            renderSection();
        });
        m_sections[i] = button;
    }
    m_heading = new QLabel(this);
    m_heading->setGeometry(170, 0, 620, 32);
    m_heading->setStyleSheet(QStringLiteral("color:#aeb7c3;font-weight:bold;font-size:13px;"));
    m_rows = new QWidget(this);
    m_rows->setGeometry(158, 34, 642, 288);
    auto* previewLabel = new QLabel(QStringLiteral("LIVE WAVEFORM PREVIEW"), this);
    previewLabel->setGeometry(168, 325, 620, 16);
    previewLabel->setStyleSheet(QStringLiteral("color:#aaaaaa;font-size:10px;"));
    auto* back = new QPushButton(QStringLiteral("BACK"), this);
    back->setGeometry(3, 398, 113, 44);
    connect(back, &QPushButton::clicked, this, &WDeckOSUtility::leave);
    m_defaults = new QPushButton(QStringLiteral("DEFAULTS"), this);
    m_defaults->setGeometry(122, 398, 178, 44);
    connect(m_defaults, &QPushButton::clicked, this, &WDeckOSUtility::defaults);
    m_apply = new QPushButton(QStringLiteral("APPLY"), this);
    m_apply->setObjectName(QStringLiteral("ApplySettings"));
    m_apply->setGeometry(306, 398, 178, 44);
    connect(m_apply, &QPushButton::clicked, this, &WDeckOSUtility::apply);
    auto* perform = new QPushButton(QStringLiteral("PERFORM"), this);
    perform->setGeometry(490, 398, 307, 44);
    connect(perform, &QPushButton::clicked, this, &WDeckOSUtility::leave);
}

void WDeckOSUtility::setup(const QDomNode& node, const SkinContext& context) {
    Q_UNUSED(node);
    m_config = context.getConfig();
    m_page = new ControlProxy(QStringLiteral("[DeckOS]"), QStringLiteral("page"), this);
    for (int i = 0; i < 3; ++i) {
        const QString key = QString::fromLatin1(kAudioKeys[i]);
        m_audio[i] = new ControlProxy(QStringLiteral("[Master]"), key, this);
        const ConfigKey saved(QStringLiteral("[DeckOSUtility]"), key);
        // Skin reconstruction must not reset mixer levels changed during a set.
        // This marker belongs to the engine control, so a new engine restores
        // saved settings while a new widget over the same engine does not.
        auto* control = ControlObject::getControl(ConfigKey("[Master]", key));
        if (control && !control->property("deckOSUtilityRestored").toBool()) {
            if (m_config->exists(saved)) {
                const double value = m_config->getValue<double>(saved);
                if (std::isfinite(value)) {
                    m_audio[i]->setParameter(std::clamp(value, 0.0, 1.0));
                }
            }
            control->setProperty("deckOSUtilityRestored", true);
        }
    }
    m_ready = true;
    snapshot();
}

void WDeckOSUtility::showEvent(QShowEvent* event) {
    WWidget::showEvent(event);
    if (m_ready) {
        snapshot();
    }
}

void WDeckOSUtility::snapshot() {
    auto* factory = WaveformWidgetFactory::instance();
    m_type = factory->getHandleIndex();
    m_zoom = static_cast<int>(factory->getDefaultZoom());
    m_gridAlpha = factory->getBeatGridAlpha();
    m_overview = std::clamp(m_config->getValue<int>(
            ConfigKey("[Waveform]", "WaveformOverviewType"), 2), 0, 2);
    m_frameRate = factory->getFrameRate();
    for (int i = 0; i < 3; ++i) {
        m_audioStage[i] = m_audio[i]->getParameter();
        m_audioDirty[i] = false;
    }
    m_typeDirty = m_zoomDirty = m_gridDirty = m_overviewDirty = false;
    m_displayDirty = false;
    m_apply->setText(QStringLiteral("APPLY"));
    renderSection();
}

void WDeckOSUtility::row(int index, const QString& label, const QString& value,
        std::function<void()> action) {
    auto* button = new QPushButton(label, m_rows);
    button->setObjectName(QStringLiteral("UtilityRow"));
    button->setGeometry(0, index * 48, 642, 48);
    button->setCheckable(static_cast<bool>(action));
    button->setChecked(index == 0 && static_cast<bool>(action));
    auto* text = new QLabel(value + (action ? QStringLiteral("  ›") : QString()), button);
    text->setGeometry(350, 0, 278, 48);
    text->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    text->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    text->setStyleSheet(QStringLiteral("font-size:16px;font-weight:bold;"));
    if (action) {
        connect(button, &QPushButton::clicked, this, [this, action] {
            action();
            changed();
            renderSection();
        });
    } else {
        button->setEnabled(false);
        text->setStyleSheet(QStringLiteral("color:#b5bbc5;font-size:16px;"));
    }
    button->show();
}

void WDeckOSUtility::renderSection() {
    const auto children = m_rows->findChildren<QWidget*>(QString(), Qt::FindDirectChildrenOnly);
    for (auto* child : children) {
        child->hide();
        child->deleteLater();
    }
    for (int i = 0; i < 8; ++i) {
        m_sections[i]->setChecked(i == m_section);
    }
    m_heading->setText(QString::fromLatin1(kSections[m_section]).toUpper() + QStringLiteral(" SETTINGS"));
    m_defaults->setEnabled(m_section == 1 || m_section == 2 || m_section == 3);
    auto* factory = WaveformWidgetFactory::instance();
    switch (m_section) {
    case 0:
        row(0, QStringLiteral("Platform"), QStringLiteral("Deck OS"));
        row(1, QStringLiteral("Language"), QLocale::system().nativeLanguageName());
        row(2, QStringLiteral("Engine"), QStringLiteral("Mixxx 2.5.6"));
        break;
    case 1:
        row(0, QStringLiteral("Resolution"), QStringLiteral("800 × 480"));
        row(1, QStringLiteral("Waveform frame rate"), QString::number(m_frameRate), [this] {
            m_frameRate = m_frameRate < 30 ? 30 : (m_frameRate < 60 ? 60 : 20);
            m_displayDirty = true;
        });
        row(2, QStringLiteral("OpenGL"), factory->getOpenGLVersion());
        break;
    case 2: {
        const auto& handles = factory->getAvailableTypes();
        const QString type = m_type >= 0 && m_type < handles.size()
                ? handles[m_type].getDisplayName() : QStringLiteral("Unavailable");
        row(0, QStringLiteral("Waveform colour"), type, [this, factory] {
            const int count = factory->getAvailableTypes().size();
            if (count > 0) {
                m_type = (m_type + 1) % count;
                m_typeDirty = true;
            }
        });
        row(1, QStringLiteral("Waveform zoom"), QString::number(m_zoom), [this] {
            const int maximum = static_cast<int>(WaveformWidgetRenderer::s_waveformMaxZoom);
            m_zoom = m_zoom >= maximum ? 1 : m_zoom + 1;
            m_zoomDirty = true;
        });
        row(2, QStringLiteral("Waveform orientation"), QStringLiteral("Horizontal"));
        row(3, QStringLiteral("Beatgrid markers"), m_gridAlpha ? QStringLiteral("On") : QStringLiteral("Off"), [this] {
            // Both native beat renderers normalize this percentage by 100, not 255.
            m_gridAlpha = m_gridAlpha ? 0 : 100;
            m_gridDirty = true;
        });
        row(4, QStringLiteral("Phrase markers"), QStringLiteral("Unavailable"));
        row(5, QStringLiteral("Overview waveform"), QString::fromLatin1(kOverviewNames[m_overview]), [this] {
            m_overview = (m_overview + 1) % 3;
            m_overviewDirty = true;
        });
        break;
    }
    case 3:
        for (int i = 0; i < 3; ++i) {
            row(i, QString::fromLatin1(kAudioLabels[i]), QString());
            auto* slider = new QSlider(Qt::Horizontal, m_rows);
            slider->setGeometry(300, i * 48 + 4, 322, 40);
            slider->setRange(0, 100);
            slider->setValue(static_cast<int>(m_audioStage[i] * 100));
            connect(slider, &QSlider::valueChanged, this, [this, i](int value) {
                m_audioStage[i] = value / 100.0;
                m_audioDirty[i] = true;
                changed();
            });
            slider->show();
        }
        row(3, QStringLiteral("Device routing"), QStringLiteral("Mixxx configuration"));
        break;
    case 4:
        row(0, QStringLiteral("Controller engine"), QStringLiteral("Mixxx MIDI / HID"));
        row(1, QStringLiteral("Connection status"), QStringLiteral("Unavailable here"));
        row(2, QStringLiteral("Hardware validation"), QStringLiteral("Not certified"));
        break;
    case 5:
        for (int i = 1; i <= 4; ++i) {
            const QString group = QStringLiteral("[Channel%1]").arg(i);
            row(i - 1, QStringLiteral("Deck %1").arg(i),
                    ControlObject::get(ConfigKey(group, "play")) > 0
                            ? QStringLiteral("Playing") : QStringLiteral("Stopped"));
        }
        row(4, QStringLiteral("Load into playing deck"),
                m_config->getValue<int>(ConfigKey("[Controls]", "LoadWhenDeckPlaying"), 0) == 0
                        ? QStringLiteral("Reject") : QStringLiteral("Allowed"));
        break;
    case 6:
        row(0, QStringLiteral("Host name"), QSysInfo::machineHostName());
        row(1, QStringLiteral("Network management"), QStringLiteral("Unavailable here"));
        break;
    case 7:
        row(0, QStringLiteral("CPU architecture"), QSysInfo::currentCpuArchitecture());
        row(1, QStringLiteral("Operating system"), QSysInfo::prettyProductName());
        row(2, QStringLiteral("Qt version"), QString::fromLatin1(qVersion()));
        row(3, QStringLiteral("Engine version"), QCoreApplication::applicationVersion());
        break;
    }
    changed();
}

void WDeckOSUtility::changed() {
    const bool dirty = m_typeDirty || m_zoomDirty || m_gridDirty || m_overviewDirty ||
            m_displayDirty ||
            std::any_of(m_audioDirty.begin(), m_audioDirty.end(), [](bool value) { return value; });
    m_apply->setEnabled(dirty);
}

void WDeckOSUtility::defaults() {
    auto* factory = WaveformWidgetFactory::instance();
    if (m_section == 2) {
        m_type = factory->findHandleIndexFromType(factory->autoChooseWidgetType());
        m_zoom = 3;
        m_gridAlpha = 100;
        m_overview = 2;
        m_typeDirty = m_zoomDirty = m_gridDirty = m_overviewDirty = true;
    } else if (m_section == 1) {
        m_frameRate = 60;
        m_displayDirty = true;
    } else if (m_section == 3) {
        for (int i = 0; i < 3; ++i) {
            m_audioStage[i] = m_audio[i]->getParameterForValue(m_audio[i]->getDefault());
            m_audioDirty[i] = true;
        }
    }
    renderSection();
}

void WDeckOSUtility::apply() {
    auto* factory = WaveformWidgetFactory::instance();
    if (m_typeDirty) {
        // The upstream setter falls back to an empty renderer on invalid input.
        // Reject stale/invalid selection before changing any live setting.
        if (m_type < 0 || m_type >= factory->getAvailableTypes().size() ||
                !factory->setWidgetTypeFromHandle(m_type)) {
            m_apply->setText(QStringLiteral("RETRY"));
            return;
        }
    }
    if (m_zoomDirty) {
        factory->setDefaultZoom(m_zoom);
    }
    if (m_gridDirty) {
        factory->setDisplayBeatGridAlpha(m_gridAlpha);
        m_config->setValue(ConfigKey("[Waveform]", "beatGridAlpha"), m_gridAlpha);
    }
    if (m_overviewDirty) {
        m_config->setValue(ConfigKey("[Waveform]", "WaveformOverviewType"), m_overview);
        auto* overview = ControlObject::getControl(ConfigKey("[Waveform]", "WaveformOverviewType"));
        if (overview) {
            overview->forceSet(m_overview);
        }
    }
    if (m_displayDirty) {
        factory->setFrameRate(m_frameRate);
    }
    for (int i = 0; i < 3; ++i) {
        if (m_audioDirty[i]) {
            m_audio[i]->setParameter(m_audioStage[i]);
            m_config->setValue(ConfigKey("[DeckOSUtility]", QString::fromLatin1(kAudioKeys[i])), m_audioStage[i]);
        }
    }
    if (!m_config->save()) {
        m_apply->setText(QStringLiteral("RETRY SAVE"));
        return;
    }
    snapshot();
}

void WDeckOSUtility::leave() {
    snapshot();
    m_page->set(0);
}
