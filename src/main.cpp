// SPDX-License-Identifier: BSD-3-Clause

#include "portalservice.h"
#include "qmldialoghost.h"
#include "themesettings.h"

#include <MDConfItem>
#include <QDBusConnection>
#include <QGuiApplication>
#include <QLoggingCategory>

Q_DECLARE_LOGGING_CATEGORY(lcPortal)

int main(int argc, char* argv[])
{
    // The dialogs look like the Glacier apps
    qputenv("QT_QUICK_CONTROLS_STYLE", "Nemo");

    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("xdg-desktop-portal-glacier"));
    app.setQuitOnLastWindowClosed(false);

    ThemeSettings themeSettings;
    MDConfItem themePath(QStringLiteral("/nemo/apps/libglacier/themePath"));
    themeSettings.setThemePath(themePath.value().toString());
    QObject::connect(&themePath, &MDConfItem::valueChanged, &themeSettings, [&themeSettings, &themePath]() {
        themeSettings.setThemePath(themePath.value().toString());
    });

    QmlDialogHost dialogHost;
    QDBusConnection connection = QDBusConnection::sessionBus();
    PortalService service(connection, &dialogHost, &themeSettings);
    if (!service.registerObject()) {
        qCCritical(lcPortal) << "Cannot register the portal object:" << connection.lastError().message();
        return 1;
    }
    if (!connection.registerService(QStringLiteral("org.freedesktop.impl.portal.desktop.glacier"))) {
        qCCritical(lcPortal) << "Cannot register the service name:" << connection.lastError().message();
        return 1;
    }

    return app.exec();
}
