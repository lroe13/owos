#pragma once

#include <functional>
#include "library/deckosstoragebackend.h"
#include <QVector>
#include "widget/wwidget.h"

class QDomNode;
class SkinContext;
class QLabel;
class QListWidget;
class QPushButton;
class QProgressBar;
class QProcess;

// Storage inspection and unmount requests stay on the GUI thread, never audio callbacks.
class WDeckOSSources : public WWidget {
    Q_OBJECT
  public:
    explicit WDeckOSSources(QWidget* parent = nullptr);
    WDeckOSSources(QWidget* parent, DeckOSStorageBackend* backend);
    void setup(const QDomNode& node, const SkinContext& context);
    void focusList();
    bool hasListFocus() const;
    void openSelectedSource();
    void setSourceInUseChecker(std::function<bool(const QString&)> checker);
  signals:
    void openSourceRequested(const QString& root);
    void pageRequested(int page);
  protected:
    void hideEvent(QHideEvent* event) override;
  private:
    void refresh();
    void updateSelection();
    void ejectSelected();
    bool canEject() const;
    void displayInventory(DeckOSStorageBackend::Inventory devices);
    void openSelected();
    void finishOperation(const QString& status);
    QVector<DeckOSStorageDevice> m_sources;
    DeckOSStorageBackend* m_backend;
    bool m_busy = false;
    bool m_refreshing = false;
    quint64 m_storageGeneration = 0;
    quint64 m_navigationGeneration = 0;
    QListWidget* m_devices;
    QLabel* m_name;
    QLabel* m_format;
    QLabel* m_capacity;
    QLabel* m_status;
    QProgressBar* m_usage;
    QPushButton* m_eject;
    QPushButton* m_refresh;
    QPushButton* m_open;

    std::function<bool(const QString&)> m_inUse;
};
