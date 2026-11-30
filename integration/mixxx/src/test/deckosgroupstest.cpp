#include <QApplication>
#include <QElapsedTimer>
#include <QLabel>
#include <QListWidget>
#include <QPointer>
#include <QPushButton>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QThread>
#include <QUuid>

#include "library/deckosgroupquery.h"
#include "library/searchquery.h"
#include "library/searchqueryparser.h"
#include "test/mixxxtest.h"
#include "track/track.h"
#include "widget/deckoslibrarygroups.h"

namespace {
class DeckOSGroupsTest : public MixxxTest {
  protected:
    void SetUp() override {
        m_connection = QUuid::createUuid().toString();
        m_database = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), m_connection);
        m_path = getTestDataDir().filePath(QStringLiteral("groups.sqlite"));
        m_database.setDatabaseName(m_path);
        ASSERT_TRUE(m_database.open());
        QSqlQuery query(m_database);
        ASSERT_TRUE(query.exec("CREATE TABLE track_locations(id INTEGER PRIMARY KEY, fs_deleted INTEGER)"));
        ASSERT_TRUE(query.exec("CREATE TABLE library(id INTEGER PRIMARY KEY, location INTEGER, "
                               "artist TEXT, album TEXT, genre TEXT, mixxx_deleted INTEGER)"));
    }

    void TearDown() override {
        m_database.close();
        m_database = QSqlDatabase();
        QSqlDatabase::removeDatabase(m_connection);
    }

    void add(int id, const QString& artist, const QString& album,
            const QString& genre, bool hidden = false, bool missing = false) {
        QSqlQuery query(m_database);
        query.prepare("INSERT INTO track_locations VALUES (?, ?)");
        query.addBindValue(id);
        query.addBindValue(missing ? 1 : 0);
        ASSERT_TRUE(query.exec());
        query.prepare("INSERT INTO library VALUES (?, ?, ?, ?, ?, ?)");
        query.addBindValue(id);
        query.addBindValue(id);
        query.addBindValue(artist);
        query.addBindValue(album);
        query.addBindValue(genre);
        query.addBindValue(hidden ? 1 : 0);
        ASSERT_TRUE(query.exec());
    }

    mixxx::DbConnectionPoolPtr pool() const {
        mixxx::DbConnection::Params params;
        params.type = QStringLiteral("QSQLITE");
        params.filePath = m_path;
        return mixxx::DbConnectionPool::create(params, m_connection + QStringLiteral("-worker"));
    }

    bool awaitGroups(DeckOSLibraryGroups* view, int count) {
        auto* list = view->findChild<QListWidget*>(QStringLiteral("LibraryGroupList"));
        QElapsedTimer timer;
        timer.start();
        while (timer.elapsed() < 15000) {
            QApplication::processEvents();
            if (list->isEnabled() && list->count() == count) {
                return true;
            }
            QThread::msleep(1);
        }
        return false;
    }

    QSqlDatabase m_database;
    QString m_connection;
    QString m_path;
};

TEST_F(DeckOSGroupsTest, GroupsUnicodeCaseAndExcludesHiddenOrMissingTracks) {
    add(1, QString::fromUtf8("Björk"), "A", "Electronic");
    add(2, QString::fromUtf8("BJÖRK"), "B", "electronic");
    add(3, "Other", "A", "Jazz");
    add(4, "Hidden", "A", "Jazz", true);
    add(5, "Missing", "A", "Jazz", false, true);
    const auto artists = readDeckOSLibraryGroups(m_database, DeckOSGroupField::Artist);
    ASSERT_TRUE(artists.error.isEmpty());
    ASSERT_EQ(artists.groups.size(), 2);
    int grouped = 0;
    for (const auto& group : artists.groups) {
        grouped += group.trackIds.size();
        if (group.trackIds.size() == 2) {
            EXPECT_EQ(group.trackIds.front(), TrackId(QVariant(1)));
            EXPECT_EQ(group.trackIds.back(), TrackId(QVariant(2)));
        }
    }
    EXPECT_EQ(grouped, 3);
    EXPECT_EQ(readDeckOSLibraryGroups(m_database, DeckOSGroupField::Album).groups.size(), 2);
    EXPECT_EQ(readDeckOSLibraryGroups(m_database, DeckOSGroupField::Genre).groups.size(), 2);
}

TEST_F(DeckOSGroupsTest, MissingMetadataIsNeutralAndSpecialTextNeverBecomesQuerySyntax) {
    add(1, QString(), QString(), QString());
    add(2, "  ", "", "");
    add(3, "DJ \"Quoted\" OR 100%_\\", "Album", "Genre");
    const auto result = readDeckOSLibraryGroups(m_database, DeckOSGroupField::Artist);
    ASSERT_EQ(result.groups.size(), 2);
    for (const auto& group : result.groups) {
        const auto filter = deckOSIdSetFilter(group.trackIds);
        EXPECT_FALSE(filter.contains("Quoted"));
        auto node = parseDeckOSGroupQuery(filter);
        ASSERT_NE(node, nullptr);
        QSqlQuery query(m_database);
        ASSERT_TRUE(query.exec(QStringLiteral("SELECT COUNT(*) FROM library WHERE %1").arg(node->toSql())));
        ASSERT_TRUE(query.next());
        EXPECT_EQ(query.value(0).toInt(), group.trackIds.size());
        if (group.trackIds.size() == 2) {
            EXPECT_QSTRING_EQ(QStringLiteral("(Unknown)"), group.label);
        }
    }
}

TEST_F(DeckOSGroupsTest, InvalidRecognizedIdSetsFailClosed) {
    EXPECT_EQ(parseDeckOSGroupQuery("artist:test"), nullptr);
    for (const QString token : {QStringLiteral("deckos_ids:"), QStringLiteral("deckos_ids:0"),
                 QStringLiteral("deckos_ids:-1"), QStringLiteral("deckos_ids:1,,2"),
                 QStringLiteral("deckos_ids:2147483648"), QStringLiteral("deckos_ids:1;DROP"),
                 QStringLiteral("deckos_ids:1, 2"), QStringLiteral("deckos_ids:1.0"),
                 QStringLiteral("deckos_ids:١")}) {
        auto node = parseDeckOSGroupQuery(token);
        ASSERT_NE(node, nullptr);
        EXPECT_QSTRING_EQ(QStringLiteral("0"), node->toSql());
        EXPECT_FALSE(node->match(Track::newTemporary()));
    }
}

TEST_F(DeckOSGroupsTest, FiftyThousandSparseIdsUseFlatSqlAndMatchDirtyTracksExactly) {
    QList<TrackId> ids;
    for (int i = 0; i < 50000; ++i) {
        ids.append(TrackId(QVariant(i * 3 + 1)));
    }
    const auto filter = deckOSIdSetFilter(ids);
    ASSERT_GT(filter.size(), 32767); // filter must never pass through a QLineEdit
    SearchQueryParser parser(nullptr, {});
    const auto node = parser.parseQuery(filter, QString());
    ASSERT_NE(node, nullptr);
    QSqlQuery query(m_database);
    ASSERT_TRUE(query.exec(QStringLiteral("SELECT COUNT(*) FROM (SELECT 1 AS id UNION ALL SELECT 2 "
                                          "UNION ALL SELECT 149998) WHERE %1").arg(node->toSql())));
    ASSERT_TRUE(query.next());
    EXPECT_EQ(query.value(0).toInt(), 2);
    TrackPointer member(new Track(mixxx::FileAccess(), TrackId(QVariant(149998))));
    TrackPointer other(new Track(mixxx::FileAccess(), TrackId(QVariant(2))));
    member->setArtist("Changed after database snapshot");
    other->setArtist("Changed after database snapshot");
    EXPECT_TRUE(member->isDirty());
    EXPECT_TRUE(other->isDirty());
    EXPECT_TRUE(node->match(member));
    EXPECT_FALSE(node->match(other));
}

TEST_F(DeckOSGroupsTest, UserOrSearchCannotEscapeMembershipInSqlOrDirtyTrackMatching) {
    SearchQueryParser parser(nullptr, {});
    const auto query = parseDeckOSFilteredQuery(parser,
            QStringLiteral("id:1 OR id:2"), QStringLiteral("deckos_ids:2,3"));
    ASSERT_NE(query, nullptr);
    QSqlQuery sql(m_database);
    ASSERT_TRUE(sql.exec(QStringLiteral("SELECT id FROM (SELECT 1 AS id UNION ALL SELECT 2 "
                                       "UNION ALL SELECT 3) WHERE %1").arg(query->toSql())));
    ASSERT_TRUE(sql.next());
    EXPECT_EQ(sql.value(0).toInt(), 2);
    EXPECT_FALSE(sql.next());
    for (int id = 1; id <= 3; ++id) {
        TrackPointer track(new Track(mixxx::FileAccess(), TrackId(QVariant(id))));
        track->setArtist("Unsaved metadata");
        EXPECT_TRUE(track->isDirty());
        EXPECT_EQ(query->match(track), id == 2);
    }
}

TEST_F(DeckOSGroupsTest, EmptySearchAndMalformedMembershipRemainConstrained) {
    SearchQueryParser parser(nullptr, {});
    EXPECT_EQ(parseDeckOSFilteredQuery(parser, "id:1", "genre:House"), nullptr);
    const auto emptySearch = parseDeckOSFilteredQuery(parser, "", "deckos_ids:2");
    ASSERT_NE(emptySearch, nullptr);
    TrackPointer track(new Track(mixxx::FileAccess(), TrackId(QVariant(2))));
    EXPECT_TRUE(emptySearch->match(track));
    EXPECT_QSTRING_EQ(QStringLiteral("id IN (2)"), emptySearch->toSql());
    for (const QString token : {QStringLiteral("deckos_ids:"),
                 QStringLiteral("deckos_ids:2 OR id:1"), QStringLiteral("deckos_ids:2,-1")}) {
        const auto invalid = parseDeckOSFilteredQuery(parser, "id:1 OR id:2", token);
        ASSERT_NE(invalid, nullptr);
        EXPECT_FALSE(invalid->match(track));
        QSqlQuery sql(m_database);
        ASSERT_TRUE(sql.exec(QStringLiteral("SELECT 2 AS id WHERE %1").arg(invalid->toSql())));
        EXPECT_FALSE(sql.next());
    }
}

TEST_F(DeckOSGroupsTest, AsyncCategoryChangesDiscardOldResultsAndActivateExactMembership) {
    add(1, "Artist A", "Album A", "Genre A");
    add(2, "Artist B", "Album A", "Genre B");
    QString selected;
    DeckOSLibraryGroups view(nullptr, pool(), [&selected](const QString& value) { selected = value; });
    view.resize(644, 298);
    view.show();
    view.openCategory("Artists");
    view.openCategory("Albums");
    ASSERT_TRUE(awaitGroups(&view, 1));
    view.activateSelection();
    EXPECT_QSTRING_EQ(QStringLiteral("deckos_ids:1,2"), selected);
    view.openCategory("Artists");
    ASSERT_TRUE(awaitGroups(&view, 2));
    view.findChild<QPushButton*>(QStringLiteral("LibraryGroupGenres"))->click();
    ASSERT_TRUE(awaitGroups(&view, 2));
    auto* list = view.findChild<QListWidget*>(QStringLiteral("LibraryGroupList"));
    EXPECT_TRUE(list->item(0)->text().startsWith("Genre"));
    view.moveSelection(1000);
    EXPECT_EQ(list->currentRow(), 1);
    view.activateSelection();
    EXPECT_QSTRING_EQ(QStringLiteral("deckos_ids:2"), selected);
}

TEST_F(DeckOSGroupsTest, DestroyingGroupViewWhileQueryRunsDoesNotRetainWidget) {
    QWidget owner;
    auto* view = new DeckOSLibraryGroups(&owner, pool(), [](const QString&) {});
    QPointer<DeckOSLibraryGroups> guarded(view);
    view->openCategory("Artists");
    delete view;
    QApplication::processEvents();
    EXPECT_TRUE(guarded.isNull());
}

TEST_F(DeckOSGroupsTest, DatabaseFailureIsDistinctFromAnEmptyLibrary) {
    const auto empty = readDeckOSLibraryGroups(m_database, DeckOSGroupField::Artist);
    EXPECT_TRUE(empty.error.isEmpty());
    EXPECT_TRUE(empty.groups.isEmpty());
    const auto failed = readDeckOSLibraryGroups(QSqlDatabase(), DeckOSGroupField::Artist);
    EXPECT_FALSE(failed.error.isEmpty());
    EXPECT_TRUE(failed.groups.isEmpty());
}
} // namespace
