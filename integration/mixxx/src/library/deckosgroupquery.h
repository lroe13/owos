#pragma once

#include <memory>
#include <QString>
#include "track/trackid.h"

class QueryNode;
class SearchQueryParser;

// Internal, typed filter for an exact snapshot of a browser group's members.
// Unrecognized tokens return nullptr. Malformed recognized tokens match none.
std::unique_ptr<QueryNode> parseDeckOSGroupQuery(const QString& token);
QString deckOSIdSetFilter(const QList<TrackId>& ids);

// Preserve the complete user query as one operand, so OR cannot escape the
// exact membership constraint. nullptr leaves non-DeckOS filters unchanged.
std::unique_ptr<QueryNode> parseDeckOSFilteredQuery(const SearchQueryParser& parser,
        const QString& query, const QString& extraFilter);
