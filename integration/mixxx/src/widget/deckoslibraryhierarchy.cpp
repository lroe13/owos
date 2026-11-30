#include "widget/deckoslibraryhierarchy.h"

#include <QAbstractItemModel>
#include <QHeaderView>
#include <QItemSelectionModel>
#include <QPainter>
#include <QPolygon>
#include <QTreeView>
#include <QVBoxLayout>
#include <utility>

#include "library/treeitemmodel.h"

namespace {
class HierarchyTree final : public QTreeView {
  public:
    explicit HierarchyTree(QWidget* parent) : QTreeView(parent) {}
    QString emptyText;

  protected:
    void paintEvent(QPaintEvent* event) override {
        QTreeView::paintEvent(event);
        if (model() && model()->rowCount(rootIndex()) == 0) {
            QPainter painter(viewport());
            painter.setPen(QColor("#adb5c1"));
            painter.drawText(viewport()->rect().adjusted(16, 0, -16, 0),
                    Qt::AlignCenter, emptyText);
        }
    }
    void drawBranches(QPainter* painter, const QRect& rect, const QModelIndex& index) const override {
        if (!model()->hasChildren(index)) {
            return;
        }
        const int x = rect.right() - indentation() / 2;
        const int y = rect.center().y();
        const QPolygon arrow = isExpanded(index)
                ? QPolygon({QPoint(x - 4, y - 2), QPoint(x + 4, y - 2), QPoint(x, y + 3)})
                : QPolygon({QPoint(x - 2, y - 4), QPoint(x - 2, y + 4), QPoint(x + 3, y)});
        painter->save();
        painter->setPen(Qt::NoPen);
        painter->setBrush(QColor("#adb5c1"));
        painter->drawPolygon(arrow);
        painter->restore();
    }
};
} // namespace

DeckOSLibraryHierarchy::DeckOSLibraryHierarchy(QWidget* parent, QAbstractItemModel* model,
        IndexAction activate, IndexAction expand)
        : QWidget(parent), m_tree(new HierarchyTree(this)) {
    setObjectName(QStringLiteral("DeckOSLibraryHierarchy"));
    m_tree->setObjectName(QStringLiteral("LibraryHierarchyTree"));
    m_tree->setHeaderHidden(true);
    m_tree->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_tree->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tree->setDragEnabled(false);
    m_tree->setAcceptDrops(false);
    m_tree->setUniformRowHeights(true);
    m_tree->setExpandsOnDoubleClick(false);
    m_tree->setIndentation(24);
    m_tree->setIconSize(QSize(24, 24));
    m_tree->setAlternatingRowColors(true);
    m_tree->setTextElideMode(Qt::ElideRight);
    m_tree->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_tree->setStyleSheet(QStringLiteral(
            "QTreeView { background:#181d23; alternate-background-color:#13181e;"
            "color:#edf0f4; border:0; outline:0; font:16px 'DejaVu Sans'; }"
            "QTreeView::item { height:44px; padding:0 8px; border:0; }"
            "QTreeView::item:selected { background:#2b5d8c; color:#edf0f4; }"
            "QTreeView::item:focus { border:1px solid #467fb8; }"
            "QScrollBar:vertical { background:#14181e; width:12px; }"
            "QScrollBar::handle:vertical { background:#495363; min-height:24px; border-radius:3px; }"));
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(m_tree);
    connect(m_tree, &QTreeView::expanded, this, [this](const QModelIndex& index) {
        if (m_expand && index != m_tree->rootIndex()) {
            // Upstream lazy expansion may remove/repopulate descendants.
            const QPersistentModelIndex stable(index);
            m_expand(stable);
        }
    });
    connect(m_tree, &QTreeView::clicked, this, [this] { activateSelection(); });
    connect(m_tree, &QTreeView::activated, this, [this] { activateSelection(); });
    setFeature(model, std::move(activate), std::move(expand));
}

void DeckOSLibraryHierarchy::setEmptyText(const QString& text) {
    static_cast<HierarchyTree*>(m_tree)->emptyText = text;
    m_tree->viewport()->update();
}

void DeckOSLibraryHierarchy::setFeature(QAbstractItemModel* model,
        IndexAction activate, IndexAction expand) {
    setEnabled(true);
    m_scopedRoot = false;
    m_featureRoot = QPersistentModelIndex();
    m_activate = std::move(activate);
    m_expand = std::move(expand);
    if (m_tree->model() == model) {
        m_selected = QPersistentModelIndex();
        resetRootIndex();
        onShow();
        return;
    }
    m_selected = QPersistentModelIndex();
    disconnect(m_modelResetConnection);
    disconnect(m_rowsRemovedConnection);
    auto* previousSelection = m_tree->selectionModel();
    if (previousSelection) {
        disconnect(previousSelection, nullptr, this, nullptr);
    }
    m_tree->setModel(model);
    resetRootIndex();
    if (model) {
        m_rowsRemovedConnection = connect(model, &QAbstractItemModel::rowsRemoved, this,
                [this] { onShow(); });
        m_modelResetConnection = connect(model, &QAbstractItemModel::modelReset, this, [this] {
            m_selected = QPersistentModelIndex();
            resetRootIndex();
            onShow();
        });
    }
    if (previousSelection && previousSelection != m_tree->selectionModel()) {
        previousSelection->deleteLater();
    }
    if (m_tree->selectionModel()) {
        connect(m_tree->selectionModel(), &QItemSelectionModel::currentChanged,
                this, [this](const QModelIndex& current) { m_selected = current; });
    }
    onShow();
}

void DeckOSLibraryHierarchy::setFeatureRoot(const QModelIndex& root) {
    m_scopedRoot = true;
    m_featureRoot = root.model() == m_tree->model() ? root : QModelIndex();
    m_selected = QPersistentModelIndex();
    resetRootIndex();
    onShow();
}

void DeckOSLibraryHierarchy::resetRootIndex() {
    if (m_scopedRoot) {
        m_tree->setRootIndex(m_featureRoot);
        return;
    }
    // Unlike conventional Qt trees, upstream TreeItemModel gives top-level
    // items a valid hidden-root parent. Anchor the view there: otherwise
    // scrollTo expands that pseudo-item and invokes lazy expansion on it.
    auto* nativeModel = qobject_cast<TreeItemModel*>(m_tree->model());
    m_tree->setRootIndex(nativeModel ? nativeModel->getRootIndex() : QModelIndex());
}

void DeckOSLibraryHierarchy::moveSelection(int steps) {
    QModelIndex current = m_tree->currentIndex();
    if (!current.isValid()) {
        onShow();
        return;
    }
    // Walk the view's visible rows, respecting expansion instead of flattening
    // or copying the feature model. Stop at the first/last visible item.
    while (steps != 0) {
        const QModelIndex next = steps > 0 ? m_tree->indexBelow(current) : m_tree->indexAbove(current);
        if (!next.isValid()) {
            break;
        }
        current = next;
        steps += steps > 0 ? -1 : 1;
    }
    m_tree->setCurrentIndex(current);
    m_tree->scrollTo(current);
}

void DeckOSLibraryHierarchy::activateSelection() {
    const QPersistentModelIndex current(m_tree->currentIndex());
    if (!isEnabled() || (m_scopedRoot && !m_featureRoot.isValid()) ||
            !current.isValid() || !m_tree->model() || current == m_tree->rootIndex()) {
        return;
    }
    m_selected = current;
    if (m_tree->model()->hasChildren(current) && !m_tree->isExpanded(current)) {
        m_tree->expand(current);
        return;
    }
    if (m_activate && current.isValid()) {
        m_activate(current);
    }
}

bool DeckOSLibraryHierarchy::backToParent() {
    const QModelIndex parent = m_tree->currentIndex().parent();
    if (!parent.isValid() || parent == m_tree->rootIndex()) {
        return false;
    }
    m_tree->collapse(parent);
    m_tree->setCurrentIndex(parent);
    m_tree->scrollTo(parent);
    setFocus();
    return true;
}

void DeckOSLibraryHierarchy::onShow() {
    const bool available = m_tree->model() && (!m_scopedRoot || m_featureRoot.isValid());
    m_tree->setVisible(available);
    if (!available) {
        m_tree->setCurrentIndex({});
        return;
    }
    const QModelIndex selected = m_selected.isValid() ? QModelIndex(m_selected)
                                                     : m_tree->model()->index(0, 0, m_tree->rootIndex());
    m_tree->setCurrentIndex(selected);
    if (selected.isValid()) {
        m_tree->scrollTo(selected);
    }
    setFocus();
}

bool DeckOSLibraryHierarchy::hasFocus() const {
    return m_tree->hasFocus();
}

void DeckOSLibraryHierarchy::setFocus() {
    m_tree->setFocus(Qt::OtherFocusReason);
}
