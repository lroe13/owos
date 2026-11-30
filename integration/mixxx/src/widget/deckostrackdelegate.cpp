#include "widget/deckostrackdelegate.h"

#include <array>
#include <cmath>
#include <QEvent>
#include <QItemSelectionModel>
#include <QPointer>
#include <QHeaderView>
#include <QPainter>
#include <QPalette>
#include <QStyledItemDelegate>
#include <QTimer>

#include "control/controlproxy.h"
#include "control/controlobject.h"
#include "library/dao/trackschema.h"
#include "library/deckoskeycompat.h"
#include "library/tabledelegates/defaultdelegate.h"
#include "library/tabledelegates/coverartdelegate.h"
#include "library/trackmodel.h"
#include "widget/wlibrary.h"
#include "widget/wtracktableview.h"

namespace {
constexpr int kRowHeight = 44;
constexpr int kHeaderHeight = 32;
constexpr int kCoverSize = 32;

class DeckOSTitleDelegate final : public QStyledItemDelegate {
  public:
    explicit DeckOSTitleDelegate(WTrackTableView* table)
            : QStyledItemDelegate(table),
              m_cover(new CoverArtDelegate(table)) {
        m_cover->setParent(this);
        // Paint requests use the embedded 32px rect. The native scroll-inhibit
        // slot assumes a visible cover column width, so cannot be used here.
        QObject::connect(m_cover, &CoverArtDelegate::rowsChanged,
                table, [table](const QList<int>&) { table->viewport()->update(); });
    }

    void paint(QPainter* painter, const QStyleOptionViewItem& option,
            const QModelIndex& index) const override {
        auto* model = dynamic_cast<const TrackModel*>(index.model());
        if (!model) {
            QStyledItemDelegate::paint(painter, option, index);
            return;
        }
        painter->save();
        painter->setClipRect(option.rect);
        const bool selected = option.state & QStyle::State_Selected;
        painter->fillRect(option.rect, selected ? QColor("#2b5d8c")
                : QColor(index.row() % 2 ? "#13181e" : "#181d23"));

        QStyleOptionViewItem coverOption(option);
        coverOption.rect = QRect(option.rect.x() + 10, option.rect.y() + 6,
                kCoverSize, kCoverSize);
        coverOption.state &= ~QStyle::State_HasFocus;
        const int coverColumn = model->fieldIndex(LIBRARYTABLE_COVERART);
        if (coverColumn >= 0) {
            m_cover->paintItem(painter, coverOption,
                    index.sibling(index.row(), coverColumn));
        }

        const int textX = option.rect.x() + 52;
        const int textWidth = qMax(0, option.rect.width() - 60);
        QFont titleFont(option.font);
        titleFont.setPixelSize(15);
        titleFont.setBold(true);
        painter->setFont(titleFont);
        painter->setPen(QColor("#f1f3f5"));
        painter->drawText(QRect(textX, option.rect.y() + 4, textWidth, 21),
                Qt::AlignLeft | Qt::AlignVCenter,
                QFontMetrics(titleFont).elidedText(index.data().toString(),
                        Qt::ElideRight, textWidth));
        const int artistColumn = model->fieldIndex(LIBRARYTABLE_ARTIST);
        const QString artist = artistColumn >= 0
                ? index.sibling(index.row(), artistColumn).data().toString() : QString();
        QFont artistFont(option.font);
        artistFont.setPixelSize(12);
        artistFont.setBold(false);
        painter->setFont(artistFont);
        painter->setPen(QColor("#adb5c1"));
        painter->drawText(QRect(textX, option.rect.y() + 24, textWidth, 17),
                Qt::AlignLeft | Qt::AlignVCenter,
                QFontMetrics(artistFont).elidedText(artist, Qt::ElideRight, textWidth));
        painter->restore();
    }

    QSize sizeHint(const QStyleOptionViewItem& option,
            const QModelIndex& index) const override {
        return QSize(QStyledItemDelegate::sizeHint(option, index).width(), kRowHeight);
    }

  private:
    CoverArtDelegate* m_cover;
};

// Keep upstream key text, model colors and selection paint. The small green
// marker adds compatibility only when an explicitly selected, loaded reference
// has a known, numerically undetuned effective engine key.
class DeckOSKeyDelegate final : public DefaultDelegate {
  public:
    explicit DeckOSKeyDelegate(WTrackTableView* table)
            : DefaultDelegate(table),
              m_reference(new ControlProxy("[DeckOS]", "reference_deck", this,
                      ControlFlag::AllowMissingOrInvalid)) {
        auto repaint = [table](double) { table->viewport()->update(); };
        m_reference->connectValueChanged(this, repaint);
        const char* fields[] = {"visual_key", "track_loaded", "visual_key_distance"};
        for (int deck = 0; deck < 4; ++deck) {
            for (int field = 0; field < 3; ++field) {
                auto* control = new ControlProxy(QStringLiteral("[Channel%1]").arg(deck + 1),
                        QString::fromLatin1(fields[field]), this, ControlFlag::AllowMissingOrInvalid);
                m_decks[deck][field] = control;
                control->connectValueChanged(this, repaint);
            }
        }
    }

    void paint(QPainter* painter, const QStyleOptionViewItem& option,
            const QModelIndex& index) const override {
        DefaultDelegate::paint(painter, option, index);
        if (compatibility(index) != DeckOSKeyCompatibility::Compatible) {
            return;
        }
        painter->save();
        painter->setClipRect(option.rect);
        painter->fillRect(QRect(option.rect.left() + 2, option.rect.top() + 8,
                                 3, qMax(0, option.rect.height() - 16)), QColor("#59d3a0"));
        painter->restore();
    }

  private:
    DeckOSKeyCompatibility compatibility(const QModelIndex& index) const {
        const double reference = m_reference->get();
        if (!m_reference->valid() || !std::isfinite(reference) || reference < 1 || reference > 4 ||
                std::floor(reference) != reference) {
            return DeckOSKeyCompatibility::Unknown;
        }
        const auto& controls = m_decks[static_cast<int>(reference) - 1];
        if (!controls[0]->valid() || !controls[1]->valid() || !controls[2]->valid()) {
            return DeckOSKeyCompatibility::Unknown;
        }
        const auto* model = dynamic_cast<const TrackModel*>(index.model());
        if (!model) {
            return DeckOSKeyCompatibility::Unknown;
        }
        const int idColumn = model->fieldIndex(LIBRARYTABLE_KEY_ID);
        const int keyId = idColumn < 0 ? 0 : index.sibling(index.row(), idColumn).data().toInt();
        const auto candidate = deckOSMetadataKey(keyId, index.data().toString());
        return deckOSKeyCompatibility(candidate, controls[0]->get(),
                controls[1]->toBool(), controls[2]->get());
    }

    ControlProxy* m_reference;
    std::array<std::array<ControlProxy*, 3>, 4> m_decks{};
};

void styleTable(WTrackTableView* table) {
    auto* model = dynamic_cast<TrackModel*>(table->model());
    if (!model) {
        return;
    }
    const int title = model->fieldIndex(LIBRARYTABLE_TITLE);
    const int bpm = model->fieldIndex(LIBRARYTABLE_BPM);
    const int key = model->fieldIndex(LIBRARYTABLE_KEY);
    const int duration = model->fieldIndex(LIBRARYTABLE_DURATION);
    if (title < 0 || bpm < 0 || key < 0 || duration < 0) {
        return; // Non-track feature views retain their native presentation.
    }
    if (!dynamic_cast<DeckOSTitleDelegate*>(table->itemDelegateForColumn(title))) {
        auto* previous = table->itemDelegateForColumn(title);
        table->setItemDelegateForColumn(title, new DeckOSTitleDelegate(table));
        delete previous;
    }
    if (!dynamic_cast<DeckOSKeyDelegate*>(table->itemDelegateForColumn(key))) {
        auto* previous = table->itemDelegateForColumn(key);
        table->setItemDelegateForColumn(key, new DeckOSKeyDelegate(table));
        delete previous;
    }
    if (!table->property("deckOSPaletteApplied").toBool()) {
        table->setProperty("deckOSPaletteApplied", true);
        table->setAlternatingRowColors(true);
        QFont font = table->font();
        font.setPixelSize(16);
        table->setFont(font);
        QPalette palette = table->palette();
        palette.setColor(QPalette::Base, QColor("#181d23"));
        palette.setColor(QPalette::AlternateBase, QColor("#13181e"));
        palette.setColor(QPalette::Text, QColor("#edf0f4"));
        palette.setColor(QPalette::Highlight, QColor("#2b5d8c"));
        palette.setColor(QPalette::HighlightedText, QColor("#edf0f4"));
        table->setPalette(palette);
        // Keep native BPM/key/duration delegates, including their real values
        // and key-color semantics. Style their common view, not replacement cells.
        table->setStyleSheet(
                "QTableView { background:#181d23; alternate-background-color:#13181e;"
                "color:#edf0f4; selection-background-color:#2b5d8c;"
                "selection-color:#edf0f4; border:0; font-size:16px; }"
                "QTableView::item:selected { background:#2b5d8c; color:#edf0f4; }"
                "QHeaderView { background:#252932; color:#adb5c1; font-size:13px; }"
                "QHeaderView::section { background:#252932; color:#adb5c1;"
                "font-size:13px; border:0; padding-left:8px; }"
                "QTableCornerButton::section { background:#252932; border:0; }");
    }
    table->setShowGrid(false);
    table->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    table->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    table->verticalHeader()->hide();
    table->verticalHeader()->setSectionResizeMode(QHeaderView::Fixed);
    table->verticalHeader()->setDefaultSectionSize(kRowHeight);
    auto* header = table->horizontalHeader();
    header->setFixedHeight(kHeaderHeight);
    header->setStretchLastSection(false);
    header->setSectionsMovable(false);
    header->setSectionResizeMode(QHeaderView::Fixed);
    const int columns[] = {title, bpm, key, duration};
    for (int column = 0; column < table->model()->columnCount(); ++column) {
        table->setColumnHidden(column,
                column != title && column != bpm && column != key && column != duration);
    }
    for (int position = 0; position < 4; ++position) {
        header->moveSection(header->visualIndex(columns[position]), position);
    }
    table->setColumnWidth(bpm, 84);
    table->setColumnWidth(key, 76);
    table->setColumnWidth(duration, 80);
    table->setColumnWidth(title, qMax(120, table->viewport()->width() - 240));
}

// Mixxx replaces its header and column delegates when switching track models.
// Reapply after show/view changes, once native state restoration has completed.
class DeckOSLibraryStyle final : public QObject {
  public:
    explicit DeckOSLibraryStyle(WLibrary* widget)
            : QObject(widget),
              m_widget(widget),
              m_category(new ControlProxy("[DeckOS]", "category", this)),
              m_pair(new ControlProxy("[DeckOS]", "deck_pair", this)) {
        const char* names[] = {"browser_preview_ready", "browser_load_left_ready",
                "browser_load_right_ready"};
        for (int index = 0; index < 3; ++index) {
            m_ready[index] = new ControlObject(ConfigKey("[DeckOS]", names[index]));
            m_ready[index]->setParent(this);
            m_ready[index]->setReadOnly();
            m_ready[index]->forceSet(0);
        }
        for (int index = 0; index < 4; ++index) {
            m_play[index] = new ControlProxy(QStringLiteral("[Channel%1]").arg(index + 1),
                    QStringLiteral("play"), this);
            m_play[index]->connectValueChanged(this, [this](double) { schedule(); });
        }
        m_pair->connectValueChanged(this, [this](double) { schedule(); });
        m_category->connectValueChanged(this, [this](double) { schedule(); });
        widget->installEventFilter(this);
        connect(widget, &QStackedWidget::currentChanged, this,
                [this](int) { schedule(); });
        schedule();
    }

    ~DeckOSLibraryStyle() override {
        for (auto* control : m_ready) {
            control->forceSet(0);
        }
    }

  protected:
    bool eventFilter(QObject*, QEvent* event) override {
        if (event->type() == QEvent::Show || event->type() == QEvent::Resize ||
                event->type() == QEvent::ChildAdded) {
            schedule();
        }
        return false;
    }

  private:
    void schedule() {
        if (m_pending) {
            return;
        }
        m_pending = true;
        QTimer::singleShot(0, this, [this] {
            m_pending = false;
            // Reserve the search row above the single native library widget.
            // Restoring category keeps its original six-row browser geometry.
            const bool searching = m_category->get() == 7;
            m_widget->setGeometry(searching ? QRect(156, 36, 644, 262)
                                           : QRect(156, 0, 644, 298));
            for (auto* table : m_widget->findChildren<WTrackTableView*>()) {
                table->installEventFilter(this);
                styleTable(table);
            }
            updateActions();
        });
    }
    void updateActions() {
        auto* table = m_widget->currentWidget() ? m_widget->getCurrentTrackTableView() : nullptr;
        auto* selection = table ? table->selectionModel() : nullptr;
        auto* model = table ? table->model() : nullptr;
        if (selection != m_selection || model != m_model) {
            for (const auto& connection : m_actionConnections) {
                disconnect(connection);
            }
            m_actionConnections.clear();
            m_selection = selection;
            m_model = model;
            if (selection) {
                m_actionConnections.append(connect(selection, &QItemSelectionModel::selectionChanged,
                        this, [this] { schedule(); }));
                m_actionConnections.append(connect(selection, &QItemSelectionModel::currentChanged,
                        this, [this] { schedule(); }));
            }
            if (model) {
                m_actionConnections.append(connect(model, &QAbstractItemModel::modelReset,
                        this, [this] { schedule(); }));
                m_actionConnections.append(connect(model, &QAbstractItemModel::rowsRemoved,
                        this, [this] { schedule(); }));
                m_actionConnections.append(connect(model, &QAbstractItemModel::rowsInserted,
                        this, [this] { schedule(); }));
                m_actionConnections.append(connect(model, &QAbstractItemModel::dataChanged,
                        this, [this] { schedule(); }));
                m_actionConnections.append(connect(model, &QAbstractItemModel::layoutChanged,
                        this, [this] { schedule(); }));
                m_actionConnections.append(connect(model, &QObject::destroyed,
                        this, [this] { schedule(); }));
            }
        }
        bool preview = false;
        bool load = false;
        auto* trackModel = dynamic_cast<TrackModel*>(model);
        const auto rows = selection ? selection->selectedRows() : QModelIndexList();
        if (trackModel && !rows.isEmpty() && rows.first().isValid()) {
            // Match native loading's first selected row without deserializing a
            // Track or performing filesystem I/O merely to update the buttons.
            const auto url = trackModel->getTrackUrl(rows.first());
            if (url.isValid() && !url.isEmpty()) {
                const auto capabilities = trackModel->getCapabilities();
                preview = capabilities.testFlag(TrackModel::Capability::LoadToPreviewDeck);
                load = capabilities.testFlag(TrackModel::Capability::LoadToDeck);
            }
        }
        const bool validPair = m_pair->get() == 0 || m_pair->get() == 1;
        const int left = m_pair->get() == 1 ? 2 : 0;
        m_ready[0]->forceSet(preview);
        m_ready[1]->forceSet(load && validPair && m_play[left]->valid() && m_play[left]->get() <= 0);
        m_ready[2]->forceSet(load && validPair && m_play[left + 1]->valid() && m_play[left + 1]->get() <= 0);
    }

    WLibrary* m_widget;
    ControlProxy* m_category;
    ControlProxy* m_pair;
    std::array<ControlProxy*, 4> m_play{};
    std::array<ControlObject*, 3> m_ready{};
    QPointer<QItemSelectionModel> m_selection;
    QPointer<QAbstractItemModel> m_model;
    QList<QMetaObject::Connection> m_actionConnections;
    bool m_pending = false;
};
} // namespace

void configureDeckOSLibrary(WLibrary* widget, Library* library) {
    Q_UNUSED(library);
    if (!widget || widget->property("deckOSLibraryConfigured").toBool()) {
        return;
    }
    widget->setProperty("deckOSLibraryConfigured", true);
    new DeckOSLibraryStyle(widget);
}
