#include "widget/deckoslibrarygroups.h"

#include <algorithm>
#include <QCollator>
#include <QFutureWatcher>
#include <QHBoxLayout>
#include <QHash>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QVBoxLayout>
#include <QtConcurrentRun>
#include "library/deckosgroupquery.h"
#include "util/db/dbconnectionpooled.h"
#include "util/db/dbconnectionpooler.h"

DeckOSLibraryGroupResult readDeckOSLibraryGroups(
        const QSqlDatabase& database, DeckOSGroupField field) {
    DeckOSLibraryGroupResult result;
    QString column;
    switch (field) {
    case DeckOSGroupField::Artist: column = QStringLiteral("artist"); break;
    case DeckOSGroupField::Album: column = QStringLiteral("album"); break;
    case DeckOSGroupField::Genre: column = QStringLiteral("genre"); break;
    }
    if (!database.isOpen() || column.isEmpty()) {
        result.error = QStringLiteral("Library database unavailable");
        return result;
    }
    QSqlQuery query(database);
    query.setForwardOnly(true);
    // Identical visibility rules to the upstream LibraryTableModel. Column is
    // selected only from the enum above, never from metadata or user input.
    if (!query.exec(QStringLiteral(
                "SELECT library.id, library.%1 FROM library "
                "INNER JOIN track_locations ON library.location=track_locations.id "
                "WHERE mixxx_deleted=0 AND fs_deleted=0 ORDER BY library.id").arg(column))) {
        result.error = QStringLiteral("Could not read library groups");
        qWarning() << "DeckOS library groups:" << query.lastError();
        return result;
    }
    QHash<QString, int> indices;
    while (query.next()) {
        const QString label = query.value(1).toString().trimmed();
        const QString key = label.toCaseFolded();
        auto found = indices.constFind(key);
        int index;
        if (found == indices.constEnd()) {
            index = result.groups.size();
            indices.insert(key, index);
            result.groups.append({label.isEmpty() ? QStringLiteral("(Unknown)") : label, {}});
        } else {
            index = found.value();
        }
        result.groups[index].trackIds.append(TrackId(query.value(0)));
    }
    if (query.lastError().isValid()) {
        result.groups.clear();
        result.error = QStringLiteral("Could not finish reading library groups");
        return result;
    }
    QCollator collator;
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    collator.setNumericMode(true);
    std::stable_sort(result.groups.begin(), result.groups.end(),
            [&collator](const auto& left, const auto& right) {
                return collator.compare(left.label, right.label) < 0;
            });
    return result;
}

DeckOSLibraryGroups::DeckOSLibraryGroups(QWidget* parent,
        mixxx::DbConnectionPoolPtr pool,
        std::function<void(const QString&)> activateFilter)
        : QWidget(parent),
          m_pool(std::move(pool)),
          m_activateFilter(std::move(activateFilter)),
          m_heading(new QLabel(this)),
          m_status(new QLabel(this)),
          m_artists(new QPushButton(tr("ARTISTS"), this)),
          m_genres(new QPushButton(tr("GENRES"), this)),
          m_list(new QListWidget(this)) {
    setObjectName(QStringLiteral("DeckOSLibraryGroups"));
    m_list->setObjectName(QStringLiteral("LibraryGroupList"));
    m_status->setObjectName(QStringLiteral("LibraryGroupStatus"));
    m_artists->setObjectName(QStringLiteral("LibraryGroupArtists"));
    m_genres->setObjectName(QStringLiteral("LibraryGroupGenres"));
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
    auto* heading = new QHBoxLayout();
    heading->setContentsMargins(10, 0, 8, 0);
    heading->addWidget(m_heading, 1);
    for (auto* button : {m_artists, m_genres}) {
        button->setCheckable(true);
        button->setFocusPolicy(Qt::NoFocus);
        button->setFixedSize(100, 34);
        heading->addWidget(button);
    }
    layout->addLayout(heading);
    m_status->setAlignment(Qt::AlignCenter);
    layout->addWidget(m_status);
    layout->addWidget(m_list, 1);
    m_list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_list->setSelectionMode(QAbstractItemView::SingleSelection);
    setStyleSheet(QStringLiteral(
            "#DeckOSLibraryGroups { background:#14171c; color:#edf0f4; }"
            "#DeckOSLibraryGroups QLabel { color:#edf0f4; font-size:16px; min-height:36px; }"
            "#DeckOSLibraryGroups QPushButton { background:#252932; color:#edf0f4;"
            " border:1px solid #343a44; font-size:14px; }"
            "#DeckOSLibraryGroups QPushButton:checked { background:#2b5d8c; }"
            "#LibraryGroupList { background:#14171c; color:#edf0f4; border:0; font-size:16px; }"
            "#LibraryGroupList::item { min-height:44px; padding-left:12px; border-bottom:1px solid #252932; }"
            "#LibraryGroupList::item:selected { background:#2b5d8c; color:#ffffff; }"));
    connect(m_artists, &QPushButton::clicked, this, [this] {
        m_field = DeckOSGroupField::Artist;
        refresh();
    });
    connect(m_genres, &QPushButton::clicked, this, [this] {
        m_field = DeckOSGroupField::Genre;
        refresh();
    });
    connect(m_list, &QListWidget::itemClicked, this, [this] { activateSelection(); });
    connect(m_list, &QListWidget::itemActivated, this, [this] { activateSelection(); });
    updateHeading();
}

void DeckOSLibraryGroups::openCategory(const QString& category) {
    m_artistCategory = category == QStringLiteral("Artists");
    m_field = m_artistCategory ? DeckOSGroupField::Artist : DeckOSGroupField::Album;
    refresh();
}

void DeckOSLibraryGroups::updateHeading() {
    m_heading->setText(m_field == DeckOSGroupField::Album ? tr("ALBUMS") :
            m_field == DeckOSGroupField::Genre ? tr("GENRES") : tr("ARTISTS"));
    m_artists->setVisible(m_artistCategory);
    m_genres->setVisible(m_artistCategory);
    m_artists->setChecked(m_field == DeckOSGroupField::Artist);
    m_genres->setChecked(m_field == DeckOSGroupField::Genre);
}

void DeckOSLibraryGroups::refresh() {
    updateHeading();
    const quint64 generation = ++m_generation;
    m_groups.clear();
    m_list->clear();
    m_list->setEnabled(false);
    m_status->setText(tr("Loading…"));
    m_status->show();
    auto* watcher = new QFutureWatcher<DeckOSLibraryGroupResult>(this);
    connect(watcher, &QFutureWatcher<DeckOSLibraryGroupResult>::finished,
            this, [this, watcher, generation] {
                const auto result = watcher->result();
                watcher->deleteLater();
                if (generation == m_generation) {
                    showResult(result);
                }
            });
    // Capture immutable data only. Destruction disconnects the watcher; workers
    // never dereference this widget or use the GUI thread's SQL connection.
    watcher->setFuture(QtConcurrent::run([pool = m_pool, field = m_field] {
        const mixxx::DbConnectionPooler pooler(pool);
        const QSqlDatabase database = mixxx::DbConnectionPooled(pool);
        return readDeckOSLibraryGroups(database, field);
    }));
}

void DeckOSLibraryGroups::showResult(DeckOSLibraryGroupResult result) {
    m_groups = std::move(result.groups);
    for (const auto& group : m_groups) {
        m_list->addItem(QStringLiteral("%1     ·     %2").arg(group.label).arg(group.trackIds.size()));
    }
    m_list->setEnabled(!m_groups.isEmpty());
    m_status->setText(result.error.isEmpty() ? tr("No tracks") : result.error);
    m_status->setVisible(!result.error.isEmpty() || m_groups.isEmpty());
    if (!m_groups.isEmpty()) {
        m_list->setCurrentRow(0);
    }
}

void DeckOSLibraryGroups::moveSelection(int steps) {
    if (m_list->count()) {
        const qint64 row = static_cast<qint64>(m_list->currentRow()) + steps;
        m_list->setCurrentRow(static_cast<int>(qBound(qint64(0), row, qint64(m_list->count() - 1))));
    }
}

void DeckOSLibraryGroups::activateSelection() {
    const int row = m_list->currentRow();
    if (m_list->isEnabled() && row >= 0 && row < m_groups.size() && m_activateFilter) {
        m_activateFilter(deckOSIdSetFilter(m_groups.at(row).trackIds));
    }
}

void DeckOSLibraryGroups::onShow() {
    setFocus();
}

bool DeckOSLibraryGroups::hasFocus() const {
    return m_list->hasFocus();
}

void DeckOSLibraryGroups::setFocus() {
    m_list->setFocus(Qt::OtherFocusReason);
}
