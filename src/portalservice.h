// SPDX-License-Identifier: BSD-3-Clause

#ifndef PORTALSERVICE_H
#define PORTALSERVICE_H

#include <QDBusAbstractAdaptor>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusObjectPath>
#include <QDBusVariant>
#include <QHash>
#include <QObject>

#include "portaltypes.h"

class DialogHost;
class DialogRequest;
class ThemeSettings;

// The object /org/freedesktop/portal/desktop with the backend interfaces that xdg-desktop-portal calls
class PortalService : public QObject {
    Q_OBJECT

public:
    PortalService(const QDBusConnection& connection, DialogHost* dialogHost, ThemeSettings* themeSettings,
        QObject* parent = nullptr);

    // Registers the object; the caller registers the service name
    bool registerObject();

    // Exports the Request object at the handle, shows the dialog and sends the reply when the request finishes
    void startRequest(DialogRequest* request, const QDBusObjectPath& handle, const QDBusMessage& message);
    DialogRequest* request(const QDBusObjectPath& handle) const;

    ThemeSettings* themeSettings() const;
    QDBusConnection connection() const;

private slots:
    void requestFinished(uint response, const QVariantMap& results);

private:
    QDBusConnection m_connection;
    DialogHost* m_dialogHost;
    ThemeSettings* m_themeSettings;
    QHash<QString, DialogRequest*> m_requests;
    QHash<DialogRequest*, QDBusMessage> m_replies;
};

// org.freedesktop.impl.portal.Request on the handle of each request
class RequestAdaptor : public QDBusAbstractAdaptor {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.impl.portal.Request")

public:
    explicit RequestAdaptor(DialogRequest* request);

public slots:
    void Close();

private:
    DialogRequest* m_request;
};

class AppChooserAdaptor : public QDBusAbstractAdaptor {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.impl.portal.AppChooser")
    Q_PROPERTY(uint version READ version CONSTANT)

public:
    explicit AppChooserAdaptor(PortalService* service);
    uint version() const;

public slots:
    uint ChooseApplication(const QDBusObjectPath& handle, const QString& app_id, const QString& parent_window,
        const QStringList& choices, const QVariantMap& options, const QDBusMessage& message, QVariantMap& results);
    void UpdateChoices(const QDBusObjectPath& handle, const QStringList& choices);

private:
    PortalService* m_service;
};

class FileChooserAdaptor : public QDBusAbstractAdaptor {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.impl.portal.FileChooser")
    Q_PROPERTY(uint version READ version CONSTANT)

public:
    explicit FileChooserAdaptor(PortalService* service);
    uint version() const;

public slots:
    uint OpenFile(const QDBusObjectPath& handle, const QString& app_id, const QString& parent_window,
        const QString& title, const QVariantMap& options, const QDBusMessage& message, QVariantMap& results);
    uint SaveFile(const QDBusObjectPath& handle, const QString& app_id, const QString& parent_window,
        const QString& title, const QVariantMap& options, const QDBusMessage& message, QVariantMap& results);
    uint SaveFiles(const QDBusObjectPath& handle, const QString& app_id, const QString& parent_window,
        const QString& title, const QVariantMap& options, const QDBusMessage& message, QVariantMap& results);

private:
    uint start(const QString& kind, const QDBusObjectPath& handle, const QString& appId, const QString& title,
        const QVariantMap& options, const QDBusMessage& message);

    PortalService* m_service;
};

class SettingsAdaptor : public QDBusAbstractAdaptor {
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.impl.portal.Settings")
    Q_PROPERTY(uint version READ version CONSTANT)

public:
    explicit SettingsAdaptor(PortalService* service);
    uint version() const;

public slots:
    SettingsMap ReadAll(const QStringList& namespaces);
    QDBusVariant Read(const QString& name_space, const QString& key, const QDBusMessage& message);

signals:
    void SettingChanged(const QString& name_space, const QString& key, const QDBusVariant& value);

private:
    QVariantMap appearance() const;

    PortalService* m_service;
};

#endif // PORTALSERVICE_H
