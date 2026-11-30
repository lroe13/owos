#include <limits>
#include <memory>
#include <vector>

#include "control/controlobject.h"
#include "engine/controls/keycontrol.h"
#include "library/deckoskeycompat.h"
#include "test/mixxxtest.h"
#include "track/keyutils.h"

namespace {
using namespace mixxx::track::io::key;
using Compatibility = DeckOSKeyCompatibility;

TEST(DeckOSKeyCompatibilityTest, CanonicalCircleOfFifthsNeighborsUseUpstreamRules) {
    for (const auto key : {C_MAJOR, G_MAJOR, F_MAJOR, A_MINOR, E_MINOR, D_MINOR}) {
        EXPECT_EQ(deckOSKeyCompatibility(key, C_MAJOR, true, 0), Compatibility::Compatible);
    }
    for (const auto key : {D_FLAT_MAJOR, F_SHARP_MAJOR, C_SHARP_MINOR}) {
        EXPECT_EQ(deckOSKeyCompatibility(key, C_MAJOR, true, 0), Compatibility::Other);
    }
    EXPECT_EQ(deckOSKeyCompatibility(C_MAJOR, A_MINOR, true, 0), Compatibility::Compatible);
}

TEST(DeckOSKeyCompatibilityTest, UnknownUnloadedAndDetunedReferencesStayNeutral) {
    for (double key : {0.0, -1.0, 25.0, 1.5, 1e100,
                 std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity()}) {
        EXPECT_EQ(deckOSKeyCompatibility(C_MAJOR, key, true, 0), Compatibility::Unknown);
    }
    EXPECT_EQ(deckOSKeyCompatibility(INVALID, C_MAJOR, true, 0), Compatibility::Unknown);
    EXPECT_EQ(deckOSKeyCompatibility(C_MAJOR, C_MAJOR, false, 0), Compatibility::Unknown);
    for (double distance : {-0.01, 0.01, std::numeric_limits<double>::quiet_NaN(),
                 std::numeric_limits<double>::infinity()}) {
        EXPECT_EQ(deckOSKeyCompatibility(C_MAJOR, C_MAJOR, true, distance), Compatibility::Unknown);
    }
    EXPECT_EQ(deckOSKeyCompatibility(C_MAJOR, C_MAJOR, true, 0.00001), Compatibility::Compatible);
    EXPECT_EQ(deckOSKeyCompatibility(C_MAJOR, C_MAJOR, true, -0.00001), Compatibility::Compatible);
}

TEST(DeckOSKeyCompatibilityTest, NativeMetadataIdWinsAndTextFallbackUsesUpstreamParser) {
    EXPECT_EQ(deckOSMetadataKey(C_MAJOR, "Gm"), C_MAJOR);
    EXPECT_EQ(deckOSMetadataKey(0, "Gm"), G_MINOR);
    EXPECT_EQ(deckOSMetadataKey(-1, "8A"), A_MINOR);
    EXPECT_EQ(deckOSMetadataKey(0, "Unrecognized"), INVALID);
    EXPECT_EQ(deckOSMetadataKey(0, QString()), INVALID);
}

class DeckOSNativeKeyTest : public MixxxTest {
  protected:
    void SetUp() override {
        // The actual KeyControl calculates pitch/rate/keylock behavior. These
        // controls supply transport state; no audio is decoded or processed.
        for (const char* name : {"rate_ratio", "vinylcontrol_enabled", "vinylcontrol_rate", "keylock"}) {
            m_controls.push_back(std::make_unique<ControlObject>(ConfigKey(m_group, name)));
        }
        set("rate_ratio", 1);
        set("vinylcontrol_rate", 1);
        m_key = std::make_unique<KeyControl>(m_group, config());
        set("file_key", C_MAJOR);
    }

    void TearDown() override {
        m_key.reset();
        m_controls.clear();
    }

    void set(const char* name, double value) {
        ControlObject::set(ConfigKey(m_group, name), value);
    }

    Compatibility compatibility(ChromaticKey candidate) {
        // DeckVisuals copies this exact native key value to visual_key on its
        // render tick; we do not recreate that update loop or its pitch math.
        return deckOSKeyCompatibility(candidate,
                ControlObject::get(ConfigKey(m_group, "key")), true,
                ControlObject::get(ConfigKey(m_group, "visual_key_distance")));
    }

    const QString m_group = QStringLiteral("[Channel1]");
    std::vector<std::unique_ptr<ControlObject>> m_controls;
    std::unique_ptr<KeyControl> m_key;
};

TEST_F(DeckOSNativeKeyTest, RateShiftAndOriginalKeylockUseActualEngineKeyControl) {
    EXPECT_EQ(compatibility(C_MAJOR), Compatibility::Compatible);
    set("rate_ratio", KeyUtils::semitoneChangeToPowerOf2(1));
    EXPECT_EQ(m_key->getKey(), D_FLAT_MAJOR);
    EXPECT_EQ(compatibility(C_MAJOR), Compatibility::Other);
    set("keylockMode", 0); // Upstream mode: lock original track key.
    set("keylock", 1);
    EXPECT_EQ(m_key->getKey(), C_MAJOR);
    EXPECT_EQ(compatibility(C_MAJOR), Compatibility::Compatible);
    set("rate_ratio", KeyUtils::semitoneChangeToPowerOf2(2));
    EXPECT_EQ(m_key->getKey(), C_MAJOR);
}

TEST_F(DeckOSNativeKeyTest, PitchChangesAndFractionalSemitonesUseNativeDistance) {
    set("pitch", 7);
    EXPECT_EQ(m_key->getKey(), G_MAJOR);
    EXPECT_EQ(compatibility(G_MAJOR), Compatibility::Compatible);
    set("pitch", 7.25);
    EXPECT_EQ(m_key->getKey(), G_MAJOR);
    EXPECT_NEAR(ControlObject::get(ConfigKey(m_group, "visual_key_distance")), 0.25, 1e-8);
    EXPECT_EQ(compatibility(G_MAJOR), Compatibility::Unknown);
    set("pitch", 0);
    EXPECT_EQ(compatibility(C_MAJOR), Compatibility::Compatible);
}

TEST_F(DeckOSNativeKeyTest, NativeUnknownFileKeyNeverProducesACompatibilityClaim) {
    set("file_key", INVALID);
    EXPECT_EQ(m_key->getKey(), INVALID);
    EXPECT_EQ(compatibility(C_MAJOR), Compatibility::Unknown);
}
} // namespace
