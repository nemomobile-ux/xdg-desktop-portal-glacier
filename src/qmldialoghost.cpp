// SPDX-License-Identifier: BSD-3-Clause

#include "qmldialoghost.h"
#include "dialogrequest.h"
#include "iconprovider.h"

#include <QLoggingCategory>
#include <QQmlComponent>
#include <QQuickWindow>

Q_DECLARE_LOGGING_CATEGORY(lcPortal)

QmlDialogHost::QmlDialogHost()
{
    m_engine.addImageProvider(QStringLiteral("appicon"), new IconProvider);
}

void QmlDialogHost::show(DialogRequest* request)
{
    QString typeName = request->kind() == QLatin1String("app") ? QStringLiteral("AppChooserDialog")
                                                               : QStringLiteral("FileChooserDialog");
    QQmlComponent component(&m_engine, QStringLiteral("Glacier.Portal"), typeName);
    QObject* object = component.createWithInitialProperties({ { QStringLiteral("request"),
        QVariant::fromValue<QObject*>(request) } });
    QQuickWindow* window = qobject_cast<QQuickWindow*>(object);
    if (!window) {
        qCWarning(lcPortal) << "Cannot create the dialog" << typeName << component.errors();
        delete object;
        request->cancel();
        return;
    }

    // The window goes away with the request: answered, cancelled or closed by xdg-desktop-portal
    QObject::connect(request, &DialogRequest::finished, window, &QObject::deleteLater);
    // Closed from the compositor: the same as Cancel
    QObject::connect(window, &QQuickWindow::closing, request, &DialogRequest::cancel);
    window->show();
    window->requestActivate();
}
