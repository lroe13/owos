#pragma once

#include <QObject>
#include <QStringList>
#include <QVector>
#include <functional>

struct DeckOSStorageDevice {
    QString objectPath;
    QString device;
    QString drive;
    QString uuid;
    QString label;
    QString filesystem;
    QString mountPath;
    quint64 size = 0;
    bool removable = false;
    bool partition = false;
    bool protectedDevice = true;
    bool configured = true;
    bool safeMount = false;

    bool sameIdentity(const DeckOSStorageDevice& other) const;
    QString refusal() const;
    bool canUnmount() const;
};

// Async service boundary: fixtures implement this without touching block devices.
class DeckOSStorageBackend : public QObject {
  public:
    using Inventory = QVector<DeckOSStorageDevice>;
    using ScanResult = std::function<void(Inventory, QString)>;
    using OperationResult = std::function<void(QString, QString)>;
    explicit DeckOSStorageBackend(QObject* parent = nullptr) : QObject(parent) {}
    virtual void scan(ScanResult result) = 0;
    virtual void mount(const DeckOSStorageDevice& device, OperationResult result) = 0;
    virtual void unmount(const DeckOSStorageDevice& device, OperationResult result) = 0;
    static DeckOSStorageBackend* create(QObject* parent);
};

#ifdef Q_OS_LINUX
#include <QDBusArgument>
#include <QDBusObjectPath>
#include <QVariantMap>
namespace deckosStorageDetail {
using Interfaces = QMap<QString, QVariantMap>;
using Objects = QMap<QDBusObjectPath, Interfaces>;
struct ConfigurationEntry {
    QString type;
    QVariantMap values;
};
using Configuration = QList<ConfigurationEntry>;
QDBusArgument& operator<<(QDBusArgument& argument, const ConfigurationEntry& entry);
const QDBusArgument& operator>>(const QDBusArgument& argument, ConfigurationEntry& entry);
void registerDBusTypes();
DeckOSStorageBackend::Inventory decodeInventory(const Objects& objects,
        const QByteArray& mountInfo, const QStringList& protectedPaths);
} // namespace deckosStorageDetail
Q_DECLARE_METATYPE(deckosStorageDetail::Interfaces)
Q_DECLARE_METATYPE(deckosStorageDetail::Objects)
Q_DECLARE_METATYPE(deckosStorageDetail::ConfigurationEntry)
Q_DECLARE_METATYPE(deckosStorageDetail::Configuration)
#endif
