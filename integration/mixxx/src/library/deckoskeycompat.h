#pragma once

#include <QString>
#include "proto/keys.pb.h"

enum class DeckOSKeyCompatibility { Unknown, Compatible, Other };

// The reference key/distance are native engine display controls. No pitch or
// keylock math is duplicated here. Distance tolerance is numerical zero only,
// not a claim about musical tolerance or audible compatibility.
DeckOSKeyCompatibility deckOSKeyCompatibility(
        mixxx::track::io::key::ChromaticKey candidate,
        double visualReferenceKey,
        bool referenceLoaded,
        double visualKeyDistance);

// Metadata-only fallback for native Browse models without a key_id column.
mixxx::track::io::key::ChromaticKey deckOSMetadataKey(int keyId, const QString& keyText);
