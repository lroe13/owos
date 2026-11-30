#include "widget/wdeckossources.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLabel>
#include <QHideEvent>
#include <QListWidget>
#include <QPointer>
#include <QStorageInfo>
#include <QProgressBar>
#include <QPushButton>
#include <QTimer>
#include <utility>

namespace {
QString capacity(qint64 bytes) {
    return QString::number(double(bytes) / (1024 * 1024 * 1024), 'f', 1) + " GB";
}
QLabel* label(QWidget* parent, const QString& text, const QRect& rect) {
    auto* result = new QLabel(text, parent);
    result->setGeometry(rect);
    return result;
}
QPushButton* button(QWidget* parent, const QString& text, const QRect& rect) {
    auto* result = new QPushButton(text, parent);
    result->setGeometry(rect);
    return result;
}
} // namespace

WDeckOSSources::WDeckOSSources(QWidget* parent)
        : WDeckOSSources(parent, nullptr) {
}

WDeckOSSources::WDeckOSSources(QWidget* parent, DeckOSStorageBackend* backend)
        : WWidget(parent),
          m_backend(backend ? backend : DeckOSStorageBackend::create(this)),
          m_devices(new QListWidget(this)),
          m_name(label(this, {}, {172, 308, 450, 28})),
          m_format(label(this, {}, {172, 337, 440, 24})),
          m_capacity(label(this, {}, {570, 337, 215, 24})),
          m_status(label(this, {}, {172, 363, 610, 23})),
          m_usage(new QProgressBar(this)),
          m_eject(button(this, "EJECT", {122, 398, 136, 44})),
          m_refresh(button(this, "REFRESH", {264, 398, 170, 44})),
          m_open(button(this, "OPEN", {440, 398, 170, 44})) {
    setObjectName("DeckOSSources");
    setStyleSheet("#DeckOSSources { background:#101216; color:#edf0f4; }"
                  "QLabel { color:#adb5c1; font-size:13px; background:transparent; }"
                  "QListWidget { background:#101216; color:#edf0f4; border:0; font-size:16px; }"
                  "QListWidget::item { min-height:78px; padding-left:14px; border-bottom:1px solid #303640; }"
                  "QListWidget::item:selected { background:#2b5d8c; }"
                  "QPushButton { background:#252932; color:#edf0f4; border:1px solid #343a44; border-radius:3px; font-size:14px; font-weight:bold; }"
                  "QPushButton:disabled { color:#727985; background:#20242c; }"
                  "QProgressBar { border:0; background:#303640; }"
                  "QProgressBar::chunk { background:#467fb8; }");
    auto* sidebar = label(this, {}, {0, 0, 156, 390});
    sidebar->setStyleSheet("background:#191e24;");
    label(this, "DEVICE", {172, 4, 470, 28});
    auto* status = label(this, "STATUS", {660, 4, 125, 28});
    status->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_devices->setObjectName("DeckOSSourceList");
    m_devices->setGeometry(158, 34, 640, 240);
    m_capacity->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
    m_name->setStyleSheet("color:#edf0f4; font-size:18px; font-weight:bold;");
    m_usage->setGeometry(570, 366, 215, 6);
    m_usage->setRange(0, 100);
    m_usage->setTextVisible(false);
    auto* back = button(this, "BACK", {3, 398, 113, 44});
    auto* perform = button(this, "PERFORM", {616, 398, 181, 44});
    connect(back, &QPushButton::clicked, this, [this] { emit pageRequested(1); });
    connect(perform, &QPushButton::clicked, this, [this] { emit pageRequested(0); });
    connect(m_refresh, &QPushButton::clicked, this, &WDeckOSSources::refresh);
    connect(m_devices, &QListWidget::currentRowChanged, this, &WDeckOSSources::updateSelection);
    connect(m_open, &QPushButton::clicked, this, &WDeckOSSources::openSelected);
    connect(m_eject, &QPushButton::clicked, this, &WDeckOSSources::ejectSelected);
    auto* timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, [this] {
        if (isVisible() && !m_busy) {
            refresh();
        }
    });
    timer->start(5000);
    refresh();
}

void WDeckOSSources::setup(const QDomNode&, const SkinContext&) {
}

void WDeckOSSources::setSourceInUseChecker(std::function<bool(const QString&)> checker) {
    m_inUse = std::move(checker);
    updateSelection();
}

void WDeckOSSources::refresh() {
    if (m_busy || m_refreshing) {
        return;
    }
    m_refreshing = true;
    const auto generation = m_storageGeneration;
    // Internal library remains available even without UDisks or a system bus.
    if (m_sources.isEmpty()) {
        displayInventory({});
    }
    updateSelection();
    QPointer<WDeckOSSources> self(this);
    m_backend->scan([self, generation](auto devices, const QString& error) {
        if (!self) return;
        self->m_refreshing = false;
        // A read-only background snapshot must not overwrite a newer operation,
        // clear its busy state, or disable the currently focused device list.
        if (self->m_busy || generation != self->m_storageGeneration) {
            self->m_refresh->setEnabled(!self->m_busy);
            return;
        }
        self->displayInventory(std::move(devices));
        self->finishOperation(error);
    });
}

void WDeckOSSources::displayInventory(DeckOSStorageBackend::Inventory devices) {
    const int oldRow = m_devices->currentRow();
    const QString selected = oldRow >= 0 && oldRow < m_sources.size()
            ? m_sources[oldRow].objectPath : QString();
    m_devices->blockSignals(true);
    m_devices->clear();
    m_sources.clear();
    m_sources.append(DeckOSStorageDevice{});
    m_devices->addItem("LOCAL    Internal library");
    int selectedRow = 0;
    for (const auto& device : devices) {
        if (!device.removable || device.protectedDevice || !device.partition) {
            continue;
        }
        m_sources.append(device);
        m_devices->addItem(QString("USB    %1\n%2").arg(
                device.label.isEmpty() ? device.device : device.label,
                device.mountPath.isEmpty() ? "NOT MOUNTED" :
                        (device.safeMount ? "READ ONLY" : "READ-WRITE / RESTRICTED")));
        if (device.objectPath == selected) selectedRow = m_sources.size() - 1;
    }
    m_devices->setCurrentRow(selectedRow);
    m_devices->blockSignals(false);
    updateSelection();
}

bool WDeckOSSources::canEject() const {
    const int row = m_devices->currentRow();
    if (m_busy || row <= 0 || row >= m_sources.size() || !m_inUse) return false;
    const auto& device = m_sources[row];
    return device.canUnmount() && !m_inUse(device.mountPath);
}

void WDeckOSSources::updateSelection() {
    const int row = m_devices->currentRow();
    if (row < 0 || row >= m_sources.size()) return;
    const auto& device = m_sources[row];
    m_name->setText(row == 0 ? "Internal library" :
            (device.label.isEmpty() ? device.device : device.label));
    m_format->setText(row == 0 ? QStringLiteral("LOCAL") :
            device.filesystem.toUpper() + "  •  " +
                    (device.mountPath.isEmpty() ? device.device : device.mountPath));
    m_capacity->setText(row == 0 ? QString() : capacity(device.size));
    if (row == 0) {
        const QStorageInfo internal(QDir::homePath());
        m_format->setText(QString::fromLatin1(internal.fileSystemType()).toUpper() +
                "  •  " + internal.rootPath());
        m_capacity->setText(capacity(internal.bytesTotal() - internal.bytesAvailable()) +
                " / " + capacity(internal.bytesTotal()));
    }
    m_usage->setVisible(false);
    m_status->setText(row == 0 ? QString() : device.refusal());
    m_open->setEnabled(row == 0 || (!m_busy && device.refusal().isEmpty()));
    m_refresh->setEnabled(!m_busy && !m_refreshing);
    m_devices->setEnabled(!m_busy);
    m_eject->setEnabled(canEject());
}

void WDeckOSSources::finishOperation(const QString& status) {
    m_busy = false;
    updateSelection();
    if (!status.isEmpty()) m_status->setText(status);
}

void WDeckOSSources::openSelected() {
    const int row = m_devices->currentRow();
    if (row == 0) {
        emit openSourceRequested({});
        return;
    }
    if (m_busy || row < 1 || row >= m_sources.size()) return;
    const auto selected = m_sources[row];
    ++m_storageGeneration;
    const auto generation = m_navigationGeneration;
    m_busy = true;
    updateSelection();
    m_status->setText("Checking device…");
    QPointer<WDeckOSSources> self(this);
    // Re-read policy and identity immediately before requesting a privileged mount.
    m_backend->scan([self, selected, generation](auto devices, const QString& error) {
        if (!self) return;
        for (const auto& current : devices) {
            if (!current.sameIdentity(selected)) continue;
            const auto refusal = current.refusal();
            if (!error.isEmpty() || !refusal.isEmpty()) {
                self->finishOperation(error.isEmpty() ? refusal : error);
                return;
            }
            if (!current.mountPath.isEmpty()) {
                self->finishOperation({});
                if (generation == self->m_navigationGeneration)
                    emit self->openSourceRequested(current.mountPath);
                return;
            }
            self->m_status->setText("Mounting read only…");
            self->m_backend->mount(current, [self, current, generation](const QString& path, const QString& failure) {
                if (!self) return;
                if (!failure.isEmpty() || path.isEmpty()) {
                    self->finishOperation(failure.isEmpty() ? "Mount failed" : failure);
                    return;
                }
                // Never trust a successful Mount reply alone: inspect effective flags and identity.
                self->m_backend->scan([self, current, path, generation](auto mounted, const QString& scanError) {
                    if (!self) return;
                    bool verified = false;
                    for (const auto& candidate : mounted) {
                        verified |= candidate.sameIdentity(current) && candidate.mountPath == path &&
                                candidate.safeMount && candidate.refusal().isEmpty();
                    }
                    self->displayInventory(std::move(mounted));
                    self->finishOperation(verified && scanError.isEmpty() ? QString() : "Mount verification failed");
                    if (verified && scanError.isEmpty() && generation == self->m_navigationGeneration)
                        emit self->openSourceRequested(path);
                });
            });
            return;
        }
        self->finishOperation(error.isEmpty() ? "Device changed or disconnected" : error);
    });
}

void WDeckOSSources::ejectSelected() {
    if (!canEject()) return;
    const auto selected = m_sources[m_devices->currentRow()];
    ++m_storageGeneration;
    m_busy = true;
    updateSelection();
    m_status->setText("Unmounting…");
    QPointer<WDeckOSSources> self(this);
    m_backend->scan([self, selected](auto devices, const QString& error) {
        if (!self) return;
        for (const auto& current : devices) {
            if (!current.sameIdentity(selected) || current.mountPath != selected.mountPath) continue;
            if (!error.isEmpty() || !current.canUnmount() ||
                    !self->m_inUse || self->m_inUse(current.mountPath)) break;
            self->m_backend->unmount(current, [self](const QString&, const QString& failure) {
                if (!self) return;
                self->finishOperation(failure.isEmpty() ? "Unmounted" : failure);
                if (failure.isEmpty()) self->refresh();
            });
            return;
        }
        self->finishOperation("Unmount refused");
    });
}

#include "moc_wdeckossources.cpp"

void WDeckOSSources::focusList() {
    if (m_devices->currentRow() < 0 && m_devices->count() > 0) {
        m_devices->setCurrentRow(0);
    }
    m_devices->setFocus(Qt::OtherFocusReason);
}

bool WDeckOSSources::hasListFocus() const {
    return m_devices->hasFocus();
}

void WDeckOSSources::openSelectedSource() {
    if (m_open->isEnabled()) {
        m_open->click();
    }
}

void WDeckOSSources::hideEvent(QHideEvent* event) {
    ++m_navigationGeneration;
    WWidget::hideEvent(event);
}
