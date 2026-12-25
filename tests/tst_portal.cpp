// SPDX-License-Identifier: BSD-3-Clause

#include "dialoghost.h"
#include "dialogrequest.h"
#include "portalservice.h"
#include "portaltypes.h"
#include "themesettings.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusReply>
#include <QDir>
#include <QFile>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QtTest>

static const char serviceName[] = "org.freedesktop.impl.portal.desktop.glacier";
static const char objectPath[] = "/org/freedesktop/portal/desktop";

// Keeps the requests; each test answers them as the user would
class FakeDialogHost : public DialogHost {
public:
    void show(DialogRequest* request) override
    {
        requests.append(request);
    }
    QList<QPointer<DialogRequest>> requests;
};

// Collects SettingChanged signals that arrive over the bus
class SignalCollector : public QObject {
    Q_OBJECT
public:
    QList<QVariantList> changes;
public slots:
    void settingChanged(const QString& name_space, const QString& key, const QDBusVariant& value)
    {
        changes.append({ name_space, key, value.variant() });
    }
};

class tst_Portal : public QObject {
    Q_OBJECT

private slots:
    void initTestCase();
    void init();
    void appChooserChoice();
    void appChooserUpdateChoicesAndCancel();
    void requestClose();
    void openFileFilters();
    void openFileOptionsWithoutFilters();
    void mimeTypeWildcard();
    void chooseFilterFromList();
    void cancelFilterChoice();
    void longFilterNameFits();
    void saveFile();
    void saveFileCurrentFile();
    void saveFilesUniqueNames();
    void uniqueFileName_data();
    void uniqueFileName();
    void settingsDefaults();
    void settingsReadAllNamespaces_data();
    void settingsReadAllNamespaces();
    void settingsUnknownKey();
    void settingsChanged();
    void versions();

private:
    QDBusPendingCall call(const QString& interface, const QString& method, const QVariantList& arguments);
    QDBusMessage waitForReply(QDBusPendingCall pending);
    QString nextHandle();
    void tap(QQuickWindow* window, const QString& objectName);
    void tapButton(QQuickWindow* window, QQuickItem* parent, const QString& text);
    std::unique_ptr<QObject> openFilterDialog(QTemporaryDir& folder, QDBusPendingCall& pending,
        const QString& method = QStringLiteral("OpenFile"), const QString& textName = QStringLiteral("Text"));

    QDBusConnection m_client = QDBusConnection(QString());
    FakeDialogHost m_host;
    ThemeSettings m_theme;
    PortalService* m_service = nullptr;
    QTemporaryDir m_dataHome;
    int m_handleNumber = 0;
    QQmlEngine m_engine;
};

void tst_Portal::initTestCase()
{
    QVERIFY(m_dataHome.isValid());
    qputenv("XDG_DATA_HOME", m_dataHome.path().toUtf8());
    qputenv("XDG_DATA_DIRS", m_dataHome.filePath(QStringLiteral("none")).toUtf8());
    QVERIFY(QDir(m_dataHome.path()).mkpath(QStringLiteral("applications")));
    QFile desktop(m_dataHome.filePath(QStringLiteral("applications/test-viewer.desktop")));
    QVERIFY(desktop.open(QIODevice::WriteOnly));
    desktop.write("[Desktop Entry]\nType=Application\nName=Test Viewer\nName[xx]=Other language\n"
                  "Icon=/usr/share/icons/test-viewer.png\nExec=test-viewer %U\n\n[Desktop Action New]\nName=New\n");
    desktop.close();

    QDBusConnection serviceConnection = QDBusConnection::sessionBus();
    QVERIFY(serviceConnection.isConnected());
    m_service = new PortalService(serviceConnection, &m_host, &m_theme, this);
    QVERIFY(m_service->registerObject());
    QVERIFY(serviceConnection.registerService(QString::fromLatin1(serviceName)));

    // A second connection, as xdg-desktop-portal is another process
    m_client = QDBusConnection::connectToBus(QDBusConnection::SessionBus, QStringLiteral("client"));
    QVERIFY(m_client.isConnected());
}

void tst_Portal::init()
{
    m_host.requests.clear();
    m_theme.setThemePath(QString());
}

QString tst_Portal::nextHandle()
{
    return QStringLiteral("/org/freedesktop/portal/desktop/request/1_1/t%1").arg(++m_handleNumber);
}

QDBusPendingCall tst_Portal::call(const QString& interface, const QString& method, const QVariantList& arguments)
{
    QDBusMessage message = QDBusMessage::createMethodCall(QString::fromLatin1(serviceName),
        QString::fromLatin1(objectPath), interface, method);
    message.setArguments(arguments);
    return m_client.asyncCall(message);
}

QDBusMessage tst_Portal::waitForReply(QDBusPendingCall pending)
{
    QDBusPendingCallWatcher watcher(pending);
    QSignalSpy spy(&watcher, &QDBusPendingCallWatcher::finished);
    if (!watcher.isFinished()) {
        spy.wait(5000);
    }
    return watcher.reply();
}

void tst_Portal::appChooserChoice()
{
    QVariantMap options;
    options.insert(QStringLiteral("last_choice"), QStringLiteral("test-viewer"));
    options.insert(QStringLiteral("filename"), QStringLiteral("photo.png"));
    options.insert(QStringLiteral("activation_token"), QStringLiteral("token-1"));
    QString handle = nextHandle();
    QDBusPendingCall pending = call(QStringLiteral("org.freedesktop.impl.portal.AppChooser"),
        QStringLiteral("ChooseApplication"),
        { QVariant::fromValue(QDBusObjectPath(handle)), QStringLiteral("org.example.Caller"), QString(),
            QStringList { QStringLiteral("test-viewer"), QStringLiteral("missing-app") }, options });

    QTRY_COMPARE(m_host.requests.size(), 1);
    DialogRequest* request = m_host.requests.first();
    QCOMPARE(request->kind(), QStringLiteral("app"));
    QCOMPARE(request->appId(), QStringLiteral("org.example.Caller"));
    QCOMPARE(request->subject(), QStringLiteral("photo.png"));
    QCOMPARE(request->lastChoice(), QStringLiteral("test-viewer"));
    QVariantList apps = request->apps();
    QCOMPARE(apps.size(), 2);
    QCOMPARE(apps.at(0).toMap().value(QStringLiteral("name")).toString(), QStringLiteral("Test Viewer"));
    QCOMPARE(apps.at(0).toMap().value(QStringLiteral("icon")).toString(),
        QStringLiteral("/usr/share/icons/test-viewer.png"));
    // No desktop file: the id is the name
    QCOMPARE(apps.at(1).toMap().value(QStringLiteral("name")).toString(), QStringLiteral("missing-app"));
    QVERIFY(!pending.isFinished());

    request->acceptApp(QStringLiteral("test-viewer"));
    QDBusMessage reply = waitForReply(pending);
    QCOMPARE(reply.type(), QDBusMessage::ReplyMessage);
    QCOMPARE(reply.arguments().size(), 2);
    QCOMPARE(reply.arguments().at(0).toUInt(), 0u);
    QVariantMap results = qdbus_cast<QVariantMap>(reply.arguments().at(1));
    QCOMPARE(results.value(QStringLiteral("choice")).toString(), QStringLiteral("test-viewer"));
    QCOMPARE(results.value(QStringLiteral("activation_token")).toString(), QStringLiteral("token-1"));
}

void tst_Portal::appChooserUpdateChoicesAndCancel()
{
    QString handle = nextHandle();
    QDBusPendingCall pending = call(QStringLiteral("org.freedesktop.impl.portal.AppChooser"),
        QStringLiteral("ChooseApplication"),
        { QVariant::fromValue(QDBusObjectPath(handle)), QString(), QString(),
            QStringList { QStringLiteral("missing-app") }, QVariantMap() });
    QTRY_COMPARE(m_host.requests.size(), 1);
    DialogRequest* request = m_host.requests.first();
    QSignalSpy appsSpy(request, &DialogRequest::appsChanged);

    QDBusMessage update = waitForReply(call(QStringLiteral("org.freedesktop.impl.portal.AppChooser"),
        QStringLiteral("UpdateChoices"),
        { QVariant::fromValue(QDBusObjectPath(handle)),
            QStringList { QStringLiteral("test-viewer"), QStringLiteral("missing-app") } }));
    QCOMPARE(update.type(), QDBusMessage::ReplyMessage);
    QCOMPARE(appsSpy.count(), 1);
    QCOMPARE(request->apps().size(), 2);

    request->cancel();
    QDBusMessage reply = waitForReply(pending);
    QCOMPARE(reply.arguments().at(0).toUInt(), 1u);
    QVERIFY(qdbus_cast<QVariantMap>(reply.arguments().at(1)).isEmpty());
}

void tst_Portal::requestClose()
{
    QString handle = nextHandle();
    QDBusPendingCall pending = call(QStringLiteral("org.freedesktop.impl.portal.FileChooser"),
        QStringLiteral("OpenFile"),
        { QVariant::fromValue(QDBusObjectPath(handle)), QString(), QString(), QStringLiteral("Title"),
            QVariantMap() });
    QTRY_COMPARE(m_host.requests.size(), 1);
    QPointer<DialogRequest> request = m_host.requests.first();

    QDBusMessage close = QDBusMessage::createMethodCall(QString::fromLatin1(serviceName), handle,
        QStringLiteral("org.freedesktop.impl.portal.Request"), QStringLiteral("Close"));
    QDBusMessage closeReply = waitForReply(m_client.asyncCall(close));
    QCOMPARE(closeReply.type(), QDBusMessage::ReplyMessage);

    QDBusMessage reply = waitForReply(pending);
    QCOMPARE(reply.arguments().at(0).toUInt(), 2u);
    // The request object is gone from the bus and from memory
    QTRY_VERIFY(request.isNull());
    QDBusMessage again = waitForReply(m_client.asyncCall(close));
    QCOMPARE(again.type(), QDBusMessage::ErrorMessage);
}

void tst_Portal::openFileFilters()
{
    FileFilter images { QStringLiteral("Images"),
        { FilterRule { 0, QStringLiteral("*.png") }, FilterRule { 1, QStringLiteral("image/jpeg") } } };
    FileFilter all { QStringLiteral("All files"), { FilterRule { 0, QStringLiteral("*") } } };
    QVariantMap options;
    options.insert(QStringLiteral("filters"), QVariant::fromValue(FileFilterList { images, all }));
    options.insert(QStringLiteral("current_filter"), QVariant::fromValue(all));
    options.insert(QStringLiteral("multiple"), true);
    options.insert(QStringLiteral("accept_label"), QStringLiteral("_Upload"));
    QTemporaryDir folder;
    options.insert(QStringLiteral("current_folder"), QByteArray(QFile::encodeName(folder.path()) + '\0'));

    QDBusPendingCall pending = call(QStringLiteral("org.freedesktop.impl.portal.FileChooser"),
        QStringLiteral("OpenFile"),
        { QVariant::fromValue(QDBusObjectPath(nextHandle())), QString(), QString(), QStringLiteral("Upload"),
            options });
    QTRY_COMPARE(m_host.requests.size(), 1);
    DialogRequest* request = m_host.requests.first();
    QCOMPARE(request->kind(), QStringLiteral("open"));
    QCOMPARE(request->title(), QStringLiteral("Upload"));
    QCOMPARE(request->acceptLabel(), QStringLiteral("Upload"));
    QCOMPARE(request->filterNames(), QStringList({ QStringLiteral("Images"), QStringLiteral("All files") }));
    QCOMPARE(request->currentFilter(), 1);
    QStringList imagePatterns = request->filterPatterns(0);
    QVERIFY(imagePatterns.contains(QStringLiteral("*.png")));
    QVERIFY2(imagePatterns.contains(QStringLiteral("*.jpg")), qPrintable(imagePatterns.join(QLatin1Char(' '))));
    QCOMPARE(request->filterPatterns(1), QStringList(QStringLiteral("*")));
    QVERIFY(request->multiple());
    QVERIFY(!request->directory());
    QCOMPARE(request->folder(), folder.path());

    request->acceptFiles({ QStringLiteral("/tmp/a b#1.png"), QStringLiteral("/tmp/ž.png") }, 0);
    QDBusMessage reply = waitForReply(pending);
    QCOMPARE(reply.arguments().at(0).toUInt(), 0u);
    QVariantMap results = qdbus_cast<QVariantMap>(reply.arguments().at(1));
    QCOMPARE(results.value(QStringLiteral("uris")).toStringList(),
        QStringList({ QStringLiteral("file:///tmp/a%20b%231.png"), QStringLiteral("file:///tmp/%C5%BE.png") }));
    FileFilter chosen = demarshall<FileFilter>(results.value(QStringLiteral("current_filter")));
    QVERIFY(chosen == images);
}

void tst_Portal::openFileOptionsWithoutFilters()
{
    QVariantMap options;
    options.insert(QStringLiteral("directory"), true);
    options.insert(QStringLiteral("current_folder"), QByteArray("/does/not/exist"));
    QDBusPendingCall pending = call(QStringLiteral("org.freedesktop.impl.portal.FileChooser"),
        QStringLiteral("OpenFile"),
        { QVariant::fromValue(QDBusObjectPath(nextHandle())), QString(), QString(), QString(), options });
    QTRY_COMPARE(m_host.requests.size(), 1);
    DialogRequest* request = m_host.requests.first();
    QVERIFY(request->directory());
    QCOMPARE(request->currentFilter(), -1);
    QVERIFY(request->filterNames().isEmpty());
    // A folder that does not exist: the home folder instead
    QCOMPARE(request->folder(), QDir::homePath());

    request->acceptFiles({ QDir::homePath() }, -1);
    QVariantMap results = qdbus_cast<QVariantMap>(waitForReply(pending).arguments().at(1));
    QCOMPARE(results.value(QStringLiteral("uris")).toStringList(),
        QStringList(QUrl::fromLocalFile(QDir::homePath()).toString(QUrl::FullyEncoded)));
    QVERIFY(!results.contains(QStringLiteral("current_filter")));
}

void tst_Portal::mimeTypeWildcard()
{
    FileFilter pictures { QStringLiteral("Pictures"), { FilterRule { 1, QStringLiteral("image/*") } } };
    QStringList patterns = pictures.globPatterns();
    QVERIFY2(patterns.contains(QStringLiteral("*.png")), qPrintable(patterns.join(QLatin1Char(' '))));
    QVERIFY(patterns.contains(QStringLiteral("*.jpg")));
    QVERIFY(!patterns.contains(QStringLiteral("*.txt")));
    QVERIFY(!patterns.contains(QStringLiteral("*.mp4")));
}

// Delegates and popups have no QObject parent in the window: search the visual tree
static QQuickItem* findItem(QQuickItem* parent, const QString& objectName)
{
    for (QQuickItem* child : parent->childItems()) {
        if (child->objectName() == objectName && child->isVisible()) {
            return child;
        }
        if (QQuickItem* found = findItem(child, objectName)) {
            return found;
        }
    }
    return nullptr;
}

void tst_Portal::tap(QQuickWindow* window, const QString& objectName)
{
    QQuickItem* item = nullptr;
    QTRY_VERIFY2((item = findItem(window->contentItem(), objectName)), qPrintable(objectName));
    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier,
        item->mapToScene(QPointF(item->width() / 2, item->height() / 2)).toPoint());
}

// A visible button with this text in the subtree of parent
static QQuickItem* findButton(QQuickItem* parent, const QString& text)
{
    for (QQuickItem* child : parent->childItems()) {
        if (child->property("text").toString() == text && child->isVisible() && child->property("primary").isValid()) {
            return child;
        }
        if (QQuickItem* found = findButton(child, text)) {
            return found;
        }
    }
    return nullptr;
}

void tst_Portal::tapButton(QQuickWindow* window, QQuickItem* parent, const QString& text)
{
    QQuickItem* item = nullptr;
    QTRY_VERIFY2((item = findButton(parent, text)), qPrintable(text));
    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier,
        item->mapToScene(QPointF(item->width() / 2, item->height() / 2)).toPoint());
}

// Opens a dialog with the filters textName, Images and All files on a folder with notes.txt and photo.png
std::unique_ptr<QObject> tst_Portal::openFilterDialog(QTemporaryDir& folder, QDBusPendingCall& pending,
    const QString& method, const QString& textName)
{
    for (const QString& name : { QStringLiteral("notes.txt"), QStringLiteral("photo.png") }) {
        QFile file(folder.filePath(name));
        if (!file.open(QIODevice::WriteOnly)) {
            return nullptr;
        }
    }
    FileFilter text { textName, { FilterRule { 0, QStringLiteral("*.txt") } } };
    FileFilter images { QStringLiteral("Images"), { FilterRule { 0, QStringLiteral("*.png") } } };
    FileFilter all { QStringLiteral("All files"), { FilterRule { 0, QStringLiteral("*") } } };
    QVariantMap options;
    options.insert(QStringLiteral("filters"), QVariant::fromValue(FileFilterList { text, images, all }));
    options.insert(QStringLiteral("current_folder"), QByteArray(QFile::encodeName(folder.path()) + '\0'));
    pending = call(QStringLiteral("org.freedesktop.impl.portal.FileChooser"), method,
        { QVariant::fromValue(QDBusObjectPath(nextHandle())), QString(), QString(), QString(), options });
    if (!QTest::qWaitFor([this]() { return m_host.requests.size() == 1; })) {
        return nullptr;
    }

    QQmlComponent component(&m_engine, QUrl::fromLocalFile(QStringLiteral(PORTAL_QML_DIR "/FileChooserDialog.qml")));
    std::unique_ptr<QObject> object(component.createWithInitialProperties({ { QStringLiteral("request"),
        QVariant::fromValue<QObject*>(m_host.requests.first().data()) } }));
    QQuickWindow* window = qobject_cast<QQuickWindow*>(object.get());
    if (!window) {
        qWarning() << component.errorString();
        return nullptr;
    }
    window->resize(480, 800);
    window->show();
    if (!QTest::qWaitForWindowExposed(window)) {
        return nullptr;
    }
    return object;
}

void tst_Portal::chooseFilterFromList()
{
    QTemporaryDir folder;
    QDBusPendingCall pending = QDBusPendingCall::fromError(QDBusError());
    std::unique_ptr<QObject> object = openFilterDialog(folder, pending);
    QQuickWindow* window = qobject_cast<QQuickWindow*>(object.get());
    QVERIFY(window);

    // The filter button is in the bottom row
    QQuickItem* button = findItem(window->contentItem(), QStringLiteral("filterButton"));
    QVERIFY(button);
    QVERIFY(button->mapToScene(QPointF(0, 0)).y() > window->height() / 2);

    tap(window, QStringLiteral("filterButton"));
    QVERIFY(!QTest::currentTestFailed());
    QQuickItem* dialog = qobject_cast<QQuickItem*>(object->findChild<QObject*>(QStringLiteral("filterMenu")));
    QVERIFY(dialog);
    QTRY_VERIFY(dialog->isVisible());
    QCOMPARE(dialog->property("selectedIndex").toInt(), 0);
    // The dialog covers the whole window, the header too
    QCOMPARE(dialog->mapToScene(QPointF(0, 0)), QPointF(0, 0));
    QCOMPARE(dialog->size(), window->size());

    tap(window, QStringLiteral("filter1"));
    QVERIFY(!QTest::currentTestFailed());
    QCOMPARE(window->property("filterIndex").toInt(), 0);
    tapButton(window, dialog, QStringLiteral("Select"));
    QVERIFY(!QTest::currentTestFailed());
    QTRY_VERIFY(!dialog->isVisible());
    QCOMPARE(window->property("filterIndex").toInt(), 1);

    // Only the picture is listed now: a tap opens it
    QTRY_VERIFY(!findItem(window->contentItem(), QStringLiteral("notes.txt")));
    tap(window, QStringLiteral("photo.png"));
    QVERIFY(!QTest::currentTestFailed());
    QDBusMessage reply = waitForReply(pending);
    QCOMPARE(reply.arguments().at(0).toUInt(), 0u);
    QVariantMap results = qdbus_cast<QVariantMap>(reply.arguments().at(1));
    QCOMPARE(results.value(QStringLiteral("uris")).toStringList(),
        QStringList(QUrl::fromLocalFile(folder.filePath(QStringLiteral("photo.png"))).toString(QUrl::FullyEncoded)));
    FileFilter images { QStringLiteral("Images"), { FilterRule { 0, QStringLiteral("*.png") } } };
    QVERIFY(demarshall<FileFilter>(results.value(QStringLiteral("current_filter"))) == images);
}

void tst_Portal::cancelFilterChoice()
{
    QTemporaryDir folder;
    QDBusPendingCall pending = QDBusPendingCall::fromError(QDBusError());
    std::unique_ptr<QObject> object = openFilterDialog(folder, pending);
    QQuickWindow* window = qobject_cast<QQuickWindow*>(object.get());
    QVERIFY(window);

    tap(window, QStringLiteral("filterButton"));
    QVERIFY(!QTest::currentTestFailed());
    QQuickItem* dialog = qobject_cast<QQuickItem*>(object->findChild<QObject*>(QStringLiteral("filterMenu")));
    QVERIFY(dialog);
    QTRY_VERIFY(dialog->isVisible());
    tap(window, QStringLiteral("filter2"));
    QVERIFY(!QTest::currentTestFailed());
    tapButton(window, dialog, QStringLiteral("Cancel"));
    QVERIFY(!QTest::currentTestFailed());
    QTRY_VERIFY(!dialog->isVisible());
    QCOMPARE(window->property("filterIndex").toInt(), 0);

    // Opened again, the dialog shows the filter in use, not the canceled choice
    tap(window, QStringLiteral("filterButton"));
    QVERIFY(!QTest::currentTestFailed());
    QTRY_VERIFY(dialog->isVisible());
    QCOMPARE(dialog->property("selectedIndex").toInt(), 0);

    m_host.requests.first()->cancel();
    QCOMPARE(waitForReply(pending).arguments().at(0).toUInt(), 1u);
}

void tst_Portal::longFilterNameFits()
{
    QTemporaryDir folder;
    QDBusPendingCall pending = QDBusPendingCall::fromError(QDBusError());
    std::unique_ptr<QObject> object = openFilterDialog(folder, pending, QStringLiteral("SaveFile"),
        QStringLiteral("Plain text documents with a very long description (*.txt)"));
    QQuickWindow* window = qobject_cast<QQuickWindow*>(object.get());
    QVERIFY(window);
    window->resize(640, 800);
    QTRY_COMPARE(window->contentItem()->width(), 640.0);

    // Filter, Cancel and Save stay inside the bottom area
    QQuickItem* button = findItem(window->contentItem(), QStringLiteral("filterButton"));
    QVERIFY(button);
    QQuickItem* row = button->parentItem();
    QTRY_VERIFY(row->width() <= row->parentItem()->width());
    QVERIFY(button->width() > 0 && button->width() < button->implicitWidth());

    m_host.requests.first()->cancel();
    QCOMPARE(waitForReply(pending).arguments().at(0).toUInt(), 1u);
}

void tst_Portal::saveFile()
{
    QTemporaryDir folder;
    QVariantMap options;
    options.insert(QStringLiteral("current_name"), QStringLiteral("bookmarks.json"));
    options.insert(QStringLiteral("current_folder"), QByteArray(QFile::encodeName(folder.path()) + '\0'));
    QDBusPendingCall pending = call(QStringLiteral("org.freedesktop.impl.portal.FileChooser"),
        QStringLiteral("SaveFile"),
        { QVariant::fromValue(QDBusObjectPath(nextHandle())), QString(), QString(), QStringLiteral("Export"),
            options });
    QTRY_COMPARE(m_host.requests.size(), 1);
    DialogRequest* request = m_host.requests.first();
    QCOMPARE(request->kind(), QStringLiteral("save"));
    QCOMPARE(request->currentName(), QStringLiteral("bookmarks.json"));
    QCOMPARE(request->folder(), folder.path());

    QString path = folder.filePath(QStringLiteral("bookmarks.json"));
    request->acceptFiles({ path }, -1);
    QVariantMap results = qdbus_cast<QVariantMap>(waitForReply(pending).arguments().at(1));
    QCOMPARE(results.value(QStringLiteral("uris")).toStringList(),
        QStringList(QUrl::fromLocalFile(path).toString(QUrl::FullyEncoded)));
}

void tst_Portal::saveFileCurrentFile()
{
    QTemporaryDir folder;
    QVariantMap options;
    options.insert(QStringLiteral("current_name"), QStringLiteral("ignored.txt"));
    options.insert(QStringLiteral("current_file"),
        QByteArray(QFile::encodeName(folder.filePath(QStringLiteral("notes.txt"))) + '\0'));
    QDBusPendingCall pending = call(QStringLiteral("org.freedesktop.impl.portal.FileChooser"),
        QStringLiteral("SaveFile"),
        { QVariant::fromValue(QDBusObjectPath(nextHandle())), QString(), QString(), QString(), options });
    QTRY_COMPARE(m_host.requests.size(), 1);
    DialogRequest* request = m_host.requests.first();
    QCOMPARE(request->currentName(), QStringLiteral("notes.txt"));
    QCOMPARE(request->folder(), folder.path());
    request->cancel();
    QCOMPARE(waitForReply(pending).arguments().at(0).toUInt(), 1u);
}

void tst_Portal::saveFilesUniqueNames()
{
    QTemporaryDir folder;
    QFile existing(folder.filePath(QStringLiteral("a.txt")));
    QVERIFY(existing.open(QIODevice::WriteOnly));
    existing.close();

    QVariantMap options;
    options.insert(QStringLiteral("files"),
        QVariant::fromValue(QList<QByteArray> { QByteArray("a.txt\0", 6), QByteArray("b.txt\0", 6) }));
    QDBusPendingCall pending = call(QStringLiteral("org.freedesktop.impl.portal.FileChooser"),
        QStringLiteral("SaveFiles"),
        { QVariant::fromValue(QDBusObjectPath(nextHandle())), QString(), QString(), QString(), options });
    QTRY_COMPARE(m_host.requests.size(), 1);
    DialogRequest* request = m_host.requests.first();
    QCOMPARE(request->kind(), QStringLiteral("savefiles"));
    QVERIFY(request->directory());
    QCOMPARE(request->files(), QStringList({ QStringLiteral("a.txt"), QStringLiteral("b.txt") }));

    request->acceptFiles({ folder.path() }, -1);
    QVariantMap results = qdbus_cast<QVariantMap>(waitForReply(pending).arguments().at(1));
    QCOMPARE(results.value(QStringLiteral("uris")).toStringList(),
        QStringList({ QUrl::fromLocalFile(folder.filePath(QStringLiteral("a (2).txt"))).toString(QUrl::FullyEncoded),
            QUrl::fromLocalFile(folder.filePath(QStringLiteral("b.txt"))).toString(QUrl::FullyEncoded) }));
}

void tst_Portal::uniqueFileName_data()
{
    QTest::addColumn<QStringList>("existing");
    QTest::addColumn<QString>("name");
    QTest::addColumn<QString>("expected");

    QTest::newRow("free") << QStringList() << "a.txt"
                          << "a.txt";
    QTest::newRow("taken") << QStringList { "a.txt" } << "a.txt"
                           << "a (2).txt";
    QTest::newRow("taken twice") << QStringList { "a.txt", "a (2).txt" } << "a.txt"
                                 << "a (3).txt";
    QTest::newRow("two suffixes") << QStringList { "x.tar.gz" } << "x.tar.gz"
                                  << "x.tar (2).gz";
    QTest::newRow("no suffix") << QStringList { "README" } << "README"
                               << "README (2)";
    QTest::newRow("hidden") << QStringList { ".config" } << ".config"
                            << ".config (2)";
}

void tst_Portal::uniqueFileName()
{
    QFETCH(QStringList, existing);
    QFETCH(QString, name);
    QFETCH(QString, expected);

    QTemporaryDir folder;
    for (const QString& fileName : existing) {
        QFile file(folder.filePath(fileName));
        QVERIFY(file.open(QIODevice::WriteOnly));
    }
    QCOMPARE(DialogRequest::uniqueFileName(QDir(folder.path()), name), expected);
}

void tst_Portal::settingsDefaults()
{
    QDBusMessage reply = waitForReply(call(QStringLiteral("org.freedesktop.impl.portal.Settings"),
        QStringLiteral("Read"), { QStringLiteral("org.freedesktop.appearance"), QStringLiteral("color-scheme") }));
    QCOMPARE(reply.type(), QDBusMessage::ReplyMessage);
    // The default Glacier theme is dark
    QCOMPARE(reply.arguments().at(0).value<QDBusVariant>().variant().toUInt(), 1u);

    reply = waitForReply(call(QStringLiteral("org.freedesktop.impl.portal.Settings"), QStringLiteral("Read"),
        { QStringLiteral("org.freedesktop.appearance"), QStringLiteral("accent-color") }));
    QCOMPARE(reply.signature(), QStringLiteral("v"));
    AccentColor accent = demarshall<AccentColor>(reply.arguments().at(0).value<QDBusVariant>().variant());
    QCOMPARE(qRound(accent.red * 255), 0x00);
    QCOMPARE(qRound(accent.green * 255), 0x91);
    QCOMPARE(qRound(accent.blue * 255), 0xe5);
}

void tst_Portal::settingsReadAllNamespaces_data()
{
    QTest::addColumn<QStringList>("namespaces");
    QTest::addColumn<bool>("matches");

    QTest::newRow("all") << QStringList() << true;
    QTest::newRow("empty string") << QStringList { QString() } << true;
    QTest::newRow("exact") << QStringList { "org.freedesktop.appearance" } << true;
    QTest::newRow("glob") << QStringList { "org.freedesktop.*" } << true;
    QTest::newRow("other") << QStringList { "org.gnome.desktop.interface" } << false;
    QTest::newRow("other glob") << QStringList { "org.gnome.*" } << false;
}

void tst_Portal::settingsReadAllNamespaces()
{
    QFETCH(QStringList, namespaces);
    QFETCH(bool, matches);

    QDBusMessage reply = waitForReply(call(QStringLiteral("org.freedesktop.impl.portal.Settings"),
        QStringLiteral("ReadAll"), { namespaces }));
    QCOMPARE(reply.type(), QDBusMessage::ReplyMessage);
    QCOMPARE(reply.signature(), QStringLiteral("a{sa{sv}}"));
    SettingsMap values = qdbus_cast<SettingsMap>(reply.arguments().at(0));
    QCOMPARE(values.contains(QStringLiteral("org.freedesktop.appearance")), matches);
    if (matches) {
        QVariantMap appearance = values.value(QStringLiteral("org.freedesktop.appearance"));
        QCOMPARE(appearance.value(QStringLiteral("color-scheme")).toUInt(), 1u);
        QVERIFY(appearance.contains(QStringLiteral("accent-color")));
    }
}

void tst_Portal::settingsUnknownKey()
{
    QDBusMessage reply = waitForReply(call(QStringLiteral("org.freedesktop.impl.portal.Settings"),
        QStringLiteral("Read"), { QStringLiteral("org.freedesktop.appearance"), QStringLiteral("no-such-key") }));
    QCOMPARE(reply.type(), QDBusMessage::ErrorMessage);
    QCOMPARE(reply.errorName(), QStringLiteral("org.freedesktop.portal.Error.NotFound"));

    reply = waitForReply(call(QStringLiteral("org.freedesktop.impl.portal.Settings"), QStringLiteral("Read"),
        { QStringLiteral("org.example"), QStringLiteral("color-scheme") }));
    QCOMPARE(reply.errorName(), QStringLiteral("org.freedesktop.portal.Error.NotFound"));
}

void tst_Portal::settingsChanged()
{
    SignalCollector collector;
    QVERIFY(m_client.connect(QString::fromLatin1(serviceName), QString::fromLatin1(objectPath),
        QStringLiteral("org.freedesktop.impl.portal.Settings"), QStringLiteral("SettingChanged"), &collector,
        SLOT(settingChanged(QString, QString, QDBusVariant))));

    QTemporaryDir folder;
    QString lightTheme = folder.filePath(QStringLiteral("light.json"));
    QFile file(lightTheme);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("{ \"backgroundColor\": \"#f0f0f0\", \"textColor\": \"#000000\", \"accentColor\": \"#ff0000\" }");
    file.close();

    m_theme.setThemePath(lightTheme);
    QTRY_COMPARE(collector.changes.size(), 2);
    QCOMPARE(collector.changes.at(0).at(0).toString(), QStringLiteral("org.freedesktop.appearance"));
    QCOMPARE(collector.changes.at(0).at(1).toString(), QStringLiteral("color-scheme"));
    QCOMPARE(collector.changes.at(0).at(2).toUInt(), 2u);
    QCOMPARE(collector.changes.at(1).at(1).toString(), QStringLiteral("accent-color"));
    AccentColor accent = demarshall<AccentColor>(collector.changes.at(1).at(2));
    QCOMPARE(accent.red, 1.0);
    QCOMPARE(accent.green, 0.0);
    QCOMPARE(accent.blue, 0.0);

    QDBusMessage reply = waitForReply(call(QStringLiteral("org.freedesktop.impl.portal.Settings"),
        QStringLiteral("Read"), { QStringLiteral("org.freedesktop.appearance"), QStringLiteral("color-scheme") }));
    QCOMPARE(reply.arguments().at(0).value<QDBusVariant>().variant().toUInt(), 2u);

    // The same theme again changes nothing
    m_theme.setThemePath(lightTheme);
    QTest::qWait(200);
    QCOMPARE(collector.changes.size(), 2);
}

void tst_Portal::versions()
{
    const QList<QPair<QString, uint>> expected = {
        { QStringLiteral("org.freedesktop.impl.portal.AppChooser"), 2 },
        { QStringLiteral("org.freedesktop.impl.portal.FileChooser"), 4 },
        { QStringLiteral("org.freedesktop.impl.portal.Settings"), 2 },
    };
    for (const QPair<QString, uint>& interface : expected) {
        QDBusMessage reply = waitForReply(call(QStringLiteral("org.freedesktop.DBus.Properties"),
            QStringLiteral("Get"), { interface.first, QStringLiteral("version") }));
        QCOMPARE(reply.type(), QDBusMessage::ReplyMessage);
        QCOMPARE(reply.arguments().at(0).value<QDBusVariant>().variant().toUInt(), interface.second);
    }
}

QTEST_MAIN(tst_Portal)
#include "tst_portal.moc"
