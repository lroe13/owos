#pragma once

#include <functional>
#include <QModelIndex>
#include <QPersistentModelIndex>
#include <QWidget>
#include "library/libraryview.h"

class QAbstractItemModel;
class QTreeView;

// Presentation over an upstream feature's existing tree model. No scanning,
// importing, filesystem writes or independent playlist state lives here.
class DeckOSLibraryHierarchy final : public QWidget, public LibraryView {
  public:
    using IndexAction = std::function<void(const QModelIndex&)>;
    DeckOSLibraryHierarchy(QWidget* parent, QAbstractItemModel* model,
            IndexAction activate, IndexAction expand = {});
    void setFeature(QAbstractItemModel* model, IndexAction activate, IndexAction expand = {});
    void setFeatureRoot(const QModelIndex& root);
    void setEmptyText(const QString& text);
    void moveSelection(int steps);
    void activateSelection();
    // Return false at the top level so the owner may leave the browser.
    bool backToParent();
    void onShow() override;
    bool hasFocus() const override;
    void setFocus() override;

  private:
    void resetRootIndex();
    QMetaObject::Connection m_modelResetConnection;
    QMetaObject::Connection m_rowsRemovedConnection;
    QPersistentModelIndex m_featureRoot;
    bool m_scopedRoot = false;
    QTreeView* m_tree;
    QPersistentModelIndex m_selected;
    IndexAction m_activate;
    IndexAction m_expand;
};
