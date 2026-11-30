#include "library/deckoskeycompat.h"

#include <cmath>
#include "track/keyutils.h"

DeckOSKeyCompatibility deckOSKeyCompatibility(
        mixxx::track::io::key::ChromaticKey candidate,
        double visualReferenceKey,
        bool referenceLoaded,
        double visualKeyDistance) {
    constexpr double kNumericalZeroDistance = 1e-4;
    using namespace mixxx::track::io::key;
    if (!referenceLoaded || !std::isfinite(visualReferenceKey) ||
            visualReferenceKey < C_MAJOR || visualReferenceKey > B_MINOR ||
            std::floor(visualReferenceKey) != visualReferenceKey ||
            !std::isfinite(visualKeyDistance) ||
            std::abs(visualKeyDistance) > kNumericalZeroDistance ||
            !ChromaticKey_IsValid(candidate) || candidate == INVALID) {
        return DeckOSKeyCompatibility::Unknown;
    }
    const auto reference = KeyUtils::keyFromNumericValue(visualReferenceKey);
    return KeyUtils::getCompatibleKeys(reference).contains(candidate)
            ? DeckOSKeyCompatibility::Compatible : DeckOSKeyCompatibility::Other;
}

mixxx::track::io::key::ChromaticKey deckOSMetadataKey(int keyId, const QString& keyText) {
    const auto key = KeyUtils::keyFromNumericValue(keyId);
    return key == mixxx::track::io::key::INVALID ? KeyUtils::guessKeyFromText(keyText) : key;
}
