#include "library/deckosgroupquery.h"

#include <algorithm>
#include <QSet>
#include <QStringList>
#include "library/searchquery.h"
#include "library/searchqueryparser.h"
#include "track/track.h"

namespace {
const QString kPrefix = QStringLiteral("deckos_ids:");

class IdSetNode final : public QueryNode {
  public:
    explicit IdSetNode(QSet<int> ids) : m_ids(std::move(ids)) {}

    bool match(const TrackPointer& track) const override {
        return track && m_ids.contains(track->getId().toVariant().toInt());
    }

    QString toSql() const override {
        if (m_ids.isEmpty()) {
            return QStringLiteral("0");
        }
        auto ordered = m_ids.values();
        std::sort(ordered.begin(), ordered.end());
        QStringList values;
        values.reserve(ordered.size());
        for (int id : ordered) {
            values.append(QString::number(id));
        }
        return QStringLiteral("id IN (%1)").arg(values.join(','));
    }

  private:
    const QSet<int> m_ids;
};
} // namespace

std::unique_ptr<QueryNode> parseDeckOSGroupQuery(const QString& token) {
    if (!token.startsWith(kPrefix)) {
        return nullptr;
    }
    QSet<int> ids;
    const auto values = token.mid(kPrefix.size()).split(',');
    for (const auto& value : values) {
        bool valid = !value.isEmpty();
        for (const auto character : value) {
            valid = valid && character >= QLatin1Char('0') && character <= QLatin1Char('9');
        }
        bool converted = false;
        const int id = value.toInt(&converted);
        if (!valid || !converted || id <= 0) {
            return std::make_unique<IdSetNode>(QSet<int>());
        }
        ids.insert(id);
    }
    return std::make_unique<IdSetNode>(std::move(ids));
}

QString deckOSIdSetFilter(const QList<TrackId>& ids) {
    QStringList values;
    values.reserve(ids.size());
    for (const auto& id : ids) {
        // Never turn a partly invalid membership list into a broader filter.
        if (!id.isValid() || id.toVariant().toInt() <= 0) {
            return kPrefix;
        }
        values.append(id.toString());
    }
    return kPrefix + values.join(',');
}

std::unique_ptr<QueryNode> parseDeckOSFilteredQuery(const SearchQueryParser& parser,
        const QString& query, const QString& extraFilter) {
    auto membership = parseDeckOSGroupQuery(extraFilter);
    if (!membership) {
        return nullptr;
    }
    auto combined = std::make_unique<AndNode>();
    combined->addNode(parser.parseQuery(query, QString()));
    combined->addNode(std::move(membership));
    return combined;
}
