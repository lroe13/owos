#include <QApplication>
#include <QListWidget>
#include <QPushButton>
#include <QTimer>
#include <memory>
#include "library/deckosstoragebackend.h"
#include "test/mixxxtest.h"
#include "widget/wdeckossources.h"

namespace {
DeckOSStorageDevice usb() {
    DeckOSStorageDevice device;
    device.objectPath = "/org/freedesktop/UDisks2/block_devices/sdz1";
    device.device = "/dev/sdz1";
    device.drive = "/org/freedesktop/UDisks2/drives/fixture";
    device.uuid = "fixture-uuid";
    device.filesystem = "vfat";
    device.label = "Synthetic USB";
    device.removable = true;
    device.partition = true;
    device.protectedDevice = false;
    device.configured = false;
    return device;
}
class FakeStorage final : public DeckOSStorageBackend {
  public:
    Inventory devices{usb()};
    QString scanError;
    QString mountError;
    bool unsafeMount = false;
    bool replaceOnMount = false;
    bool holdMount = false;
    OperationResult pendingMount;
    bool holdNextScan = false;
    ScanResult pendingScan;
    int mounts = 0;
    int unmounts = 0;
    void scan(ScanResult result) override {
        if (holdNextScan) { holdNextScan = false; pendingScan = result; return; }
        QTimer::singleShot(0, this, [this, result] { result(devices, scanError); });
    }
    void mount(const DeckOSStorageDevice&, OperationResult result) override {
        ++mounts;
        if (holdMount) { pendingMount = result; return; }
        completeMount(result);
    }
    void completeMount(OperationResult result) {
        QTimer::singleShot(0, this, [this, result] {
            if (!mountError.isEmpty()) { result({}, mountError); return; }
            devices[0].mountPath = "/media/deck/fixture";
            devices[0].safeMount = !unsafeMount;
            if (replaceOnMount) devices[0].uuid = "replacement";
            result(devices[0].mountPath, {});
        });
    }
    void unmount(const DeckOSStorageDevice&, OperationResult result) override {
        ++unmounts;
        QTimer::singleShot(0, this, [result] { result({}, {}); });
    }
};
void drain() {
    for (int i = 0; i < 12; ++i) QApplication::processEvents();
}
class DeckOSStorageTest : public MixxxTest {};

TEST_F(DeckOSStorageTest, PolicyRejectsProtectedConfiguredAndJournaledMedia) {
    auto device = usb();
    EXPECT_TRUE(device.refusal().isEmpty());
    device.uuid.clear();
    EXPECT_FALSE(device.refusal().isEmpty());
    EXPECT_FALSE(device.sameIdentity(device));
    device = usb();
    device.protectedDevice = true;
    EXPECT_FALSE(device.refusal().isEmpty());
    device = usb(); device.configured = true;
    EXPECT_FALSE(device.refusal().isEmpty());
    device = usb(); device.filesystem = "ext4";
    EXPECT_FALSE(device.refusal().isEmpty());
    device = usb(); device.mountPath = "/media/fixture";
    EXPECT_FALSE(device.refusal().isEmpty());
    device.safeMount = true;
    EXPECT_TRUE(device.refusal().isEmpty());
}

TEST_F(DeckOSStorageTest, NativeUnmountBoundaryRejectsInvalidRequestsWithoutDBus) {
    std::unique_ptr<DeckOSStorageBackend> backend(DeckOSStorageBackend::create(nullptr));
    for (int mode = 0; mode < 7; ++mode) {
        auto device = usb();
        device.mountPath = "/media/fixture";
        switch (mode) {
        case 0: device.uuid.clear(); break;
        case 1: device.protectedDevice = true; break;
        case 2: device.configured = true; break;
        case 3: device.removable = false; break;
        case 4: device.partition = false; break;
        case 5: device.mountPath.clear(); break;
        case 6: device.drive = "/"; break;
        }
        EXPECT_FALSE(device.canUnmount());
        QString error;
        backend->unmount(device, [&error](const QString&, const QString& failure) { error = failure; });
        drain();
        EXPECT_EQ(error, "Unmount refused");
    }
}

TEST_F(DeckOSStorageTest, ExplicitOpenWaitsForMountAndEffectiveSafetyVerification) {
    FakeStorage backend;
    WDeckOSSources widget(nullptr, &backend);
    QStringList opened;
    QObject::connect(&widget, &WDeckOSSources::openSourceRequested,
            [&opened](const QString& root) { opened.append(root); });
    drain();
    EXPECT_EQ(backend.mounts, 0); // Discovery never mounts automatically.
    widget.findChild<QListWidget*>()->setCurrentRow(1);
    widget.openSelectedSource();
    EXPECT_TRUE(opened.isEmpty());
    drain();
    ASSERT_EQ(opened.size(), 1);
    EXPECT_EQ(opened.first(), "/media/deck/fixture");
    EXPECT_EQ(backend.mounts, 1);
}

TEST_F(DeckOSStorageTest, BackgroundInventoryKeepsFocusAndCannotOverwriteMountOperation) {
    FakeStorage backend;
    WDeckOSSources widget(nullptr, &backend);
    widget.show();
    widget.activateWindow();
    drain();
    auto* list = widget.findChild<QListWidget*>();
    list->setCurrentRow(1);
    widget.focusList();
    drain();
    ASSERT_TRUE(widget.hasListFocus());
    backend.holdNextScan = true;
    for (auto* button : widget.findChildren<QPushButton*>()) {
        if (button->text() == "REFRESH") button->click();
    }
    ASSERT_TRUE(bool(backend.pendingScan));
    EXPECT_TRUE(list->isEnabled());
    EXPECT_TRUE(widget.hasListFocus());
    backend.pendingScan(backend.devices, {});
    EXPECT_TRUE(widget.hasListFocus());
    EXPECT_EQ(list->currentRow(), 1);

    backend.holdNextScan = true;
    for (auto* button : widget.findChildren<QPushButton*>()) {
        if (button->text() == "REFRESH") button->click();
    }
    backend.holdMount = true;
    widget.openSelectedSource();
    drain();
    ASSERT_EQ(backend.mounts, 1);
    EXPECT_FALSE(list->isEnabled());
    backend.pendingScan({}, {}); // Older inventory must not clear the selected device/busy guard.
    EXPECT_FALSE(list->isEnabled());
    EXPECT_EQ(list->count(), 2);
    backend.completeMount(backend.pendingMount);
    drain();
    EXPECT_TRUE(list->isEnabled());
    EXPECT_EQ(list->count(), 2);
}

TEST_F(DeckOSStorageTest, LeavingSourcesDuringMountDoesNotStealNavigation) {
    FakeStorage backend;
    backend.holdMount = true;
    WDeckOSSources widget(nullptr, &backend);
    int opened = 0;
    QObject::connect(&widget, &WDeckOSSources::openSourceRequested,
            [&opened](const QString&) { ++opened; });
    widget.show();
    drain();
    auto* list = widget.findChild<QListWidget*>();
    list->setCurrentRow(1);
    widget.openSelectedSource();
    drain();
    ASSERT_EQ(backend.mounts, 1);
    EXPECT_FALSE(list->isEnabled());
    widget.hide();
    drain();
    ASSERT_TRUE(bool(backend.pendingMount));
    backend.completeMount(backend.pendingMount);
    drain();
    EXPECT_EQ(opened, 0);
    EXPECT_TRUE(list->isEnabled());
    EXPECT_EQ(backend.unmounts, 0);
    EXPECT_EQ(list->count(), 2);
}

TEST_F(DeckOSStorageTest, DenialUnsafeFlagsAndReplacementNeverOpenLibrary) {
    for (int mode = 0; mode < 3; ++mode) {
        FakeStorage backend;
        backend.mountError = mode == 0 ? "Not authorized" : "";
        backend.unsafeMount = mode == 1;
        backend.replaceOnMount = mode == 2;
        WDeckOSSources widget(nullptr, &backend);
        int opened = 0;
        QObject::connect(&widget, &WDeckOSSources::openSourceRequested,
                [&opened](const QString&) { ++opened; });
        drain();
        widget.findChild<QListWidget*>()->setCurrentRow(1);
        widget.openSelectedSource();
        drain();
        EXPECT_EQ(opened, 0) << mode;
        EXPECT_EQ(backend.mounts, 1);
        EXPECT_EQ(backend.unmounts, 0); // Never unmount a potentially replaced device.
    }
}

TEST_F(DeckOSStorageTest, DisconnectedSelectionCannotMountAndLocalStillOpens) {
    FakeStorage backend;
    WDeckOSSources widget(nullptr, &backend);
    QStringList opened;
    QObject::connect(&widget, &WDeckOSSources::openSourceRequested,
            [&opened](const QString& root) { opened.append(root); });
    drain();
    widget.findChild<QListWidget*>()->setCurrentRow(1);
    backend.devices.clear();
    widget.openSelectedSource();
    drain();
    EXPECT_EQ(backend.mounts, 0);
    EXPECT_TRUE(opened.isEmpty());
    widget.findChild<QListWidget*>()->setCurrentRow(0);
    widget.openSelectedSource();
    ASSERT_EQ(opened.size(), 1);
    EXPECT_TRUE(opened.first().isEmpty());
}
TEST_F(DeckOSStorageTest, ServiceAbsenceStillExposesInternalLibrary) {
    FakeStorage backend;
    backend.devices.clear();
    backend.scanError = "USB service unavailable";
    WDeckOSSources widget(nullptr, &backend);
    QStringList opened;
    QObject::connect(&widget, &WDeckOSSources::openSourceRequested,
            [&opened](const QString& root) { opened.append(root); });
    drain();
    EXPECT_EQ(widget.findChild<QListWidget*>()->count(), 1);
    widget.openSelectedSource();
    ASSERT_EQ(opened.size(), 1);
    EXPECT_TRUE(opened.first().isEmpty());
    EXPECT_EQ(backend.mounts, 0);
}
} // namespace

#ifdef Q_OS_LINUX
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingReply>
#include <QDBusVirtualObject>
#include <QElapsedTimer>
#include <QProcess>
#include <QThread>
#include <QUuid>

namespace {
using namespace deckosStorageDetail;
const QString blockInterface = "org.freedesktop.UDisks2.Block";
const QString fsInterface = "org.freedesktop.UDisks2.Filesystem";

class InventoryService final : public QDBusVirtualObject {
  public:
    Objects objects;
    QString introspect(const QString&) const override { return {}; }
    bool handleMessage(const QDBusMessage& message, const QDBusConnection& connection) override {
        if (message.member() != "GetManagedObjects") return false;
        connection.send(message.createReply({QVariant::fromValue(objects)}));
        return true;
    }
};

// A private bus carries real a{oa{sa{sv}}}, a(sa{sv}), and aay payloads. It never
// connects to the host system bus and does not implement any mount operation.
class InventoryWireFixture {
  public:
    QProcess daemon;
    ~InventoryWireFixture() { daemon.kill(); daemon.waitForFinished(1000); }
    Objects roundTrip(const Objects& objects) {
        registerDBusTypes();
        daemon.start("dbus-daemon", {"--session", "--nofork", "--print-address=1"});
        if (!daemon.waitForReadyRead(3000)) {
            ADD_FAILURE() << "Private fixture bus did not start";
            return {};
        }
        const auto address = QString::fromLocal8Bit(daemon.readLine()).trimmed();
        const auto name = QUuid::createUuid().toString();
        Objects decoded;
        {
            auto server = QDBusConnection::connectToBus(address, name + "server");
            auto client = QDBusConnection::connectToBus(address, name + "client");
            InventoryService service;
            service.objects = objects;
            EXPECT_TRUE(server.registerVirtualObject("/inventory", &service));
            auto request = QDBusMessage::createMethodCall(server.baseService(), "/inventory",
                    "org.freedesktop.DBus.ObjectManager", "GetManagedObjects");
            QDBusPendingReply<Objects> reply = client.asyncCall(request, 3000);
            QElapsedTimer timer;
            timer.start();
            while (!reply.isFinished() && timer.elapsed() < 3500) {
                QApplication::processEvents();
                QThread::msleep(1);
            }
            EXPECT_TRUE(reply.isFinished());
            EXPECT_FALSE(reply.isError()) << reply.error().message().toStdString();
            if (reply.isFinished() && !reply.isError()) decoded = reply.value();
            server.unregisterObject("/inventory");
        }
        QDBusConnection::disconnectFromBus(name + "server");
        QDBusConnection::disconnectFromBus(name + "client");
        return decoded;
    }
};

void addDevice(Objects* objects, const QString& path, const QString& drive,
        const QList<QByteArray>& mountPoints, bool configured = false) {
    (*objects)[QDBusObjectPath(drive)]["org.freedesktop.UDisks2.Drive"] =
            {{"ConnectionBus", "usb"}, {"Removable", true}};
    Configuration configuration;
    if (configured) configuration.append({"fstab", {{"opts", QByteArray("rw")}}});
    (*objects)[QDBusObjectPath(path)] = {
            {blockInterface, {{"Device", QByteArray("/dev/fixture1\0", 14)},
                                     {"Drive", QVariant::fromValue(QDBusObjectPath(drive))},
                                     {"IdUUID", path}, {"IdType", "vfat"},
                                     {"IdUsage", "filesystem"}, {"HintSystem", false},
                                     {"HintIgnore", false},
                                     {"Configuration", QVariant::fromValue(configuration)}}},
            {fsInterface, {{"MountPoints", QVariant::fromValue(mountPoints)}}},
            {"org.freedesktop.UDisks2.Partition", {}}};
}

TEST_F(DeckOSStorageTest, RealDBusInventoryPreservesConfigurationAndProtectsParentDrives) {
    Objects objects;
    const QStringList roots{"/", "/boot", "/home/deck", "/var/lib/deck-os"};
    for (int i = 0; i < roots.size(); ++i) {
        const auto drive = QString("/drive%1").arg(i);
        addDevice(&objects, QString("/system%1").arg(i), drive, {roots[i].toUtf8()});
        addDevice(&objects, QString("/sibling%1").arg(i), drive, {});
    }
    addDevice(&objects, "/usb", "/external", {});
    addDevice(&objects, "/configured", "/external2", {}, true);
    InventoryWireFixture wire;
    const auto decoded = decodeInventory(wire.roundTrip(objects), {}, roots);
    ASSERT_EQ(decoded.size(), 10);
    for (const auto& item : decoded) {
        if (item.objectPath == "/usb") {
            EXPECT_FALSE(item.configured);
            EXPECT_FALSE(item.protectedDevice);
            EXPECT_TRUE(item.refusal().isEmpty());
        } else if (item.objectPath == "/configured") {
            EXPECT_TRUE(item.configured);
            EXPECT_FALSE(item.refusal().isEmpty());
        } else {
            EXPECT_TRUE(item.protectedDevice) << item.objectPath.toStdString();
        }
    }
}

TEST_F(DeckOSStorageTest, RealDBusMountAliasesAndEffectiveFlagsFailClosed) {
    Objects objects;
    addDevice(&objects, "/system", "/os", {QByteArray("/")});
    addDevice(&objects, "/safe", "/drive1", {QByteArray("/media/one two")});
    addDevice(&objects, "/unsafe", "/drive2", {QByteArray("/media/rw")});
    addDevice(&objects, "/alias", "/drive3", {QByteArray("/media/a"), QByteArray("/media/b")});
    const QByteArray mounts =
            "1 0 8:1 / /media/one\\040two ro,nosuid,nodev,noexec - vfat /dev/f1 ro\n"
            "2 0 8:2 / /media/rw rw,nosuid,nodev,noexec - vfat /dev/f2 rw\n"
            "3 0 8:3 / /media/a ro,nosuid,nodev,noexec - vfat /dev/f3 ro\n"
            "4 0 8:3 / /media/b ro,nosuid,nodev,noexec - vfat /dev/f3 ro\n";
    InventoryWireFixture wire;
    const auto decoded = decodeInventory(wire.roundTrip(objects), mounts, {"/"});
    ASSERT_EQ(decoded.size(), 4);
    for (const auto& item : decoded) {
        EXPECT_EQ(item.safeMount, item.objectPath == "/safe");
    }
}
#endif

#ifdef Q_OS_LINUX
} // namespace
#endif
