#include <QApplication>
#include <QElapsedTimer>
#include <QScopeGuard>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QThread>
#include <QUuid>
#include <QDialog>
#include <QListWidget>
#include <QPushButton>
#include <memory>
#include <vector>

#include "control/controlobject.h"
#include "library/librarycontrol.h"
#include "library/deckosstoragebackend.h"
#include "library/libraryview.h"
#include "library/treeitem.h"
#include "library/treeitemmodel.h"
#include "test/mixxxtest.h"
#include "widget/wdeckosnavigation.h"
#include "widget/deckoslibrarygroups.h"
#include "widget/deckoslibraryhierarchy.h"
#include "widget/wdeckossources.h"
#include "widget/wlibrary.h"

namespace {
// A real Qt item view supplies native cursor/focus behavior without audio,
// database fixtures or mocking the LibraryControl event dispatch under test.
class NavigationListView final : public QListWidget, public LibraryView {
  public:
    void onShow() override {}
    bool hasFocus() const override { return QListWidget::hasFocus(); }
    void setFocus() override { QListWidget::setFocus(Qt::OtherFocusReason); }
};

// Navigation must not depend on the host system bus or UDisks response time.
// Hold the real widget's async service boundary until the test completes discovery.
class NavigationStorage final : public DeckOSStorageBackend {
  public:
    ScanResult pendingScan;
    void scan(ScanResult result) override { pendingScan = std::move(result); }
    void mount(const DeckOSStorageDevice&, OperationResult) override {
        ADD_FAILURE() << "Internal-library navigation must not mount media";
    }
    void unmount(const DeckOSStorageDevice&, OperationResult) override {
        ADD_FAILURE() << "Internal-library navigation must not unmount media";
    }
};

class DeckOSNavigationTest : public MixxxTest {
  protected:
    void SetUp() override {
        for (const char* item : {"num_decks", "num_samplers", "num_preview_decks"}) {
            m_appControls.push_back(std::make_unique<ControlObject>(ConfigKey("[App]", item)));
        }
        m_page = std::make_unique<ControlObject>(ConfigKey("[DeckOS]", "page"));
        m_category = std::make_unique<ControlObject>(ConfigKey("[DeckOS]", "category"));
        m_page->set(1);
        m_category->set(4);
        m_window.resize(800, 480);
        m_library = new WLibrary(&m_window);
        m_library->setGeometry(156, 32, 644, 298);
        m_view = new NavigationListView();
        m_view->addItems({"First", "Second", "Third"});
        ASSERT_TRUE(m_library->registerView("Tracks", m_view));
        m_view->setCurrentRow(0);
        m_navigation = new WDeckOSNavigation(&m_window);
        m_navigation->setGeometry(0, 32, 156, 390);
        QObject::connect(m_navigation, &WDeckOSNavigation::categoryRequested,
                &m_window, [this](const QString& category) { m_activated.append(category); });
        m_controls = std::make_unique<LibraryControl>(nullptr);
        m_controls->bindLibraryWidget(m_library, nullptr);
        m_window.show();
        m_window.activateWindow();
        m_view->setFocus();
        flush();
        ASSERT_EQ(QApplication::activeWindow(), &m_window);
    }

    void TearDown() override {
        m_controls.reset();
        m_window.hide();
        delete m_navigation;
        delete m_library;
        m_page.reset();
        m_category.reset();
        m_appControls.clear();
        flush();
    }

    static void flush() { QCoreApplication::processEvents(); }

    void command(const char* name, double value = 1) {
        ControlObject::set(ConfigKey("[Library]", name), value);
        flush();
        ControlObject::set(ConfigKey("[Library]", name), 0);
        flush();
    }

    QWidget m_window;
    WLibrary* m_library = nullptr;
    NavigationListView* m_view = nullptr;
    WDeckOSNavigation* m_navigation = nullptr;
    std::unique_ptr<LibraryControl> m_controls;
    std::unique_ptr<ControlObject> m_page, m_category;
    std::vector<std::unique_ptr<ControlObject>> m_appControls;
    QStringList m_activated;
};

TEST_F(DeckOSNavigationTest, EncoderFocusSelectsCategoryThenReturnsToNativeRows) {
    command("MoveFocusForward");
    ASSERT_TRUE(m_navigation->hasCategoryFocus());
    command("MoveVertical", -1);
    EXPECT_EQ(m_category->get(), 4); // Turning alone does not open a category.
    command("MoveFocusForward");
    ASSERT_EQ(m_activated.size(), 1);
    EXPECT_EQ(m_activated.first(), QStringLiteral("Albums"));
    EXPECT_TRUE(m_view->hasFocus());
    command("MoveVertical");
    EXPECT_EQ(m_view->currentRow(), 1);
}

TEST_F(DeckOSNavigationTest, BackwardReturnsWithoutActivationAndHiddenNavKeepsNativeMovement) {
    command("MoveFocusBackward");
    ASSERT_TRUE(m_navigation->hasCategoryFocus());
    command("MoveVertical", 2);
    command("MoveFocusBackward");
    EXPECT_TRUE(m_activated.isEmpty());
    EXPECT_TRUE(m_view->hasFocus());
    m_navigation->hide();
    command("MoveVertical");
    EXPECT_EQ(m_view->currentRow(), 1);
    EXPECT_TRUE(m_activated.isEmpty());
}

TEST_F(DeckOSNavigationTest, SourceListUsesNativeSelectionAndExistingOpenAction) {
    NavigationStorage storage;
    WDeckOSSources sources(&m_window, &storage);
    auto* sourceList = sources.findChild<QListWidget*>(QStringLiteral("DeckOSSourceList"));
    ASSERT_NE(sourceList, nullptr);
    ASSERT_TRUE(storage.pendingScan);
    ASSERT_TRUE(sourceList->isEnabled()); // Read-only discovery must not disable navigation.
    auto completeScan = std::move(storage.pendingScan);
    completeScan({}, {});
    ASSERT_TRUE(sourceList->isEnabled());
    sources.setGeometry(0, 32, 800, 448);
    sources.show();
    m_navigation->raise();
    m_page->set(3);
    sources.focusList();
    flush();
    ASSERT_TRUE(sources.hasListFocus());
    QStringList opened;
    QObject::connect(&sources, &WDeckOSSources::openSourceRequested,
            &m_window, [&opened](const QString& root) { opened.append(root); });
    command("MoveFocusBackward");
    ASSERT_TRUE(m_navigation->hasCategoryFocus());
    command("MoveFocusBackward");
    ASSERT_TRUE(sources.hasListFocus());
    command("MoveFocusForward");
    ASSERT_EQ(opened.size(), 1);
    EXPECT_TRUE(opened.first().isEmpty()); // The real internal-library entry.
}

TEST_F(DeckOSNavigationTest, ModalDialogDoesNotActivateBackgroundCategory) {
    command("MoveFocusForward");
    QDialog dialog(&m_window);
    dialog.setModal(true);
    QPushButton confirm("Confirm", &dialog);
    bool confirmed = false;
    QObject::connect(&confirm, &QPushButton::clicked, &dialog, [&confirmed] { confirmed = true; });
    dialog.show();
    dialog.activateWindow();
    confirm.setFocus();
    flush();
    ASSERT_EQ(QApplication::activeModalWidget(), &dialog);
    command("GoToItem");
    EXPECT_TRUE(confirmed);
    EXPECT_TRUE(m_activated.isEmpty());
}
TEST_F(DeckOSNavigationTest, EncoderEntersRealDatabaseGroupsAndBackwardReturnsToCategories) {
    const QString name = QUuid::createUuid().toString();
    const auto removeConnection = qScopeGuard([name] { QSqlDatabase::removeDatabase(name); });
    auto database = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), name);
    const QString path = getTestDataDir().filePath("navigation-groups.sqlite");
    database.setDatabaseName(path);
    ASSERT_TRUE(database.open());
    {
        QSqlQuery query(database);
        ASSERT_TRUE(query.exec("CREATE TABLE track_locations(id INTEGER PRIMARY KEY, fs_deleted INTEGER)"));
        ASSERT_TRUE(query.exec("CREATE TABLE library(id INTEGER PRIMARY KEY, location INTEGER, "
                              "artist TEXT, album TEXT, genre TEXT, mixxx_deleted INTEGER)"));
        ASSERT_TRUE(query.exec("INSERT INTO track_locations VALUES (1,0),(2,0),(3,0)"));
        ASSERT_TRUE(query.exec("INSERT INTO library VALUES "
                              "(1,1,'Alpha','One','Genre',0),"
                              "(2,2,'Bravo','Two','Genre',0),"
                              "(3,3,'Charlie','Three','Genre',0)"));
    }
    mixxx::DbConnection::Params params;
    params.type = QStringLiteral("QSQLITE");
    params.filePath = path;
    const auto pool = mixxx::DbConnectionPool::create(params, name + "-worker");
    QStringList filters;
    auto* groups = new DeckOSLibraryGroups(nullptr, pool,
            [&filters](const QString& filter) { filters.append(filter); });
    ASSERT_TRUE(m_library->registerView("DeckOSGroups", groups));
    m_library->switchToView("DeckOSGroups");
    groups->openCategory("Artists");
    auto* list = groups->findChild<QListWidget*>(QStringLiteral("LibraryGroupList"));
    ASSERT_NE(list, nullptr);
    QElapsedTimer timer;
    timer.start();
    while ((!list->isEnabled() || list->count() != 3) && timer.elapsed() < 15000) {
        flush();
        QThread::msleep(1);
    }
    ASSERT_EQ(list->count(), 3);
    groups->setFocus();
    flush();
    ASSERT_TRUE(groups->hasFocus());
    command("MoveVertical");
    ASSERT_EQ(list->currentRow(), 1);
    command("MoveFocusForward");
    ASSERT_EQ(filters.size(), 1);
    EXPECT_EQ(filters.last(), QStringLiteral("deckos_ids:2"));
    command("MoveVertical");
    command("GoToItem");
    ASSERT_EQ(filters.size(), 2);
    EXPECT_EQ(filters.last(), QStringLiteral("deckos_ids:3"));
    command("MoveFocusBackward");
    EXPECT_TRUE(m_navigation->hasCategoryFocus());
    EXPECT_EQ(filters.size(), 2);
}
TEST_F(DeckOSNavigationTest, EncoderExpandsHierarchyAndActivatesOriginalChild) {
    TreeItemModel model;
    auto root = std::make_unique<TreeItem>();
    root->appendChild("Parent", 10)->appendChild("Playlist", 42);
    model.setRootItem(std::move(root));
    QList<QVariant> activated;
    auto* hierarchy = new DeckOSLibraryHierarchy(nullptr, &model,
            [&activated](const QModelIndex& index) {
                activated.append(index.data(TreeItemModel::kDataRole));
            });
    ASSERT_TRUE(m_library->registerView("DeckOSHierarchy", hierarchy));
    m_library->switchToView("DeckOSHierarchy");
    hierarchy->setFocus();
    flush();
    ASSERT_TRUE(hierarchy->hasFocus());
    command("MoveFocusForward"); // Open native tree disclosure first.
    EXPECT_TRUE(activated.isEmpty());
    command("MoveVertical");
    command("GoToItem");
    ASSERT_EQ(activated.size(), 1);
    EXPECT_EQ(activated.first().toInt(), 42);
    // Contextual Library::deckOsBack uses the real Library owner in production;
    // this small dispatch fixture deliberately has no Library/database owner.
}
} // namespace
