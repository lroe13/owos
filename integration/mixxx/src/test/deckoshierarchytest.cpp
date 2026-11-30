#include <QApplication>
#include <QTreeView>
#include <QTest>

#include "library/treeitem.h"
#include "library/treeitemmodel.h"
#include "test/mixxxtest.h"
#include "widget/deckoslibraryhierarchy.h"

namespace {
class DeckOSHierarchyTest : public MixxxTest {
  protected:
    void SetUp() override {
        auto root = std::make_unique<TreeItem>();
        auto* folder = root->appendChild("Folder", "/fixture/folder/");
        folder->appendChild("Child", "/fixture/folder/child/");
        root->appendChild("Playlist", 42);
        m_model.setRootItem(std::move(root));
    }
    static void show(DeckOSLibraryHierarchy* view) {
        view->resize(644, 298);
        view->show();
        view->activateWindow();
        view->onShow();
        QApplication::processEvents();
    }
    TreeItemModel m_model;
};

TEST_F(DeckOSHierarchyTest, NativeModelExpansionActivationAndBackRetainSelection) {
    QList<QVariant> opened;
    int expansions = 0;
    DeckOSLibraryHierarchy view(nullptr, &m_model,
            [&opened](const QModelIndex& index) { opened.append(index.data(TreeItemModel::kDataRole)); },
            [&expansions](const QModelIndex&) { ++expansions; });
    show(&view);
    auto* tree = view.findChild<QTreeView*>();
    ASSERT_NE(tree, nullptr);
    EXPECT_EQ(tree->model(), &m_model); // Reuse the feature model, no copied tree.
    EXPECT_EQ(tree->rootIndex(), m_model.getRootIndex());
    EXPECT_EQ(expansions, 0); // Showing a feature must not expand its hidden root.
    view.activateSelection();
    EXPECT_EQ(expansions, 1);
    EXPECT_TRUE(opened.isEmpty());
    view.moveSelection(1);
    EXPECT_EQ(tree->currentIndex().data().toString(), "Child");
    view.activateSelection();
    ASSERT_EQ(opened.size(), 1);
    EXPECT_EQ(opened.first().toString(), "/fixture/folder/child/");
    view.hide();
    show(&view); // Returning from a track result keeps the selected folder.
    EXPECT_EQ(tree->currentIndex().data().toString(), "Child");
    EXPECT_TRUE(view.backToParent());
    EXPECT_EQ(tree->currentIndex().data().toString(), "Folder");
    EXPECT_FALSE(view.backToParent());
}

TEST_F(DeckOSHierarchyTest, TouchLeafActivatesOriginalPlaylistIdentifier) {
    QList<QVariant> opened;
    DeckOSLibraryHierarchy view(nullptr, &m_model,
            [&opened](const QModelIndex& index) { opened.append(index.data(TreeItemModel::kDataRole)); });
    show(&view);
    auto* tree = view.findChild<QTreeView*>();
    ASSERT_NE(tree, nullptr);
    const auto playlist = m_model.index(1, 0);
    QTest::mouseClick(tree->viewport(), Qt::LeftButton, Qt::NoModifier,
            tree->visualRect(playlist).center());
    ASSERT_EQ(opened.size(), 1);
    EXPECT_EQ(opened.first().toInt(), 42);
}

TEST_F(DeckOSHierarchyTest, RemovedSelectionAndModelReplacementDoNotReuseStaleIndexes) {
    int activations = 0;
    DeckOSLibraryHierarchy view(nullptr, &m_model,
            [&activations](const QModelIndex&) { ++activations; });
    show(&view);
    view.activateSelection();
    view.moveSelection(1);
    ASSERT_TRUE(m_model.removeRows(0, 1)); // Remove selected child's entire parent.
    view.onShow();
    auto* tree = view.findChild<QTreeView*>();
    ASSERT_NE(tree, nullptr);
    EXPECT_EQ(tree->currentIndex().data().toString(), "Playlist");
    view.activateSelection();
    EXPECT_EQ(activations, 1);
    TreeItemModel replacement;
    view.setFeature(&replacement, [&activations](const QModelIndex&) { ++activations; });
    view.activateSelection();
    EXPECT_EQ(activations, 1);
    EXPECT_FALSE(view.backToParent());
    EXPECT_EQ(tree->model(), &replacement);
}

TEST_F(DeckOSHierarchyTest, ModelResetRestoresHiddenRootWithoutExpandingIt) {
    int expansions = 0;
    DeckOSLibraryHierarchy view(nullptr, &m_model, {},
            [&expansions](const QModelIndex&) { ++expansions; });
    show(&view);
    auto replacementRoot = std::make_unique<TreeItem>();
    replacementRoot->appendChild("Replacement", 99);
    m_model.setRootItem(std::move(replacementRoot));
    QApplication::processEvents();
    auto* tree = view.findChild<QTreeView*>();
    ASSERT_NE(tree, nullptr);
    EXPECT_EQ(tree->rootIndex(), m_model.getRootIndex());
    EXPECT_EQ(tree->currentIndex().data().toString(), "Replacement");
    EXPECT_EQ(expansions, 0);
    EXPECT_FALSE(view.backToParent());
}

TEST_F(DeckOSHierarchyTest, LazyExpansionMayReplaceDescendantsSafely) {
    DeckOSLibraryHierarchy view(nullptr, &m_model, {}, [this](const QModelIndex& parent) {
        ASSERT_TRUE(m_model.removeRows(0, 1, parent));
        std::vector<std::unique_ptr<TreeItem>> children;
        children.push_back(std::make_unique<TreeItem>("Refreshed", "/fixture/refreshed/"));
        m_model.insertTreeItemRows(std::move(children), 0, parent);
    });
    show(&view);
    view.activateSelection();
    view.moveSelection(1);
    auto* tree = view.findChild<QTreeView*>();
    ASSERT_NE(tree, nullptr);
    EXPECT_EQ(tree->currentIndex().data().toString(), "Refreshed");
    EXPECT_TRUE(view.backToParent());
}
TEST_F(DeckOSHierarchyTest, DeviceScopeExcludesOtherRootsAndBackStopsAtDeviceBoundary) {
    m_model.getRootItem()->child(0)->child(0)->appendChild("Nested playlist", 77);
    DeckOSLibraryHierarchy view(nullptr, &m_model, {});
    const auto device = m_model.index(0, 0, m_model.getRootIndex());
    view.setFeatureRoot(device);
    show(&view);
    auto* tree = view.findChild<QTreeView*>();
    ASSERT_NE(tree, nullptr);
    EXPECT_EQ(tree->rootIndex(), device);
    EXPECT_EQ(tree->currentIndex().data().toString(), "Child");
    EXPECT_FALSE(view.backToParent());
    view.activateSelection();
    view.moveSelection(1);
    EXPECT_EQ(tree->currentIndex().data().toString(), "Nested playlist");
    EXPECT_TRUE(view.backToParent());
    EXPECT_FALSE(view.backToParent());
    view.moveSelection(100);
    EXPECT_NE(tree->currentIndex().data().toString(), "Playlist");
}

TEST_F(DeckOSHierarchyTest, FeatureSelectionClearsLoadingDisableAndPriorDeviceScope) {
    DeckOSLibraryHierarchy view(nullptr, &m_model, {});
    view.setFeatureRoot(m_model.index(0, 0, m_model.getRootIndex()));
    view.setEnabled(false); // Sources loading/error state.
    view.setFeature(&m_model, {}); // Ordinary category may reuse exactly this model.
    show(&view);
    auto* tree = view.findChild<QTreeView*>();
    EXPECT_TRUE(view.isEnabled());
    EXPECT_EQ(tree->rootIndex(), m_model.getRootIndex());
    EXPECT_EQ(tree->currentIndex().data().toString(), "Folder");
}

TEST_F(DeckOSHierarchyTest, InvalidatedDeviceScopeCannotExposeOtherDevices) {
    int opened = 0;
    DeckOSLibraryHierarchy view(nullptr, &m_model,
            [&opened](const QModelIndex&) { ++opened; });
    view.setFeatureRoot(m_model.index(0, 0, m_model.getRootIndex()));
    show(&view);
    ASSERT_TRUE(m_model.removeRows(0, 1));
    view.onShow();
    view.activateSelection();
    auto* tree = view.findChild<QTreeView*>();
    EXPECT_FALSE(tree->isVisible());
    EXPECT_FALSE(tree->currentIndex().isValid());
    EXPECT_EQ(opened, 0);
    EXPECT_FALSE(view.backToParent());
    view.setFeature(&m_model, {});
    EXPECT_EQ(tree->currentIndex().data().toString(), "Playlist");
}
} // namespace
