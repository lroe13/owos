#include "widget/wdeckosstatusbar.h"

#include <QAction>
#include <QDateTime>
#include <QLabel>
#include <QMenu>
#include <QPushButton>
#include <QTimer>
#include "control/controlproxy.h"

WDeckOSStatusBar::WDeckOSStatusBar(QWidget* parent, std::function<qint64()> monotonicNow)
        : WWidget(parent),
          m_now(std::move(monotonicNow)),
          m_page(new ControlProxy("[DeckOS]", "page", this)),
          m_left(new QLabel(this)),
          m_source(new QLabel(QStringLiteral("SOURCES"), this)),
          m_clock(new QPushButton(this)),
          m_menu(new QMenu(this)) {
    m_elapsed.start();
    if (!m_now) {
        m_now = [this] { return m_elapsed.elapsed(); };
    }
    setObjectName(QStringLiteral("DeckOSStatusBar"));
    setAttribute(Qt::WA_StyledBackground, true);
    setStyleSheet(QStringLiteral(
            "#DeckOSStatusBar { background:#252932; }"
            "QLabel { color:#edf0f4; background:transparent; font: bold 13px 'DejaVu Sans'; }"
            "QLabel#StatusCountdown { font-size:16px; }"
            "QPushButton { background:transparent; color:#edf0f4; border:0;"
            "font:13px 'DejaVu Sans'; text-align:right; padding-right:8px; }"
            "QPushButton:pressed { background:#343a44; }"));
    m_left->setObjectName(QStringLiteral("StatusCountdown"));
    m_left->setGeometry(12, 0, 260, 32);
    m_source->setGeometry(280, 0, 240, 32);
    m_source->setAlignment(Qt::AlignCenter);
    m_source->setStyleSheet(QStringLiteral("color:#8adbb1;font-size:12px;font-weight:normal;"));
    m_clock->setObjectName(QStringLiteral("CountdownClock"));
    m_clock->setGeometry(704, 0, 90, 32);
    m_clock->setFocusPolicy(Qt::NoFocus);
    m_menu->setObjectName(QStringLiteral("CountdownChoices"));
    m_menu->setStyleSheet(QStringLiteral(
            "QMenu { background:#191e24; color:#edf0f4; border:1px solid #343a44;"
            "font:16px 'DejaVu Sans'; }"
            "QMenu::item { padding:12px 28px; }"
            "QMenu::item:selected { background:#2b5d8c; }"));
    for (int minutes = 30; minutes <= 180; minutes += 30) {
        auto* choice = m_menu->addAction(QStringLiteral("%1 min").arg(minutes));
        choice->setData(minutes);
        connect(choice, &QAction::triggered, this, [this, minutes] {
            startCountdown(minutes);
            m_menu->hide();
        });
    }
    m_menu->addSeparator();
    auto* stop = m_menu->addAction(QStringLiteral("Stop countdown"));
    stop->setObjectName(QStringLiteral("StopCountdown"));
    stop->setEnabled(false);
    connect(stop, &QAction::triggered, this, [this] {
        m_active = false;
        m_menu->hide();
        refresh();
    });
    connect(m_clock, &QPushButton::clicked, this, [this] {
        m_menu->popup(m_clock->mapToGlobal(QPoint(0, m_clock->height())));
    });
    m_page->connectValueChanged(this, [this](double) { refresh(); });
    auto* tick = new QTimer(this);
    tick->setObjectName(QStringLiteral("StatusClockTick"));
    connect(tick, &QTimer::timeout, this, [this] { refresh(); });
    tick->start(1000);
    refresh();
}

void WDeckOSStatusBar::setup(const QDomNode&, const SkinContext&) {
    refresh();
}

void WDeckOSStatusBar::startCountdown(int minutes) {
    m_deadline = m_now() + qint64(minutes) * 60 * 1000;
    m_active = true;
    refresh();
}

void WDeckOSStatusBar::refresh() {
    const int page = static_cast<int>(m_page->get());
    m_clock->setText(QDateTime::currentDateTime().toString(QStringLiteral("HH:mm")));
    m_source->setVisible(page == 3);
    if (m_active) {
        const qint64 remaining = qMax(qint64(0), m_deadline - m_now());
        const qint64 seconds = (remaining + 999) / 1000;
        m_left->setText(QStringLiteral("%1:%2:%3")
                               .arg(seconds / 3600, 2, 10, QLatin1Char('0'))
                               .arg(seconds / 60 % 60, 2, 10, QLatin1Char('0'))
                               .arg(seconds % 60, 2, 10, QLatin1Char('0')));
    } else {
        m_left->setText(page == 2 ? QStringLiteral("UTILITY") :
                page == 1 || page == 3 ? QStringLiteral("BROWSE") : QString());
    }
    m_menu->findChild<QAction*>(QStringLiteral("StopCountdown"))->setEnabled(m_active);
}
