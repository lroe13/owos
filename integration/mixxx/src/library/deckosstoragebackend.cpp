#include "library/deckosstoragebackend.h"

#include <QDir>
#include <QFile>
#include <QSet>
#include <QTimer>
#ifdef Q_OS_LINUX
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusMetaType>
#include <QDBusObjectPath>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#endif

bool DeckOSStorageDevice::sameIdentity(const DeckOSStorageDevice& other) const {
    return !uuid.isEmpty() && objectPath == other.objectPath && device == other.device &&
            drive == other.drive && uuid == other.uuid && filesystem == other.filesystem;
}

QString DeckOSStorageDevice::refusal() const {
    if (!removable || !partition || protectedDevice || configured ||
            uuid.isEmpty() || objectPath.isEmpty() || device.isEmpty() || drive.isEmpty() || drive == "/") {
        return QStringLiteral("Protected device");
    }
    if (!mountPath.isEmpty()) {
        return safeMount ? QString() : QStringLiteral("Read-only mount required");
    }
    if (filesystem != "vfat" && filesystem != "exfat") {
        return QStringLiteral("Filesystem not supported for mounting");
    }
    return {};
}

bool DeckOSStorageDevice::canUnmount() const {
    return removable && partition && !protectedDevice && !configured &&
            !uuid.isEmpty() && !objectPath.isEmpty() && !device.isEmpty() &&
            !drive.isEmpty() && drive != "/" && !mountPath.isEmpty();
}

#ifdef Q_OS_LINUX
namespace deckosStorageDetail {
QDBusArgument& operator<<(QDBusArgument& argument, const ConfigurationEntry& entry) {
    argument.beginStructure();
    argument << entry.type << entry.values;
    argument.endStructure();
    return argument;
}
const QDBusArgument& operator>>(const QDBusArgument& argument, ConfigurationEntry& entry) {
    argument.beginStructure();
    argument >> entry.type >> entry.values;
    argument.endStructure();
    return argument;
}
void registerDBusTypes() {
    qDBusRegisterMetaType<QList<QByteArray>>();
    qDBusRegisterMetaType<Interfaces>();
    qDBusRegisterMetaType<Objects>();
    qDBusRegisterMetaType<ConfigurationEntry>();
    qDBusRegisterMetaType<Configuration>();
}
} // namespace deckosStorageDetail
using namespace deckosStorageDetail;
#endif

namespace {
#ifdef Q_OS_LINUX
const QString kService = QStringLiteral("org.freedesktop.UDisks2");
const QString kBlock = QStringLiteral("org.freedesktop.UDisks2.Block");
const QString kFilesystem = QStringLiteral("org.freedesktop.UDisks2.Filesystem");

QString decodePath(const QByteArray& bytes) {
    return QString::fromLocal8Bit(bytes.constData());
}
QString unescapeMount(QString path) {
    // mountinfo escapes whitespace/backslash with octal sequences.
    return path.replace("\\040", " ").replace("\\011", "\t")
            .replace("\\012", "\n").replace("\\134", "\\");
}
QMap<QString, bool> mountSafety(const QByteArray& mountInfo) {
    QMap<QString, bool> result;
    for (const auto& line : mountInfo.split('\n')) {
        const auto fields = line.split(' ');
        if (fields.size() < 7) {
            continue;
        }
        const auto options = fields[5].split(',');
        result.insert(unescapeMount(QString::fromLocal8Bit(fields[4])),
                options.contains("ro") && options.contains("nosuid") &&
                        options.contains("nodev") && options.contains("noexec"));
    }
    return result;
}
#endif
} // namespace
#ifdef Q_OS_LINUX
DeckOSStorageBackend::Inventory deckosStorageDetail::decodeInventory(const Objects& objects,
        const QByteArray& mountInfo, const QStringList& protectedPaths) {
    DeckOSStorageBackend::Inventory result;
    const auto safety = mountSafety(mountInfo);
    QSet<QString> protectedDrives;
    bool unknownProtectedDrive = false;
    bool rootObserved = false;
    for (auto it = objects.cbegin(); it != objects.cend(); ++it) {
        const auto block = it.value().value(kBlock);
        if (block.isEmpty() || !it.value().contains(kFilesystem)) {
            continue;
        }
        DeckOSStorageDevice item;
        item.objectPath = it.key().path();
        item.device = decodePath(block.value("Device").toByteArray());
        item.drive = qvariant_cast<QDBusObjectPath>(block.value("Drive")).path();
        item.uuid = block.value("IdUUID").toString();
        item.label = block.value("IdLabel").toString();
        item.filesystem = block.value("IdType").toString();
        item.size = block.value("Size").toULongLong();
        item.partition = it.value().contains("org.freedesktop.UDisks2.Partition");
        item.protectedDevice = block.value("HintSystem", true).toBool() ||
                block.value("HintIgnore", true).toBool() ||
                block.value("IdUsage").toString() != "filesystem";
        const auto drive = objects.value(QDBusObjectPath(item.drive))
                                   .value("org.freedesktop.UDisks2.Drive");
        item.removable = drive.value("ConnectionBus").toString() == "usb" ||
                drive.value("Removable").toBool();
        // Any configured block is excluded: fstab overrides Mount's safety options.
        if (block.value("Configuration").canConvert<QDBusArgument>()) {
            const auto config = qvariant_cast<QDBusArgument>(block.value("Configuration"));
            if (config.currentSignature() == "a(sa{sv})") {
                item.configured = !qdbus_cast<Configuration>(config).isEmpty();
            }
        }
        const auto points = qdbus_cast<QList<QByteArray>>(
                it.value().value(kFilesystem).value("MountPoints"));
        for (const auto& point : points) {
            const auto path = decodePath(point);
            rootObserved |= path == "/";
            for (const auto& protectedPath : protectedPaths) {
                if (path == "/" || protectedPath == path ||
                        protectedPath.startsWith(path + "/")) {
                    protectedDrives.insert(item.drive);
                    unknownProtectedDrive |= item.drive.isEmpty() || item.drive == "/";
                }
            }
            if (item.mountPath.isEmpty()) {
                item.mountPath = path;
                item.safeMount = safety.value(path, false);
            } else {
                item.safeMount = false; // Multiple mount aliases require operator review.
            }
        }
        result.append(item);
    }
    for (auto& item : result) {
        item.protectedDevice = item.protectedDevice || !rootObserved || unknownProtectedDrive ||
                protectedDrives.contains(item.drive);
    }
    return result;
}
#endif

namespace {
class NativeStorageBackend final : public DeckOSStorageBackend {
  public:
    explicit NativeStorageBackend(QObject* parent) : DeckOSStorageBackend(parent) {
#ifdef Q_OS_LINUX
        registerDBusTypes();
#endif
    }
    void scan(ScanResult result) override {
#ifdef Q_OS_LINUX
        auto message = QDBusMessage::createMethodCall(kService,
                "/org/freedesktop/UDisks2", "org.freedesktop.DBus.ObjectManager",
                "GetManagedObjects");
        auto* watcher = new QDBusPendingCallWatcher(
                QDBusConnection::systemBus().asyncCall(message, 10000), this);
        connect(watcher, &QDBusPendingCallWatcher::finished, this,
                [watcher, result](QDBusPendingCallWatcher*) {
                    QDBusPendingReply<Objects> reply = *watcher;
                    watcher->deleteLater();
                    QFile mountInfo("/proc/self/mountinfo");
                    mountInfo.open(QIODevice::ReadOnly);
                    result(reply.isError() ? Inventory() : decodeInventory(reply.value(),
                                   mountInfo.readAll(), {"/", "/boot", "/boot/firmware",
                                           QDir::homePath(), "/var/lib/deck-os"}),
                            reply.isError() ? QStringLiteral("USB service unavailable") : QString());
                });
#else
        QTimer::singleShot(0, this, [result] { result({}, "USB service unavailable"); });
#endif
    }
    void mount(const DeckOSStorageDevice& device, OperationResult result) override {
        if (!device.refusal().isEmpty() || !device.mountPath.isEmpty()) {
            QTimer::singleShot(0, this, [result] { result({}, "Mount refused"); });
            return;
        }
        operation(device, "Mount", result);
    }
    void unmount(const DeckOSStorageDevice& device, OperationResult result) override {
        if (!device.canUnmount()) {
            QTimer::singleShot(0, this, [result] { result({}, "Unmount refused"); });
            return;
        }
        operation(device, "Unmount", result);
    }
  private:
    void operation(const DeckOSStorageDevice& device, const QString& method,
            OperationResult result) {
#ifdef Q_OS_LINUX
        QVariantMap options{{"auth.no_user_interaction", true}};
        if (method == "Mount") {
            options.insert("options", "ro,nosuid,nodev,noexec");
        }
        auto message = QDBusMessage::createMethodCall(kService,
                device.objectPath, kFilesystem, method);
        message << options;
        auto* watcher = new QDBusPendingCallWatcher(
                QDBusConnection::systemBus().asyncCall(message, 30000), this);
        connect(watcher, &QDBusPendingCallWatcher::finished, this,
                [watcher, result](QDBusPendingCallWatcher*) {
                    const auto reply = watcher->reply();
                    watcher->deleteLater();
                    result(reply.arguments().isEmpty() ? QString() : reply.arguments().first().toString(),
                            reply.type() == QDBusMessage::ErrorMessage
                                    ? QStringLiteral("USB operation failed") : QString());
                });
#else
        Q_UNUSED(device);
        Q_UNUSED(method);
        QTimer::singleShot(0, this, [result] { result({}, "USB service unavailable"); });
#endif
    }
};
} // namespace

DeckOSStorageBackend* DeckOSStorageBackend::create(QObject* parent) {
    return new NativeStorageBackend(parent);
}
