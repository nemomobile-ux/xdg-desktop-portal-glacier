// SPDX-License-Identifier: BSD-3-Clause

#include "portalservice.h"
#include "dialoghost.h"
#include "dialogrequest.h"
#include "themesettings.h"

#include <QLoggingCategory>

Q_LOGGING_CATEGORY(lcPortal, "glacier.portal")

static const char appearanceNamespace[] = "org.freedesktop.appearance";

PortalService::PortalService(const QDBusConnection& connection, DialogHost* dialogHost,
    ThemeSettings* themeSettings, QObject* parent)
    : QObject(parent)
    , m_connection(connection)
    , m_dialogHost(dialogHost)
    , m_themeSettings(themeSettings)
{
    registerPortalTypes();
    new AppChooserAdaptor(this);
    new FileChooserAdaptor(this);
    new SettingsAdaptor(this);
}

bool PortalService::registerObject()
{
    return m_connection.registerObject(QStringLiteral("/org/freedesktop/portal/desktop"), this,
        QDBusConnection::ExportAdaptors);
}

void PortalService::startRequest(DialogRequest* request, const QDBusObjectPath& handle, const QDBusMessage& message)
{
    message.setDelayedReply(true);
    request->setParent(this);
    new RequestAdaptor(request);

    QString path = handle.path();
    if (!m_connection.registerObject(path, request, QDBusConnection::ExportAdaptors)) {
        qCWarning(lcPortal) << "Cannot export the request object at" << path;
    }
    m_requests.insert(path, request);

    m_replies.insert(request, message);
    connect(request, &DialogRequest::finished, this, &PortalService::requestFinished);

    m_dialogHost->show(request);
}

void PortalService::requestFinished(uint response, const QVariantMap& results)
{
    DialogRequest* request = qobject_cast<DialogRequest*>(sender());
    QString path = m_requests.key(request);
    m_connection.unregisterObject(path);
    m_requests.remove(path);
    // The reply carries the response and the results of the dialog
    m_connection.send(m_replies.take(request).createReply({ QVariant::fromValue(response), results }));
    request->deleteLater();
}

DialogRequest* PortalService::request(const QDBusObjectPath& handle) const
{
    return m_requests.value(handle.path());
}

ThemeSettings* PortalService::themeSettings() const
{
    return m_themeSettings;
}

QDBusConnection PortalService::connection() const
{
    return m_connection;
}

RequestAdaptor::RequestAdaptor(DialogRequest* request)
    : QDBusAbstractAdaptor(request)
    , m_request(request)
{
}

void RequestAdaptor::Close()
{
    m_request->close();
}

AppChooserAdaptor::AppChooserAdaptor(PortalService* service)
    : QDBusAbstractAdaptor(service)
    , m_service(service)
{
}

uint AppChooserAdaptor::version() const
{
    return 2;
}

uint AppChooserAdaptor::ChooseApplication(const QDBusObjectPath& handle, const QString& app_id,
    const QString& parent_window, const QStringList& choices, const QVariantMap& options,
    const QDBusMessage& message, QVariantMap& results)
{
    Q_UNUSED(parent_window)
    Q_UNUSED(results)
    DialogRequest* request = new DialogRequest(QStringLiteral("app"), app_id, QString(), options);
    request->setChoices(choices);
    m_service->startRequest(request, handle, message);
    // The reply is sent when the user answers
    return DialogRequest::Ended;
}

void AppChooserAdaptor::UpdateChoices(const QDBusObjectPath& handle, const QStringList& choices)
{
    DialogRequest* request = m_service->request(handle);
    if (request) {
        request->setChoices(choices);
    }
}

FileChooserAdaptor::FileChooserAdaptor(PortalService* service)
    : QDBusAbstractAdaptor(service)
    , m_service(service)
{
}

uint FileChooserAdaptor::version() const
{
    return 4;
}

uint FileChooserAdaptor::OpenFile(const QDBusObjectPath& handle, const QString& app_id, const QString& parent_window,
    const QString& title, const QVariantMap& options, const QDBusMessage& message, QVariantMap& results)
{
    Q_UNUSED(parent_window)
    Q_UNUSED(results)
    return start(QStringLiteral("open"), handle, app_id, title, options, message);
}

uint FileChooserAdaptor::SaveFile(const QDBusObjectPath& handle, const QString& app_id, const QString& parent_window,
    const QString& title, const QVariantMap& options, const QDBusMessage& message, QVariantMap& results)
{
    Q_UNUSED(parent_window)
    Q_UNUSED(results)
    return start(QStringLiteral("save"), handle, app_id, title, options, message);
}

uint FileChooserAdaptor::SaveFiles(const QDBusObjectPath& handle, const QString& app_id, const QString& parent_window,
    const QString& title, const QVariantMap& options, const QDBusMessage& message, QVariantMap& results)
{
    Q_UNUSED(parent_window)
    Q_UNUSED(results)
    return start(QStringLiteral("savefiles"), handle, app_id, title, options, message);
}

uint FileChooserAdaptor::start(const QString& kind, const QDBusObjectPath& handle, const QString& appId,
    const QString& title, const QVariantMap& options, const QDBusMessage& message)
{
    DialogRequest* request = new DialogRequest(kind, appId, title, options);
    m_service->startRequest(request, handle, message);
    return DialogRequest::Ended;
}

SettingsAdaptor::SettingsAdaptor(PortalService* service)
    : QDBusAbstractAdaptor(service)
    , m_service(service)
{
    ThemeSettings* theme = service->themeSettings();
    connect(theme, &ThemeSettings::colorSchemeChanged, this, [this, theme]() {
        emit SettingChanged(QString::fromLatin1(appearanceNamespace), QStringLiteral("color-scheme"),
            QDBusVariant(theme->colorScheme()));
    });
    connect(theme, &ThemeSettings::accentColorChanged, this, [this, theme]() {
        emit SettingChanged(QString::fromLatin1(appearanceNamespace), QStringLiteral("accent-color"),
            QDBusVariant(QVariant::fromValue(theme->accentColor())));
    });
}

uint SettingsAdaptor::version() const
{
    return 2;
}

QVariantMap SettingsAdaptor::appearance() const
{
    ThemeSettings* theme = m_service->themeSettings();
    QVariantMap values;
    values.insert(QStringLiteral("color-scheme"), theme->colorScheme());
    values.insert(QStringLiteral("accent-color"), QVariant::fromValue(theme->accentColor()));
    return values;
}

SettingsMap SettingsAdaptor::ReadAll(const QStringList& namespaces)
{
    QString name = QString::fromLatin1(appearanceNamespace);
    bool matches = namespaces.isEmpty();
    for (const QString& pattern : namespaces) {
        // Globbing is supported only for trailing sections: "org.freedesktop.*"
        if (pattern.isEmpty() || pattern == name
            || (pattern.endsWith(QLatin1String(".*")) && name.startsWith(pattern.chopped(1)))) {
            matches = true;
        }
    }

    SettingsMap result;
    if (matches) {
        result.insert(name, appearance());
    }
    return result;
}

QDBusVariant SettingsAdaptor::Read(const QString& name_space, const QString& key, const QDBusMessage& message)
{
    QVariantMap values = appearance();
    if (name_space != QLatin1String(appearanceNamespace) || !values.contains(key)) {
        message.setDelayedReply(true);
        m_service->connection().send(message.createErrorReply(QStringLiteral("org.freedesktop.portal.Error.NotFound"),
            QStringLiteral("Requested setting not found")));
        return QDBusVariant();
    }
    return QDBusVariant(values.value(key));
}
