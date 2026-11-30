#pragma once

#include <functional>
#include <QList>
#include <QWidget>
#include "library/libraryview.h"
#include "track/trackid.h"
#include "util/db/dbconnectionpool.h"

class QLabel;
class QListWidget;
class QPushButton;
class QSqlDatabase;

enum class DeckOSGroupField { Artist, Album, Genre };

struct DeckOSLibraryGroup {
    QString label;
    QList<TrackId> trackIds;
};

struct DeckOSLibraryGroupResult {
    QList<DeckOSLibraryGroup> groups;
    QString error;
};

// Called on the database's owning thread; production invokes it in a worker.
DeckOSLibraryGroupResult readDeckOSLibraryGroups(
        const QSqlDatabase& database, DeckOSGroupField field);

class DeckOSLibraryGroups final : public QWidget, public LibraryView {
  public:
    DeckOSLibraryGroups(QWidget* parent,
            mixxx::DbConnectionPoolPtr pool,
            std::function<void(const QString&)> activateFilter);
    void openCategory(const QString& category);
    void moveSelection(int steps);
    void activateSelection();
    void onShow() override;
    bool hasFocus() const override;
    void setFocus() override;

  private:
    void refresh();
    void showResult(DeckOSLibraryGroupResult result);
    void updateHeading();

    const mixxx::DbConnectionPoolPtr m_pool;
    const std::function<void(const QString&)> m_activateFilter;
    DeckOSGroupField m_field = DeckOSGroupField::Artist;
    bool m_artistCategory = true;
    quint64 m_generation = 0;
    QLabel* m_heading;
    QLabel* m_status;
    QPushButton* m_artists;
    QPushButton* m_genres;
    QListWidget* m_list;
    QList<DeckOSLibraryGroup> m_groups;
};
