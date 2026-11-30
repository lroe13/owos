#pragma once

#include <array>
#include <functional>

#include "preferences/usersettings.h"
#include "widget/wwidget.h"

class ControlProxy;
class QLabel;
class QPushButton;
class QDomNode;
class QShowEvent;
class SkinContext;

// GUI-thread settings adapter over upstream Mixxx preferences and controls.
class WDeckOSUtility : public WWidget {
  public:
    explicit WDeckOSUtility(QWidget* parent = nullptr);
    void setup(const QDomNode& node, const SkinContext& context);

  protected:
    void showEvent(QShowEvent* event) override;

  private:
    void snapshot();
    void renderSection();
    void row(int index, const QString& label, const QString& value,
            std::function<void()> action = {});
    void apply();
    void defaults();
    void leave();
    void changed();

    UserSettingsPointer m_config;
    QWidget* m_rows = nullptr;
    QLabel* m_heading = nullptr;
    QPushButton* m_apply = nullptr;
    QPushButton* m_defaults = nullptr;
    std::array<QPushButton*, 8> m_sections{};
    std::array<ControlProxy*, 3> m_audio{};
    std::array<double, 3> m_audioStage{};
    std::array<bool, 3> m_audioDirty{};
    ControlProxy* m_page = nullptr;
    int m_section = 2;
    int m_type = 0;
    int m_zoom = 3;
    int m_gridAlpha = 100;
    int m_overview = 2;
    int m_frameRate = 60;
    bool m_typeDirty = false;
    bool m_zoomDirty = false;
    bool m_gridDirty = false;
    bool m_overviewDirty = false;
    bool m_displayDirty = false;
    bool m_ready = false;
};
