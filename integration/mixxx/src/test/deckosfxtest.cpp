#include <QDomDocument>
#include <QTest>
#include <memory>

#include "control/controlproxy.h"
#include "effects/backends/effectsbackendmanager.h"
#include "effects/effectchain.h"
#include "effects/effectslot.h"
#include "effects/effectsmanager.h"
#include "engine/channelhandle.h"
#include "engine/effects/engineeffectsmanager.h"
#include "skin/legacy/skincontext.h"
#include "test/mixxxtest.h"
#include "widget/wdeckosbeatselector.h"

namespace {
class DeckOSFXTest : public MixxxTest {
  protected:
    void SetUp() override {
        auto handles = std::make_shared<ChannelHandleFactory>();
        m_manager = std::make_unique<EffectsManager>(config(), handles);
        // EffectsManager::setup builds an OutputEffectChain that requires the
        // main input registered by EngineMixer during application startup.
        // Register native routing identities; these tests do not render audio.
        m_manager->registerInputChannel(ChannelHandleAndGroup(
                handles->getOrCreateHandle("[MasterOutput]"), "[MasterOutput]"));
        m_manager->registerOutputChannel(ChannelHandleAndGroup(
                handles->getOrCreateHandle("[Master]"), "[Master]"));
        m_manager->setup();
        m_manager->getEngineEffectsManager()->onCallbackStart();
        m_slot = m_manager->getStandardEffectChain(0)->getEffectSlot(0);
        m_selector = std::make_unique<WDeckOSBeatSelector>(nullptr, m_manager.get());
        QDomDocument document;
        ASSERT_TRUE(document.setContent(QStringLiteral(
                "<DeckOSBeatSelector><EffectUnit>1</EffectUnit><Effect>1</Effect></DeckOSBeatSelector>")));
        SkinContext context(config(), QStringLiteral("test"));
        m_selector->setup(document.documentElement(), context);
        m_selector->resize(92, 23);
        m_selector->show();
    }
    void TearDown() override {
        m_selector.reset();
        m_slot.clear();
        m_manager->getEngineEffectsManager()->onCallbackStart();
        m_manager.reset();
    }
    void load(const QString& id) {
        const auto manifest = m_manager->getBackendManager()->getManifest(id, EffectBackendType::BuiltIn);
        ASSERT_TRUE(manifest);
        m_slot->loadEffectWithDefaults(manifest);
        m_manager->getEngineEffectsManager()->onCallbackStart();
        QApplication::processEvents();
    }
    std::unique_ptr<EffectsManager> m_manager;
    EffectSlotPointer m_slot;
    std::unique_ptr<WDeckOSBeatSelector> m_selector;
};

TEST_F(DeckOSFXTest, BeatChoiceChangesActualRawEffectParameterWithinManifestBounds) {
    load("org.mixxx.effects.echo");
    ASSERT_TRUE(m_selector->isEnabled());
    ControlProxy time(m_slot->getGroup(), "parameter1");
    EXPECT_DOUBLE_EQ(time.get(), 0.5);
    const int index = m_selector->findData(0.5);
    ASSERT_GE(index, 0);
    m_selector->setCurrentIndex(index);
    QTest::keyClick(m_selector.get(), Qt::Key_Down);
    EXPECT_DOUBLE_EQ(time.get(), 1.0);
    for (int item = 0; item < m_selector->count(); ++item) {
        EXPECT_GE(m_selector->itemData(item).toDouble(), 0.0);
        EXPECT_LE(m_selector->itemData(item).toDouble(), 2.0);
    }
}

TEST_F(DeckOSFXTest, NonpresetControllerValueIsDisplayedWithoutInventingDivision) {
    load("org.mixxx.effects.echo");
    ControlProxy time(m_slot->getGroup(), "parameter1");
    time.set(0.3);
    QApplication::processEvents();
    EXPECT_DOUBLE_EQ(m_selector->currentData().toDouble(), 0.3);
    EXPECT_EQ(m_selector->currentText(), QStringLiteral("0.3"));
}

TEST_F(DeckOSFXTest, RemappedParameterFollowsManifestInsteadOfFixedSlotNumber) {
    load("org.mixxx.effects.echo");
    m_slot->swapParameters(EffectParameterType::Knob, 0, 1);
    ControlProxy time(m_slot->getGroup(), "parameter2");
    const int index = m_selector->findData(0.5);
    ASSERT_GE(index, 0);
    m_selector->setCurrentIndex(index);
    QTest::keyClick(m_selector.get(), Qt::Key_Down);
    EXPECT_DOUBLE_EQ(time.get(), 1.0);
}

TEST_F(DeckOSFXTest, NonbeatAndUnloadedEffectsHaveNoActiveDivisionControl) {
    load("org.mixxx.effects.echo");
    ASSERT_TRUE(m_selector->isEnabled());
    load("org.mixxx.effects.filter");
    EXPECT_FALSE(m_selector->isEnabled());
    EXPECT_EQ(m_selector->currentText(), QStringLiteral("—"));
    m_slot->loadEffectWithDefaults(nullptr);
    EXPECT_FALSE(m_selector->isEnabled());
    EXPECT_EQ(m_selector->currentText(), QStringLiteral("—"));
}
} // namespace
