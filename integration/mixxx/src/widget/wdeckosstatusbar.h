#pragma once

#include <QElapsedTimer>
#include <functional>
#include "widget/wwidget.h"

class ControlProxy;
class QLabel;
class QMenu;
class QPushButton;
class QDomNode;
class SkinContext;

// GUI-only set timer. Playback is never stopped or modified on expiry.
class WDeckOSStatusBar final : public WWidget {
  public:
    explicit WDeckOSStatusBar(QWidget* parent = nullptr,
            std::function<qint64()> monotonicNow = {});
    void setup(const QDomNode& node, const SkinContext& context);

  private:
    void refresh();
    void startCountdown(int minutes);
    QElapsedTimer m_elapsed;
    std::function<qint64()> m_now;
    ControlProxy* m_page;
    QLabel* m_left;
    QLabel* m_source;
    QPushButton* m_clock;
    QMenu* m_menu;
    qint64 m_deadline = 0;
    bool m_active = false;
};
