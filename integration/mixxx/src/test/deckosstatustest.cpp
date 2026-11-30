#include <QAction>
#include <QLabel>
#include <QMenu>
#include <QPushButton>
#include <QTimer>
#include "control/controlobject.h"
#include "test/mixxxtest.h"
#include "widget/wdeckosstatusbar.h"

namespace {
class DeckOSStatusTest : public MixxxTest {
  protected:
    void SetUp() override {
        page = std::make_unique<ControlObject>(ConfigKey("[DeckOS]", "page"));
        play = std::make_unique<ControlObject>(ConfigKey("[Channel1]", "play"));
        bar = std::make_unique<WDeckOSStatusBar>(nullptr, [this] { return now; });
        bar->resize(800, 32);
        bar->show();
        QApplication::processEvents();
    }
    void TearDown() override { bar.reset(); play.reset(); page.reset(); }
    QAction* choice(int minutes) {
        for (auto* action : bar->findChild<QMenu*>()->actions()) {
            if (action->data().isValid() && action->data().toInt() == minutes) {
                return action;
            }
        }
        return nullptr;
    }
    QString text() { return bar->findChild<QLabel*>("StatusCountdown")->text(); }
    void tick() { QMetaObject::invokeMethod(bar->findChild<QTimer*>("StatusClockTick"), "timeout"); }
    qint64 now = 0;
    std::unique_ptr<ControlObject> page, play;
    std::unique_ptr<WDeckOSStatusBar> bar;
};

TEST_F(DeckOSStatusTest, PerformanceBrandIsRemovedAndSixDurationsAreAvailable) {
    EXPECT_TRUE(text().isEmpty());
    int durations = 0;
    for (auto* action : bar->findChild<QMenu*>()->actions()) {
        durations += action->data().isValid();
    }
    EXPECT_EQ(durations, 6);
    for (int minutes = 30; minutes <= 180; minutes += 30) {
        ASSERT_NE(choice(minutes), nullptr);
        choice(minutes)->trigger();
        EXPECT_EQ(text(), QStringLiteral("%1:%2:00")
                                  .arg(minutes / 60, 2, 10, QLatin1Char('0'))
                                  .arg(minutes % 60, 2, 10, QLatin1Char('0')));
    }
}

TEST_F(DeckOSStatusTest, DelayedTicksUseElapsedTimeAndExpiryNeverChangesPlayback) {
    play->set(1);
    choice(30)->trigger();
    now = 95000;
    tick();
    EXPECT_EQ(text(), QStringLiteral("00:28:25"));
    now = 2000000;
    tick();
    EXPECT_EQ(text(), QStringLiteral("00:00:00"));
    EXPECT_DOUBLE_EQ(play->get(), 1);
}

TEST_F(DeckOSStatusTest, CountdownSurvivesPageChangesAndCanBeStoppedOrRestarted) {
    choice(60)->trigger();
    now = 1000;
    page->set(2);
    QApplication::processEvents();
    EXPECT_EQ(text(), QStringLiteral("00:59:59"));
    bar->findChild<QAction*>("StopCountdown")->trigger();
    EXPECT_EQ(text(), QStringLiteral("UTILITY"));
    page->set(0);
    QApplication::processEvents();
    EXPECT_TRUE(text().isEmpty());
    choice(180)->trigger();
    now += 1000;
    tick();
    EXPECT_EQ(text(), QStringLiteral("02:59:59"));
}

TEST_F(DeckOSStatusTest, TappingClockOpensTheDurationMenu) {
    EXPECT_FALSE(bar->findChild<QMenu*>()->isVisible());
    bar->findChild<QPushButton*>("CountdownClock")->click();
    QApplication::processEvents();
    EXPECT_TRUE(bar->findChild<QMenu*>()->isVisible());
    choice(30)->trigger();
    EXPECT_FALSE(bar->findChild<QMenu*>()->isVisible());
    EXPECT_EQ(text(), QStringLiteral("00:30:00"));
}
} // namespace
