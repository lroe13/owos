#include <QCoreApplication>
#include <QDir>
#include <QDomDocument>
#include <QEvent>
#include <QFile>
#include <QImage>
#include <QPainter>
#include <QPushButton>
#include <QSlider>
#include <QTemporaryDir>
#include <gtest/gtest.h>
#include <memory>

#include "control/controlaudiotaperpot.h"
#include "control/controlobject.h"
#include "control/controlpotmeter.h"
#include "control/controlproxy.h"
#include "preferences/usersettings.h"
#include "skin/legacy/skincontext.h"
#include "waveform/waveformwidgetfactory.h"
#include "waveform/renderers/waveformrenderbeat.h"
#include "waveform/renderers/waveformwidgetrenderer.h"
#include "track/beats.h"
#include "track/track.h"
#include "widget/wdeckosutility.h"

namespace {
class DeckOSUtilityTest : public testing::Test {
  protected:
    void SetUp() override {
        ASSERT_TRUE(m_directory.isValid());
        m_path = m_directory.filePath("mixxx.cfg");
        QFile file(m_path);
        ASSERT_TRUE(file.open(QIODevice::WriteOnly));
        file.close();
        m_config.reset(new UserSettings(m_path));
        ControlDoublePrivate::setUserConfig(m_config);
        m_page = std::make_unique<ControlObject>(ConfigKey("[DeckOS]", "page"));
        m_touch = std::make_unique<ControlObject>(ConfigKey("[Controls]", "touch_shift"));
        makeAudioControls();
        m_factory = WaveformWidgetFactory::createInstance();
        ASSERT_TRUE(m_factory->setConfig(m_config));
        m_factory->setDefaultZoom(3);
        m_factory->setFrameRate(60);
        makeWidget();
    }

    void TearDown() override {
        m_widget.reset();
        WaveformWidgetFactory::destroy();
        m_gain.reset();
        m_headGain.reset();
        m_headMix.reset();
        m_page.reset();
        m_touch.reset();
        ControlDoublePrivate::setUserConfig(UserSettingsPointer());
    }

    void validateNativeBeatOpacity() {
        const int alpha = m_factory->getBeatGridAlpha();
        // Native shader and raster beat renderers divide by 100; this catches
        // byte-alpha values such as180 even when a factory getter accepts them.
        ASSERT_GE(alpha, 0);
        ASSERT_LE(alpha, 100);
        QColor color(Qt::white);
        color.setAlphaF(static_cast<float>(alpha) / 100.0f);
        EXPECT_NEAR(color.alphaF(), alpha / 100.0, 1.0 / 65535.0);

        WaveformWidgetRenderer renderer(QStringLiteral("[Channel1]"));
        renderer.setDisplayBeatGridAlpha(alpha);
        auto track = Track::newTemporary();
        ASSERT_TRUE(track->trySetBeats(mixxx::Beats::fromConstTempo(mixxx::audio::SampleRate(44100),
                mixxx::audio::kStartFramePos, mixxx::Bpm(120))));
        renderer.setTrack(track);
        WaveformRenderBeat beatRenderer(&renderer);
        QDomDocument document;
        ASSERT_TRUE(document.setContent(QStringLiteral("<Visual><BeatColor>#ffffff</BeatColor></Visual>")));
        SkinContext context(m_config, QStringLiteral("test"));
        beatRenderer.setup(document.documentElement(), context);
        QImage image(8, 8, QImage::Format_ARGB32);
        image.fill(Qt::black);
        QPainter painter(&image);
        // Exercise native beat setup/draw with synthetic beat metadata. With no
        // transport sample window it exits before painting waveform geometry.
        beatRenderer.draw(&painter, nullptr);
    }

    void makeAudioControls() {
        m_gain = std::make_unique<ControlAudioTaperPot>(ConfigKey("[Master]", "gain"), -14, 14, 0.5);
        m_headGain = std::make_unique<ControlAudioTaperPot>(ConfigKey("[Master]", "headGain"), -14, 14, 0.5);
        m_headMix = std::make_unique<ControlPotmeter>(ConfigKey("[Master]", "headMix"), -1., 1.);
        m_headMix->setDefaultValue(-1.);
    }

    void makeWidget() {
        m_widget = std::make_unique<WDeckOSUtility>();
        m_widget->resize(800, 448);
        SkinContext context(m_config, QStringLiteral("test"));
        m_widget->setup(QDomNode(), context);
        m_widget->show();
        flushEvents();
    }

    static void flushEvents() {
        QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
        QCoreApplication::processEvents();
    }

    QPushButton* button(const QString& text) {
        for (auto* candidate : m_widget->findChildren<QPushButton*>()) {
            if (candidate->text() == text && candidate->isVisible()) {
                return candidate;
            }
        }
        ADD_FAILURE() << "Missing visible button: " << text.toStdString();
        return nullptr;
    }

    void click(const QString& text) {
        auto* target = button(text);
        ASSERT_NE(target, nullptr);
        ASSERT_TRUE(target->isEnabled());
        target->click();
        flushEvents();
    }

    QTemporaryDir m_directory;
    QString m_path;
    UserSettingsPointer m_config;
    WaveformWidgetFactory* m_factory = nullptr;
    std::unique_ptr<ControlObject> m_page, m_touch;
    std::unique_ptr<ControlAudioTaperPot> m_gain, m_headGain;
    std::unique_ptr<ControlPotmeter> m_headMix;
    std::unique_ptr<WDeckOSUtility> m_widget;
};

TEST_F(DeckOSUtilityTest, CancelDoesNotChangeEngineAndApplySurvivesSettingsReload) {
    click("Waveform zoom");
    EXPECT_DOUBLE_EQ(m_factory->getDefaultZoom(), 3);
    click("BACK");
    EXPECT_DOUBLE_EQ(m_factory->getDefaultZoom(), 3);
    click("Waveform zoom");
    click("APPLY");
    EXPECT_DOUBLE_EQ(m_factory->getDefaultZoom(), 4);
    click("Display");
    click("Waveform frame rate");
    EXPECT_EQ(m_factory->getFrameRate(), 60);
    click("APPLY");
    EXPECT_EQ(m_factory->getFrameRate(), 20);
    UserSettings reloaded(m_path);
    EXPECT_DOUBLE_EQ(reloaded.getValue<double>(ConfigKey("[Waveform]", "DefaultZoom")), 4);
    EXPECT_EQ(reloaded.getValue<int>(ConfigKey("[Waveform]", "FrameRate")), 20);
}

TEST_F(DeckOSUtilityTest, ApplyingMarkersDoesNotOverwriteUneditedLiveZoom) {
    click("Beatgrid markers");
    m_factory->setDefaultZoom(6); // Another native control changed while Utility was open.
    click("APPLY");
    EXPECT_DOUBLE_EQ(m_factory->getDefaultZoom(), 6);
    EXPECT_EQ(m_factory->getBeatGridAlpha(), 0);
    UserSettings reloaded(m_path);
    EXPECT_DOUBLE_EQ(reloaded.getValue<double>(ConfigKey("[Waveform]", "DefaultZoom")), 6);
    EXPECT_EQ(reloaded.getValue<int>(ConfigKey("[Waveform]", "beatGridAlpha")), 0);
}

TEST_F(DeckOSUtilityTest, MarkerOnAndWaveformDefaultsUseBrighterOpacityOnlyAfterApply) {
    click("Beatgrid markers");
    click("APPLY");
    ASSERT_EQ(m_factory->getBeatGridAlpha(), 0);
    click("Beatgrid markers");
    EXPECT_EQ(m_factory->getBeatGridAlpha(), 0);
    click("APPLY");
    EXPECT_EQ(m_factory->getBeatGridAlpha(), 100);
    validateNativeBeatOpacity();
    click("Beatgrid markers");
    click("APPLY");
    click("DEFAULTS");
    EXPECT_EQ(m_factory->getBeatGridAlpha(), 0);
    click("APPLY");
    EXPECT_EQ(m_factory->getBeatGridAlpha(), 100);
    validateNativeBeatOpacity();
    UserSettings reloaded(m_path);
    EXPECT_EQ(reloaded.getValue<int>(ConfigKey("[Waveform]", "beatGridAlpha")), 100);
}

TEST_F(DeckOSUtilityTest, UneditedOperatorOpacityRemainsWithinNativePercentContract) {
    m_factory->setDisplayBeatGridAlpha(42);
    m_config->setValue(ConfigKey("[Waveform]", "beatGridAlpha"), 42);
    m_widget.reset();
    makeWidget();
    click("Waveform zoom");
    click("APPLY");
    EXPECT_EQ(m_factory->getBeatGridAlpha(), 42);
    validateNativeBeatOpacity();
    UserSettings reloaded(m_path);
    EXPECT_EQ(reloaded.getValue<int>(ConfigKey("[Waveform]", "beatGridAlpha")), 42);
    click("Beatgrid markers");
    click("APPLY");
    EXPECT_EQ(m_factory->getBeatGridAlpha(), 0);
    validateNativeBeatOpacity();
}

TEST_F(DeckOSUtilityTest, DefaultsAreStagedUntilApplyAndCanBeCancelled) {
    click("Display");
    click("Waveform frame rate");
    click("APPLY");
    ASSERT_EQ(m_factory->getFrameRate(), 20);
    click("DEFAULTS");
    EXPECT_EQ(m_factory->getFrameRate(), 20);
    click("BACK");
    EXPECT_EQ(m_factory->getFrameRate(), 20);
    click("DEFAULTS");
    click("APPLY");
    EXPECT_EQ(m_factory->getFrameRate(), 60);
    UserSettings reloaded(m_path);
    EXPECT_EQ(reloaded.getValue<int>(ConfigKey("[Waveform]", "FrameRate")), 60);
}

TEST_F(DeckOSUtilityTest, AudioApplyPersistsButSkinReloadDoesNotResetLiveMixer) {
    click("Audio");
    auto sliders = m_widget->findChildren<QSlider*>();
    ASSERT_EQ(sliders.size(), 3);
    sliders[0]->setValue(40);
    ControlProxy gain("[Master]", "gain");
    EXPECT_NEAR(gain.getParameter(), 0.5, 0.001);
    click("APPLY");
    EXPECT_NEAR(gain.getParameter(), 0.4, 0.001);
    gain.setParameter(0.7);
    m_widget.reset();
    makeWidget();
    EXPECT_NEAR(gain.getParameter(), 0.7, 0.001);
    UserSettings reloaded(m_path);
    EXPECT_NEAR(reloaded.getValue<double>(ConfigKey("[DeckOSUtility]", "gain")), 0.4, 0.001);
}

TEST_F(DeckOSUtilityTest, NewEngineControlsRestoreSavedAudioAfterSettingsReload) {
    click("Audio");
    const auto sliders = m_widget->findChildren<QSlider*>();
    ASSERT_EQ(sliders.size(), 3);
    sliders[0]->setValue(35);
    click("APPLY");
    m_widget.reset();
    m_gain.reset();
    m_headGain.reset();
    m_headMix.reset();
    m_config.reset(new UserSettings(m_path));
    ControlDoublePrivate::setUserConfig(m_config);
    ASSERT_TRUE(m_factory->setConfig(m_config));
    makeAudioControls();
    makeWidget();
    ControlProxy gain("[Master]", "gain");
    EXPECT_NEAR(gain.getParameter(), 0.35, 0.001);
}

TEST_F(DeckOSUtilityTest, SaveFailureRemainsVisibleAndCanBeRetried) {
    click("Waveform zoom");
    ASSERT_TRUE(QFile::remove(m_path));
    ASSERT_TRUE(QDir().mkdir(m_path)); // A real filesystem error, not a mocked save.
    click("APPLY");
    ASSERT_NE(button("RETRY SAVE"), nullptr);
    EXPECT_TRUE(button("RETRY SAVE")->isEnabled());
    ASSERT_TRUE(QDir().rmdir(m_path));
    click("RETRY SAVE");
    ASSERT_NE(button("APPLY"), nullptr);
    EXPECT_FALSE(button("APPLY")->isEnabled());
    UserSettings reloaded(m_path);
    EXPECT_DOUBLE_EQ(reloaded.getValue<double>(ConfigKey("[Waveform]", "DefaultZoom")), 4);
}
} // namespace
