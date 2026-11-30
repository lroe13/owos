#include <QApplication>
#include <QItemSelectionModel>
#include <QStandardItem>
#include <QStandardItemModel>
#include <memory>
#include <vector>

#include "control/controlobject.h"
#include "control/controlproxy.h"
#include "library/browse/browsetablemodel.h"
#include "test/librarytest.h"
#include "widget/deckoslibrarygroups.h"
#include "widget/deckostrackdelegate.h"
#include "widget/wlibrary.h"
#include "widget/wtracktableview.h"

namespace {
// The production table's Qt6 edit-click workaround dereferences its application
// Library. These read-only selection tests need neither editors nor an audio/
// AutoDJ application graph. Keep Qt's real selection handling, omitting only
// that editing workaround rather than passing a fake Library pointer.
class SelectionTestTable final : public WTrackTableView {
  public:
    using WTrackTableView::WTrackTableView;

  protected:
    void selectionChanged(const QItemSelection& selected,
            const QItemSelection& deselected) override {
        QTableView::selectionChanged(selected, deselected);
    }
};

// Real native models/selection and ControlObjects exercise GUI availability.
// The synthetic metadata rows are not decoded audio or hardware evidence.
class DeckOSBrowserActionsTest : public LibraryTest {
  protected:
    void SetUp() override {
        for (const char* key : {"category", "deck_pair"}) {
            m_controls.push_back(std::make_unique<ControlObject>(ConfigKey("[DeckOS]", key)));
        }
        for (int deck = 1; deck <= 4; ++deck) {
            m_controls.push_back(std::make_unique<ControlObject>(
                    ConfigKey(QStringLiteral("[Channel%1]").arg(deck), "play")));
        }
        m_window = std::make_unique<QWidget>();
        m_library = new WLibrary(m_window.get());
        m_table = new SelectionTestTable(m_library, config(), nullptr, 0);
        m_model = std::make_unique<BrowseTableModel>(nullptr, trackCollectionManager(), nullptr);
        m_table->setModel(m_model.get());
        m_library->addWidget(m_table);
        m_groups = new DeckOSLibraryGroups(m_library, dbConnectionPooler(), [](const QString&) {});
        m_library->addWidget(m_groups);
        configureDeckOSLibrary(m_library, nullptr);
        flush();
    }

    void TearDown() override {
        m_window.reset();
        m_model.reset();
        m_controls.clear();
        flush();
    }

    static void flush() {
        QApplication::processEvents();
        QApplication::processEvents();
    }

    void addRow(const QString& path = QStringLiteral("/synthetic/fixture.wav")) {
        QList<QStandardItem*> row;
        for (int column = 0; column < NUM_COLUMNS; ++column) {
            row.append(new QStandardItem());
        }
        row[COLUMN_TITLE]->setText("Synthetic fixture");
        row[COLUMN_NATIVELOCATION]->setText(path);
        m_model->appendRow(row);
        flush();
    }

    void selectRow(int row = 0) {
        m_table->selectionModel()->select(m_model->index(row, 0),
                QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
        m_table->selectionModel()->setCurrentIndex(m_model->index(row, 0), QItemSelectionModel::NoUpdate);
        flush();
    }

    void expectReady(bool preview, bool left, bool right) {
        EXPECT_EQ(ControlObject::get(ConfigKey("[DeckOS]", "browser_preview_ready")), preview ? 1 : 0);
        EXPECT_EQ(ControlObject::get(ConfigKey("[DeckOS]", "browser_load_left_ready")), left ? 1 : 0);
        EXPECT_EQ(ControlObject::get(ConfigKey("[DeckOS]", "browser_load_right_ready")), right ? 1 : 0);
    }

    std::unique_ptr<QWidget> m_window;
    std::unique_ptr<BrowseTableModel> m_model;
    WLibrary* m_library = nullptr;
    WTrackTableView* m_table = nullptr;
    DeckOSLibraryGroups* m_groups = nullptr;
    std::vector<std::unique_ptr<ControlObject>> m_controls;
};

TEST_F(DeckOSBrowserActionsTest, EmptyGroupAndUnselectedViewsDisableActions) {
    expectReady(false, false, false);
    addRow();
    expectReady(false, false, false);
    selectRow();
    expectReady(true, true, true);
    m_library->setCurrentWidget(m_groups);
    flush();
    expectReady(false, false, false);
    m_library->setCurrentWidget(m_table);
    flush();
    expectReady(true, true, true);
    m_table->clearSelection();
    flush();
    expectReady(false, false, false);
}

TEST_F(DeckOSBrowserActionsTest, PlayingGuardFollowsTheActiveDeckPair) {
    addRow();
    selectRow();
    ControlObject::set(ConfigKey("[Channel1]", "play"), 1);
    ControlObject::set(ConfigKey("[Channel4]", "play"), 1);
    flush();
    expectReady(true, false, true);
    ControlObject::set(ConfigKey("[DeckOS]", "deck_pair"), 1);
    flush();
    expectReady(true, true, false);
    ControlObject::set(ConfigKey("[Channel3]", "play"), 1);
    flush();
    expectReady(true, false, false);
    ControlObject::set(ConfigKey("[Channel3]", "play"), 0);
    ControlObject::set(ConfigKey("[Channel4]", "play"), 0);
    flush();
    expectReady(true, true, true);
}

TEST_F(DeckOSBrowserActionsTest, InvalidTrackUrlRemovalAndModelReplacementDisableActions) {
    addRow(QString());
    selectRow();
    expectReady(false, false, false);
    // Populate metadata as the browse worker does, not through the editable
    // model's setData(), which intentionally imports/writes a real Track.
    m_model->item(0, COLUMN_NATIVELOCATION)->setText("/synthetic/fixture.wav");
    flush();
    expectReady(true, true, true);
    m_model->removeRow(0);
    flush();
    expectReady(false, false, false);
    addRow();
    selectRow();
    expectReady(true, true, true);
    QStandardItemModel nonTrackModel;
    nonTrackModel.appendRow(new QStandardItem("A group, not a track"));
    m_table->setModel(&nonTrackModel);
    m_table->selectRow(0);
    flush();
    expectReady(false, false, false);
    m_table->setModel(m_model.get());
    flush();
    selectRow();
    expectReady(true, true, true);
}

TEST_F(DeckOSBrowserActionsTest, ReconfigurationIsIdempotentAndWidgetTeardownClearsReadiness) {
    addRow();
    selectRow();
    auto* original = ControlObject::getControl(ConfigKey("[DeckOS]", "browser_preview_ready"));
    ASSERT_NE(original, nullptr);
    configureDeckOSLibrary(m_library, nullptr);
    EXPECT_EQ(original, ControlObject::getControl(ConfigKey("[DeckOS]", "browser_preview_ready")));
    // A ControlObject deliberately does not echo its own writes through its
    // valueChanged signal. Retain a real consumer proxy and inspect its value.
    ControlProxy observer(ConfigKey("[DeckOS]", "browser_preview_ready"));
    EXPECT_EQ(observer.get(), 1);
    m_window.reset();
    flush();
    EXPECT_EQ(observer.get(), 0);
}
} // namespace
